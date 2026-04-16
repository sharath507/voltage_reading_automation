#include "controller.h"

#include "measurement.h"
#include "storage.h"

ProcessController::ProcessController(MeasurementEngine& engine, StorageManager& storage)
    : engine_(engine), storage_(storage) {}

void ProcessController::begin() {
  mutex_ = xSemaphoreCreateMutex();
}

bool ProcessController::start(const MeasurementConfig& cfg, String& err) {
  if (cfg.batteryId < 1 || cfg.batteryId > 16) {
    err = "battery_id must be 1..16";
    return false;
  }
  if (cfg.intervalSec < 1 || cfg.intervalSec > 10) {
    err = "interval_sec must be 1..10";
    return false;
  }
  if (cfg.iterations < 1) {
    err = "iterations must be >= 1";
    return false;
  }

  xSemaphoreTake(mutex_, portMAX_DELAY);
  if (status_ == RunStatus::Running) {
    xSemaphoreGive(mutex_);
    err = "Already running";
    return false;
  }

  cfg_ = cfg;
  currentIteration_ = 0;
  abortRequested_ = false;
  status_ = RunStatus::Running;
  xSemaphoreGive(mutex_);

  if (taskHandle_ == nullptr) {
    BaseType_t ok = xTaskCreatePinnedToCore(taskTrampoline_, "meas_task", 6144, this, 2,
                                           &taskHandle_, 1);
    if (ok != pdPASS) {
      xSemaphoreTake(mutex_, portMAX_DELAY);
      status_ = RunStatus::Stopped;
      xSemaphoreGive(mutex_);
      err = "Failed to create measurement task";
      taskHandle_ = nullptr;
      return false;
    }
  }

  return true;
}

bool ProcessController::abort(String& err) {
  (void)err;
  xSemaphoreTake(mutex_, portMAX_DELAY);
  if (status_ != RunStatus::Running) {
    status_ = RunStatus::Stopped;
    abortRequested_ = false;
    xSemaphoreGive(mutex_);
    return true;
  }
  abortRequested_ = true;
  xSemaphoreGive(mutex_);
  return true;
}

ControllerStatusView ProcessController::getStatus() {
  xSemaphoreTake(mutex_, portMAX_DELAY);
  ControllerStatusView v;
  v.batteryId = cfg_.batteryId;
  v.intervalSec = cfg_.intervalSec;
  v.iterationsTotal = cfg_.iterations;
  v.currentIteration = currentIteration_;
  v.status = statusToString_(status_);
  xSemaphoreGive(mutex_);
  return v;
}

void ProcessController::taskTrampoline_(void* arg) {
  static_cast<ProcessController*>(arg)->taskLoop_();
}

void ProcessController::taskLoop_() {
  // Task scheduling logic:
  // - Runs independently of the web UI.
  // - Uses FreeRTOS delays instead of Arduino delay() for cooperative multitasking.
  // - Takes 100 ADC samples per iteration, averages to one value, stores one CSV row.

  for (;;) {
    MeasurementConfig localCfg;
    xSemaphoreTake(mutex_, portMAX_DELAY);
    RunStatus st = status_;
    localCfg = cfg_;
    bool abortReq = abortRequested_;
    xSemaphoreGive(mutex_);

    if (st != RunStatus::Running) {
      vTaskDelay(pdMS_TO_TICKS(200));
      continue;
    }

    if (abortReq) {
      xSemaphoreTake(mutex_, portMAX_DELAY);
      abortRequested_ = false;
      status_ = RunStatus::Stopped;
      xSemaphoreGive(mutex_);
      continue;
    }

    uint32_t nextIteration;
    xSemaphoreTake(mutex_, portMAX_DELAY);
    nextIteration = currentIteration_ + 1;
    xSemaphoreGive(mutex_);

    if (nextIteration > localCfg.iterations) {
      xSemaphoreTake(mutex_, portMAX_DELAY);
      status_ = RunStatus::Completed;
      xSemaphoreGive(mutex_);
      continue;
    }

    // DEMUX selection then ADC sampling.
    engine_.selectBattery(localCfg.batteryId);
    float v = engine_.readVoltageAveraged100();

    String timestamp = uptimeTimeString_();
    storage_.appendReading(localCfg.batteryId, nextIteration, v, timestamp);

    xSemaphoreTake(mutex_, portMAX_DELAY);
    currentIteration_ = nextIteration;
    xSemaphoreGive(mutex_);

    // Interval timing between iterations.
    for (uint32_t i = 0; i < localCfg.intervalSec * 10; i++) {
      xSemaphoreTake(mutex_, portMAX_DELAY);
      bool abortNow = abortRequested_;
      xSemaphoreGive(mutex_);
      if (abortNow) break;
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
}

String ProcessController::uptimeTimeString_() {
  // Refresh persistence logic:
  // - Timestamp is derived from ESP32 uptime. It continues even if the user refreshes.
  // - For absolute wall clock time, add NTP and store epoch.

  uint32_t sec = millis() / 1000;
  uint32_t hh = (sec / 3600) % 24;
  uint32_t mm = (sec / 60) % 60;
  uint32_t ss = sec % 60;

  char buf[16];
  snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", (unsigned long)hh, (unsigned long)mm,
           (unsigned long)ss);
  return String(buf);
}

String ProcessController::statusToString_(RunStatus st) {
  switch (st) {
    case RunStatus::Idle:
      return "Idle";
    case RunStatus::Running:
      return "Running";
    case RunStatus::Stopped:
      return "Stopped";
    case RunStatus::Completed:
      return "Completed";
  }
  return "Idle";
}

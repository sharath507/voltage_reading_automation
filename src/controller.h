#pragma once

#include <Arduino.h>

#include "measurement.h"

// Process Controller
// - Owns the run state (Idle/Running/Stopped/Completed)
// - Starts/stops a FreeRTOS measurement task
// - Keeps state independent from the web page, so refresh does not interrupt measurement

enum class RunStatus : uint8_t {
  Idle,
  Running,
  Stopped,
  Completed,
};

struct ControllerStatusView {
  String status;
  uint8_t batteryId;
  uint32_t intervalSec;
  uint32_t iterationsTotal;
  uint32_t currentIteration;
};

class MeasurementEngine;
class StorageManager;

class ProcessController {
 public:
  ProcessController(MeasurementEngine& engine, StorageManager& storage);

  void begin();

  bool start(const MeasurementConfig& cfg, String& err);
  bool abort(String& err);

  ControllerStatusView getStatus();

 private:
  static void taskTrampoline_(void* arg);
  void taskLoop_();

  String uptimeTimeString_();
  String statusToString_(RunStatus st);

  MeasurementEngine& engine_;
  StorageManager& storage_;

  SemaphoreHandle_t mutex_ = nullptr;

  MeasurementConfig cfg_;
  RunStatus status_ = RunStatus::Idle;
  uint32_t currentIteration_ = 0;
  bool abortRequested_ = false;

  TaskHandle_t taskHandle_ = nullptr;
};

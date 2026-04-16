#pragma once

#include <Arduino.h>

struct MeasurementConfig {
  uint8_t batteryId = 1;     // 1..16
  uint32_t iterations = 100; // number of rows to produce
  uint32_t intervalSec = 1;  // time between rows
};

struct MeasurementRow {
  uint8_t batteryId;
  uint32_t iteration;
  float voltage;
  String timestamp;
};

class MeasurementEngine {
 public:
  void begin();

  // DEMUX selection using 4 GPIO lines (S0..S3). For battery channel N (0..15),
  // the binary value of N is written on S3..S0.
  void selectBattery(uint8_t batteryId);

  // Reads ADC 100 times, averages, then applies scaling.
  // This matches the requirement "take 100 readings" but stores one averaged sample per iteration.
  float readVoltageAveraged100();

 private:
  uint16_t readAdcRaw();
};

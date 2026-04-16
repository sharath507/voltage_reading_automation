#pragma once

#include <Arduino.h>

class StorageManager {
 public:
  bool begin();

  bool ensureCsvHeader();
  bool appendReading(uint8_t batteryId, uint32_t iteration, float voltage, const String& timestamp);

  // Reads the last N CSV data lines (excluding header) and returns JSON-ready rows.
  // Output JSON format is built by the WebServer module.
  bool readLastLines(size_t maxLines, String& outCsvLines);

  bool clearCsv();

  const char* csvPath() const { return "/readings.csv"; }
};

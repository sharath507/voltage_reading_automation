#include "storage.h"

#include <FS.h>
#include <LittleFS.h>

namespace {
constexpr const char* kHeader = "battery_id,iteration,voltage,timestamp\n";
}

bool StorageManager::begin() {
  if (!LittleFS.begin(true)) {
    return false;
  }
  return ensureCsvHeader();
}

bool StorageManager::ensureCsvHeader() {
  if (!LittleFS.exists(csvPath())) {
    File f = LittleFS.open(csvPath(), FILE_WRITE);
    if (!f) return false;
    f.print(kHeader);
    f.close();
    return true;
  }

  // If file exists but is empty/corrupted, re-add header.
  File f = LittleFS.open(csvPath(), FILE_READ);
  if (!f) return false;
  size_t sz = f.size();
  f.close();

  if (sz == 0) {
    File fw = LittleFS.open(csvPath(), FILE_WRITE);
    if (!fw) return false;
    fw.print(kHeader);
    fw.close();
  }

  return true;
}

bool StorageManager::appendReading(uint8_t batteryId, uint32_t iteration, float voltage, const String& timestamp) {
  File f = LittleFS.open(csvPath(), FILE_APPEND);
  if (!f) return false;

  // CSV format:
  // battery_id,iteration,voltage,timestamp
  // B1,1,12.45,10:00:01
  String line;
  line.reserve(48);
  line += "B";
  line += String(batteryId);
  line += ",";
  line += String(iteration);
  line += ",";
  line += String(voltage, 3);
  line += ",";
  line += timestamp;
  line += "\n";

  size_t written = f.print(line);
  f.close();
  return written == line.length();
}

bool StorageManager::readLastLines(size_t maxLines, String& outCsvLines) {
  outCsvLines = "";

  File f = LittleFS.open(csvPath(), FILE_READ);
  if (!f) return false;

  // Simple tail implementation:
  // Read from end backwards until we collect maxLines newline boundaries.
  // This avoids loading the whole file into RAM.
  const size_t fileSize = f.size();
  if (fileSize == 0) {
    f.close();
    return true;
  }

  size_t pos = fileSize;
  size_t foundNewlines = 0;
  const size_t kChunk = 256;

  while (pos > 0 && foundNewlines <= maxLines + 1) {
    size_t readLen = (pos >= kChunk) ? kChunk : pos;
    pos -= readLen;
    f.seek(pos, SeekSet);

    uint8_t buf[kChunk];
    size_t n = f.read(buf, readLen);

    for (size_t i = 0; i < n; i++) {
      if (buf[i] == '\n') foundNewlines++;
    }

    if (foundNewlines > maxLines + 1) break;
  }

  f.seek(pos, SeekSet);

  // Skip header line.
  String all = f.readString();
  f.close();

  int firstNl = all.indexOf('\n');
  if (firstNl >= 0) {
    all = all.substring(firstNl + 1);
  } else {
    all = "";
  }

  // Keep only last maxLines lines.
  // Count lines and drop leading ones if needed.
  size_t lineCount = 0;
  for (size_t i = 0; i < all.length(); i++) {
    if (all[i] == '\n') lineCount++;
  }

  if (lineCount <= maxLines) {
    outCsvLines = all;
    return true;
  }

  size_t drop = lineCount - maxLines;
  size_t idx = 0;
  while (idx < all.length() && drop > 0) {
    if (all[idx] == '\n') drop--;
    idx++;
  }

  outCsvLines = all.substring(idx);
  return true;
}

bool StorageManager::clearCsv() {
  if (LittleFS.exists(csvPath())) {
    LittleFS.remove(csvPath());
  }
  return ensureCsvHeader();
}

#include <Arduino.h>

#include <WiFi.h>

#include "controller.h"
#include "measurement.h"
#include "storage.h"
#include "webserver.h"

// ========================
// Configurable Pin Mapping
// ========================

// ADC input pin for voltage reading
const int ADC_PIN = 34;

// 4 select pins for DEMUX channel selection
const int SEL0 = 25;
const int SEL1 = 26;
const int SEL2 = 27;
const int SEL3 = 14;

// ========================
// WiFi Configuration
// ========================

static const char* WIFI_SSID = "YOUR_SSID";
static const char* WIFI_PASS = "YOUR_PASSWORD";

// ========================
// Global Modules
// ========================

static MeasurementEngine gEngine;
static StorageManager gStorage;
static ProcessController gController(gEngine, gStorage);
static WebServerModule gWeb(gStorage, gController);

// ========================
// Setup / Loop
// ========================

static void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(200);
  }
}

void setup() {
  Serial.begin(115200);

  gEngine.begin();

  if (!gStorage.begin()) {
    Serial.println("LittleFS mount failed");
  }

  gController.begin();

  connectWiFi();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  gWeb.begin();
}

void loop() {
  // Web server is async; measurement runs in FreeRTOS task.
  // Keep loop light.
  delay(50);
}

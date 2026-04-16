#include "webserver.h"

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <AsyncJson.h>
#include <LittleFS.h>

#include "index_html.h"
#include "storage.h"
#include "controller.h"

namespace {
AsyncWebServer server(80);
}

WebServerModule::WebServerModule(StorageManager& storage, ProcessController& controller)
    : storage_(storage), controller_(controller) {}

bool WebServerModule::begin() {
  setupRoutes_();
  server.begin();
  return true;
}

String WebServerModule::jsonEscape_(const String& in) {
  String out;
  out.reserve(in.length() + 8);
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else out += c;
  }
  return out;
}

void WebServerModule::setupRoutes_() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    AsyncWebServerResponse* resp = request->beginResponse_P(200, "text/html", INDEX_HTML);
    resp->addHeader("Cache-Control", "no-store");
    request->send(resp);
  });

  server.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest* request) {
    ControllerStatusView st = controller_.getStatus();

    String batteryLabel = (st.batteryId >= 1 && st.batteryId <= 16) ? (String("B") + st.batteryId) : "";

    String json;
    json.reserve(256);
    json += "{";
    json += "\"status\":\"" + jsonEscape_(st.status) + "\",";
    json += "\"battery_id\":" + String(st.batteryId) + ",";
    json += "\"battery_label\":\"" + jsonEscape_(batteryLabel) + "\",";
    json += "\"interval_sec\":" + String(st.intervalSec) + ",";
    json += "\"total_iterations\":" + String(st.iterationsTotal) + ",";
    json += "\"current_iteration\":" + String(st.currentIteration);
    json += "}";

    AsyncWebServerResponse* resp = request->beginResponse(200, "application/json", json);
    resp->addHeader("Cache-Control", "no-store");
    request->send(resp);
  });

  server.on("/api/recent", HTTP_GET, [this](AsyncWebServerRequest* request) {
    size_t limit = 60;
    if (request->hasParam("limit")) {
      limit = (size_t)request->getParam("limit")->value().toInt();
      if (limit == 0) limit = 60;
      if (limit > 200) limit = 200;
    }

    String lines;
    if (!storage_.readLastLines(limit, lines)) {
      request->send(500, "application/json", "{\"rows\":[]}");
      return;
    }

    // lines is CSV data lines: B1,1,12.45,10:00:01\n...
    // Convert to JSON array.
    String json;
    json.reserve(lines.length() + 64);
    json += "{\"rows\":[";

    int start = 0;
    bool first = true;
    while (start < (int)lines.length()) {
      int end = lines.indexOf('\n', start);
      if (end < 0) end = lines.length();
      String line = lines.substring(start, end);
      start = end + 1;

      if (line.length() == 0) continue;

      int c1 = line.indexOf(',');
      int c2 = (c1 >= 0) ? line.indexOf(',', c1 + 1) : -1;
      int c3 = (c2 >= 0) ? line.indexOf(',', c2 + 1) : -1;
      if (c1 < 0 || c2 < 0 || c3 < 0) continue;

      String battery = line.substring(0, c1);
      String iteration = line.substring(c1 + 1, c2);
      String voltage = line.substring(c2 + 1, c3);
      String timestamp = line.substring(c3 + 1);

      if (!first) json += ",";
      first = false;

      json += "{";
      json += "\"battery\":\"" + jsonEscape_(battery) + "\",";
      json += "\"iteration\":" + iteration + ",";
      json += "\"voltage\":" + voltage + ",";
      json += "\"timestamp\":\"" + jsonEscape_(timestamp) + "\"";
      json += "}";
    }

    json += "]}";

    AsyncWebServerResponse* resp = request->beginResponse(200, "application/json", json);
    resp->addHeader("Cache-Control", "no-store");
    request->send(resp);
  });

  // JSON body endpoints
  AsyncCallbackJsonWebHandler* startHandler = new AsyncCallbackJsonWebHandler(
      "/api/start", [this](AsyncWebServerRequest* request, JsonVariant& json) {
        JsonObject obj = json.as<JsonObject>();
        MeasurementConfig cfg;
        cfg.batteryId = (uint8_t)(obj["battery_id"] | 1);
        cfg.intervalSec = (uint32_t)(obj["interval_sec"] | 1);
        cfg.iterations = (uint32_t)(obj["iterations"] | 100);

        String err;
        bool ok = controller_.start(cfg, err);

        String resp = "{\"ok\":";
        resp += ok ? "true" : "false";
        if (!ok) resp += ",\"error\":\"" + jsonEscape_(err) + "\"";
        resp += "}";

        request->send(ok ? 200 : 400, "application/json", resp);
      });
  server.addHandler(startHandler);

  AsyncCallbackJsonWebHandler* abortHandler = new AsyncCallbackJsonWebHandler(
      "/api/abort", [this](AsyncWebServerRequest* request, JsonVariant& json) {
        (void)json;
        String err;
        bool ok = controller_.abort(err);

        String resp = "{\"ok\":";
        resp += ok ? "true" : "false";
        if (!ok) resp += ",\"error\":\"" + jsonEscape_(err) + "\"";
        resp += "}";

        request->send(ok ? 200 : 400, "application/json", resp);
      });
  server.addHandler(abortHandler);

  AsyncCallbackJsonWebHandler* clearHandler = new AsyncCallbackJsonWebHandler(
      "/api/clear", [this](AsyncWebServerRequest* request, JsonVariant& json) {
        (void)json;
        bool ok = storage_.clearCsv();
        request->send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
      });
  server.addHandler(clearHandler);

  server.on("/export.csv", HTTP_GET, [this](AsyncWebServerRequest* request) {
    request->send(LittleFS, storage_.csvPath(), "text/csv", true);
  });

  server.onNotFound([](AsyncWebServerRequest* request) {
    request->send(404, "text/plain", "Not Found");
  });
}

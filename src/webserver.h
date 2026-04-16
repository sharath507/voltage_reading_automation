#pragma once

#include <Arduino.h>

class StorageManager;
class ProcessController;

class WebServerModule {
 public:
  WebServerModule(StorageManager& storage, ProcessController& controller);

  bool begin();

 private:
  StorageManager& storage_;
  ProcessController& controller_;

  void setupRoutes_();

  static String jsonEscape_(const String& in);
};

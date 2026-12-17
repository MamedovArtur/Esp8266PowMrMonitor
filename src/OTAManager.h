#pragma once
#include <ArduinoOTA.h>
class OTAManager {
  bool started = false;

public:
  void tick(const MonitorConfig &c) {
    if (!WiFi.isConnected() ||
        ESP.getFlashChipRealSize() != ESP.getFlashChipSize())
      return;
    if (!started) {
      ArduinoOTA.setHostname(c.hostname);
      ArduinoOTA.setPassword(c.admin);
      ArduinoOTA.begin(false);
      started = true;
    }
    ArduinoOTA.handle();
  }
};

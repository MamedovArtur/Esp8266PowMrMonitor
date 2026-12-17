#pragma once
#include "ConfigManager.h"
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>

class WiFiManager {
  static constexpr uint32_t windowMs = 5 * 60 * 1000;
  bool ap = false, mdns = false;
  uint32_t opened = 0;

  void closeMDNS() {
    if (mdns) MDNS.close();
    mdns = false;
  }

public:
  static constexpr const char *setupSSID = "PowMR-Setup";

  void begin(const MonitorConfig &c) {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.hostname(c.hostname);
    WiFi.setAutoReconnect(true);
    if (*c.ip) {
      IPAddress ip, gw, mask, dns;
      ip.fromString(c.ip);
      gw.fromString(c.gateway);
      mask.fromString(c.mask);
      dns.fromString(c.dns);
      WiFi.config(ip, gw, mask, dns);
    }
    if (*c.ssid)
      WiFi.begin(c.ssid, c.wifiPass);
  }

  bool pairing() const { return ap; }
  unsigned secondsLeft() const {
    uint32_t elapsed = millis() - opened;
    return ap && elapsed < windowMs ? (windowMs - elapsed + 999) / 1000 : 0;
  }

  void stopPairing(const MonitorConfig &c) {
    // Do not resume normal HTTP routes while the open AP is still running.
    WiFi.softAPdisconnect(true);
    if (!WiFi.mode(WIFI_STA)) {
      opened = millis() - windowMs;
      return;
    }
    ap = false;
    begin(c);
  }

  void togglePairing(const MonitorConfig &c) {
    if (ap) {
      stopPairing(c);
      return;
    }
    closeMDNS();
    WiFi.setAutoReconnect(false);
    WiFi.disconnect();
    // Scanning for nearby SSIDs needs the station interface enabled.
    ap = true;
    opened = millis();
    if (!WiFi.softAP(setupSSID, nullptr, 1, 0, 1)) {
      Serial.println("Cannot start pairing AP");
      stopPairing(c);
    }
  }

  void tick(const MonitorConfig &c) {
    if (ap) {
      if (!secondsLeft()) stopPairing(c);
      return;
    }
    if (!WiFi.isConnected()) {
      closeMDNS();
      return;
    }
    if (!mdns) {
      mdns = MDNS.begin(c.hostname);
      if (mdns) MDNS.addService("http", "tcp", 80);
    }
    if (mdns) MDNS.update();
  }
};

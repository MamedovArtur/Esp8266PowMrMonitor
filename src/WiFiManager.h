#pragma once
#include "ConfigManager.h"
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
class WiFiManager {
  bool ap = false, mdns = false;
  uint32_t lastUp = 0;

public:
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
  void tick(const MonitorConfig &c) {
    bool up = WiFi.status() == WL_CONNECTED;
    if (up) {
      lastUp = millis();
      if (ap) {
        WiFi.softAPdisconnect(true);
        ap = false;
      }
      if (!mdns) {
        mdns = MDNS.begin(c.hostname);
        if (mdns)
          MDNS.addService("http", "tcp", 80);
      }
      if (mdns)
        MDNS.update();
    } else {
      if (mdns) {
        MDNS.close();
        mdns = false;
      }
      if (!ap && (!*c.ssid || millis() - lastUp > 30000)) {
        WiFi.mode(WIFI_AP_STA);
        ap = WiFi.softAP("PowMR-Setup", c.admin);
      }
    }
  }
};

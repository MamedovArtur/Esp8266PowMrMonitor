#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <coredecls.h>
#include <sys/time.h>
#include <time.h>

class MonitorTime {
  bool connected = false;
  uint32_t requested = 0;

public:
  uint32_t synced = 0;
  bool ntp = false;
  static bool plausible(int64_t epoch) {
    return epoch >= 1704067200 && epoch <= 4102444799LL;
  }
  uint32_t now() const {
    time_t t = time(nullptr);
    return synced && plausible(t) ? t : 0;
  }
  void begin() {
    setenv("TZ", "EET-2EEST,M3.5.0/3,M10.5.0/4", 1);
    tzset();
    settimeofday_cb([this](bool network) {
      if (network && plausible(time(nullptr))) {
        synced = time(nullptr);
        ntp = true;
      }
    });
  }
  void request() {
    requested = millis();
    configTime("EET-2EEST,M3.5.0/3,M10.5.0/4", "pool.ntp.org",
               "time.cloudflare.com", "time.google.com");
  }
  void tick() {
    bool online = WiFi.isConnected();
    if (online && (!connected || millis() - requested >= 21600000UL))
      request();
    connected = online;
  }
  void browser(uint32_t t) {
    if (ntp || !plausible(t))
      return;
    timeval tv{static_cast<time_t>(t), 0};
    if (settimeofday(&tv, nullptr) == 0)
      synced = t;
  }
  const char *source() const {
    if (!now())
      return "unsynced";
    if (!connected || now() > synced + (ntp ? 21660u : 60u))
      return "holdover";
    return ntp ? "NTP" : "browser";
  }
};

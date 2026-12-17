#pragma once
#include <cassert>
#include <cstring>
#include <cstdint>

inline uint32_t nowMs = 0;
inline uint32_t millis() { return nowMs; }
constexpr int WIFI_STA = 1;
struct IPAddress { void fromString(const char *) {} };
inline struct {
  bool ap = false, connected = false, reconnect = false;
  bool canStart = true;
  int attempts = 0;
  void persistent(bool value) { assert(!value); }
  bool mode(int mode) { assert(mode == WIFI_STA); ap = false; return true; }
  void hostname(const char *) {}
  void setAutoReconnect(bool enabled) { reconnect = enabled; }
  void config(IPAddress, IPAddress, IPAddress, IPAddress) {}
  void begin(const char *, const char *) { ++attempts; }
  void disconnect() { connected = false; }
  bool isConnected() { return connected; }
  int softAPIP() { return 1; }
  bool softAP(const char *name, const char *password, int, int, int clients) {
    assert(!strcmp(name, "PowMR-Setup") && !password && clients == 1);
    return ap = canStart;
  }
  void softAPdisconnect(bool) { ap = false; }
} WiFi;
inline struct { void println(const char *) {} } Serial;

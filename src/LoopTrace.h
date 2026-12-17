#pragma once
#include <stdint.h>
#ifdef ARDUINO_ARCH_ESP8266
#include <Arduino.h>
#include <esp8266_peri.h>
#endif

// One aligned RTC word. eboot uses words 0..31 during OTA.
namespace LoopTrace {
enum Stage : uint8_t {
  Unknown,
  Setup,
  Uart,
  Clock,
  Heap,
  Storage,
  Read,
  Csv,
  Chart,
  Tcp,
  Http,
  Wifi,
  Ota,
  Mqtt,
  Config,
  Oled,
  Usb,
  Scheduler,
  Count
};
constexpr const char *names[] = {
    "unknown",      "setup",      "uart",
    "clock",        "heap",       "history_storage",
    "history_read", "csv_format", "chart_aggregate",
    "history_tcp",  "http",       "wifi",
    "ota",          "mqtt",       "config",
    "oled",         "usb",        "yield"};
static_assert(sizeof(names) / sizeof(*names) == Count, "stage names");
constexpr uint32_t encode(Stage stage) {
  return 0x504d0000u | ((255u - stage) << 8) | stage;
}
inline Stage decode(uint32_t word) {
  auto id = static_cast<Stage>(word & 255);
  return id < Count && word == encode(id) ? id : Unknown;
}
inline Stage current = Unknown, previous = Unknown, slowest = Unknown;
inline uint32_t entered = 0, longestUs = 0, maxLoopUs = 0;
inline void mark(Stage stage) {
#ifdef ARDUINO_ARCH_ESP8266
  if (stage == current)
    return;
  uint32_t now = micros();
  uint32_t elapsed = now - entered;
  if (current != Unknown && current != Setup && elapsed > longestUs) {
    slowest = current;
    longestUs = elapsed;
  }
  RTC_USER_MEM[127] = encode(stage);
  current = stage;
  entered = now;
#else
  current = stage;
#endif
}
inline void begin() {
#ifdef ARDUINO_ARCH_ESP8266
  auto reason = ESP.getResetInfoPtr()->reason;
  if (reason == REASON_WDT_RST || reason == REASON_SOFT_WDT_RST ||
      reason == REASON_EXCEPTION_RST)
    previous = decode(RTC_USER_MEM[127]);
#endif
  mark(Setup);
}
inline void pause() {
  mark(Scheduler);
  yield();
}
} // namespace LoopTrace

#pragma once
#include <Arduino.h>
struct Diagnostics {
  uint32_t ok = 0, crc = 0, timeout = 0, invalid = 0, exceptions = 0,
           lastGood = 0, bytes = 0;
  char packet[193] = {};
  void capture(const uint8_t *p, size_t n) {
    const char *hex = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) {
      packet[2 * i] = hex[p[i] >> 4];
      packet[2 * i + 1] = hex[p[i] & 15];
    }
    packet[2 * n] = 0;
  }
};

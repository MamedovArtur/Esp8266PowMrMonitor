#pragma once
#include "InverterProtocol.h"
#include <string.h>

namespace Profile {
// Persisted indices. Append new profiles without reordering existing entries.
constexpr uint8_t Auto = 0, Generic = 1, Hvm42E = 2;
constexpr const char *names[] = {
    "Auto", "WiFi-VM", "POW-HVM4.2K-24V-E", "POW-HVM1.5H-12V",
    "POW-HVM2.0H-12V", "POW-HVM2.4H-24V", "POW-HVM3.2H-24V",
    "POW-HVM10.2M", "POW-HVM3.6M-24V", "POW-HVM4.2M-24V",
    "POW-HVM5.5K-48V", "POW-HVM6.2M-48V", "POW-HVM8.2M"};
constexpr size_t count = sizeof(names) / sizeof(names[0]);

// Modbus Read Device Identification, individual access to ModelName (05).
inline void identify(uint8_t slave, uint8_t (&q)[7]) {
  q[0] = slave;
  q[1] = 0x2b;
  q[2] = 0x0e;
  q[3] = 4;
  q[4] = 5;
  const auto crc = Rtu::crc(q, 5);
  q[5] = crc;
  q[6] = crc >> 8;
}
inline uint8_t match(const uint8_t *p, size_t n, uint8_t slave) {
  if (n < 13 || p[0] != slave || p[1] != 0x2b || p[2] != 0x0e ||
      p[3] != 4 || (p[4] != 0x82 && p[4] != 0x83) || p[5] || p[6] ||
      p[7] != 1 || p[8] != 5 || n != size_t(p[9]) + 12 || Rtu::crc(p,n))
    return Generic;
  for (uint8_t i = Hvm42E; i < count; ++i)
    if (strlen(names[i]) == p[9] && !memcmp(p + 10, names[i], p[9]))
      return i;
  return Generic;
}
}

#pragma once
#include "InverterProtocol.h"
#include <string.h>

namespace Profile {
// Persisted indices. Append new profiles without reordering existing entries.
constexpr uint8_t Auto = 0, Generic = 1, Hvm42E = 2, Hvm15H = 3, Hvm20H = 4,
                  Hvm24H = 5, Hvm32H = 6, Hvm102M = 7, Hvm36M = 8,
                  Hvm42M = 9, Retired55K = 10, Hvm62M = 11, Hvm82M = 12,
                  Hvm62E = 13, Lvm36M = 14, Hvm62MN = 19, Mps5500 = 28;
constexpr const char *names[] = {
    "Auto", "WiFi-VM", "POW-HVM4.2K-24V-E", "POW-HVM1.5H-12V",
    "POW-HVM2.0H-12V", "POW-HVM2.4H-24V", "POW-HVM3.2H-24V",
    "POW-HVM10.2M", "POW-HVM3.6M-24V", "POW-HVM4.2M-24V",
    "", "POW-HVM6.2M-48V", "POW-HVM8.2M", "POW-HVM6.2K-48V-E",
    "POW-LVM3.6M-24V", "POW-LVM6.2M-48V", "POW-HVM2H-12V-N",
    "POW-HVM3.2H-24V-N", "POW-HVM4.2M-24V-N", "POW-HVM6.2M-48V-N",
    "VM-3KW", "VM-5KW", "VM PLUS-3.5KW-WIFI", "VM PLUS-5.5KW-WIFI",
    "SM-3.2KW-24V", "SM-3.2KW-48V", "SM-5.2KW-48V",
    "MPS-VI1-3500W-24V", "MPS-VI1-5500W-48V"};
constexpr size_t count = sizeof(names) / sizeof(names[0]);

static_assert(count == Mps5500 + 1, "Assign a write policy when adding a profile");

// Keep the old EEPROM and API indices of the models after HVM5.5K.
inline bool selectable(unsigned profile) {
  return profile < count && names[profile][0] != 0;
}

inline bool experimental(uint8_t profile) {
  return profile >= Lvm36M && profile <= Mps5500;
}

inline bool usesEspHome(uint8_t profile) {
  if (experimental(profile)) return true;
  switch (profile) {
    case Hvm15H: case Hvm20H: case Hvm32H: case Hvm36M:
    case Hvm42M: case Hvm62M: case Hvm82M:
      return true;
    default: return false;
  }
}
inline bool supportsWrites(uint8_t profile, uint8_t allowedProfile = Auto) {
  return profile == Hvm42E || profile == Hvm62E ||
         profile == Hvm24H || profile == Hvm102M ||
         (profile == allowedProfile && usesEspHome(profile));
}

// Programs 02 and 11. Refer to the revision notes in the compatibility table.
struct CurrentLimits {
  uint8_t total, grid;
  bool grid2A;
};
inline CurrentLimits currents(uint8_t profile) {
  if (experimental(profile)) return {80, 60, false};
  switch (profile) {
    case Hvm42E: case Hvm62E:
      return {120, 100, true};
    case Hvm15H: case Hvm20H: case Hvm24H: case Hvm32H:
      return {80, 60, true};
    case Hvm36M: case Hvm62M:
      return {120, 60, true}; // Retain the ESPHome grid ceiling for unclear revisions.
    case Hvm42M:
      return {140, 100, true};
    case Hvm82M: case Hvm102M:
      return {160, 140, true};
    default:
      return {90, 90, false};
  }
}
inline Rtu::Setting setting(uint8_t profile, unsigned key) {
  auto s = Rtu::settings[key];
  const auto limits = currents(profile);
  if (s.writeAddress == 5022) s.maximum = limits.total;
  if (s.writeAddress == 5024) {
    s.maximum = limits.grid;
    if (limits.grid2A) s.extra = 2;
  }
  // A menu option alone does not establish its Modbus encoding.
  if (s.writeAddress == 5017) {
    if (experimental(profile) || profile == Hvm15H || profile == Hvm20H || profile == Hvm24H || profile == Hvm32H)
      s.minimum = 0;
    if (profile == Hvm102M || profile == Hvm62M || profile == Hvm62MN) {
      s.minimum = 0;
      s.maximum = 2;
    }
  }
  if (profile == Hvm102M && s.writeAddress == 5018) s.maximum = 3;
  return s;
}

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
    if (selectable(i) && strlen(names[i]) == p[9] && !memcmp(p + 10, names[i], p[9]))
      return i;
  return Generic;
}
}

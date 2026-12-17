#pragma once
#include "DisplayPages.h"
#include "InverterProfile.h"
#include "Simulation.h"
#include <EEPROM.h>
inline bool hasSettingsPassword(const char *password) {
  const size_t n = strnlen(password, 33);
  return n >= 8 && n <= 32 && strcmp(password, "00000000") != 0;
}
struct MonitorConfig {
  uint32_t magic;
  char ssid[33], wifiPass[65], admin[33], hostname[33], broker[65], user[65],
      mqttPass[65], prefix[65];
  char ip[16], gateway[16], mask[16], dns[16];
  uint32_t baud;
  uint16_t mqttPort;
  uint8_t slave, poll;
  uint8_t displayMode, simulationMode;
  char legacyName[30];
  uint8_t allowedProfile; // Zero in previous versions. Never carry consent to another profile.
  uint8_t swapPower; // Previously zeroed by every v5 save.
  uint8_t profile; // Reuse the zero terminator of the retired login field.
  uint8_t legacyAuth;
  uint16_t checksum;
  char discoveryPrefix[49], previousDiscovery[49], model[49];
  uint16_t extendedChecksum;
};
static_assert(offsetof(MonitorConfig, checksum) == offsetof(MonitorConfig, legacyName) + 34,
              "The v3 EEPROM checksum offset must stay unchanged");
class ConfigManager {
  static uint16_t sum(const MonitorConfig &c) {
    return Rtu::crc((const uint8_t *)&c, offsetof(MonitorConfig, checksum));
  }

public:
  MonitorConfig c{};
  bool save(MonitorConfig &next) {
    if(next.magic!=0x504d0005){
      memset(next.discoveryPrefix,0,sizeof next.discoveryPrefix);
      memset(next.previousDiscovery,0,sizeof next.previousDiscovery);
      memset(next.model,0,sizeof next.model);
      strcpy(next.discoveryPrefix,"homeassistant");
      strcpy(next.model,"WiFi-VM");
      next.profile = Profile::Auto;
      next.swapPower = 0;
      next.allowedProfile = 0;
      next.magic=0x504d0005;
    }
    memset(next.legacyName, 0, sizeof(next.legacyName));
    if (!Profile::selectable(next.profile) || next.swapPower > 1) return false;
    if (!Profile::usesEspHome(next.profile) || next.allowedProfile != next.profile)
      next.allowedProfile = 0;
    next.legacyAuth = 0;
    next.checksum = sum(next);
    next.extendedChecksum=Rtu::crc(reinterpret_cast<const uint8_t*>(&next),offsetof(MonitorConfig,extendedChecksum));
    EEPROM.put(0, next);
    if (!EEPROM.commit())
      return false;
    return true;
  }
  bool begin() {
    EEPROM.begin(1024);
    EEPROM.get(0, c);
    if (c.magic == 0x504d0005) {
      if (c.swapPower > 1 || sum(c) != c.checksum ||
          c.extendedChecksum != Rtu::crc(reinterpret_cast<const uint8_t *>(&c),
                                         offsetof(MonitorConfig, extendedChecksum)))
        return false;
      if (c.profile == Profile::Retired55K) {
        c.profile = Profile::Generic;
        c.poll = 0;
        return save(c);
      }
      return Profile::selectable(c.profile);
    }
    if ((c.magic == 0x504d0003 || c.magic == 0x504d0004) &&
        sum(c) == c.checksum && c.displayMode <= ButtonOnly &&
        c.simulationMode <= Simulation::Blackout) {
      if (c.magic == 0x504d0004)
        return c.legacyAuth <= 1 && save(c);
      c.magic = 0x504d0004;
      c.profile = 0;
      return save(c);
    }
    // Each extension starts at the preceding format's checksum offset.
    const bool version1 = c.magic == 0x504d0001;
    const size_t oldSize = version1 ? offsetof(MonitorConfig, displayMode)
                                    : offsetof(MonitorConfig, legacyName);
    uint16_t oldChecksum;
    EEPROM.get(oldSize, oldChecksum);
    if ((version1 || c.magic == 0x504d0002) &&
        Rtu::crc(reinterpret_cast<const uint8_t *>(&c), oldSize) ==
            oldChecksum) {
      if (version1) {
        c.displayMode = AutoScroll;
        c.simulationMode = 0;
      }
      memset(c.legacyName, 0, sizeof(c.legacyName));
      c.profile = 0;
      c.magic = 0x504d0004;
      return save(c);
    }
    c = {};
    c.magic = 0x504d0004;
    c.displayMode = AutoScroll;
    c.baud = 2400;
    c.slave = 5;
    c.mqttPort = 1883;
    strcpy(c.hostname, "powmr");
    snprintf(c.prefix, sizeof(c.prefix), "powmr/%06x", ESP.getChipId());
    return save(c);
  }
};

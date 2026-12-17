#pragma once
#include "InverterProtocol.h"
#include <LittleFS.h>
#include <algorithm>

// Estimated AC import, independent of the history ring and MQTT connectivity.
class GridImport {
  struct __attribute__((packed)) Snapshot {
    uint32_t magic;
    uint64_t mWh;
    uint16_t crc;
  };
  static constexpr uint32_t magic = 0x50474901;
  static uint16_t checksum(const Snapshot &s) {
    return Rtu::crc(reinterpret_cast<const uint8_t *>(&s), sizeof s - 2);
  }
  bool simulated = false, enabled = false, measured = false;
  int active = -1;
  uint64_t saved = 0;
  double wattMs = 0;
  float previous = NAN;
  uint32_t lastSample = 0, lastSave = 0;

  const char *path(int slot) const {
    if (simulated)
      return slot ? "/sim-grid1.bin" : "/sim-grid0.bin";
    return slot ? "/grid1.bin" : "/grid0.bin";
  }
  bool read(int slot, Snapshot &s) const {
    File f = LittleFS.open(path(slot), "r");
    return f && f.size() == sizeof s &&
           f.read(reinterpret_cast<uint8_t *>(&s), sizeof s) == sizeof s &&
           s.magic == magic && checksum(s) == s.crc;
  }
  bool save(int slot, uint64_t total) {
    Snapshot s{magic, total, 0};
    s.crc = checksum(s);
    File f = LittleFS.open(path(slot), "w");
    if (!f || f.write(reinterpret_cast<uint8_t *>(&s), sizeof s) != sizeof s)
      return false;
    f.close();
    return read(slot, s) && s.mWh == total;
  }

public:
  static float power(const InverterData &d) {
    if (d.v[GridOn] == 0)
      return 0;
    if (d.v[GridOn] != 1)
      return NAN;
    for (Metric m : {LoadW, ChargeW, DischargeW, PvW})
      if (!std::isfinite(d.v[m]) || d.v[m] < 0)
        return NAN;
    return std::max(0.f,
                    d.v[LoadW] + d.v[ChargeW] - d.v[DischargeW] - d.v[PvW]);
  }
  void begin(bool mounted, bool sim) {
    if (!mounted)
      return;
    simulated = sim;
    bool found = false;
    for (int slot = 0; slot < 2; ++slot) {
      if (!LittleFS.exists(path(slot)))
        continue;
      found = true;
      Snapshot s;
      if (read(slot, s) && (active < 0 || s.mWh > saved)) {
        active = slot;
        saved = s.mWh;
      }
    }
    // Never replace an unreadable existing counter with a new zero.
    enabled = !found || active >= 0;
  }
  bool known() const { return active >= 0; }
  double kWh() const { return saved / 1000000.; }

  void tick(uint32_t now, const InverterData *sample) {
    if (!enabled)
      return;
    if (sample) {
      float watts = power(*sample);
      uint32_t elapsed = now - lastSample;
      if (std::isfinite(previous) && std::isfinite(watts) && elapsed &&
          elapsed <= 10000) {
        wattMs += (double(previous) + watts) * 0.5 * elapsed;
        measured = true;
      }
      previous = watts;
      lastSample = now;
    } else if (now - lastSample > 10000) {
      previous = NAN;
    }
    if (!measured || now - lastSave < 60000)
      return;
    lastSave = now;
    // Carry fractional mWh across checkpoints. Only publish verified totals.
    const uint64_t delta = uint64_t(wattMs / 3600.);
    if (known() && !delta)
      return;
    const int slot = active == 0 ? 1 : 0;
    if (!save(slot, saved + delta))
      return;
    saved += delta;
    wattMs -= delta * 3600.;
    active = slot;
  }
};

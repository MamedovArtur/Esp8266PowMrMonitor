#pragma once
#include "InverterData.h"
#include <algorithm>
#include <cstring>
#include <limits>

// The order and scales of these 16 values define the v2 disk format.
struct Column {
  const char *name;
  Metric metric;
  uint16_t scale;
  uint8_t legacy;
};
constexpr Column columns[] = {{"grid_v", GridV, 10, 0},
                              {"grid_hz", GridHz, 100, 18},
                              {"battery_v", BatV, 100, 3},
                              {"charge_a", ChargeA, 10, 8},
                              {"discharge_a", DischargeA, 10, 10},
                              {"soc", Soc, 10, 12},
                              {"charge_w_calc", ChargeW, 1, 22},
                              {"discharge_w_calc", DischargeW, 1, 25},
                              {"charging_calc", Charging, 100, 27},
                              {"load_w", LoadW, 1, 6},
                              {"load_w_max", LoadW, 1, 7},
                              {"load_va", LoadVA, 1, 21},
                              {"load_pct", LoadPct, 10, 20},
                              {"pv_w", PvW, 1, 15},
                              {"pv_v", PvV, 10, 19},
                              {"pv_a_calc", PvA, 100, 26}};
constexpr unsigned packedColumns = sizeof(columns) / sizeof(columns[0]);
enum HistoryField : unsigned {
  AverageLoad = 9,
  PeakLoad = 10,
  NetCurrent = packedColumns,
  LoadWh,
  ChargeWh,
  DischargeWh,
  GridPresent,
  FreeRam,
  MinRam,
  Fragmentation,
  LargestBlock,
  SignalDbm,
  UartErrors,
  MqttStatus,
  ResetCode,
  BootSession,
  UptimeSeconds,
  columnCount
};
constexpr const char *extraNames[] = {
    "battery_a_calc",    "load_wh",   "charge_wh",     "discharge_wh",
    "grid_present_calc", "free_heap", "min_free_heap", "heap_fragmentation",
    "max_free_block",    "rssi",      "uart_errors",   "mqtt_connected",
    "reset_code",        "boot_id",   "uptime_s"};
static_assert(columnCount <= 32 &&
                  columnCount ==
                      packedColumns + sizeof(extraNames) / sizeof(*extraNames),
              "history field mask");
inline const char *columnName(unsigned i) {
  return i < packedColumns ? columns[i].name : extraNames[i - packedColumns];
}

struct __attribute__((packed)) SystemMinute {
  uint16_t freeBytes = UINT16_MAX, minimum = UINT16_MAX, largest = UINT16_MAX;
  uint8_t fragmentation = UINT8_MAX;
  int8_t rssi = INT8_MIN;
  uint8_t errors = UINT8_MAX, mqtt = UINT8_MAX, reset = UINT8_MAX;
  void observe(uint32_t bytes, uint32_t block, uint8_t frag, int signal,
               bool connected, uint8_t reason) {
    freeBytes = std::min<uint32_t>(bytes, UINT16_MAX - 1);
    if (freeBytes < minimum)
      minimum = freeBytes;
    largest = std::min<uint32_t>(block, UINT16_MAX - 1);
    fragmentation = frag;
    rssi = signal > INT8_MIN && signal < 0 ? signal : INT8_MIN;
    mqtt = connected;
    reset = reason;
  }
};
struct __attribute__((packed)) Minute {
  uint32_t utc, uptime, boot;
  uint16_t values[packedColumns];
  uint32_t mWh[3];
  SystemMinute system;
  uint16_t crc;
  double get(unsigned i) const {
    if (i < packedColumns)
      return values[i] == UINT16_MAX ? NAN
                                     : values[i] / double(columns[i].scale);
    if (i >= LoadWh && i <= DischargeWh) {
      uint32_t n = mWh[i - LoadWh];
      return n == UINT32_MAX ? NAN : n / 1000.;
    }
    switch (i) {
    case NetCurrent:
      return get(3) - get(4);
    case GridPresent:
      return values[0] == UINT16_MAX ? NAN : double(values[0] > 0);
    case FreeRam:
      return system.freeBytes == UINT16_MAX ? NAN : system.freeBytes;
    case MinRam:
      return system.minimum == UINT16_MAX ? NAN : system.minimum;
    case Fragmentation:
      return system.fragmentation == UINT8_MAX ? NAN : system.fragmentation;
    case LargestBlock:
      return system.largest == UINT16_MAX ? NAN : system.largest;
    case SignalDbm:
      return system.rssi == INT8_MIN ? NAN : system.rssi;
    case UartErrors:
      return system.errors == UINT8_MAX ? NAN : system.errors;
    case MqttStatus:
      return system.mqtt == UINT8_MAX ? NAN : system.mqtt;
    case ResetCode:
      return system.reset == UINT8_MAX ? NAN : system.reset;
    case BootSession:
      return boot;
    case UptimeSeconds:
      return uptime;
    default:
      return NAN;
    }
  }
};
static_assert(sizeof(Minute) == 69, "history v2 record layout");
struct __attribute__((packed)) LegacyMinute {
  uint32_t utc, uptime, boot;
  uint16_t values[28];
  uint32_t mWh[3];
  uint16_t crc;
  void convert(Minute &r) const {
    r = Minute{};
    r.utc = utc;
    r.uptime = uptime;
    r.boot = boot;
    for (unsigned i = 0; i < packedColumns; ++i)
      r.values[i] = values[columns[i].legacy];
    memcpy(r.mWh, mWh, sizeof mWh);
  }
};
static_assert(sizeof(LegacyMinute) == 82, "history v1 record layout");
struct MinuteStats {
  struct Stat {
    double sum = 0;
    float low = INFINITY, high = -INFINITY, last = NAN;
    unsigned n = 0;
    void add(float v) {
      if (std::isfinite(v)) {
        sum += v;
        low = std::min(low, v);
        high = std::max(high, v);
        last = v;
        ++n;
      }
    }
  } stats[MetricCount];
  double energy[3]{};
  bool measured[3]{};
  void sample(const InverterData &d) {
    for (unsigned i = 0; i < MetricCount; ++i)
      stats[i].add(d.v[i]);
  }
  // Endpoints may straddle a minute. Integrate only the specified fraction.
  void integrate(const InverterData &a, const InverterData &b, double first,
                 double last, uint32_t ms) {
    Metric powers[] = {LoadW, ChargeW, DischargeW};
    for (unsigned i = 0; i < 3; ++i) {
      double x = a.v[powers[i]], y = b.v[powers[i]];
      if (!std::isfinite(x) || !std::isfinite(y) || x < 0 || y < 0)
        continue;
      energy[i] +=
          (x + (y - x) * (first + last) * 0.5) * (last - first) * ms / 3600.;
      measured[i] = true;
    }
  }
  Minute finish(uint32_t boot, uint32_t uptime, uint32_t utc) const {
    Minute r{};
    r.boot = boot;
    r.uptime = uptime;
    r.utc = utc;
    for (unsigned i = 0; i < packedColumns; ++i) {
      auto &s = stats[columns[i].metric];
      double v = s.n ? s.sum / s.n : NAN;
      if (i == PeakLoad)
        v = s.high;
      if (columns[i].metric == Soc)
        v = s.last;
      double n = round(v * columns[i].scale);
      r.values[i] = std::isfinite(n) && n >= 0 && n < UINT16_MAX ? uint16_t(n)
                                                                 : UINT16_MAX;
    }
    for (unsigned i = 0; i < 3; ++i)
      r.mWh[i] = measured[i] ? uint32_t(round(energy[i])) : UINT32_MAX;
    return r;
  }
};

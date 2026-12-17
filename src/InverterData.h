#pragma once
#include <cmath>
#include <stdint.h>
enum Metric {
  GridV,
  GridHz,
  GridOn,
  GridW,
  Bypass,
  BatV,
  ChargeA,
  DischargeA,
  BatA,
  ChargeW,
  DischargeW,
  Soc,
  Charging,
  Bms,
  BatTemp,
  OutV,
  OutHz,
  LoadW,
  LoadVA,
  LoadPct,
  Source,
  PvV,
  PvA,
  PvW,
  Mppt,
  Temp,
  Mode,
  Fault,
  Warning,
  MetricCount
};
struct InverterData {
  float v[MetricCount];
  InverterData() { clear(); }
  void clear() {
    for (auto &value : v)
      value = NAN;
  }
  void derive() {
    v[GridOn] = std::isfinite(v[GridV]) && std::isfinite(v[GridHz]) ? float(v[GridV] > 0 && v[GridHz] > 0) : NAN;
    v[PvA] = v[PvV] > 0 ? v[PvW] / v[PvV] : NAN;
    v[BatA] = v[ChargeA] - v[DischargeA];
    v[ChargeW] = v[ChargeA] * v[BatV];
    v[DischargeW] = v[DischargeA] * v[BatV];
    v[Charging] = std::isfinite(v[ChargeA]) ? float(v[ChargeA] > 0) : NAN;
  }
};
static const char *const keys[] = {"grid_v",
                                   "grid_hz",
                                   "grid_present_calc",
                                   "grid_w",
                                   "bypass",
                                   "battery_v",
                                   "charge_a",
                                   "discharge_a",
                                   "battery_a_calc",
                                   "charge_w_calc",
                                   "discharge_w_calc",
                                   "soc",
                                   "charging_calc",
                                   "bms",
                                   "battery_c",
                                   "output_v",
                                   "output_hz",
                                   "load_w",
                                   "load_va",
                                   "load_pct",
                                   "source",
                                   "pv_v",
                                   "pv_a_calc",
                                   "pv_w",
                                   "mppt",
                                   "inverter_c",
                                   "mode",
                                   "error",
                                   "warning"};
static const char *const units[] = {
    "V", "Hz", "",  "W",  "",  "V", "A", "A", "A", "W", "W",  "%", "", "", "°C",
    "V", "Hz", "W", "VA", "%", "",  "V", "A", "W", "",  "°C", "",  "", ""};

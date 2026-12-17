#pragma once
#include "Firmware.h"
#include "InverterData.h"
#include <ArduinoJson.h>

class MqttDiscovery {
public:
  enum Extra {
    EnergyLoad = MetricCount,
    EnergyCharge,
    EnergyDischarge,
    GridEnergyCalc,
    GridPowerCalc,
    Link,
    Node,
    Rssi,
    Uptime,
    Total
  };
  static const char *key(unsigned i) {
    static const char *const extra[] = {
        "load_energy",   "charge_energy", "discharge_energy",
        "grid_energy_calc", "grid_w_calc",
        "inverter_link", "esp_status",    "wifi_rssi",
        "uptime"};
    return i < MetricCount ? keys[i] : extra[i - MetricCount];
  }
  bool binary(unsigned i) const {
    return i == GridOn || i == Charging || i == Link || i == Node;
  }
  const char *deviceClass(unsigned i) const {
    if (i >= EnergyLoad && i <= GridEnergyCalc)
      return "energy";
    if (i == GridOn)
      return "power";
    if (i == Charging)
      return "battery_charging";
    if (i == GridPowerCalc)
      return "power";
    if (i == Node || i == Link)
      return "connectivity";
    if (i == Rssi)
      return "signal_strength";
    if (i == Uptime)
      return "duration";
    if (i >= MetricCount)
      return nullptr;
    const char *unit = units[i];
    if (!strcmp(unit, "W"))
      return "power";
    if (!strcmp(unit, "VA"))
      return "apparent_power";
    if (!strcmp(unit, "A"))
      return "current";
    if (!strcmp(unit, "V"))
      return "voltage";
    if (!strcmp(unit, "Hz"))
      return "frequency";
    if (i == Soc)
      return "battery";
    if (i == Temp || i == BatTemp)
      return "temperature";
    return nullptr;
  }
  static bool physicalMetric(unsigned i) {
    switch (i) {
    case GridV:
    case GridHz:
    case GridOn:
    case PvV:
    case PvW:
    case PvA:
    case BatV:
    case BatA:
    case ChargeA:
    case DischargeA:
    case ChargeW:
    case DischargeW:
    case Charging:
    case Soc:
    case OutV:
    case OutHz:
    case LoadW:
    case LoadVA:
    case LoadPct:
      return true;
    default:
      return false;
    }
  }

  static const char *name(unsigned i) {
    static const char *const names[] = {
        "Grid voltage", "Grid frequency", "Grid presence", "Grid power",
        "Bypass", "Battery voltage", "Battery charge current",
        "Battery discharge current", "Battery current", "Battery charge power",
        "Battery discharge power", "Battery level", "Battery charging",
        "Battery management system", "Battery temperature", "Output voltage",
        "Output frequency", "Load power", "Load apparent power", "Load percentage",
        "Power source", "Solar voltage", "Solar current", "Solar power",
        "MPPT", "Inverter temperature", "Operating mode", "Fault", "Warning",
        "Load energy", "Battery charge energy", "Battery discharge energy",
        "Grid import energy (estimated)", "Grid import power (estimated)",
        "Inverter connectivity", "Monitor connectivity", "Wi-Fi signal strength",
        "Uptime"};
    static_assert(sizeof(names) / sizeof(*names) == Total, "Missing MQTT label");
    return names[i];
  }

  const String &clientId, &base, &model;
  bool simulation;
  JsonDocument &d;

  void component(unsigned i) {
    d.clear();
    d["p"] = binary(i) ? "binary_sensor" : "sensor";
    d["name"] = name(i);
    d["uniq_id"] = clientId + "_" + key(i);
    if (i == Charging && !simulation)
      d["def_ent_id"] = "binary_sensor.powmr_battery_charging";
    const String availability = base + "/availability";
    if (i == Node)
      d["stat_t"] = availability;
    if (i < MetricCount || i == GridPowerCalc) {
      auto topics = d.createNestedArray("avty");
      topics.createNestedObject()["topic"] = availability;
      topics.createNestedObject()["topic"] = base + "/link";
      d["avty_mode"] = "all";
    } else if (i != Node)
      d["avty_t"] = availability;
    if (i != Node) {
      d["val_tpl"] = String("{{value_json.") + key(i) + "|default(none)}}";
      d["exp_aft"] = 15;
    }
    bool energy = i >= EnergyLoad && i <= GridEnergyCalc;
    const char *unit = i < MetricCount ? units[i]
                       : i == GridPowerCalc ? "W"
                       : energy        ? "kWh"
                       : i == Rssi     ? "dBm"
                       : i == Uptime   ? "s"
                                       : "";
    if (*unit)
      d["unit_of_meas"] = unit;
    auto cls = deviceClass(i);
    if (cls)
      d["dev_cla"] = cls;
    if (energy)
      d["stat_cla"] = "total_increasing";
    else if (*unit)
      d["stat_cla"] = "measurement";
    if (binary(i)) {
      d["pl_on"] = i == Node ? "online" : "1";
      d["pl_off"] = i == Node ? "offline" : "0";
    }
    if (i >= Link)
      d["ent_cat"] = "diagnostic";
  }

  // Serialize one component at a time. The complete tree exceeds ESP8266 RAM.
  size_t render(const String &url, String *out) {
    d.clear();
    auto dev = d.createNestedObject("dev");
    dev.createNestedArray("ids").add(clientId);
    dev["name"] = simulation ? "PowMR Inverter (simulation)" : "PowMR Inverter";
    dev["mf"] = "PowMR";
    dev["mdl"] = model;
    dev["sw"] = firmwareVersion;
    dev["cu"] = url;
    auto origin = d.createNestedObject("o");
    origin["name"] = "PowMR ESP Monitor";
    origin["sw"] = firmwareVersion;
    d["stat_t"] = base + "/state";
    if (d.overflowed())
      return 0;
    String header;
    serializeJson(d, header);
    if (header.length() != measureJson(d))
      return 0;
    header[header.length() - 1] = ',';
    header += "\"cmps\":{";
    if (out)
      *out += header;
    size_t length = header.length();
    bool first = true;
    for (unsigned i = 0; i < Total; ++i) {
      if (i < MetricCount && !physicalMetric(i) &&
          !(simulation && (i == GridW || i == Temp || i == Fault || i == Warning)))
        continue;
      component(i);
      if (d.overflowed())
        return 0;
      // Component IDs are fixed ASCII keys, independent of the translated name.
      length += (first ? 3 : 4) + strlen(key(i)) + measureJson(d);
      if (out) {
        *out += first ? "\"" : ",\"";
        *out += key(i);
        *out += "\":";
        serializeJson(d, *out);
      }
      first = false;
    }
    if (out)
      *out += "}}";
    return length + 2;
  }
};

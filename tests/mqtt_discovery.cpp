#include <cassert>
#include <iostream>
#include <string>
using String = std::string;
#include "../src/MqttDiscovery.h"

int main() {
  for (bool simulation : {false, true}) {
    StaticJsonDocument<1280> scratch;
    String id = simulation ? "powmr-759c0c-sim" : "powmr-759c0c";
    String base = simulation ? "powmr/759c0c/simulation" : "powmr/759c0c";
    String model = "POW-HVM4.2K-24V-E";
    String url = "http://192.0.2.1/";
    MqttDiscovery config{id, base, model, simulation, scratch};
    String out;
    const size_t size = config.render(url, nullptr);
    assert(size && config.render(url, &out) == size && out.size() == size);
    DynamicJsonDocument doc(32768);
    assert(!deserializeJson(doc, out));
    auto components = doc["cmps"].as<JsonObject>();
    assert(components.size() == (simulation ? 32 : 28));
    assert(components["charging_calc"]["dev_cla"] == "battery_charging");
    assert(components["charging_calc"]["p"] == "binary_sensor");
    assert(components["grid_present_calc"]["dev_cla"] == "power");
    assert(components["load_w"]["name"] == "Load power");
    assert(components["load_w"]["uniq_id"] == id + "_load_w");
    assert(components["charge_energy"]["stat_cla"] == "total_increasing");
    assert(components["grid_energy_calc"]["unit_of_meas"] == "kWh");
    assert(components["esp_status"]["stat_t"] == base + "/availability");
    assert(components["inverter_link"]["ent_cat"] == "diagnostic");
    assert(doc["dev"]["cu"] == url && doc["dev"]["sw"] == firmwareVersion);
    for (auto item : components) {
      String key = item.key().c_str();
      assert(item.value()["uniq_id"] == id + "_" + key);
      assert(item.value()["name"] != key);
    }
    std::cout << out << std::endl;
  }
}

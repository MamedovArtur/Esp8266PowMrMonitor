#include "../src/Simulation.h"
#include <cstdlib>
#include <iostream>
int main(int argc, char **argv) {
  if (argc != 3)
    return 1;
  Simulation sim;
  unsigned setting = std::strtoul(argv[1], nullptr, 10);
  if (setting > Simulation::Blackout)
    return 1;
  sim.select(setting);
  InverterData d;
  if (setting != Simulation::Off)
    sim.update(d, std::strtoul(argv[2], nullptr, 10));
  std::cout << "{\"build\":\"" << (setting ? "simulation" : "monitor")
            << "\",\"scene\":" << sim.scene
            << ",\"fresh\":" << (!setting ? "false" : "true")
            << ",\"metrics\":{";
  for (int i = 0; i < MetricCount; i++) {
    if (i)
      std::cout << ',';
    std::cout << '"' << keys[i] << "\":";
    if (std::isnan(d.v[i]))
      std::cout << "null";
    else
      std::cout << d.v[i];
  }
  std::cout << "},\"model\":null,\"inverter_firmware\":null}\n";
}

#include "../src/GridImport.h"
#include <cassert>
#include <iostream>

FlashFS LittleFS;
int main(int argc, char **argv) {
  assert(argc == 2);
  LittleFS.mount(argv[1]);
  InverterData d;
  assert(std::isnan(GridImport::power(d)));
  d.v[GridOn] = 0;
  assert(GridImport::power(d) == 0);
  d.v[GridOn] = 1;
  d.v[LoadW] = 500;
  d.v[ChargeW] = 100;
  d.v[DischargeW] = 25;
  assert(std::isnan(GridImport::power(d)));
  d.v[PvW] = 200;
  assert(GridImport::power(d) == 375);
  d.v[PvW] = 700;
  assert(GridImport::power(d) == 0);
  d.v[PvW] = 0;
  d.v[ChargeW] = d.v[DischargeW] = 0;

  GridImport grid;
  grid.begin(true, false);
  assert(!grid.known());
  // 0 -> 720 W in 5 s (0.5 Wh), then 720 W for 2.5 s (0.5 Wh).
  d.v[LoadW] = 0;
  grid.tick(0, &d);
  d.v[LoadW] = 720;
  grid.tick(5000, &d);
  grid.tick(7500, &d);
  d.v[LoadW] = NAN;
  grid.tick(8000, &d);
  d.v[LoadW] = 720;
  grid.tick(9000, &d);
  grid.tick(59999, &d);
  assert(!grid.known());
  grid.tick(60000, nullptr);
  assert(grid.known() && grid.kWh() == 0.001);
  grid.tick(64999, &d);
  grid.tick(120000, nullptr);
  assert(grid.kWh() == 0.002);
  assert(!lfs_unmount(&LittleFS.fs));
  assert(!lfs_mount(&LittleFS.fs, &LittleFS.cfg));
  GridImport resumed;
  resumed.begin(true, false);
  assert(resumed.known() && resumed.kWh() == 0.002);
  GridImport simulation;
  simulation.begin(true, true);
  assert(!simulation.known());
  d.v[GridOn] = 0;
  simulation.tick(50000, &d);
  simulation.tick(60000, &d);
  assert(simulation.known() && simulation.kWh() == 0);
  assert(!LittleFS.exists("/sim-grid1.bin"));
  simulation.tick(120000, &d);
  assert(!LittleFS.exists("/sim-grid1.bin"));

  // A torn write must leave the preceding snapshot readable.
  {
    File f = LittleFS.open("/grid1.bin", "r+");
    assert(f.truncate(6));
  }
  GridImport recovered;
  recovered.begin(true, false);
  assert(recovered.known() && recovered.kWh() == 0.001);
  {
    File f = LittleFS.open("/grid0.bin", "r+");
    assert(f.truncate(6));
  }
  GridImport invalid;
  invalid.begin(true, false);
  invalid.tick(50000, &d);
  invalid.tick(60000, &d);
  assert(!invalid.known());
  std::cout << "PASS grid estimate, integration, missing data, restart, "
               "simulation, torn checkpoints\n";
}

#include "../src/MinuteStats.h"
#include "../src/InverterProtocol.h"
#include "../src/Simulation.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>
int main() {
  std::ifstream input("tests/fixtures/wifi-vm.hex");
  std::string hex;
  input >> hex;
  assert(hex.size() == 190);
  std::vector<uint8_t> p;
  for (size_t i = 0; i < hex.size(); i += 2)
    p.push_back(std::stoi(hex.substr(i, 2), nullptr, 16));
  uint8_t query[8];
  Rtu::request(5, query);
  const uint8_t captured[] = {5, 3, 0x11, 0x95, 0, 45, 0x91, 0x43};
  assert(std::equal(query, query + 8, captured));
  assert(Rtu::crc(p.data(), p.size()) == 0);
  InverterData d;
  assert(Rtu::decode(p.data(), p.size(), 5, d) == Rtu::Ok);
  assert(d.v[BatV] == 22.6f && d.v[LoadW] == 500 && d.v[Soc] == 27);
  assert(d.v[BatA] == -23 && d.v[LoadVA] == 564 && d.v[LoadPct] == 25);
  assert(d.v[GridV] == 3 && d.v[OutV] == 229.8f && d.v[OutHz] == 50);
  assert(d.v[PvV] == 2 && d.v[PvW] == 0 && d.v[GridOn] == 0);
  for (size_t n = 0; n < p.size(); n++)
    assert(Rtu::decode(p.data(), n, 5, d) != Rtu::Ok);
  assert(Rtu::decode(p.data(), p.size(), 1, d) == Rtu::Format);
  p[4] ^= 1;
  assert(Rtu::decode(p.data(), p.size(), 5, d) == Rtu::Crc);
  assert(d.v[BatV] == 22.6f);
  uint8_t exception[] = {5, 0x83, 2, 0, 0};
  auto crc = Rtu::crc(exception, 3);
  exception[3] = crc;
  exception[4] = crc >> 8;
  assert(Rtu::decode(exception, 5, 5, d) == Rtu::Exception);
  Simulation sim;
  for (unsigned scene = 0; scene < 6; scene++) {
    sim.scene = scene;
    sim.update(d, 0);
    switch (scene) {
    case 0:
      assert(d.v[GridOn] == 1);
      break;
    case 1:
      assert(!d.v[GridOn] && d.v[BatA] < 0);
      break;
    case 2:
      assert(d.v[ChargeW] > 0);
      break;
    case 3:
      assert(d.v[LoadW] > 3500);
      break;
    case 4:
      assert(d.v[Fault] == 1);
      break;
    case 5:
      for (float v : d.v)
        assert(std::isnan(v));
    }
  }
  for (auto mode : {Simulation::Day, Simulation::Mains, Simulation::Blackout}) {
    sim.select(mode);
    sim.update(d, 2);
    assert((d.v[PvW] > 0) == (mode == Simulation::Day));
    assert((d.v[GridW] > 0) == (mode != Simulation::Blackout));
    assert((d.v[BatA] > 0) == (mode != Simulation::Blackout));
    if (mode == Simulation::Blackout)
      assert(d.v[GridV] == 0 && d.v[BatA] < 0 && d.v[LoadW] > 0);
    else
      assert(std::abs(d.v[GridW]+d.v[PvW]-d.v[ChargeW]-d.v[LoadW]) < .01f);
  }
  MinuteStats m;
  InverterData left,right;
  left.v[LoadW]=0;right.v[LoadW]=3600;
  left.v[GridV]=0;right.v[GridV]=230;
  m.sample(left);m.sample(right);
  m.integrate(left,right,0,1,2000);
  Minute r=m.finish(1,60,0);
  assert(r.get(0)==115 && r.get(GridPresent)==1 && std::isnan(r.get(1)));
  assert(r.get(AverageLoad)==1800 && r.get(PeakLoad)==3600 && r.mWh[0]==1000);
  assert(r.mWh[1]==UINT32_MAX && std::isnan(r.get(3)));
  std::cout << "PASS: captured request/response, CRC, frame rejection, "
               "measurements, 6 scenarios and minute integration\n";
}

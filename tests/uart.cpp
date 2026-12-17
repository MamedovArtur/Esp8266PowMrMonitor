#include "../src/UartMonitor.h"
#include <cassert>
#include <fstream>
#include <iostream>
uint32_t mockClock = 0;
int main() {
  for (unsigned key : {5u, 6u}) {
    const auto &setting = Rtu::settings[key];
    for (unsigned a = 0; a <= 120; ++a)
      assert(setting.allows(a) == (a >= 10 && a <= 90 && a % 10 == 0));
    uint8_t command[8];
    Rtu::writeSetting(5, setting, 90, command);
    assert(command[1] == 6 && command[2] * 256 + command[3] == (key == 5 ? 5022 : 5024));
    assert(command[4] == 0 && command[5] == 90 && Rtu::crc(command, 8) == 0);
  }
  UartMonitor u;
  InverterData d;
  u.begin(2400, 5, true, Profile::Hvm42E);
  mockClock = 3000;
  u.tick(d);
  assert(transmitted.size() == 8);
  mockClock += 1101;
  u.tick(d);
  assert(u.stats.timeout == 1 && !u.fresh);
  mockClock = 9000;
  u.tick(d);
  assert(transmitted.size() == 16);
  std::string hex;
  std::ifstream("tests/fixtures/hvm4.2k-24v-e.hex") >> hex;
  std::vector<uint8_t> good;
  for (size_t i = 0; i < hex.size(); i += 2)
    good.push_back(std::stoi(hex.substr(i, 2), nullptr, 16));
  auto feed = [&](const std::vector<uint8_t> &frame) {
    received.insert(received.end(), frame.begin(), frame.end());
    u.tick(d);
    mockClock += 25;
    u.tick(d);
  };
  auto bad = good;
  bad.back() ^= 1;
  feed(bad);
  assert(u.stats.crc == 1);
  mockClock = 15000;
  u.tick(d);
  feed(good);
  assert(u.fresh && u.stats.ok == 1);
  assert(d.v[LoadW] == 260 && d.v[LoadVA] == 368 && d.v[LoadPct] == 9);
  mockClock += 11000;
  u.tick(d);
  assert(!u.fresh && std::isnan(d.v[LoadW]));
  feed(good);
  assert(u.fresh && u.stats.ok == 2);
  // Buzzer is bit 0 in the first wire byte of register 4535.
  const unsigned flags = 3 + 2 * (4535 - 4501);
  const unsigned initial = good[flags] & 1;
  assert(u.values[0] == initial);
  assert(!u.submit(0, initial, 2));
  assert(u.submit(0, initial, !initial));
  assert(!u.submit(1, u.values[1], !u.values[1]));
  u.tick(d);
  assert(transmitted[transmitted.size()-7] == 3);
  feed(good);
  std::vector<uint8_t> echo(transmitted.end()-8, transmitted.end());
  assert(echo[0] == 5 && echo[1] == 6 && echo[2] == 0x13 &&
         echo[3] == 0x8a && echo[4] == 0 && echo[5] == !initial &&
         Rtu::crc(echo.data(), 8) == 0);
  feed(echo);
  assert(u.pending() && transmitted[transmitted.size()-7] == 3);
  auto changed = good;
  changed[flags] ^= 1;
  auto crc = Rtu::crc(changed.data(), changed.size()-2);
  changed[93] = crc;
  changed[94] = crc >> 8;
  feed(changed);
  assert(!strcmp(u.status, "confirmed") && u.values[0] == !initial);

  assert(u.submit(0, !initial, initial));
  u.tick(d);
  const auto before = transmitted.size();
  feed(good);
  assert(!strcmp(u.status, "changed") && before == transmitted.size());
  assert(u.submit(0, initial, !initial));
  u.tick(d);
  feed(good);
  const auto afterWrite = transmitted.size();
  mockClock += 1101;
  u.tick(d);
  assert(!strcmp(u.status, "unconfirmed") && afterWrite == transmitted.size());
  auto response = [](const char *model) {
    std::vector<uint8_t> bytes{5, 43, 14, 4, 0x82, 0, 0, 1, 5, uint8_t(strlen(model))};
    bytes.insert(bytes.end(), model, model + strlen(model));
    auto checksum = Rtu::crc(bytes.data(), bytes.size());
    bytes.push_back(checksum);
    bytes.push_back(checksum >> 8);
    return bytes;
  };
  for (unsigned i = Profile::Hvm42E; i < Profile::count; ++i) {
    auto reply = response(Profile::names[i]);
    assert(Profile::match(reply.data(), reply.size(), 5) == i);
    assert(Profile::match(reply.data(), reply.size(), 6) == Profile::Generic);
    assert(Profile::match(reply.data(), reply.size()-1, 5) == Profile::Generic);
    reply.back() ^= 1;
    assert(Profile::match(reply.data(), reply.size(), 5) == Profile::Generic);
  }
  for (int scenario = 0; scenario < 5; ++scenario) {
    u = UartMonitor{};
    transmitted.clear();
    u.begin(2400, 5, true, scenario == 4 ? Profile::Generic : Profile::Auto);
    mockClock += 3000;
    u.tick(d);
    assert(transmitted.size() == 8 && transmitted[1] == 3);
    feed(good);
    assert(u.fresh && !u.writable());
    if (scenario != 4) {
      assert(transmitted.size() == 15 && transmitted[9] == 43 &&
             transmitted[10] == 14 && transmitted[11] == 4 && transmitted[12] == 5 &&
             Rtu::crc(transmitted.data()+8, 7) == 0);
      if (scenario == 0) feed(response("POW-HVM4.2K-24V-E"));
      if (scenario == 1) feed(response("POW-HVM4.2K-24V"));
      if (scenario == 2) feed({5, 0xab, 1, 0, 0});
      mockClock += 1150;
      u.tick(d);
    }
    assert(u.identified() == (scenario == 0));
    assert(!strcmp(u.model(), scenario == 0 ? "POW-HVM4.2K-24V-E" : "WiFi-VM"));
    assert(!u.submit(0, initial, !initial));
    mockClock += 3000;
    u.tick(d);
    feed(good);
    assert(transmitted.size() == (scenario == 4 ? 16 : 23));
    assert(u.stats.ok == 2 && u.stats.timeout == 0 && u.fresh);
  }
  for (uint8_t i = Profile::Generic; i < Profile::count; ++i) {
    UartMonitor manual;
    manual.begin(2400, 5, true, i);
    assert(manual.writable() == (i == Profile::Hvm42E));
    assert(!strcmp(manual.model(), Profile::names[i]));
  }
  UartMonitor listener;
  listener.begin(2400, 5, false);
  transmitted.clear();
  received.insert(received.end(), good.begin(), good.end());
  listener.tick(d);
  mockClock += 50;
  listener.tick(d);
  assert(!listener.fresh && listener.stats.bytes == good.size() &&
         transmitted.empty());
  std::cout
      << "PASS: profile identification, fallback, write guards, UART timeout, CRC, retry, stale expiry, recovery, passive RX\n";
}

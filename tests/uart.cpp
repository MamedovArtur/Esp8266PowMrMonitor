#include "../src/UartMonitor.h"
#include <cassert>
#include <fstream>
#include <iostream>
uint32_t mockClock = 0;
int main() {
  static_assert(Profile::count == 29);
  for (unsigned i = 14; i <= 28; ++i) {
    assert(Profile::usesEspHome(i) && !Profile::supportsWrites(i));
    assert(Profile::supportsWrites(i, i));
  }
  assert(!Profile::supportsWrites(29, 29));
  for (auto profile : {Profile::Hvm42E, Profile::Hvm62E}) {
    for (unsigned key : {5u, 6u}) {
      UartMonitor device;
      device.begin(2400, 5, true, profile);
      const auto setting = device.limits(key);
      const unsigned maximum = key == 5 ? 120 : 100;
      for (unsigned a = 0; a <= 255; ++a)
        assert(setting.allows(a) == ((key == 6 && a == 2) ||
               (a >= 10 && a <= maximum && a % 10 == 0)));
      device.values[key] = 90;
      device.fresh = true;
      assert(!device.submit(key, 90, maximum + 10));
      assert(device.submit(key, 90, maximum));
      uint8_t command[8];
      Rtu::writeSetting(5, setting, maximum, command);
      assert(command[1] == 6 && command[2] * 256 + command[3] == (key == 5 ? 5022 : 5024));
      assert(command[4] == 0 && command[5] == maximum && Rtu::crc(command, 8) == 0);
    }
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
  InverterData swapped;
  assert(Rtu::decode(good.data(), good.size(), 5, swapped, true) == Rtu::Ok);
  assert(swapped.v[LoadW] == 368 && swapped.v[LoadVA] == 260 && swapped.v[LoadPct] == 9);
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
    if (i == 10) {
      auto retired = response("POW-HVM5.5K-48V");
      assert(Profile::match(retired.data(), retired.size(), 5) == Profile::Generic);
      continue;
    }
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
    if (i == 10) {
      assert(!Profile::selectable(i) && !Profile::supportsWrites(i));
      assert(!manual.writable() && !strcmp(manual.model(), "WiFi-VM"));
      transmitted.clear();
      mockClock += 4000;
      manual.tick(d);
      assert(transmitted.empty());
      continue;
    }
    assert(Profile::selectable(i));
    const bool small = i == Profile::Hvm24H, large = i == Profile::Hvm102M;
    assert(manual.writable() == (i == 2 || i == 13 || small || large));
    if (i < 2) assert(!Profile::supportsWrites(i, i));
    assert(Profile::usesEspHome(i) == (i > 2 && i != 5 && i != 7 && i != 13));
    if (i == 13) {
      assert(!strcmp(manual.model(), "POW-HVM6.2K-48V-E"));
      for (unsigned k = 0; k < Rtu::settingCount; ++k)
        for (unsigned v = 0; v < 256; ++v)
          assert(manual.limits(k).allows(v) == Profile::setting(Profile::Hvm42E,k).allows(v));
    }
    if (Profile::usesEspHome(i)) {
      manual.fresh = true;
      assert(!manual.submit(0, 0, 1));
      assert(!Profile::supportsWrites(i, i+1));
      UartMonitor passive;
      passive.begin(2400, 5, false, i, i);
      assert(!passive.writable());
      const unsigned total = i == 9 ? 140 : i == 12 ? 160 : (i == 8 || i == 11) ? 120 : 80;
      const unsigned grid = i == 9 ? 100 : i == 12 ? 140 : 60;
      const unsigned maximum[] = {1, 1, 1, (i == 11 || i == 19) ? 2u : 3u, 2, total, grid};
      for (unsigned key = 0; key < Rtu::settingCount; ++key) {
        UartMonitor device;
        device.begin(2400, 5, true, i, i);
        const auto s = device.limits(key);
        for (unsigned n = 0; n <= 200; ++n) {
          const bool expected = key < 5 ? n <= maximum[key] && !(key == 3 && !n && (i == 8 || i == 9 || i == 12))
              : (key == 6 && n == 2 && i < 14) || (n && n <= maximum[key] && n % 10 == 0);
          assert(s.allows(n) == expected);
        }
        device.values[key] = key < 5 ? 0 : 10;
        assert(!device.submit(key, device.values[key], maximum[key]));
        device.fresh = true;
        assert(!device.submit(key, device.values[key], maximum[key] + 1));
        assert(device.submit(key, device.values[key], maximum[key]));
      }
    }
    if (small || large) {
      assert(!strcmp(manual.model(), small ? "POW-HVM2.4H-24V" : "POW-HVM10.2M"));
      assert(manual.limits(3).allows(0));
      assert(manual.limits(3).allows(3) == small);
      assert(manual.limits(4).allows(3) == large);
      for (unsigned a = 0; a <= 200; ++a) {
        bool tens = a && a % 10 == 0;
        assert(manual.limits(5).allows(a) == (tens && a <= (small ? 80 : 160)));
        assert(manual.limits(6).allows(a) == (a == 2 || (tens && a <= (small ? 60 : 140))));
      }
      manual.fresh = true;
      manual.values[6] = 30;
      assert(!manual.submit(6, 30, small ? 70 : 150));
      assert(!manual.submit(6, 30, 3));
      assert(manual.submit(6, 30, 2));
    }
    assert(!strcmp(manual.model(), Profile::names[i]));
  }
  assert(!Profile::supportsWrites(255));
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

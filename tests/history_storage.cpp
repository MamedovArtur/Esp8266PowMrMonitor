// Build against the same littlefs C sources as the ESP8266 core.
#include "../src/HistoryManager.h"
#include <iostream>
FlashFS LittleFS;
int main(int argc, char **argv) {
  assert(argc == 2);
  LittleFS.mount(argv[1]);
  const unsigned empty = lfs_fs_size(&LittleFS.fs) * 8192;
  InverterData d;
  d.v[LoadW] = 3600;
  d.v[ChargeW] = 100;
  d.v[DischargeW] = 0;
  unsigned epoch = 1800000000;
  uint64_t total = 0;
  for (bool sim : {true, false}) {
    HistoryManager h;
    h.begin(true, sim);
    unsigned minutes = sim ? 300 : 10200;
    for (uint64_t ms = 0; ms <= minutes * 60000ULL; ms += 3000)
      h.tick(ms, ms < 120000 ? 0 : epoch + ms / 1000, &d);
    assert(!h.errors && h.count == (sim ? 192 : 10080));
    Minute r;
    assert(h.read(h.first(), r) && r.uptime == (minutes - h.count + 1) * 60);
    assert(h.read(h.end() - 1, r) && r.mWh[0] == 60000 &&
           r.utc == epoch + minutes * 60);
    assert(h.totals[0] == minutes * 60000ULL);
    total = h.totals[0];
  }
  auto used = lfs_fs_size(&LittleFS.fs) * 8192;
  assert(!lfs_unmount(&LittleFS.fs));
  assert(!lfs_mount(&LittleFS.fs, &LittleFS.cfg));
  {
    HistoryManager h;
    h.begin(true, false);
    assert(h.count == 10080 && h.totals[0] == total);
    Minute r;
    assert(h.read(h.end() - 1, r));
    unsigned previous = h.end();
    h.tick(0, 0, &d);
    h.tick(60000, 0, &d);
    assert(h.read(previous, r) && r.utc == 0 && r.mWh[0] == UINT32_MAX);
    h.tick(63000, epoch + 10200 * 60 + 63, &d);
    assert(h.timestamp(r) == epoch + 10200 * 60 + 60);
  }
  // Emulate an incomplete last record. Earlier records and totals must survive.
  {
    File f = LittleFS.open("/h2-00.bin", "r+");
    assert(f && f.size() > sizeof(Minute));
    assert(f.truncate(f.size() - 10));
  }
  HistoryManager recovered;
  recovered.begin(true, false);
  assert(recovered.end() == 10200 && recovered.totals[0] == total);
  recovered.tick(0, 0, &d);
  recovered.tick(60000, 0, &d);
  assert(recovered.end() == 10201 && !recovered.errors);
  std::cout
      << "PASS FS used assets=" << empty << " full rings=" << used
      << " spare=" << (1024000 - used)
      << " bytes; wrap, reset, torn tail, gap, UTC anchor, energy continuity\n";
}

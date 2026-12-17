#include "../src/HistoryManager.h"
#include <iostream>
FlashFS LittleFS;
struct __attribute__((packed)) V1Header {
  uint32_t magic, first, previous;
  uint64_t totals[3];
  uint8_t known;
  uint16_t crc;
};
template <class T> void put(File &f, T &item) {
  auto bytes = reinterpret_cast<uint8_t *>(&item);
  item.crc = Rtu::crc(bytes, sizeof item - 2);
  assert(f.write(bytes, sizeof item) == sizeof item);
}
int main(int argc, char **argv) {
  assert(argc == 2);
  LittleFS.mount(argv[1]);
  constexpr uint32_t start = 1800000000, oldCount = 10200;
  for (unsigned seq = 96; seq < oldCount; seq += 96) {
    char name[24];
    snprintf(name, sizeof name, "/h1-%02u.bin", (seq / 96) % 106);
    auto file = LittleFS.open(name, "w");
    V1Header header{0x504d4801,
                    seq,
                    start + 60 * seq,
                    {seq * 1000ULL, seq * 2000ULL, seq * 3000ULL},
                    7,
                    0};
    put(file, header);
    for (unsigned j = seq; j < std::min(seq + 96, oldCount); ++j) {
      LegacyMinute row{
          start + (j + 1) * 60, (j + 1) * 60, 5, {}, {1000, 2000, 3000}, 0};
      for (unsigned i = 0; i < 28; ++i)
        row.values[i] = i + 100;
      put(file, row);
    }
  }
  InverterData sample;
  sample.v[GridV] = 230;
  sample.v[LoadW] = 60;
  sample.v[ChargeW] = 120;
  sample.v[DischargeW] = 180;
  const auto epoch = start + oldCount * 60;
  Minute r;
  {
    HistoryManager h;
    h.begin(true, false);
    assert(h.count == 10080 && h.end() == oldCount && h.first() == 120);
    assert(h.read(h.end() - 1, r) && r.boot == 5 && r.utc == epoch &&
           r.get(0) == 10 && r.get(1) == 1.18);
    assert(r.get(AverageLoad) == 106 && r.get(PeakLoad) == 107 &&
           r.get(GridPresent) == 1);
    assert(std::isnan(r.get(FreeRam)) && std::isnan(r.get(MqttStatus)));
    SystemMinute metrics;
    metrics.observe(11000, 10000, 4, -72, true, 3);
    h.observe(metrics, 1);
    metrics = SystemMinute{};
    metrics.observe(21000, 12000, 20, -70, false, 3);
    h.observe(metrics, 3);
    for (unsigned ms = 0; ms <= 60000; ms += 3000)
      h.tick(ms, epoch + ms / 1000, &sample);
    assert(!h.errors && h.read(oldCount, r) && r.boot == 6 &&
           r.utc == epoch + 60);
    assert(r.get(MinRam) == 11000 && r.get(FreeRam) == 21000 &&
           r.get(ResetCode) == 3);
    assert(r.get(UartErrors) == 3 && r.get(SignalDbm) == -70 &&
           r.get(MqttStatus) == 0);
    assert(r.get(LargestBlock) == 12000 && r.get(Fragmentation) == 20);
  }
  assert(!lfs_unmount(&LittleFS.fs));
  assert(!lfs_mount(&LittleFS.fs, &LittleFS.cfg));
  {
    HistoryManager h;
    h.begin(true, false);
    assert(h.end() == oldCount + 1 && h.read(oldCount - 1, r) && r.boot == 5);
    assert(h.read(oldCount, r) && r.get(MinRam) == 11000 && r.boot == 6);
    for (unsigned ms = 0; ms <= 604800000; ms += 3000) {
      h.tick(ms, epoch + 60 + ms / 1000, &sample);
      if (ms % 60000 == 0)
        assert(!h.errors && h.read(h.first(), r));
    }
    assert(h.count == 10080 && h.read(h.first(), r) && r.boot == 7);
    for (unsigned i = 0; i < 3; ++i)
      assert(h.totals[i] == uint64_t(oldCount + 10081) * 1000 * (i + 1));
  }
  for (unsigned i = 0; i < 106; ++i) {
    char name[24];
    snprintf(name, sizeof name, "/h1-%02u.bin", i);
    assert(!LittleFS.exists(name));
  }
  std::cout << "PASS migration of wrapped v1, mixed restart, diagnostics, "
               "totals and v1 retirement\n";
}

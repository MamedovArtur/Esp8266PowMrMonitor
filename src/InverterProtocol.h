#pragma once
#include "InverterData.h"
#include <stddef.h>
namespace Rtu {
inline uint16_t crc(const uint8_t *p, size_t n) {
  uint16_t c = 0xffff;
  while (n--) {
    c ^= *p++;
    for (int i = 0; i < 8; i++)
      c = (c & 1) ? (c >> 1) ^ 0xa001 : c >> 1;
  }
  return c;
}
inline void request(uint8_t id, uint8_t (&p)[8]) {
  p[0] = id;
  p[1] = 3;
  p[2] = 0x11;
  p[3] = 0x95;
  p[4] = 0;
  p[5] = 45;
  uint16_t c = crc(p, 6);
  p[6] = c;
  p[7] = c >> 8;
}
struct Setting {
  uint16_t writeAddress, readAddress, mask;
  uint8_t minimum, maximum, step;
  uint8_t extra = 0; // Optional isolated choice below the regular range.
  bool allows(unsigned value) const {
    if (extra && value == extra) return true;
    return value >= minimum && value <= maximum && (value - minimum) % step == 0;
  }
};
constexpr Setting settings[] = {
    {5002, 4535, 1, 0, 1, 1}, {5007, 4535, 32, 0, 1, 1},
    {5009, 4535, 128, 0, 1, 1}, {5017, 4536, 0, 1, 3, 1},
    {5018, 4537, 0, 0, 2, 1}, {5022, 4541, 0, 10, 90, 10},
    {5024, 4543, 0, 10, 90, 10}};
constexpr unsigned settingCount = sizeof(settings) / sizeof(settings[0]);
inline void writeSetting(uint8_t id, const Setting &s, uint8_t value, uint8_t (&p)[8]) {
  p[0] = id;
  p[1] = 6;
  p[2] = s.writeAddress >> 8;
  p[3] = s.writeAddress;
  p[4] = 0;
  p[5] = value;
  auto c = crc(p, 6);
  p[6] = c;
  p[7] = c >> 8;
}
enum Result { Ok, Format, Crc, Exception };
inline Result decode(const uint8_t *p, size_t n, uint8_t id,
                     InverterData &data, bool swapPower = false) {
  if (n < 5 || p[0] != id)
    return Format;
  if (crc(p, n) != 0)
    return Crc;
  if (n == 5 && p[1] == 0x83)
    return Exception;
  if (n != 95 || p[1] != 3 || p[2] != 90)
    return Format;
  auto readRegister = [&](int address) {
    const auto q = p + 3 + 2 * (address - 4501);
    unsigned word = q[0] + 256u * q[1];
    return word == 0xffff ? NAN : float(word);
  };
  InverterData d;
  d.v[GridV] = readRegister(4502) / 10.f;
  d.v[GridHz] = readRegister(4503) / 10.f;
  d.v[PvV] = readRegister(4504) / 10.f;
  d.v[PvW] = readRegister(4505);
  d.v[BatV] = readRegister(4506) / 10.f;
  d.v[Soc] = readRegister(4507) <= 100 ? readRegister(4507) : NAN;
  d.v[ChargeA] = readRegister(4508);
  d.v[DischargeA] = readRegister(4509);
  d.v[OutV] = readRegister(4510) / 10.f;
  d.v[OutHz] = readRegister(4511) / 10.f;
  d.v[LoadVA] = readRegister(swapPower ? 4513 : 4512);
  d.v[LoadW] = readRegister(swapPower ? 4512 : 4513);
  d.v[LoadPct] = readRegister(4514);
  d.derive();
  data = d;
  return Ok;
}
} // namespace Rtu

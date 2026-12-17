#pragma once
#include "InverterData.h"
class Simulation {
public:
  unsigned scene = 0;
  enum Setting : uint8_t { Off, Day, Mains, Blackout };
  void select(uint8_t setting) {
    // Retain the original live scenario IDs used by /api/scene.
    scene = setting == Day        ? 2
            : setting == Mains    ? 6
            : setting == Blackout ? 1
                                  : 0;
  }
  void update(InverterData &d, unsigned seconds) {
    d.clear();
    if (scene == 5)
      return;
    bool grid = scene != 1;
    bool solar = scene == 2;
    bool charge = solar || scene == 6;
    d.v[GridV] = grid ? 230 : 0;
    d.v[GridHz] = grid ? 50 : 0;
    d.v[BatV] = charge ? 27.4 : 25.6;
    d.v[ChargeA] = charge ? 8 : 0;
    d.v[DischargeA] = grid ? 0 : 6;
    d.v[Soc] = 76;
    d.v[Temp] = 34 + seconds % 4;
    d.v[OutV] = 230;
    d.v[OutHz] = 50;
    d.v[LoadW] = (scene == 3 ? 3800 : 150) + seconds % 9;
    d.v[PvV] = solar ? 120 : 0;
    d.v[PvW] = solar ? 280 : 0;
    d.v[GridW] = grid ? d.v[LoadW] + d.v[ChargeA] * d.v[BatV] - d.v[PvW] : 0;
    d.v[Fault] = scene == 4 ? 1 : 0;
    d.v[Warning] = 0;
    d.derive();
  }
};

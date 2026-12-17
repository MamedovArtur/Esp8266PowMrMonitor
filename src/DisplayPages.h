#pragma once
#include <stdint.h>

enum DisplayMode : uint8_t { HomeOnly, AutoScroll, ButtonOnly };

class DisplayPages {
  bool rawDown = false, stableDown = false;
  bool held = false, wakeOnly = false;
  uint32_t edgeTime = 0, lastPage = 0, lastPress = 0, started = 0;

  bool changed(bool down, uint32_t now) {
    if (down != rawDown) {
      rawDown = down;
      edgeTime = now;
    }
    if (stableDown == rawDown || now - edgeTime < 40)
      return false;
    stableDown = rawDown;
    return true;
  }

public:
  unsigned page = 0;
  bool asleep = false;
  bool pairingRequested = false;

  bool tick(uint8_t mode, bool down, uint32_t now) {
    pairingRequested = false;
    if (!stableDown && now - lastPress >= 60000)
      asleep = true;
    if (changed(down, now)) {
      lastPress = now;
      if (stableDown) {
        started = edgeTime;
        held = false;
        wakeOnly = asleep;
        if (asleep) {
          asleep = false;
          lastPage = now;
          return true;
        }
      } else if (!held && edgeTime - started >= 5000) {
        pairingRequested = true;
        return false;
      } else if (!held && !wakeOnly && mode == ButtonOnly) {
        page = (page + 1) % 7;
        return true;
      }
    }
    if (stableDown) {
      if (down && !held && now - started >= 5000)
        pairingRequested = held = true;
      return false;
    }
    if (asleep)
      return false;
    if (mode == HomeOnly)
      page = 0;
    if (mode == AutoScroll && now - lastPage >= 10000) {
      page = (page + 1) % 7;
      lastPage = now;
      return true;
    }
    return false;
  }
};

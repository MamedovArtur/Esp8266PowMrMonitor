#pragma once
#include <stdint.h>

enum DisplayMode : uint8_t { HomeOnly, AutoScroll, ButtonOnly };

class DisplayPages {
  bool rawDown = false, stableDown = false;
  uint32_t edgeTime = 0, lastPage = 0, lastPress = 0;

  bool pressed(bool down, uint32_t now) {
    if (down != rawDown) {
      rawDown = down;
      edgeTime = now;
    }
    if (stableDown == rawDown || now - edgeTime < 40)
      return false;
    stableDown = rawDown;
    return stableDown;
  }

public:
  unsigned page = 0;
  bool asleep = false;

  bool tick(uint8_t mode, bool down, uint32_t now) {
    if (now - lastPress >= 60000)
      asleep = true;
    if (pressed(down, now)) {
      lastPress = now;
      if (asleep) {
        asleep = false;
        lastPage = now;
        return true;
      }
      if (mode == ButtonOnly) {
        page = (page + 1) % 7;
        return true;
      }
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

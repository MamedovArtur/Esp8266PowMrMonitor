#pragma once
#include "Arduino.h"
#include <deque>
#include <vector>
constexpr int SWSERIAL_8N1 = 0;
inline std::deque<uint8_t> received;
inline std::vector<uint8_t> transmitted;
class SoftwareSerial {
public:
  void begin(unsigned, int, int, int, bool, unsigned, unsigned) {}
  int available() { return received.size(); }
  int read() {
    int b = received.front();
    received.pop_front();
    return b;
  }
  void write(const uint8_t *p, size_t n) {
    transmitted.insert(transmitted.end(), p, p + n);
  }
};

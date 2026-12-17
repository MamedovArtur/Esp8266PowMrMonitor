#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>

inline struct {
  uint8_t data[1024]{};
  void begin(size_t) {}
  template<class T> void get(unsigned offset, T &out) {
    memcpy(&out, data + offset, sizeof(T));
  }
  template<class T> void put(unsigned offset, const T &value) {
    memcpy(data + offset, &value, sizeof(T));
  }
  bool commit() { return true; }
} EEPROM;
inline struct { unsigned getChipId() { return 42; } } ESP;

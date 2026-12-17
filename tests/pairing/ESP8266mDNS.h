#pragma once
inline struct {
  bool begin(const char *) { return true; }
  void close() {}
  void addService(const char *, const char *, int) {}
  void update() {}
} MDNS;

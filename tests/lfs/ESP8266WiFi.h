#pragma once
#include <string>
#include <cstdio>
#include <cstdint>
#include <algorithm>

// Host adapters for the history HTTP stream.
class String : public std::string {
public:
  using std::string::string;
  using std::string::operator+=;
  String(const std::string &s) : std::string(s) {}
  String(unsigned n) : std::string(std::to_string(n)) {}
  String(double n, int precision) {
    char text[64];
    snprintf(text, sizeof text, "%.*f", precision, n);
    assign(text);
  }
  void operator+=(unsigned n) { append(std::to_string(n)); }
  void remove(size_t pos) { erase(pos); }
  String substring(size_t start, size_t end = npos) const {
    return substr(start, end-start);
  }
  void replace(const std::string &a, const std::string &b) {
    for (auto p = find(a); p != npos; p = find(a, p+b.size()))
      std::string::replace(p, a.size(), b);
  }
};
inline uint32_t nowMs;
inline uint32_t millis() { return nowMs; }
inline uint32_t mockStepUs, mockUs;
inline uint32_t micros() { return mockUs += mockStepUs; }
struct WiFiClient {
  std::string *data = nullptr;
  bool connected() const { return true; }
  int availableForWrite() const { return nowMs % 5 ? 1400 : 0; }
  size_t write(const uint8_t *p, size_t n) {
    if (nowMs % 7 == 0) return 0;
    n = std::min<size_t>(n, 513);
    data->append(reinterpret_cast<const char *>(p), n);
    return n;
  }
  void stop(int) {}
  void abort() { assert(false); }
};

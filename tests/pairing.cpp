#include "../src/WiFiManager.h"
#include <map>
#include <string>
#include <iterator>

struct String : std::string {
  using std::string::string;
  bool startsWith(const char *s) const { return find(s) == 0; }
  int indexOf(char c) const { return find(c) == npos ? -1 : int(find(c)); }
  void toCharArray(char *out, size_t n) const {
    assert(size() < n);
    strcpy(out, c_str());
  }
};

ConfigManager cfg;
WiFiManager network;
uint32_t rebootAt = 0;
struct { bool pending() const { return false; } } uart;
struct {
  int address = 1, status = 0;
  std::map<String, String> headers, fields;
  void sendHeader(const char *, const char *) {}
  String header(const char *k) { return headers[k]; }
  auto &client() { return *this; }
  int localIP() { return address; }
  bool authenticate(const char *name, const char *pass) {
    assert(!*name);
    return headers["Authorization"] == std::string("Basic ") + pass;
  }
  int args() { return fields.size(); }
  String arg(const char *name) { return fields.count(name) ? fields.at(name) : String(); }
  String argName(int i) { return std::next(fields.begin(),i)->first; }
  void send(int code, const char * = nullptr, const char * = nullptr) { status = code; }
} http;
#include "../src/WebAccess.h"

int main() {
  assert(cfg.begin());
  network.begin(cfg.c);
  nowMs = 100000;
  network.tick(cfg.c);
  assert(!WiFi.ap && authorized());
  http.headers["X-PowMR"] = "1";
  assert(!authorized(true) && http.status == 403);
  pairDevice();
  assert(http.status == 403 && !rebootAt);

  network.togglePairing(cfg.c);
  assert(WiFi.ap && !WiFi.reconnect && network.secondsLeft() == 300);
  assert(!authorized() && !authorized(true) && authorized(false, true));
  http.address = 2;
  pairDevice();
  assert(http.status == 403);
  http.address = 1;
  http.fields = {{"ssid","example"}, {"wifiPass","wifi-test"}, {"admin","00000000"}};
  pairDevice();
  assert(http.status == 400 && !rebootAt);
  http.fields["admin"] = "new-password";
  http.fields["poll"] = "1";
  pairDevice();
  assert(http.status == 400 && !rebootAt);
  http.fields.erase("poll");
  pairDevice();
  assert(http.status == 200 && rebootAt);
  assert(cfg.begin() && !strcmp(cfg.c.ssid,"example") && !strcmp(cfg.c.admin,"new-password"));
  rebootAt = 0;
  network.togglePairing(cfg.c);
  assert(!WiFi.ap && WiFi.reconnect && WiFi.attempts == 1);
  assert(!authorized(true) && http.status == 401);
  http.headers["Authorization"] = "Basic wrong";
  assert(!authorized(true) && http.status == 401);
  http.headers["Authorization"] = "Basic new-password";
  assert(authorized(true));
  http.headers.erase("X-PowMR");
  assert(!authorized(true) && http.status == 403);
  http.headers["X-PowMR"] = "1";
  http.headers.erase("Authorization");

  WiFi.connected = true;
  nowMs = UINT32_MAX - 100;
  network.togglePairing(cfg.c);
  assert(WiFi.ap && !WiFi.connected);
  pairDevice();
  assert(http.status == 401 && !rebootAt);
  nowMs += 299999;
  assert(network.secondsLeft() == 1);
  ++nowMs;
  pairDevice();
  assert(http.status == 403 && !rebootAt);
  network.tick(cfg.c);
  assert(!WiFi.ap && WiFi.attempts == 2);
  nowMs += 40000;
  network.tick(cfg.c);
  assert(!WiFi.ap);
  WiFi.canStart = false;
  network.togglePairing(cfg.c);
  assert(!network.pairing() && WiFi.reconnect && WiFi.attempts == 3);
  // A v0.4 board can have a custom login and the old optional web lock.
  MonitorConfig previous = cfg.c;
  strcpy(previous.legacyName, "old-login");
  previous.legacyAuth = 1;
  strcpy(previous.broker, "broker.example");
  previous.checksum = Rtu::crc(reinterpret_cast<const uint8_t *>(&previous),
                               offsetof(MonitorConfig, checksum));
  previous.extendedChecksum = Rtu::crc(reinterpret_cast<const uint8_t *>(&previous),
                                       offsetof(MonitorConfig, extendedChecksum));
  EEPROM.put(0, previous);
  assert(cfg.begin() && authorized());
  assert(!authorized(true) && http.status == 401);
  http.headers["Authorization"] = "Basic new-password";
  assert(authorized(true));
  WiFi.canStart = true;
  network.togglePairing(cfg.c);
  http.fields = {{"ssid", "another-network"}, {"wifiPass", ""}, {"admin", ""}};
  pairDevice();
  assert(http.status == 200 && cfg.begin());
  assert(!strcmp(cfg.c.admin, "new-password") && !strcmp(cfg.c.broker, "broker.example"));
  assert(!*cfg.c.legacyName && !cfg.c.legacyAuth && !cfg.c.profile && !*cfg.c.wifiPass);
  assert(!cfg.c.swapPower);
  cfg.c.swapPower = 1;
  assert(cfg.save(cfg.c) && cfg.begin() && cfg.c.swapPower == 1);
  cfg.c.swapPower = 2;
  assert(!cfg.save(cfg.c) && cfg.begin() && cfg.c.swapPower == 1);
  cfg.c.swapPower = 0;
  cfg.c.profile = Profile::Hvm42E;
  assert(cfg.save(cfg.c) && cfg.begin() && cfg.c.profile == Profile::Hvm42E && !cfg.c.swapPower);
  cfg.c.profile = Profile::count;
  assert(!cfg.save(cfg.c) && cfg.begin() && cfg.c.profile == Profile::Hvm42E && !cfg.c.swapPower);
  previous = cfg.c;
  previous.profile = 10;
  previous.poll = 1;
  assert(!cfg.save(previous));
  previous.checksum = Rtu::crc(reinterpret_cast<const uint8_t *>(&previous),
                               offsetof(MonitorConfig, checksum));
  previous.extendedChecksum = Rtu::crc(reinterpret_cast<const uint8_t *>(&previous),
                                       offsetof(MonitorConfig, extendedChecksum));
  EEPROM.put(0, previous);
  for (int boot = 0; boot < 2; ++boot) {
    assert(cfg.begin() && cfg.c.profile == Profile::Generic && !cfg.c.poll);
    assert(!strcmp(cfg.c.broker, "broker.example") && !strcmp(cfg.c.admin, "new-password"));
  }
  cfg.c.profile = 11;
  assert(cfg.save(cfg.c) && cfg.begin() && cfg.c.profile == Profile::Hvm62M);
  assert(!cfg.c.allowedProfile);
  cfg.c.allowedProfile = cfg.c.profile;
  assert(cfg.save(cfg.c) && cfg.begin() && cfg.c.allowedProfile == 11);
  cfg.c.profile = 12;
  assert(cfg.save(cfg.c) && cfg.begin() && !cfg.c.allowedProfile);
  cfg.c.profile = 11;
  assert(cfg.save(cfg.c) && cfg.begin() && !cfg.c.allowedProfile);
  cfg.c.profile = cfg.c.allowedProfile = 28;
  assert(cfg.save(cfg.c) && cfg.begin() && cfg.c.profile == 28 && cfg.c.allowedProfile == 28);
  cfg.c.profile = 14;
  assert(cfg.save(cfg.c) && cfg.begin() && cfg.c.profile == 14 && !cfg.c.allowedProfile);
  cfg.c.profile = 29;
  assert(!cfg.save(cfg.c));
  puts("PASS pairing, timeout, interface isolation, password checks and v0.4 migration");
}

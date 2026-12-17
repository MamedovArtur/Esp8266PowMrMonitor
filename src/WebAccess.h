#pragma once

// Only the setup page, network scan and pairing handler are available on the AP.
bool authorized(bool change = false, bool allowPairing = false) {
  http.sendHeader("Cache-Control", "no-store");
  if (network.pairing() &&
      (!allowPairing || !network.secondsLeft() || WiFi.isConnected() ||
       http.client().localIP() != WiFi.softAPIP())) {
    http.send(403, "text/plain", "Pairing only");
    return false;
  }
  if (!change) return true;
  if (http.header("X-PowMR") != "1") {
    http.send(403, "text/plain", "Missing request header");
    return false;
  }
  if (!hasSettingsPassword(cfg.c.admin)) {
    if (network.pairing()) return true;
    http.send(403, "text/plain", "Pairing required");
    return false;
  }
  if (!http.header("Authorization").startsWith("Basic ") ||
      !http.authenticate("", cfg.c.admin)) {
    // No browser challenge. The dashboard asks for the password on each save.
    http.send(401, "text/plain", "Invalid settings password");
    return false;
  }
  return true;
}

void saveAndRestart(MonitorConfig &next) {
  if (!cfg.save(next)) {
    http.send(500, "text/plain", "EEPROM commit failed");
    return;
  }
  http.send(200, "application/json", "{\"restarting\":true}");
  rebootAt = millis() + 500;
}

void pairDevice() {
  if (!network.pairing()) {
    http.send(403, "text/plain", "Pairing disabled");
    return;
  }
  if (!authorized(true, true)) return;
  if (rebootAt || uart.pending()) {
    http.send(409);
    return;
  }
  for (int i = 0; i < http.args(); ++i) {
    const String name = http.argName(i);
    if (name != "ssid" && name != "wifiPass" && name != "admin") {
      http.send(400, "text/plain", "Unexpected pairing field");
      return;
    }
  }
  MonitorConfig next = cfg.c;
  auto copy = [](const char *key, auto &out) {
    String value = http.arg(key);
    if (value.length() >= sizeof(out) || strlen(value.c_str()) != value.length() ||
        value.indexOf('\r') >= 0 || value.indexOf('\n') >= 0)
      return false;
    memset(out, 0, sizeof(out));
    value.toCharArray(out, sizeof(out));
    return true;
  };
  if (!copy("ssid", next.ssid) || !*next.ssid ||
      !copy("wifiPass", next.wifiPass) ||
      (*next.wifiPass && strlen(next.wifiPass) < 8) ||
      (http.arg("admin").length() && !copy("admin", next.admin)) ||
      !hasSettingsPassword(next.admin)) {
    http.send(400, "text/plain", "Invalid network or password");
    return;
  }
  // A previous static address may not work on the newly selected network.
  next.ip[0] = next.gateway[0] = next.mask[0] = next.dns[0] = 0;
  saveAndRestart(next);
}

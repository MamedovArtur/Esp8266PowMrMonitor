#pragma once
#include "Firmware.h"
#include "WebAccess.h"
JsonDocument &responseJson() {
  jsonBuffer.clear();
  return jsonBuffer;
}
void jsonReply(JsonDocument &doc) {
  String body;
  serializeJson(doc, body);
  http.send(200, "application/json", body);
}
bool labelValid(const String &s, bool topic) {
  if (!s.length() || s[0] == '-' || s.endsWith("-"))
    return false;
  for (char c : s)
    if (!isalnum((unsigned char)c) && c != '-' &&
        !(topic && (c == '/' || c == '_')))
      return false;
  return true;
}
void configure() {
  if (!authorized(true))
    return;
  if (rebootAt) {
    http.send(409, "text/plain", "Restart pending");
    return;
  }
  if (uart.pending()) {
    http.send(409, "text/plain", "Inverter write pending");
    return;
  }
  if (http.hasArg("adminName") || http.hasArg("webAuth")) {
    http.send(400, "text/plain", "Obsolete login settings");
    return;
  }
  MonitorConfig next = cfg.c;
  auto field = [&](const char *key, auto &buffer, bool secret = false) {
    if (!http.hasArg(key))
      return true;
    String v = http.arg(key);
    if (secret && !v.length())
      return true;
    if (strlen(v.c_str()) != v.length() || v.length() >= sizeof(buffer) || v.indexOf('\r') >= 0 ||
        v.indexOf('\n') >= 0)
      return false;
    memset(buffer, 0, sizeof(buffer));
    v.toCharArray(buffer, sizeof(buffer));
    return true;
  };
  auto number = [&](const char *key, unsigned lo, unsigned hi, auto &out) {
    if (!http.hasArg(key))
      return true;
    String s = http.arg(key);
    if (s.isEmpty() || s.length() > 6)
      return false;
    for (char c : s)
      if (!isdigit(c))
        return false;
    unsigned n = s.toInt();
    if (n < lo || n > hi)
      return false;
    out = n;
    return true;
  };
  bool valid =
      field("ssid", next.ssid) && field("wifiPass", next.wifiPass, true) &&
      field("admin", next.admin) &&
      field("hostname", next.hostname) && field("broker", next.broker) &&
      field("user", next.user) && field("mqttPass", next.mqttPass, true) &&
      field("discoveryPrefix",next.discoveryPrefix) && field("model",next.model) && field("prefix", next.prefix) && field("ip", next.ip) &&
      field("gateway", next.gateway) && field("mask", next.mask) &&
      field("dns", next.dns) && number("baud", 1200, 19200, next.baud) &&
      number("slave", 1, 247, next.slave) &&
      number("mqttPort", 1, 65535, next.mqttPort) &&
      number("poll", 0, 1, next.poll) &&
      number("swapPower", 0, 1, next.swapPower) &&
      number("profile", 0, Profile::count - 1, next.profile) &&
      Profile::selectable(next.profile) &&
      number("displayMode", HomeOnly, ButtonOnly, next.displayMode) &&
      number("simulationMode", Simulation::Off, Simulation::Blackout,
             next.simulationMode);
  if (next.profile != cfg.c.profile) next.allowedProfile = 0;
  if (http.hasArg("allowUnverified")) {
    uint8_t allow = 0;
    valid &= http.hasArg("profile") && number("allowUnverified", 0, 1, allow) &&
             (!allow || Profile::usesEspHome(next.profile));
    next.allowedProfile = allow ? next.profile : 0;
  }
  if (!http.hasArg("simulationMode") && http.hasArg("simulationEnabled")) {
    uint8_t enabled = 0;
    valid &= number("simulationEnabled", 0, 1, enabled);
    if (!enabled)
      next.simulationMode = Simulation::Off;
    else if (next.simulationMode == Simulation::Off)
      next.simulationMode = Simulation::Day;
  }
  if (http.arg("clearWifiPass") == "1")
    next.wifiPass[0] = 0;
  if (http.arg("clearMqttPass") == "1")
    next.mqttPass[0] = 0;
  IPAddress a;
  if (*next.ip)
    for (const char *v : {next.ip, next.gateway, next.mask, next.dns})
      valid &= a.fromString(v);
  valid &= labelValid(next.hostname, false) && labelValid(next.prefix, true) &&
           hasSettingsPassword(next.admin);
  valid &= next.baud == 1200 || next.baud == 2400 || next.baud == 4800 ||
           next.baud == 9600 || next.baud == 19200;
  valid &= labelValid(next.discoveryPrefix,true) && next.model[0];
  if(strcmp(cfg.c.discoveryPrefix,next.discoveryPrefix)){
    if(cfg.c.previousDiscovery[0]){http.send(409,"text/plain","Discovery migration pending");return;}
    strcpy(next.previousDiscovery,cfg.c.discoveryPrefix);
  }
  if (!valid) {
    http.send(400, "text/plain", "Invalid configuration");
    return;
  }
  saveAndRestart(next);
}
bool unsignedArg(const char *name,uint32_t &value){
  if(!http.hasArg(name))return true;
  String s=http.arg(name);if(!s.length()||s.length()>10)return false;
  uint64_t n=0;for(char c:s){if(c<'0'||c>'9')return false;n=n*10+c-'0';}
  if(n>UINT32_MAX)return false;
  value=n;return true;
}
void historyReply(bool csv){
  if(!authorized())return;
  uint32_t to=csv?UINT32_MAX:monitorClock.now(),from=csv?0:(to>3600?to-3600:0),resolution=240,mask=0;
  if(!unsignedArg("from",from)||!unsignedArg("to",to)||!unsignedArg("resolution",resolution)||
     to<from||!resolution||resolution>1024){http.send(400);return;}
  String fields=","+http.arg("fields")+",";
  for(unsigned i=0;i<columnCount;++i)
    if(!http.hasArg("fields")||fields.indexOf(","+String(columnName(i))+",")>=0)mask|=1UL<<i;
  if(!csv && !mask){http.send(400);return;}
  bool daily = !csv && http.arg("daily") == "1";
  bool continuous = http.arg("continuous") == "1";
  for(auto &stream:historyStreams)if(!stream.active){
    stream.start(http.takeHistoryClient(),history,csv,from,to,resolution,mask,daily,continuous);return;
  }
  http.send(503,"text/plain","History streams busy");
}
template<class T> void clockFields(T &d){
  d["unix"]=monitorClock.now();d["time_source"]=monitorClock.source();
  d["last_sync"]=monitorClock.synced;
}
void startWeb() {
  http.collectHeaders("X-PowMR");
  http.on("/api/inverter", HTTP_GET, [] {
    if (!authorized()) return;
    auto &d = responseJson();
    d["fresh"] = uart.fresh;
    d["writable"] = uart.writable();
    d["profile"] = uart.profile();
    d["solarFirstCode"] = uart.limits(3).maximum == 2 ? 0 : 1;
    d["espHomeLimits"] = Profile::usesEspHome(cfg.c.profile);
    d["allowUnverified"] = Profile::usesEspHome(cfg.c.profile) && cfg.c.profile == cfg.c.allowedProfile;
    d["status"] = uart.status;
    d["setting"] = uart.setting;
    d["target"] = uart.target;
    auto rows = d.createNestedArray("settings");
    for (unsigned i = 0; i < Rtu::settingCount; ++i) {
      auto row = rows.createNestedArray();
      if (uart.fresh) row.add(uart.values[i]); else row.add(nullptr);
      const auto s = uart.limits(i);
      row.add(s.minimum);
      row.add(s.maximum);
      row.add(s.step);
      if (s.extra) row.add(s.extra);
    }
    jsonReply(d);
  });
  http.on("/api/inverter", HTTP_POST, [] {
    if (!authorized(true)) return;
    if (!uart.writable()) { http.send(403, "text/plain", "Read-only profile"); return; }
    unsigned args[3];
    unsigned i = 0;
    for (const char *key : {"setting", "expected", "value"}) {
      String v = http.arg(key);
      if (!v.length() || v.length() > 5) { http.send(400); return; }
      for (char c : v)
        if (c < '0' || c > '9') { http.send(400); return; }
      args[i++] = v.toInt();
    }
    if (rebootAt || !uart.submit(args[0], args[1], args[2])) {
      http.send(409);
      return;
    }
    http.send(202, "application/json", "{}");
  });
  http.on("/api/time",HTTP_POST,[]{
    // Initial browser time fallback runs automatically on the read-only dashboard.
    if (http.arg("sync") == "1") {
      if (!authorized(true)) return;
    } else {
      if (!authorized()) return;
      if (http.header("X-PowMR") != "1") { http.send(403); return; }
    }
    uint32_t epoch=0;
    if(!unsignedArg("unix",epoch)||(http.hasArg("unix")&&!MonitorTime::plausible(epoch))){http.send(400);return;}
    if(http.arg("sync")=="1")monitorClock.request();
    if(epoch && (!monitorClock.now() || http.arg("sync")=="1"))monitorClock.browser(epoch);
    auto &d = responseJson();
    clockFields(d);
    jsonReply(d);
  });
  http.on("/api/state", HTTP_GET, [] {
    if (!authorized())
      return;
    auto &d = responseJson();
    d["build"] = buildMode;
    d["fresh"] = fresh;
    d["scene"] = simulation.scene;
    auto m = d.createNestedObject("metrics");
    for (int i = 0; i < MetricCount; i++)
      m[keys[i]] = readings.v[i];
    clockFields(d);
    d["model"] = simulated ? "Simulation" : uart.model();
    d["profile"] = cfg.c.profile;
    d["identified"] = uart.identified();
    d["inverter_firmware"] = nullptr;
    jsonReply(d);
  });
  http.on("/api/diagnostics", HTTP_GET, [] {
    if (!authorized())
      return;
    auto &d = responseJson();
    auto &s = uart.stats;
    d["firmware"] = firmwareVersion;
    d["build"] = buildMode;
    d["uart"] = simulated                   ? "off"
                : cfg.c.poll && !diagnostic ? "poll"
                                            : "listen";
    d["success"] = s.ok;
    d["crc"] = s.crc;
    d["timeouts"] = s.timeout;
    d["invalid"] = s.invalid;
    d["exceptions"] = s.exceptions;
    d["bytes"] = s.bytes;
    d["last_packet"] = s.packet;
    d["free_heap"] = ESP.getFreeHeap();
    d["min_free_stack"] = ESP.getFreeContStack();
    d["reset_reason"] = ESP.getResetReason();
    if (LoopTrace::previous != LoopTrace::Unknown)
      d["last_fault_stage"] = LoopTrace::names[LoopTrace::previous];
    else d["last_fault_stage"] = nullptr;
    d["max_loop_us"] = LoopTrace::maxLoopUs;
    d["slowest_stage"] = LoopTrace::names[LoopTrace::slowest];
    d["max_stage_us"] = LoopTrace::longestUs;
    d["min_heap_since_boot"]=minHeapSinceBoot;
    d["heap_fragmentation"]=uint8_t(latestHealth.fragmentation);
    d["max_free_block"]=uint16_t(latestHealth.largest);
    d["history_format"]=2;
    FSInfo info{};
    if(fsMounted && LittleFS.info(info)){d["fs_bytes"]=info.totalBytes;d["fs_free"]=info.totalBytes-info.usedBytes;}
    d["history_count"]=history.count;d["history_errors"]=history.errors;
    Minute edge;
    for(unsigned i=0;i<2;++i){
      const char *k=i?"history_newest":"history_oldest";
      uint32_t stamp=history.count && history.read(i?history.end()-1:history.first(),edge)?history.timestamp(edge):0;
      if(stamp)d[k]=isoTime(stamp,false);else d[k]=nullptr;
    }
    d["mqtt_connected"]=broker.connected();d["inverter_connected"]=uart.fresh;clockFields(d);
    if (WiFi.isConnected())
      d["rssi"] = WiFi.RSSI();
    else
      d["rssi"] = nullptr;
    d["uptime_s"] = uptimeMs / 1000;
    d["flash_bytes"] = ESP.getFlashChipRealSize();
    d["ota_free"] = ESP.getFreeSketchSpace();
    d["baud"] = cfg.c.baud;
    d["slave"] = cfg.c.slave;
    d["oled_sda"] = screen.sda;
    d["oled_scl"] = screen.scl;
    d["oled_address"] = screen.address;
    if (s.ok)
      d["last_good_age_ms"] = millis() - s.lastGood;
    else
      d["last_good_age_ms"] = nullptr;
    jsonReply(d);
  });
  http.on("/api/pair", HTTP_POST, pairDevice);
  http.on("/api/config", HTTP_GET, [] {
    if (!authorized(false, true))
      return;
    auto &d = responseJson();
    // Borrow persistent config strings so the profile lists fit the shared JSON buffer.
    const auto &c = cfg.c;
    d["pairing"] = network.pairing();
    d["passwordSet"] = hasSettingsPassword(c.admin);
    if (network.pairing()) {
      d["secondsLeft"] = network.secondsLeft();
      jsonReply(d);
      return;
    }
    d["ssid"] = static_cast<const char *>(c.ssid);
    d["hostname"] = static_cast<const char *>(c.hostname);
    d["ip"] = static_cast<const char *>(c.ip);
    d["gateway"] = static_cast<const char *>(c.gateway);
    d["mask"] = static_cast<const char *>(c.mask);
    d["dns"] = static_cast<const char *>(c.dns);
    d["broker"] = static_cast<const char *>(c.broker);
    d["mqttPort"] = c.mqttPort;
    d["user"] = static_cast<const char *>(c.user);
    d["prefix"] = static_cast<const char *>(c.prefix);
    d["discoveryPrefix"] = static_cast<const char *>(c.discoveryPrefix);
    d["model"] = static_cast<const char *>(c.model);
    d["baud"] = c.baud;
    d["slave"] = c.slave;
    d["poll"] = c.poll;
    d["profile"] = c.profile;
    d["swapPower"] = c.swapPower;
    d["allowUnverified"] = Profile::usesEspHome(c.profile) && c.profile == c.allowedProfile;
    d["experimentalFrom"] = Profile::Lvm36M;
    auto profiles = d.createNestedArray("profiles");
    auto writable = d.createNestedArray("writeProfiles");
    auto espHome = d.createNestedArray("espHomeProfiles");
    for (uint8_t i = 0; i < Profile::count; ++i) {
      profiles.add(Profile::names[i]);
      if (Profile::supportsWrites(i)) writable.add(i);
      if (Profile::usesEspHome(i)) espHome.add(i);
    }
    d["displayMode"] = c.displayMode;
    d["simulationEnabled"] = c.simulationMode != Simulation::Off ? 1 : 0;
    d["simulationMode"] = c.simulationMode;
    jsonReply(d);
  });
  http.on("/api/config", HTTP_POST, configure);
  http.on("/api/networks", HTTP_GET, [] {
    if (!authorized(false, true))
      return;
    int n = WiFi.scanComplete();
    auto &d = responseJson();
    auto a = d.createNestedArray("ssids");
    for (int i = 0; i < std::min(n, 16); i++)
      a.add(WiFi.SSID(i));
    d["pending"] = n < 0;
    if (n >= 0)
      WiFi.scanDelete();
    else if (n != -1)
      WiFi.scanNetworks(true);
    jsonReply(d);
  });
  http.on("/history.csv", HTTP_GET, []{historyReply(true);});
  http.on("/api/history", HTTP_GET, []{historyReply(false);});
  if (simulated)
    http.on("/api/scene", HTTP_POST, [] {
      if (!authorized(true))
        return;
      String s = http.arg("id");
      if (s.length() != 1 || s[0] < '0' || s[0] > '5') {
        http.send(400);
        return;
      }
      simulation.scene = s[0] - '0';
      http.send(204);
    });
  http.onNotFound([] {
    String path = http.uri();
    if (path == "/")
      path = "/index.html";
    if (http.method() != HTTP_GET ||
        (path != "/index.html" && path != "/app.js" && path != "/history.js" && path != "/style.css" &&
         path != "/icons.woff2")) {
      http.send(404);
      return;
    }
    if (!authorized(false, true))
      return;
    File f;
    if (fsMounted) {
      if (!path.endsWith(".woff2"))
        f = LittleFS.open(path + ".gz", "r");
      if (!f) f = LittleFS.open(path, "r");
    }
    if (!f) {
      http.send(503, "text/plain", "Install the LittleFS image via USB.");
      return;
    }
    http.streamFile(f, path.endsWith(".js")      ? "application/javascript"
                       : path.endsWith(".css")   ? "text/css"
                       : path.endsWith(".woff2") ? "font/woff2"
                                                 : "text/html; charset=utf-8");
  });
  http.begin();
}

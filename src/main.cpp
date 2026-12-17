#include "DisplayManager.h"
#include "HistoryManager.h"
#include "MQTTManager.h"
#include "MonitorHttpServer.h"
#include "MonitorTime.h"
#include "HistoryStream.h"
#include "OTAManager.h"
#include "Simulation.h"
#include "UartMonitor.h"
#include "WiFiManager.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
bool simulated = false;
#ifdef POWMR_DIAGNOSTIC
constexpr bool diagnostic = true;
#else
constexpr bool diagnostic = false;
#endif
const char *buildMode = diagnostic ? "diagnostic" : "monitor";
ConfigManager cfg;
WiFiManager network;
OTAManager ota;
// HTTP handlers and MQTT tick run sequentially. Async callbacks never use this buffer.
StaticJsonDocument<1536> jsonBuffer;
MQTTManager broker(jsonBuffer);
DisplayManager screen;
UartMonitor uart;
InverterData readings;
HistoryManager history;
GridImport gridImport;
MonitorTime monitorClock;
HistoryStream historyStreams[2];
Simulation simulation;
MonitorHttpServer http(80);
bool fsMounted = false, ready = false, fresh = false;
uint64_t uptimeMs = 0;
uint32_t rebootAt = 0;
SystemMinute latestHealth;
uint32_t minHeapSinceBoot=UINT32_MAX;
void sampleHealth(uint32_t now) {
  static uint32_t sampledAt=0;
  if (latestHealth.freeBytes!=UINT16_MAX && now-sampledAt<1000) return;
  sampledAt=now;
  uint32_t freeBytes,largest;
  uint8_t frag;
  ESP.getHeapStats(&freeBytes,&largest,&frag);
  minHeapSinceBoot=std::min(minHeapSinceBoot,freeBytes);
  latestHealth=SystemMinute{};
  latestHealth.observe(freeBytes,largest,frag,WiFi.isConnected()?WiFi.RSSI():0,
                      broker.connected(),ESP.getResetInfoPtr()->reason);
  const auto &s=uart.stats;
  history.observe(latestHealth,s.crc+s.timeout+s.invalid+s.exceptions);
}
#include "WebServer.h"
void setup() {
  LoopTrace::begin();
  Serial.begin(115200);
  Serial.println();
  if (ESP.getFlashChipRealSize() != ESP.getFlashChipSize()) {
    Serial.println("Flash layout mismatch; use correct USB image.");
    return;
  }
  if (!cfg.begin()) {
    Serial.println("Configuration storage failed.");
    return;
  }
  simulated = cfg.c.simulationMode != Simulation::Off;
  simulation.select(cfg.c.simulationMode);
  if (simulated)
    buildMode = "simulation";
  Serial.printf("PowMR %s; hold D0 for 5 s to pair.\n", buildMode);
  LittleFSConfig policy;
  policy.setAutoFormat(false);
  LittleFS.setConfig(policy);
  fsMounted = LittleFS.begin();
  monitorClock.begin();
  history.begin(fsMounted,simulated);
  gridImport.begin(fsMounted,simulated);
  screen.begin();
  Serial.printf("OLED SDA=%d SCL=%d address=0x%02x; Flash=%u bytes\n",
                screen.sda, screen.scl, screen.address,
                ESP.getFlashChipRealSize());
  network.begin(cfg.c);
  network.tick(cfg.c);
  if (!simulated)
    uart.begin(cfg.c.baud, cfg.c.slave, cfg.c.poll && !diagnostic, cfg.c.profile,
               cfg.c.allowedProfile);
  broker.begin(cfg.c, simulated, uart.model());
  startWeb();
  ready = true;
}
// USB recovery disables writes and OTA until a new pairing.
void handleUsbPasswordReset() {
  constexpr char command[] = "RESET-ADMIN";
  static size_t matched = 0;
  for (unsigned i = 0; i < 32 && Serial.available(); ++i) {
    char ch = Serial.read();
    if (ch == '\r' || ch == '\n') {
      bool reset = matched == sizeof(command) - 1;
      matched = 0;
      if (reset) {
        MonitorConfig next = cfg.c;
        memset(next.admin, 0, sizeof(next.admin));
        if (cfg.save(next)) {
          Serial.println("Hold D0 for 5 s to set a new password after restart.");
          rebootAt = millis() + 200;
        } else {
          Serial.println("Password reset failed.");
        }
      }
    } else if (matched < sizeof(command)) {
      matched = ch == command[matched] ? matched + 1 : sizeof(command);
    }
  }
}

// Keep the configuration copy off the stack during HTTP and MQTT processing.
__attribute__((noinline)) void saveDiscoveryMigration() {
  MonitorConfig next = cfg.c;
  next.previousDiscovery[0] = 0;
  if (cfg.save(next)) {
    cfg.c = next;
    broker.migrationSaved();
  }
}

void loop() {
  if (!ready) {
    yield();
    return;
  }
  const uint32_t loopStart=micros();
  LoopTrace::mark(LoopTrace::Uart);
  static uint32_t prev = 0;
  uint32_t now = millis();
  uptimeMs += uint32_t(now - prev);
  prev = now;
  bool previousFresh = fresh;
  uint32_t before=uart.stats.ok;
  if (simulated) {
    simulation.update(readings, uptimeMs / 1000);
    fresh = simulation.scene != 5;
  } else {
    bool hadPendingWrite = uart.pending();
    const auto previousModel = uart.model();
    uart.tick(readings, cfg.c.swapPower);
    if (previousModel != uart.model()) broker.updateProfile(cfg.c, uart.model());
    if (hadPendingWrite && !uart.pending())
      Serial.printf("Inverter register %u target %u: %s\n",
                    Rtu::settings[uart.setting].writeAddress, uart.target, uart.status);
    fresh = uart.fresh;
  }
  if (fresh != previousFresh)
    Serial.printf("Data %s at %lu s\n", fresh ? "available" : "stale",
                  static_cast<unsigned long>(uptimeMs / 1000));
  static uint32_t simulatedAt=0;
  bool measured=simulated?fresh && now-simulatedAt>=1000:before!=uart.stats.ok;
  if(simulated && measured)simulatedAt=now;
  LoopTrace::mark(LoopTrace::Clock);
  monitorClock.tick();
  LoopTrace::mark(LoopTrace::Heap);
  sampleHealth(now);
  LoopTrace::mark(LoopTrace::Storage);
  history.tick(uptimeMs,monitorClock.now(),measured?&readings:nullptr);
  gridImport.tick(now, measured ? &readings : nullptr);
  // Share one history slice between both clients on each loop.
  static unsigned turn=0;
  for (unsigned n=0;n<2;++n) {
    auto &stream=historyStreams[turn];
    turn ^= 1;
    if (!stream.active) continue;
    stream.tick(history);
    LoopTrace::pause();
    break;
  }
  LoopTrace::mark(LoopTrace::Usb);
  handleUsbPasswordReset();
  LoopTrace::mark(LoopTrace::Http);
  http.handleClient();
  LoopTrace::mark(LoopTrace::Wifi);
  network.tick(cfg.c);
  LoopTrace::mark(LoopTrace::Ota);
  if (!network.pairing() && hasSettingsPassword(cfg.c.admin) && !rebootAt)
    ota.tick(cfg.c);
  LoopTrace::mark(LoopTrace::Mqtt);
  broker.tick(readings, fresh, history, gridImport, uptimeMs/1000);
  LoopTrace::mark(LoopTrace::Config);
  if (!rebootAt && broker.migrated())
    saveDiscoveryMigration();
  LoopTrace::mark(LoopTrace::Oled);
  if (screen.button(cfg.c.displayMode) && !rebootAt)
    network.togglePairing(cfg.c);
  screen.tick(readings, fresh, simulated, network.secondsLeft(),
              !*cfg.c.ssid);
  if (rebootAt && int32_t(now - rebootAt) >= 0)
    ESP.restart();
  LoopTrace::pause();
  LoopTrace::maxLoopUs=std::max<uint32_t>(LoopTrace::maxLoopUs,micros()-loopStart);
}

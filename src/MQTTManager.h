#pragma once
#include "ConfigManager.h"
#include "HistoryManager.h"
#include "GridImport.h"
#include "MqttDiscovery.h"
#include <ArduinoJson.h>
#include <AsyncMqttClient.h>

class MQTTManager {
  AsyncMqttClient mqtt;
  JsonDocument &json;
  String base, availability, clientId, discovery, oldPrefix, model, birth;
  uint32_t attempt = 0, published = 0, announcedAt = 0;
  bool connecting = false, online = false, available = false;
  bool simulation = false, announcePending = true;
  IPAddress announcedIp;
  unsigned cleanup = 0;
  uint16_t awaiting = 0, discoveryPacket = 0;

  String deviceTopic(const String &prefix, const String &id) const {
    return prefix + "/device/" + id + "/config";
  }

  bool announce(IPAddress ip) {
    MqttDiscovery config{clientId, base, model, simulation, json};
    String url = String("http://") + ip.toString() + "/";
    String topic = deviceTopic(discovery, clientId);
    String payload;
    const size_t size = config.render(url, nullptr);
    if (!size || ESP.getFreeHeap() < 2 * size + 4096 || !payload.reserve(size))
      return false;
    if (config.render(url, &payload) != size || payload.length() != size)
      return false;
    // AsyncMqttClient copies the whole payload into its outgoing packet.
    if (ESP.getMaxFreeBlockSize() < size + topic.length() + 512)
      return false;
    discoveryPacket = mqtt.publish(topic.c_str(), 1, true, payload.c_str(), size);
    return discoveryPacket != 0;
  }

public:
  explicit MQTTManager(JsonDocument &buffer) : json(buffer) {}
  bool connected() { return mqtt.connected(); }
  bool migrated() const {
    return oldPrefix.length() && cleanup >= 2;
  }
  void migrationSaved() { oldPrefix = ""; }
  void updateProfile(const MonitorConfig &c, const char *name) {
    if (!*c.broker) return;
    // Preserve custom MQTT labels. Older releases prefilled the test model.
    model = !strcmp(c.model, Profile::names[Profile::Hvm42E]) ||
            !strcmp(c.model, Profile::names[Profile::Generic]) ? name : c.model;
    announcePending = true;
  }
  void begin(const MonitorConfig &c, bool sim, const char *name) {
    if (!*c.broker)
      return;
    simulation = sim;
    base = c.prefix;
    if (sim)
      base += "/simulation";
    clientId =
        String("powmr-") + String(ESP.getChipId(), HEX) + (sim ? "-sim" : "");
    availability = base + "/availability";
    discovery = c.discoveryPrefix;
    oldPrefix = c.previousDiscovery;
    updateProfile(c, name);
    birth = discovery + "/status";
    mqtt.setServer(c.broker, c.mqttPort)
        .setClientId(clientId.c_str())
        .setWill(availability.c_str(), 1, true, "offline");
    if (*c.user)
      mqtt.setCredentials(c.user, c.mqttPass);
    mqtt.onConnect([this](bool) {
      connecting = false;
      announcePending = true;
      discoveryPacket = 0;
      online = false;
      available = false;
      awaiting = 0;
      mqtt.subscribe(birth.c_str(), 1);
    });
    mqtt.onMessage([this](char *t, char *p, AsyncMqttClientMessageProperties,
                          size_t n, size_t off, size_t total) {
      if (!off && n == 6 && total == 6 && birth == t &&
          !memcmp(p, "online", 6)) {
        announcePending = true;
      }
    });
    mqtt.onPublish([this](uint16_t id) {
      if (id == discoveryPacket)
        discoveryPacket = 0;
      if (awaiting && id == awaiting) {
        awaiting = 0;
        ++cleanup;
      }
    });
    mqtt.onDisconnect([this](AsyncMqttClientDisconnectReason) {
      connecting = false;
      attempt = millis();
      awaiting = 0;
    });
  }
  void tick(const InverterData &d, bool fresh, const HistoryManager &h,
            const GridImport &grid, uint32_t uptime) {
    if (!base.length() || !WiFi.isConnected())
      return;
    auto now = millis();
    if (!mqtt.connected()) {
      if (connecting && now - attempt >= 15000) {
        mqtt.disconnect(true);
        connecting = false;
        attempt = now;
      }
      if (!connecting && now - attempt >= 10000) {
        attempt = now;
        connecting = true;
        mqtt.connect();
      }
      return;
    }
    if (!online || fresh != available)
      mqtt.publish((base + "/link").c_str(), 1, true,
                   fresh ? "online" : "offline");
    if (!online)
      online = mqtt.publish(availability.c_str(), 1, true, "online");
    if (oldPrefix.length() && !migrated()) {
      if (!awaiting) {
        String id = String("powmr-") + String(ESP.getChipId(), HEX) +
                    (cleanup ? "-sim" : "");
        awaiting = mqtt.publish(deviceTopic(oldPrefix, id).c_str(), 1, true, "");
      }
      return;
    }
    IPAddress ip = WiFi.localIP();
    if ((announcePending || ip != announcedIp) && !discoveryPacket &&
        now - announcedAt >= 3000) {
      announcedAt = now;
      if (announce(ip)) {
        announcePending = false;
        announcedIp = ip;
      }
    }
    if (now - published < 3000 && fresh == available)
      return;
    published = now;
    available = fresh;
    auto &doc = json;
    doc.clear();
    if (fresh)
      for (unsigned i = 0; i < MetricCount; ++i)
        if (std::isfinite(d.v[i]))
          doc[keys[i]] = d.v[i];
    for (unsigned i = 0; i < 3; ++i)
      if (h.known & (1 << i))
        doc[MqttDiscovery::key(MqttDiscovery::EnergyLoad + i)] = h.totals[i] / 1000000.;
    if (fresh) {
      float watts = GridImport::power(d);
      if (std::isfinite(watts))
        doc[MqttDiscovery::key(MqttDiscovery::GridPowerCalc)] = watts;
    }
    if (grid.known())
      doc[MqttDiscovery::key(MqttDiscovery::GridEnergyCalc)] = grid.kWh();
    doc[MqttDiscovery::key(MqttDiscovery::Link)] = int(fresh);
    doc[MqttDiscovery::key(MqttDiscovery::Rssi)] = WiFi.RSSI();
    doc[MqttDiscovery::key(MqttDiscovery::Uptime)] = uptime;
    String body;
    serializeJson(doc, body);
    mqtt.publish((base + "/state").c_str(), 0, false, body.c_str());
  }
};

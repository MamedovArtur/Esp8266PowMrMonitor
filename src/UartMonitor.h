#pragma once
#include "Diagnostics.h"
#include "InverterProtocol.h"
#include <SoftwareSerial.h>
#include <string.h>
class UartMonitor {
  SoftwareSerial port;
  uint8_t frame[96], id = 5;
  size_t used = 0;
  bool active = false, waiting = false, overflow = false;
  uint32_t sent = 0, lastByte = 0, period = 3000;
  unsigned gap = 20;

  enum Phase { Idle, Preflight, SendWrite, Echo, Verify };
  Phase phase = Idle;
  uint16_t expected = 0;
  uint8_t command[8]{};
  uint32_t queuedAt = 0;
  void finish(const char *result) {
    status = result;
    phase = Idle;
  }

public:
  uint16_t values[Rtu::settingCount]{};
  unsigned setting = 0, target = 0;
  const char *status = "idle";
  bool pending() const { return phase != Idle; }
  bool submit(unsigned key, unsigned old, unsigned value) {
    if (!active || !fresh || pending() || key >= Rtu::settingCount ||
        !Rtu::settings[key].allows(value) || values[key] != old || value == old)
      return false;
    setting = key;
    expected = old;
    target = value;
    queuedAt = millis();
    phase = Preflight;
    status = "pending";
    return true;
  }
  bool fresh = false;
  Diagnostics stats;
  void begin(unsigned baud, uint8_t slave, bool poll) {
    active = poll;
    id = slave;
    gap = 40000 / baud + 4;
    port.begin(baud, SWSERIAL_8N1, 4, poll ? 5 : -1, false, 128, 512);
  }
  void tick(InverterData &data) {
    auto now = millis();
    for (int i = 0; i < 192 && port.available(); i++) {
      uint8_t b = port.read();
      stats.bytes++;
      lastByte = now;
      if (used < sizeof(frame))
        frame[used++] = b;
      else
        overflow = true;
    }
    if (used && now - lastByte >= gap) {
      stats.capture(frame, used);
      if (waiting && phase == Echo) {
        if (!overflow && used == 8 && !memcmp(frame, command, 8))
          phase = Verify;
        else
          finish("unconfirmed");
        waiting = false;
      } else if (waiting) {
        auto r = overflow ? Rtu::Format : Rtu::decode(frame, used, id, data);
        if (r == Rtu::Ok) {
          for (unsigned i = 0; i < Rtu::settingCount; ++i) {
            const auto &s = Rtu::settings[i];
            const auto *p = frame + 3 + 2 * (s.readAddress - 4501);
            const unsigned word = p[0] + 256u * p[1];
            values[i] = s.mask ? !!(word & s.mask) : word;
          }
          if (phase == Verify)
            finish(values[setting] == target ? "confirmed" : "unconfirmed");
          else if (phase == Preflight) {
            if (values[setting] == expected)
              phase = SendWrite;
            else
              finish("changed");
          }
          stats.ok++;
          stats.lastGood = now;
          fresh = true;
          period = 3000;
        } else if (r == Rtu::Crc)
          stats.crc++;
        else if (r == Rtu::Exception)
          stats.exceptions++;
        else
          stats.invalid++;
        waiting = false;
      }
      used = 0;
      overflow = false;
    }
    if (waiting && now - sent >= 1100) {
      stats.timeout++;
      if (phase == Echo || phase == Verify)
        finish("unconfirmed");
      waiting = false;
      period = std::min<uint32_t>(period * 2, 12000);
    }
    if (fresh && now - stats.lastGood > 10000) {
      fresh = false;
      data.clear();
    }
    if (pending() && now - queuedAt > 6000)
      finish("unconfirmed");
    if (active && !waiting && !used && (pending() || now - sent >= period) &&
        now - lastByte >= gap) {
      uint8_t q[8];
      if (phase == SendWrite) {
        Rtu::writeSetting(id, Rtu::settings[setting], target, command);
        port.write(command, 8);
        phase = Echo;
      } else {
        Rtu::request(id, q);
        port.write(q, 8);
      }
      sent = now;
      waiting = true;
    }
  }
};

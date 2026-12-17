#pragma once
#include "InverterProtocol.h"
#include "MinuteStats.h"
#include <LittleFS.h>

class HistoryManager {
  static constexpr unsigned perFile = 112, slots = 91;
  static constexpr unsigned legacySize = 96, legacySlots = 106;
  struct __attribute__((packed)) OldHeader {
    uint32_t magic, first, previousUTC;
    uint64_t totals[3];
    uint8_t known;
    uint16_t crc;
  };
  struct __attribute__((packed)) Header {
    uint32_t origin;
    uint32_t magic, first, previousUTC;
    uint64_t totals[3];
    uint8_t known;
    uint16_t crc;
  };
  static_assert(sizeof(Header) + perFile * sizeof(Minute) < 8192,
                "segment fits one FS block");
  struct TimeBounds {
    uint32_t low = UINT32_MAX, high = 0;
    bool complete = false;
  };
  TimeBounds bounds[slots + 1];
  uint32_t origin = 0, retired = 0, lastUartErrors = 0, uartErrors = 0;
  SystemMinute health;
  unsigned capacity() const { return simulation ? 192 : 10080; }
  unsigned indexSlot(uint32_t seq) const {
    return (seq / perFile) % (slots + 1);
  }
  uint32_t indexAt = 0, pruneAfter = 0;
  unsigned slotCount = slots;
  bool simulation = false, enabled = false;
  uint32_t boot = 1, next = 0, anchor = 0, cachedBoot = 0, cachedAnchor = 0,
           lastDated = 0;
  uint64_t boundary = 60000, previousMs = 0;
  bool havePrevious = false;
  InverterData previous;
  MinuteStats minute;
  char filename[24];
  uint32_t fileFirst = UINT32_MAX;
  File reader;
  void path(unsigned slot, bool old = false) {
    snprintf(filename, sizeof filename, "/%c%u-%02u.bin",
             simulation ? 's' : 'h', old ? 1 : 2, slot);
  }
  template <class T> static uint16_t checksum(const T &r) {
    return Rtu::crc(reinterpret_cast<const uint8_t *>(&r), sizeof(T) - 2);
  }
  void credit(const Minute &r) {
    for (unsigned i = 0; i < 3; ++i)
      if (r.mWh[i] != UINT32_MAX) {
        totals[i] += r.mWh[i];
        known |= 1u << i;
      }
  }
  // Retire v1 only after its last record is outside the durable v2 window.
  void retireOld() {
    if (!origin || next <= origin || next <= capacity())
      return;
    const uint32_t limit = std::min(origin, next - capacity());
    if (retired >= limit || std::min(origin, retired + legacySize) > limit)
      return;
    path((retired / legacySize) % (simulation ? 3 : legacySlots), true);
    if (LittleFS.exists(filename) && !LittleFS.remove(filename)) {
      ++errors;
      return;
    }
    retired += legacySize;
  }
  bool append(Minute &r) {
    unsigned pos = (next - origin) % perFile;
    path(((next - origin) / perFile) % slotCount);
    reader.close();
    fileFirst = UINT32_MAX;
    File f = LittleFS.open(filename, pos ? "r+" : "w");
    if (!f)
      return false;
    if (!pos) {
      Header h{};
      h.magic = 0x504d4802;
      h.origin = origin;
      h.first = next;
      h.previousUTC = lastDated;
      h.known = known;
      memcpy(h.totals, totals, sizeof totals);
      h.crc = checksum(h);
      if (f.write(reinterpret_cast<uint8_t *>(&h), sizeof h) != sizeof h)
        return false;
    }
    uint32_t offset = sizeof(Header) + pos * sizeof(Minute);
    if (f.size() < offset || (f.size() > offset && !f.truncate(offset)) ||
        !f.seek(offset))
      return false;
    r.crc = checksum(r);
    if (f.write(reinterpret_cast<uint8_t *>(&r), sizeof r) != sizeof r)
      return false;
    f.close();
    Minute check;
    if (!read(next, check) || check.crc != r.crc)
      return false;
    credit(r);
    if (next % perFile == 0)
      bounds[indexSlot(next)] = TimeBounds{};
    ++next;
    count = std::min(count + 1, uint32_t(capacity()));
    retireOld();
    return true;
  }

public:
  uint32_t count = 0, errors = 0;
  uint64_t totals[3]{};
  uint8_t known = 0;
  uint32_t first() const { return next - count; }
  uint32_t end() const { return next; }
  uint32_t timestamp(const Minute &r) {
    if (r.utc == UINT32_MAX)
      return 0;
    if (r.utc)
      return r.utc;
    if (r.boot == boot)
      return anchor ? anchor + r.uptime : 0;
    if (cachedBoot != r.boot) {
      cachedBoot = r.boot;
      cachedAnchor = 0;
      uint32_t left = first(), right = end();
      while (left < right) {
        uint32_t mid = left + (right - left) / 2;
        Minute probe;
        if (!read(mid, probe))
          return 0;
        if (probe.boot < r.boot || (probe.boot == r.boot && probe.utc == 0))
          left = mid + 1;
        else
          right = mid;
      }
      Minute probe;
      if (left < end() && read(left, probe) && probe.boot == r.boot &&
          probe.utc && probe.utc != UINT32_MAX)
        cachedAnchor = probe.utc - probe.uptime;
    }
    return cachedAnchor ? cachedAnchor + r.uptime : 0;
  }
  bool read(uint32_t seq, Minute &r) {
    const bool old = seq < origin;
    const unsigned size = old ? legacySize : perFile;
    const uint32_t relative = old ? seq : seq - origin;
    const uint32_t first = seq - relative % size;
    if (fileFirst != first || !reader) {
      reader.close();
      path((relative / size) %
               (old ? (simulation ? 3 : legacySlots) : slotCount),
           old);
      reader = LittleFS.open(filename, "r");
      if (!reader)
        return false;
      bool valid;
      if (old) {
        OldHeader h;
        valid = reader.read(reinterpret_cast<uint8_t *>(&h), sizeof h) ==
                    sizeof h &&
                h.magic == 0x504d4801 && h.first == first &&
                h.crc == checksum(h);
      } else {
        Header h;
        valid = reader.read(reinterpret_cast<uint8_t *>(&h), sizeof h) ==
                    sizeof h &&
                h.magic == 0x504d4802 && h.origin == origin &&
                h.first == first && h.crc == checksum(h);
      }
      if (!valid) {
        reader.close();
        return false;
      }
      fileFirst = first;
    }
    if (old) {
      LegacyMinute v;
      unsigned pos = sizeof(OldHeader) + (relative % size) * sizeof v;
      if ((reader.position() != pos && !reader.seek(pos)) ||
          reader.read(reinterpret_cast<uint8_t *>(&v), sizeof v) != sizeof v ||
          checksum(v) != v.crc)
        return false;
      v.convert(r);
      return true;
    }
    unsigned pos = sizeof(Header) + (relative % size) * sizeof(Minute);
    return (reader.position() == pos || reader.seek(pos)) &&
           reader.read(reinterpret_cast<uint8_t *>(&r), sizeof r) == sizeof r &&
           checksum(r) == r.crc;
  }
  uint32_t skip(uint32_t seq, uint32_t from, uint32_t to) const {
    if (seq < first())
      return first();
    const auto &b = bounds[indexSlot(seq)];
    return b.complete && (b.high < from || b.low > to)
               ? (seq / perFile + 1) * perFile
               : seq;
  }
  void maintain(uint32_t utc, uint32_t now) {
    // Build the range index incrementally, including previously sealed files.
    indexAt = std::max(indexAt, first());
    for (unsigned i = 0; i < 4 && indexAt < next; ++i, ++indexAt) {
      Minute r;
      auto &b = bounds[indexSlot(indexAt)];
      if (indexAt % perFile == 0)
        b = TimeBounds{};
      if (read(indexAt, r)) {
        auto stamp = timestamp(r);
        b.low = std::min(b.low, stamp);
        b.high = std::max(b.high, stamp);
      }
      if (indexAt % perFile == perFile - 1)
        b.complete = true;
    }
    if (utc <= 604800 || !count || int32_t(now - pruneAfter) < 0)
      return;
    Minute r;
    for (unsigned i = 0; i < 8 && count && read(first(), r); ++i) {
      auto stamp = timestamp(r);
      if (!stamp || stamp >= utc - 604800) {
        pruneAfter = now + 60000;
        return;
      }
      --count;
    }
  }
  void begin(bool mounted, bool sim) {
    if (!mounted)
      return;
    simulation = sim;
    slotCount = sim ? 3 : slots;
    Header latest{};
    bool found = false;
    for (unsigned slot = 0; slot < slotCount; ++slot) {
      path(slot);
      if (!LittleFS.exists(filename))
        continue;
      File f = LittleFS.open(filename, "r");
      Header h;
      if (f && f.read(reinterpret_cast<uint8_t *>(&h), sizeof h) == sizeof h &&
          h.magic == 0x504d4802 && h.first >= h.origin &&
          (h.first - h.origin) % perFile == 0 &&
          ((h.first - h.origin) / perFile) % slotCount == slot &&
          h.crc == checksum(h) && (!found || h.first > latest.first)) {
        latest = h;
        found = true;
      }
      yield();
    }
    const bool legacy = !found;
    if (legacy) {
      for (unsigned slot = 0; slot < (sim ? 3 : legacySlots); ++slot) {
        path(slot, true);
        if (!LittleFS.exists(filename))
          continue;
        File f = LittleFS.open(filename, "r");
        OldHeader h;
        if (f &&
            f.read(reinterpret_cast<uint8_t *>(&h), sizeof h) == sizeof h &&
            h.magic == 0x504d4801 && h.first % legacySize == 0 &&
            (h.first / legacySize) % (sim ? 3 : legacySlots) == slot &&
            h.crc == checksum(h) && (!found || h.first > latest.first)) {
          found = true;
          latest.first = h.first;
          latest.previousUTC = h.previousUTC;
          latest.known = h.known;
          memcpy(latest.totals, h.totals, sizeof h.totals);
        }
        yield();
      }
    }
    if (found) {
      origin = legacy ? UINT32_MAX : latest.origin;
      next = latest.first;
      lastDated = latest.previousUTC;
      known = latest.known;
      memcpy(totals, latest.totals, sizeof totals);
      Minute r;
      if (next && read(next - 1, r))
        boot = r.boot + 1;
      for (unsigned i = 0; i < (legacy ? legacySize : perFile) && read(next, r);
           ++i) {
        credit(r);
        if (r.utc && r.utc != UINT32_MAX)
          lastDated = r.utc;
        boot = r.boot + 1;
        ++next;
      }
      if (legacy)
        origin = next;
      count = std::min(next, uint32_t(capacity()));
      const unsigned oldSlots = sim ? 3 : legacySlots;
      const uint32_t oldFiles = (origin + legacySize - 1) / legacySize;
      retired = oldFiles > oldSlots ? (oldFiles - oldSlots) * legacySize : 0;
      if (origin && !legacy) {
        // Skip previously reclaimed slots on restart.
        while (retired < origin &&
               std::min(origin, retired + legacySize) <= next - count) {
          path((retired / legacySize) % (sim ? 3 : legacySlots), true);
          if (LittleFS.exists(filename))
            break;
          retired += legacySize;
        }
      }
    }
    enabled = true;
  }
  void observe(const SystemMinute &sample, uint32_t errorsTotal) {
    auto minimum = health.minimum;
    health = sample;
    if (minimum < health.minimum)
      health.minimum = minimum;
    uartErrors = errorsTotal;
  }
  void tick(uint64_t ms, uint32_t utc, const InverterData *sample) {
    if (!enabled)
      return;
    if (utc && !anchor) {
      anchor = utc - ms / 1000;
      for (auto &b : bounds)
        b = TimeBounds{};
      indexAt = first();
    }
    maintain(utc, ms);
    bool paired =
        sample && havePrevious && ms > previousMs && ms - previousMs <= 10000;
    // Wait for a possible bracketing sample before closing the interval.
    if (ms >= boundary && (sample || ms - boundary >= 10000)) {
      if (paired && previousMs < boundary)
        minute.integrate(previous, *sample, 0,
                         double(boundary - previousMs) / (ms - previousMs),
                         ms - previousMs);
      uint32_t seconds = boundary / 1000;
      Minute r =
          minute.finish(boot, seconds, utc ? utc - (ms / 1000 - seconds) : 0);
      r.system = health;
      if (health.freeBytes != UINT16_MAX && !simulation)
        r.system.errors = std::min<uint32_t>(254, uartErrors - lastUartErrors);
      lastUartErrors = uartErrors;
      health = SystemMinute{};
      if (r.utc && r.utc <= lastDated)
        r.utc = UINT32_MAX;
      if (!append(r)) {
        ++errors;
        enabled = false;
        return;
      }
      if (r.utc && r.utc != UINT32_MAX)
        lastDated = r.utc;
      minute = MinuteStats{};
      if (paired && ms > boundary)
        minute.integrate(previous, *sample,
                         double(boundary - previousMs) / (ms - previousMs), 1,
                         ms - previousMs);
      boundary += 60000;
    } else if (paired)
      minute.integrate(previous, *sample, 0, 1, ms - previousMs);
    if (sample) {
      minute.sample(*sample);
      previous = *sample;
      previousMs = ms;
      havePrevious = true;
    }
  }
};

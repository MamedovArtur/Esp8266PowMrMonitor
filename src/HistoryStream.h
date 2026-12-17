#pragma once
#include "HistoryManager.h"
#include "LoopTrace.h"
#include <ESP8266WiFi.h>
#include <time.h>

inline void appendIso(String &out, uint32_t epoch, bool local) {
  if (!epoch)
    return;
  time_t t = epoch;
  tm parts{};
  char buf[36];
  if (local)
    localtime_r(&t, &parts);
  else
    gmtime_r(&t, &parts);
  auto n =
      strftime(buf, sizeof buf,
               local ? "%Y-%m-%dT%H:%M:%S%z" : "%Y-%m-%dT%H:%M:%SZ", &parts);
  if (!n)
    return;
  if (local && n == 24) {
    memmove(buf + 23, buf + 22, 3);
    buf[22] = ':';
  }
  out += buf;
}
inline String isoTime(uint32_t epoch, bool local) {
  String out;
  appendIso(out, epoch, local);
  return out;
}

// Keep the socket after the HTTP handler returns. Each loop scans a bounded
// number of records and writes only what the TCP buffer can accept.
class HistoryStream {
  WiFiClient socket;
  uint32_t seq = 0, end = 0, from = 0, to = 0, width = 60, lastIO = 0,
           bucket = 0;
  bool continuous = false;
  uint32_t lastStamp = 0, validMask = 0, lastBoot = 0;
  bool daily = false, exportCsv = false, finishing = false, haveBucket = false;
  uint32_t mask = 0, samples = 0, pointTime = 0;
  struct Summary {
    double sum = 0, lo = INFINITY, hi = -INFINITY;
    unsigned n = 0;
  } bins[columnCount];
  String pending;
  size_t sent = 0;
  bool transmitting = false;
  void number(double value, unsigned precision) {
    char text[36];
#ifdef ARDUINO_ARCH_ESP8266
    dtostrf(value, 0, precision, text);
#else
    snprintf(text, sizeof text, "%.*f", int(precision), value);
#endif
    pending += text;
  }
  void emit() {
    pending += (continuous || daily || samples == 1 ? pointTime : bucket);
    pending += ',';
    pending += samples;
    for (unsigned i = 0; i < columnCount; ++i)
      if (mask & (1UL << i)) {
        auto &b = bins[i];
        pending += ',';
        if (b.n)
          number(daily ? b.sum : b.sum / b.n, 4);
        pending += ',';
        if (b.n)
          number(b.lo, 4);
        pending += ',';
        if (b.n)
          number(b.hi, 4);
        pending += ',';
        pending += b.n;
        b = Summary{};
      }
    if (continuous) {
      pending += ',';
      pending += lastStamp;
    }
    pending += '\n';
    haveBucket = false;
    samples = 0;
  }

public:
  bool active = false;
  void start(WiFiClient client, HistoryManager &h, bool csv, uint32_t a,
             uint32_t b, unsigned resolution, uint32_t fields,
             bool byDay = false, bool splitGaps = false) {
    continuous = splitGaps && !csv && !byDay;
    daily = byDay;
    socket = client;
    seq = h.first();
    end = h.end();
    from = a;
    to = b;
    width = std::max<uint32_t>(
        60,
        ((uint64_t(b) - a + resolution * 60ULL) / (resolution * 60ULL)) * 60);
    mask = fields;
    exportCsv = csv;
    finishing = false;
    active = true;
    lastIO = millis();
    sent = 0;
    samples = 0;
    haveBucket = false;
    for (auto &s : bins)
      s = Summary{};
    transmitting = true;
    pending.reserve(1536);
    pending =
        "HTTP/1.1 200 OK\r\nContent-Type: text/csv; "
        "charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n";
    if (csv) {
      Minute r;
      uint32_t lo = a, hi = b;
      if (!lo && seq < end && h.read(seq, r))
        lo = h.timestamp(r);
      if (hi == UINT32_MAX && seq < end && h.read(end - 1, r))
        hi = h.timestamp(r);
      String name = isoTime(lo, false) + "_" + isoTime(hi, false);
      name.replace(":", "-");
      pending += "Content-Disposition: attachment; filename=\"powmr-" + name +
                 ".csv\"\r\n";
    }
    pending += "\r\n";
    pending +=
        csv ? "unix_timestamp,utc,local,uptime_s" : "unix_timestamp,minutes";
    for (unsigned i = 0; i < columnCount; ++i)
      if (csv ? i != UptimeSeconds : (fields & (1UL << i))) {
        String key = columnName(i);
        pending += "," + key;
        if (daily)
          pending += "_sum";
        if (!csv)
          pending += "," + key + "_low," + key + "_high," + key + "_count";
      }
    if (continuous)
      pending += ",last_timestamp";
    pending += '\n';
  }
  void tick(HistoryManager &h) {
    if (!active)
      return;
    LoopTrace::mark(LoopTrace::Tcp);
    if (!socket.connected() || millis() - lastIO > 15000) {
      socket.abort();
      active = false;
      return;
    }
    if (transmitting && sent < pending.length()) {
      size_t n =
          std::min<size_t>(socket.availableForWrite(), pending.length() - sent);
      if (n) {
        size_t written = socket.write(
            reinterpret_cast<const uint8_t *>(pending.c_str() + sent), n);
        sent += written;
        if (written)
          lastIO = millis();
      }
      return;
    }
    if (transmitting) {
      pending.remove(0);
      sent = 0;
      transmitting = false;
    }
    if (finishing) {
      socket.stop(1);
      active = false;
      return;
    }
    const uint32_t started = micros();
    for (unsigned budget = 0; budget < 16 && seq < end; ++budget) {
      if (budget && (micros() - started >= 1000 || pending.length() >= 960))
        break;
      LoopTrace::mark(LoopTrace::Read);
      seq = h.skip(seq, from, to);
      if (seq >= end)
        break;
      Minute r;
      if (!h.read(seq, r)) {
        ++seq;
        continue;
      }
      uint32_t stamp = h.timestamp(r);
      if (stamp < from || stamp > to || (!stamp && !exportCsv)) {
        ++seq;
        continue;
      }
      if (exportCsv) {
        LoopTrace::mark(LoopTrace::Csv);
        if (stamp)
          pending += stamp;
        pending += ',';
        appendIso(pending, stamp, false);
        pending += ',';
        appendIso(pending, stamp, true);
        pending += ',';
        pending += r.uptime;
        for (unsigned i = 0; i < columnCount; ++i) {
          if (i == UptimeSeconds)
            continue;
          double v = r.get(i);
          pending += ',';
          if (std::isfinite(v))
            number(v, 3);
        }
        pending += '\n';
        ++seq;
        continue;
      }
      LoopTrace::mark(LoopTrace::Chart);
      uint32_t start = from + ((stamp - from) / width) * width;
      if (daily) {
        // Records mark the interval end. Midnight belongs to the preceding day.
        time_t instant = stamp - 1;
        tm local{};
        localtime_r(&instant, &local);
        start = local.tm_year * 366 + local.tm_yday;
      }
      // Keep both edges of a gap, even inside a single chart bucket.
      uint32_t valid = 0;
      if (continuous) {
        for (unsigned i = 0; i < columnCount; ++i)
          if ((mask & (1UL << i)) && std::isfinite(r.get(i)))
            valid |= 1UL << i;
      }
      if (haveBucket &&
          (start != bucket ||
           (continuous && (stamp - lastStamp > 61 || valid != validMask ||
                           lastBoot != r.boot))))
        emit();
      lastBoot = r.boot;
      lastStamp = stamp;
      validMask = valid;
      bucket = start;
      if (!haveBucket)
        pointTime = daily ? stamp - 1 : stamp;
      haveBucket = true;
      ++samples;
      for (unsigned i = 0; i < columnCount; ++i)
        if (mask & (1UL << i)) {
          double v = r.get(i);
          if (!std::isfinite(v))
            continue;
          auto &s = bins[i];
          s.sum += v;
          ++s.n;
          s.lo = std::min(s.lo, v);
          s.hi = std::max(s.hi, i == AverageLoad ? r.get(PeakLoad) : v);
        }
      ++seq;
    }
    if (seq >= end) {
      if (haveBucket) {
        LoopTrace::mark(LoopTrace::Chart);
        emit();
      }
      finishing = true;
    }
    // Keep small slices together until the TCP payload is worth sending.
    transmitting = finishing || pending.length() >= 960;
    lastIO = millis();
  }
};

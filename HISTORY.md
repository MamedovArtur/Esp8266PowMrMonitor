# Seven-day history and time

**EN** · [RU](docs/ru/history.md) · [UA](docs/uk/history.md) · [Home](README.md)

The monitor closes an interval every 60 seconds of uninterrupted operation. In
the live profile it counts each new verified FC03 reply once. Polling runs every
three seconds. A restart begins a new interval.

## Format v2 and upgrades from v1

Since 0.3.0, the monitor writes `/h2-NN.bin` files. LittleFS occupies 1,024,000
bytes at offset 0x300000. The ring has 91 segments of 112 minutes each,
including one spare. The API returns up to 10,080 recent minutes. With valid
UTC, the monitor excludes dated records older than seven days. The simulator
uses separate `/s2-NN.bin` files and displays up to 192 minutes.

Each 69-byte record uses 12 bytes for time and session ID, 32 for measurements,
12 for energy increments, 11 for diagnostics, and 2 for CRC16. The 43-byte
header stores the format boundary, version, first record number, previous UTC
time, cumulative counters with an availability mask, and CRC16. A header and 112
records use 7,771 bytes of an 8,192-byte block. A week of records uses 695,520
bytes. The main ring needs up to 745,472 bytes of blocks.

Before upgrading, save a full flash image and CSV export. Preserve LittleFS
segments when updating the application and [dashboard files](BUILD.md). Firmware
reads surviving v1 files and resumes counters from the last valid minute. New
diagnostic fields stay blank in old rows. API and CSV use the new columns for
both versions. Keep your earlier CSV for retired fields. The monitor deletes
each v1 segment once its last record leaves the ring. Firmware 0.2 cannot read
v2. Restore the entire backup to roll back.

The monitor commits each completed minute to LittleFS once and reads it back to
verify it. At startup it restores counters from the last valid header and reads
records until the first incomplete or corrupt tail. The next write replaces that
tail. Power loss discards the unfinished minute. A write error increments the
error counter and stops archiving until restart. Polling, OLED, and MQTT
continue. Automatic formatting is disabled.

Before 0.2, history lived only in RAM. Export CSV before restarting. Uptime
alone cannot identify a calendar date. From 0.2 onward, application OTA
preserves LittleFS. **Flashing `littlefs.bin` replaces the archive.** Export CSV
first.

## Measurements

The archive stores 16 telemetry fields.

| Group | Fields |
|---|---|
| Grid | `grid_v`, `grid_hz` |
| Battery | `battery_v`, `charge_a`, `discharge_a`, `soc`, `charge_w_calc`, `discharge_w_calc`, `charging_calc` |
| Load | `load_w`, `load_w_max`, `load_va`, `load_pct` |
| Solar | `pv_w`, `pv_v`, `pv_a_calc` |

State of charge (`soc`) uses the last available reply. `load_w_max` is the
minute peak. Other fields average valid replies. In history, `grid_present_calc`
is 1 for positive mean grid voltage, 0 for zero, and blank without samples. It
cannot tell you how long grid power was present within that minute. Live
readings and MQTT retain their own rules.

## Diagnostics

The monitor samples system metrics once a second. Each completed minute stores
the last sample and minimum free memory. Brief dips and unfinished minutes may
be missing. `boot_id` identifies a session with recorded minutes. Reset reason
describes how that session began. Resets before the first minute ends may leave
no record.

| Field | Meaning |
|---|---|
| `free_heap`, `min_free_heap`, `max_free_block` | Free memory, minute minimum, and largest free block in bytes |
| `heap_fragmentation` | Fragmentation percentage |
| `rssi` | Wi-Fi signal in dBm, blank when disconnected |
| `uart_errors` | Timeouts, CRC and format errors, and Modbus exceptions per minute. 254 means 254 or more. |
| `mqtt_connected` | 1 if connected at sampling time, otherwise 0 |
| `reset_code` | 0 power on, 1 hardware watchdog, 2 exception, 3 software watchdog, 4 software reset, 5 wake, 6 external reset |

## Energy

Battery current equals charge current minus discharge current. Load energy
integrates active load power. Battery energy integrates battery voltage times
each charge and discharge current separately. The trapezoidal rule uses actual
reply intervals and splits at minute boundaries. Gaps over 10 seconds are
skipped. CSV reports Wh per minute and MQTT reports cumulative kWh. Partial
intervals include only observed energy.

## Daily totals and energy flows

The dashboard shows today and yesterday in Kyiv time. Select **7 days** to add
five earlier days. Totals refresh every five minutes. Load, charge, and
discharge totals divide recorded Wh by 1,000. Estimated solar kWh equals the sum
of minute averages of `pv_w` divided by 60,000. Each recorded minute carries
equal weight, even with partial coverage. A dash indicates missing data.

The battery arrow follows the sign of calculated current. The grid line shows
voltage presence. Active input power is unknown. You can hide both panels in
tile settings.

## Clock and time range

The system clock uses UTC. The SNTP client starts on Wi-Fi connection and
reconnection. It uses `pool.ntp.org`, `time.cloudflare.com`, and
`time.google.com`. Offline, the board keeps time with its system timer. On first
opening, the browser supplies time if the ESP lacks it. The sync button restarts
SNTP. After a valid NTP reply, NTP takes precedence until reboot.

Before the first sync, records store uptime and session ID. The session clock
anchors them to UTC. After restart, a dated minute from the same session can
restore that anchor. If the clock moves backward past an existing timestamp,
overlapping minutes export with blank dates. Full CSV includes undated rows in
recording order. Local time uses Europe/Kyiv with seasonal offsets.

Choose charts in **Settings**. This browser remembers your selection. On
**Overview**, select a period. Use arrows to pan and plus or minus to zoom.
Hover or tap to see simultaneous readings across charts. Keyboard arrows move
between points. Drag across at least two minutes to zoom in. At wide ranges,
points show group means and vertical bars show extremes. Zoom in for minute
values. Range CSV exports raw minutes.

Enter custom times in Kyiv time. When an hour repeats in autumn, the dashboard
chooses its first occurrence. Unix timestamps in the API let you select either
occurrence.

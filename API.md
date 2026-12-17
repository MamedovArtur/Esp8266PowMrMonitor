# Local API

**EN** · [RU](docs/ru/api.md) · [UA](docs/uk/api.md) · [Home](README.md)

Read access is open. To save settings, write inverter parameters, change
scenes, or force time sync, use HTTP Basic with an empty username and the
current settings password. With curl, use `--basic --user ''` to prompt for it.
Send POST data as `application/x-www-form-urlencoded` with `X-PowMR: 1`.
Automatic browser time fallback needs no password. Use a trusted network
because HTTP carries credentials without encryption.

| Method | Path | Result |
|---|---|---|
| GET | /api/state | build, fresh, scene, metrics, model, inverter_firmware |
| GET | /api/diagnostics | UART, counters, last frame, RAM, RSSI, uptime, flash, OTA, version, and detected OLED GPIOs |
| GET | /api/inverter | Current settings and last operation result |
| POST | /api/inverter | Request a single setting change. HTTP Basic is mandatory. |
| GET | /api/config | Nonsecret settings only |
| POST | /api/config | Save changes and schedule a restart |
| POST | /api/pair | Save Wi-Fi and password during pairing |
| GET | /api/networks | Asynchronous scan, pending, and up to 16 SSIDs |
| GET | /api/history | Chart CSV with from, to, resolution, and fields |
| POST | /api/time | unix for fallback time sync, sync=1 to retry SNTP |
| GET | /history.csv | Minute row stream with optional Unix UTC from and to |
| POST | /api/scene | Simulator only, id from 0 to 5 |

```sh
curl http://powmr.local/api/state
curl http://powmr.local/history.csv -o history.csv
```

Unavailable values appear as `null` in the API and empty cells in CSV. See
[fields, units, and calculations](PROTOCOL.md). Readings expire after 10 s.
Simulation reports `build=simulation`. Diagnostics report time since the last
reply in milliseconds, uptime in seconds, memory in bytes, RSSI in dBm, and the
last raw frame in hex. Counters cover the current boot. An empty `last_packet`
means no frame has arrived.

## Pairing

During [pairing](FIRST_START.md), the setup network allows dashboard assets,
`GET /api/networks`, `GET /api/config` (only `pairing`, `passwordSet`, and
`secondsLeft`), and `POST /api/pair`. Other API calls return 403.
The home network rejects `POST /api/pair` with 403.

Send `ssid`, `wifiPass` (empty for open Wi-Fi), and `admin` (new settings
password). The first pairing sets the password. Subsequent pairing requires
the current password via Basic and accepts an empty `admin` to keep it.
A successful save restarts the board with DHCP. MQTT settings, polling, and
history stay intact.

## Configuration

`POST /api/config` changes only submitted fields. Other sections retain their
settings. A second save while a restart is pending returns 409.

- Wi-Fi uses `ssid`, `wifiPass`, and `hostname`. Leave `ip` empty for DHCP.
  Static addressing requires IPv4 values for `ip`, `gateway`, `mask`, and `dns`.
- MQTT uses `broker`, `mqttPort` (1–65535), `user`, `mqttPass`, and `prefix`. An
  empty `broker` disables MQTT.
- Blank password fields preserve saved passwords. Clear them with
  `clearWifiPass=1` or `clearMqttPass=1`.
- Set `admin` to change the settings and ArduinoOTA password after restart.
  Use 8–32 UTF-8 bytes, excluding `00000000`. Omit it to keep the password.
  The server rejects `adminName` and `webAuth` with 400.
- `baud` accepts 1200, 2400, 4800, 9600, or 19200. `slave` accepts 1–247. Use
  `poll=0` for passive listening or `poll=1` for the supported read request in
  the main build.

The server returns 400 for invalid settings, 401 for missing authentication, 403
for a missing required header, 404 for an unknown route, and 500 for a save
failure.

For GET and POST on `/api/config`, `simulationMode` accepts 0 (None, live
inverter), 1 (Day), 2 (Grid), or 3 (Blackout). Saving restarts the board. Legacy
`simulationEnabled` accepts 0 to disable simulation and 1 to keep the active
scenario or select Day. If both fields appear, `simulationMode` wins. Old
unchecked and checked settings map to None and Day respectively.

`displayMode` accepts 0 (home only), 1 (auto-scroll every 10 s), or 2 (D0
button) on the same endpoint. Older configurations default to 1 on upgrade.
Changes apply after saving and restarting.

## Inverter profile

`GET /api/config` returns `profiles` and the selected index `profile`.
POST the index to the same route. Index 0 selects automatic detection, 1
selects generic WiFi-VM, and 2 selects POW-HVM4.2K-24V-E. In `/api/state`,
`model` reports the active name and `identified` marks an exact automatic
match. Custom MQTT model labels override the discovered name in Home Assistant.

Skip empty `profiles` entries without changing indices. ID 10 is retired.
ID 13 selects POW-HVM6.2K-48V-E. `writeProfiles` lists profiles enabled by
default. For a profile in `espHomeProfiles`, POST `profile` and
`allowUnverified=1` together. Use 0 to revoke. Changing profiles clears
the previous permission. `swapPower=1` exchanges 4512 and 4513 for new samples.

In 0.6.2, `experimentalFrom` marks the first experimental ID. IDs 14–28
use the shared WiFi-VM decoder and require per-model write consent.

Check `writable` in `GET /api/inverter`. Writes require polling, fresh data,
a manual profile, and the settings password. Read-only profiles return 403.
A fifth element in a `settings` row adds a single value below the range.
`solarFirstCode` gives the code for solar priority in program 16.
Check the LCD because register codes [vary by revision][modes].

Both profiles follow the [K-E manual]. Program 02 offers 10–120 A. Program 11
offers 2 A or 10–100 A. Both ranges use 10 A steps. The total limit also caps
grid charging. See the [1.5H/2.4H], [2H/3.2H], [M series] and [8.2M/10.2M]
manuals. For 3.6M and 6.2M the grid ceiling stays at 60 A from [ESPHome]
because the higher grid choices are unclear. The [4.2M report] and
[10.2M register map] give additional model-specific evidence.

[modes]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter/pull/81/files
[K-E manual]: https://manuals.plus/m/dcf4c3a44c280052e5c80d007a19e9aaa46e47bebecb6c4b2d9b09ea3cc67acb_optim.pdf#page=20
[1.5H/2.4H]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter/blob/main/docs/POW-HVM2.4H-24V.pdf
[2H/3.2H]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter/blob/main/docs/POW-HVM3.2H-24V.pdf
[M series]: https://www.scribd.com/document/708522259/Pow-Hvm4-2m-Pow-Hvm3-6m-User-Manual
[8.2M/10.2M]: https://manuals.plus/m/58afc30d4cfcf8372a69f7e90e4ba686e79df3cc727ab31dfa82a7d0cec05d00
[ESPHome]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter/blob/main/src/modules/inverter.yaml#L734-L766
[4.2M report]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter/issues/26
[10.2M register map]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter/pull/69/files

## MQTT

The monitor connects to the configured local broker over TCP. The default prefix
contains the chip ID. Simulation appends `/simulation`.

| Topic | Payload |
|---|---|
| PREFIX/state | JSON with fresh available fields only, no retain |
| PREFIX/availability | online/offline, retained, Last Will offline |
| PREFIX/link | Inverter link, online/offline, retained |
| DISCOVERY/device/ID/config | Single retained Home Assistant device announcement |

Since 0.4.0, the monitor uses MQTT Device Discovery. `discoveryPrefix` sets
`DISCOVERY` (default `homeassistant`). `ID` combines `powmr-` with the
hexadecimal chip ID. Simulation adds `-sim`. The monitor announces the active
profile upon connection, IP change, or receipt of `online` on
`DISCOVERY/status`. When the prefix changes, it removes both announcements under
the old prefix and waits for broker acknowledgment. The device card shows
firmware version and local dashboard address.

The live profile announces 28 entities and the simulator 32. JSON keys and
`unique_id` stay stable across display name changes. Replace numeric
`charging_calc` references with the `Battery charging` binary sensor of class
`battery_charging`. Positive charging current gives `on`. `Grid presence` uses
class `power`. For 0.3.x upgrades,
[migrate discovery messages](BUILD.md#mqtt-discovery-migration).

`PREFIX/availability` reports ESP status with a retained Last Will.
`PREFIX/link` tracks inverter data freshness. RSSI, uptime, and link status
publish independently of telemetry. `load_energy`, `charge_energy`, and
`discharge_energy` use kWh, `energy`, and `total_increasing`. In the Energy
Dashboard, assign charge and discharge energy to the battery and load energy to
an individual device.

### Estimated grid import

Since 0.3.2, `PREFIX/state` includes two estimates. Discovery labels them
“estimated” on the same PowMR device.

| Field | Unit | Device class | State class |
|---|---|---|---|
| `grid_w_calc` | W | power | measurement |
| `grid_energy_calc` | kWh | energy | total_increasing |

With grid power available, the estimate is
`max(0, load_w + charge_w_calc − discharge_w_calc − pv_w)`. It excludes
conversion losses and inverter consumption. Confirmed grid absence gives zero
power. The power field is omitted for unknown grid status, stale data, or
missing inputs.

Starting with the first valid intervals after installation, the counter
integrates consecutive power samples up to 10 seconds apart using the
trapezoidal rule, even offline from the broker. Only committed totals publish.
They survive inverter disconnection. In the Energy Dashboard, select
`Grid import energy (estimated)` if an estimate suits your needs.

When the total changes, the monitor saves it once a minute, alternating between
CRC-checked `/grid0.bin` and `/grid1.bin`. Preserve these files with the archive
when updating the dashboard. Simulation uses `/sim-grid0.bin` and
`/sim-grid1.bin`. A reset loses only the increment since the last successful
write. Minute history and CSV exclude both estimated fields.

## Query history

`from` and `to` are inclusive UTC seconds. `fields` lists comma-separated
columns. `resolution` limits the group count to 1–1024 (default 240).

`/api/history?from=1800000000&to=1800003600&resolution=120&fields=load_w,soc`

Unix time and minute count come first. Each field then has a mean, minimum,
maximum, and valid minute count. Single points use the minute timestamp and
groups use the bucket start. Missing values stay blank. The main loop serves two
concurrent streams in chunks. A busy server returns 503.

With `continuous=1`, gaps over 61 seconds or changes in available readings from
`fields` split groups. `unix_timestamp` and the final `last_timestamp` identify
the first and last records. Splits can exceed `resolution`. Daily totals and CSV
export are unaffected. Diagnostics report the ESP8266 reset reason in
`reset_reason`.

Use this query for daily totals.

`/api/history?daily=1&fields=load_wh,charge_wh,discharge_wh,pv_w&from=1800000000&to=1800086400`

Daily mode groups minutes by the Europe/Kyiv calendar regardless of
`resolution`. Each group returns the first timestamp minus one second, record
count, and `<name>_sum`, `_low`, `_high`, and `_count` fields. Records mark
interval ends, so midnight belongs to the previous day. For a full day, set
`from` to midnight plus one second and `to` to the next midnight. Days without
records are omitted.

Since 0.3.0, CSV and chart columns follow [format v2](HISTORY.md). Column names
and order changed, so import by header. `/api/diagnostics` includes
`history_format`, `min_heap_since_boot`, `heap_fragmentation`, and
`max_free_block`. Use `fields=min_free_heap` to chart minimum free memory per
minute.

Since 0.3.1, `max_loop_us` in `/api/diagnostics` reports the longest loop since
boot. `slowest_stage` and `max_stage_us` identify the longest measured stage and
duration in microseconds. `yield` includes system wait time. Stage and loop
maxima may come from different iterations.

After a watchdog reset or exception, `last_fault_stage` shows the last valid RTC
marker before reset. Normal boots and missing markers return `null`. The marker
locates the interruption but cannot establish its cause.

Since 0.3.3, `min_free_stack` in `GET /api/diagnostics` reports the minimum
unused main loop stack in bytes since boot. Measurement restarts on reboot.

`/history.csv` exports all raw minutes or a selected range. See
[history](HISTORY.md) for measurement formats, calendar time, and recovery.
`GET /api/state` and `/api/diagnostics` return `unix`, `last_sync`, and
`time_source`. Zero in a state time field indicates no synchronization.

## Inverter settings

Each item in the `settings` array from `GET /api/inverter` contains the current
value (`null` if unavailable), minimum, maximum, and write step. The index
matches the table.

| Index | Setting | Write register |
|---|---|---|
| 0 | Audible alarm | 5002 |
| 1 | Alarm on loss of primary source | 5007 |
| 2 | Overload bypass | 5009 |
| 3 | Battery charging source | 5017 |
| 4 | Load power source | 5018 |
| 5 | Total charging current limit | 5022 |
| 6 | Grid charging current limit | 5024 |

POST accepts index `setting`, current value `expected`, and new value `value`.
HTTP 202 means queued. Check `status` via GET. `confirmed` means the readback
matched, `changed` means the value changed before writing, and `unconfirmed`
means confirmation is missing. `setting` and `target` refer to the latest
operation.

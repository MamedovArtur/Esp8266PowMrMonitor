# Testing

**EN** · [RU](docs/ru/testing.md) · [UA](docs/uk/testing.md) · [Home](README.md)

## Without an ESP8266

Run from the repository root.

```sh
g++ -std=c++17 -Wall -Wextra tests/test.cpp -o /tmp/powmr-test
/tmp/powmr-test
g++ -std=c++17 -Wall -Wextra -Itests/fakes tests/uart.cpp -o /tmp/powmr-uart
/tmp/powmr-uart
g++ -std=c++17 -Wall -Wextra tests/display_pages.cpp -o /tmp/powmr-display
/tmp/powmr-display
g++ -std=c++17 -Wall -Wextra -Itests/pairing tests/pairing.cpp -o /tmp/powmr-pair
/tmp/powmr-pair
node --check data/app.js
node --check data/history.js
python3 tools/preview.py
```

The first test checks the [captured exchange](PROTOCOL.md), scaling, byte order,
truncated and corrupt frames, wrong slave IDs, exceptions, six scenarios, and
minute integration. The UART test uses controlled time and a byte buffer to
check timeout, retry, CRC, stale data, recovery, and silent TX in passive mode.
The display test checks page switching.

Open the [local simulator](http://127.0.0.1:8787). The Linux preview uses the
firmware generator. The selected scenario lasts until the process exits. Reading
state adds history at most once a minute. Check networking, MQTT, EEPROM, OTA,
and OLED on the board.

Use `demo-only` to save settings in the preview. Restart the simulator with
`python3 tools/preview.py --pair` to test pairing. Use dummy credentials only.

## Test the installer without a board

After the [build](BUILD.md), run the tests from the project root.

- Linux and macOS — `.venv/bin/python -m unittest discover -s tests`
- Windows — `.\.venv\Scripts\python.exe -m unittest discover -s tests`

Tests simulate esptool to check offsets, cancellation, checksums, and backup and
write order. To validate real images, specify a port and add `--dry-run` to the
[first installation](BUILD.md#first-installation) command. The port stays
closed.

## Bench tests

| Action | Expected result |
|---|---|
| Save **None** | Live profile, N/A if no data |
| Save **Day** | Solar power and positive battery current |
| Save **Grid** | PV at 0 W, grid supplies load and charges battery |
| Save **Blackout** | Grid at 0 V, negative battery current |
| Switch languages and themes at 375 px width | All tabs, charts, and CSV work |
| Save **Day** in **Test scenarios** | OLED shows SIM |
| Save **Home screen only** and wait 15 s | Home page remains visible |
| Save **Auto-scroll** | Page changes every 10 s |
| Save **Button navigation** with D0 connected | Each short press advances on release. The seventh returns home. |
| In each mode, wait 60 s and press D0 | The display sleeps. One press restores the page. A second advances in manual mode. Auto-scroll resumes after 10 s. |
| Disable home Wi-Fi for 40 s | PowMR-Setup stays off. The board reconnects when Wi-Fi returns. |
| Hold D0 for 5 s | Pairing opens for 5 min. Another 5 s hold closes it early. |
| Save settings with a wrong password | HTTP 401. Settings stay unchanged. |
| Restart the ESP | Settings and completed minutes persist, uptime resets |
| Stop and restart the broker | Local functions continue, publication and discovery resume |
| Send a corrupt reply from a UART emulator | Bad CRC increments `crc`. Invalid structure with good CRC increments `invalid`. |
| Disconnect RX during polling | `timeouts` rises, data expires in 10 s, a valid reply restores it |
| Update the application via OTA | Password and network persist, dashboard returns after restart |

Use only the **3.3 V TTL side** or a separate converter pair for UART emulation.
Replay the fixture bytes after `05 03 11 95 00 2d 91 43`. Corrupt the last byte
and expect rejection. Never inject errors or simulate faults on a real inverter.

## LittleFS ring buffers

After building LittleFS, test an in-memory copy of the image. The tests fill
both rings and check remount recovery, incomplete final records, counters, and
gaps.

```sh
lfs_root="${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages/framework-arduinoespressif8266/libraries/LittleFS/lib/littlefs"
cc -O2 -I"$lfs_root" -c "$lfs_root/lfs.c" -o /tmp/powmr-lfs.o
cc -O2 -I"$lfs_root" -c "$lfs_root/lfs_util.c" -o /tmp/powmr-lfs-util.o
c++ -std=c++17 -O2 -Itests/lfs -I"$lfs_root" tests/history_storage.cpp /tmp/powmr-lfs.o /tmp/powmr-lfs-util.o -o /tmp/powmr-storage
/tmp/powmr-storage artifacts/littlefs.bin
c++ -std=c++17 -O2 -Itests/lfs -I"$lfs_root" tests/history_stream.cpp /tmp/powmr-lfs.o /tmp/powmr-lfs-util.o -o /tmp/powmr-stream
/tmp/powmr-stream artifacts/littlefs.bin
c++ -std=c++17 -O2 -Itests/lfs -I"$lfs_root" tests/history_migration.cpp /tmp/powmr-lfs.o /tmp/powmr-lfs-util.o -o /tmp/powmr-migration
/tmp/powmr-migration artifacts/littlefs.bin
c++ -std=c++17 -O2 -Itests/lfs -I"$lfs_root" tests/grid_import.cpp /tmp/powmr-lfs.o /tmp/powmr-lfs-util.o -o /tmp/powmr-grid
/tmp/powmr-grid artifacts/littlefs.bin
```

The stream test checks the order of 10,080 CSV rows with partial socket writes,
daily totals across daylight saving time, and blank measurements. It uses a
simulated TCP client. Check Wi-Fi stability and response times on hardware.

The migration test fills a v1 ring, writes the first v2 minute, remounts the
file system, and writes a week of data. It checks diagnostics, cumulative
counters, reading old records, and space reclamation after eviction.

## MQTT Discovery

After building `monitor`, run this test with the project’s ArduinoJson library.

```sh
g++ -std=c++17 -O2 -I.pio/libdeps/monitor/ArduinoJson/src tests/mqtt_discovery.cpp -o /tmp/powmr-mqtt
/tmp/powmr-mqtt > /tmp/powmr-discovery.jsonl
```

The test generates live and simulated discovery messages and checks packet
sizes, names, IDs, and sensor classes. After installation, verify Home Assistant
references to load and counters and check that charging appears under
`binary_sensor`.

## MQTT connection stability

1. Run `monitor` with Wi-Fi and a configured broker. Wait for
   `mqtt_connected=true` in `GET /api/diagnostics`.
2. Request diagnostics every 5 s for 90 s. Open the overview and load the last
   hour’s chart twice.
3. Verify that `uptime_s` rises, `min_free_stack` stays positive, and
   `history_errors` stays stable. With synchronized time, `history_newest`
   should advance by at least one minute.

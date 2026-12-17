# Build and flash the ESP8266

**EN** · [RU](docs/ru/build.md) · [UA](docs/uk/build.md) · [Home](README.md)

Install Git and Python 3.10 or later with `venv` and `pip`. The first build
needs internet access. You can build without a board. Flashing requires a board
with 4 MiB of flash. Run the scripts locally.

## Get the source

```sh
git clone https://github.com/MamedovArtur/Esp8266PowMrMonitor.git PowMr8266Monitor
cd PowMr8266Monitor
```

If you downloaded a ZIP archive, extract it. Run all commands from the directory
containing [platformio.ini](platformio.ini).

## Linux and macOS

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
./scripts/build
./scripts/flash --list
```

If the ZIP extraction lost executable permissions, run
`chmod +x scripts/build scripts/flash`. On Linux, if `venv` creation fails,
install the virtual environment package for your Python version. For port access
errors, check
[PlatformIO udev rules](https://docs.platformio.org/en/latest/core/installation/udev-rules.html)
and the group that owns the port. On macOS, select a `/dev/cu.*` port.

## Windows

Use PowerShell or Command Prompt. If `py` is unavailable, replace `py -3` with
`python`. You can leave the environment inactive.

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\scripts\build.cmd
.\scripts\flash.cmd --list
```

If the port is missing, check the USB cable and look for the USB-to-serial
adapter in Device Manager. CH340 boards may need the
[WCH driver](https://www.wch-ic.com/downloads/CH341SER_EXE.html).

## Build output

The [build script](scripts/build.py) runs PlatformIO for three profiles and
builds LittleFS from the [dashboard assets](data/). It copies the images to
`artifacts/` and writes checksums to `artifacts/SHA256SUMS`. Rebuild after
changing source files or switching versions.

| File | Purpose |
|---|---|
| `monitor.bin` | Main profile. UART transmission is off by default. |
| `diagnostic.bin` | Board tests and passive listening with polling disabled. |
| `simulation.bin` | Legacy name for the diagnostic build. Select a scenario in the dashboard. |
| `littlefs.bin` | Shared dashboard image with no measurement history. |

The `nodemcuv2` profile uses the `eagle.flash.4m1m.ld` layout. The application
starts at `0x0`. LittleFS occupies 1,024,000 bytes at `0x300000`. Settings
reside separately at `0x3FB000`.

## First installation

Disconnect the inverter and external power. Leave only USB connected. Close
other programs using the port. Compare `--list` output before and after
connecting the board. **Substitute your board’s port** in the commands below.

| OS | Install the application and dashboard |
|---|---|
| Linux | `./scripts/flash --port /dev/ttyUSB0 --install` |
| macOS | `./scripts/flash --port /dev/cu.usbserial-110 --install` |
| Windows | `.\scripts\flash.cmd --port COM4 --install` |

The default profile is `monitor`. Add `--profile diagnostic` for passive
testing. Add `--dry-run` to check images and addresses without opening the port.

**`--install` replaces LittleFS and erases history and counters.** Type
`INSTALL` when prompted. The script checks image checksums, chip type, and flash
capacity, then reads and verifies a full backup in `backups/`. A `.partial` file
indicates an unfinished backup. Store backups privately. They may contain
passwords.

Wait for `Flash verified. Board restarted.` and continue to
[first boot](FIRST_START.md). If USB is unstable, retry with `--baud 115200`. If
the board stays in the bootloader, press Reset after the script exits. If
writing stopped midway, repeat the flash operation first.

## Upgrade to 0.6.2

Update **both the application and the dashboard** when upgrading from 0.6.1
or earlier. Older dashboards lack the experimental profile warning. Export CSV and keep
a full flash backup. If you need the archive on the device, replace only
the five dashboard files from `.pio/build/monitor/web/` in a copy of the
existing LittleFS image. Preserve history segments and counter files and
verify the image before writing. The installer does not merge these files.
Using `--install` replaces the filesystem and clears history and counters.

Existing network settings and a valid password carry over. If the password
is missing or still `00000000`, [pair with D0](FIRST_START.md) before saving settings
or using ArduinoOTA.

## Update the application

With the same layout and a compatible dashboard, omit `--install`. Use
`--backup` to save a full copy before writing the application.

| OS | Update with a backup |
|---|---|
| Linux | `./scripts/flash --port /dev/ttyUSB0 --backup` |
| macOS | `./scripts/flash --port /dev/cu.usbserial-110 --backup` |
| Windows | `.\scripts\flash.cmd --port COM4 --backup` |

If the dashboard files changed, update them separately. Save
[history](HISTORY.md) and a full flash backup before replacing LittleFS. The
script does not migrate archive files into the new image.

Read the boot log with
`.venv/bin/python -m platformio device monitor -p /dev/ttyUSB0 -b 115200`. On
Windows, use `.\.venv\Scripts\python.exe` and your COM port.

## Update over Wi-Fi

After configuring Wi-Fi, check `ota_free` in diagnostics. Over-the-air updates
write only the application. Use the board’s IP or `powmr.local`.

```sh
.venv/bin/python tools/ota.py powmr.local artifacts/monitor.bin
```

On Windows, use `.\.venv\Scripts\python.exe`. Enter the settings password
when prompted.
[ArduinoOTA](https://arduino-esp8266.readthedocs.io/en/stable/ota_updates/readme.html)
uses UDP port 8266 on the device and connects back to TCP port 18266 on your
computer. If the update fails, use USB.

## MQTT Discovery migration

Upgrading from 0.3.x to 0.4.0 or later? Migrate the existing discovery messages before
the new firmware connects to the broker. Skip this for a new installation.
Follow the
[Home Assistant procedure](https://www.home-assistant.io/integrations/mqtt/#migration-from-single-component-to-device-discovery).

1. Save the board’s discovery messages and record the `entity_id` values. Check
   dependencies on the numeric `charging_calc` sensor. Stop the old firmware.
   Leave Home Assistant and the broker running.
2. Send `{"migrate_discovery":true}` to each old `config` topic for the entities
   you are moving. Skip the old `sensor` for `charging_calc` because its domain
   changes.
3. Start the new firmware. Check `DISCOVERY/device/ID/config`, the existing
   identifiers, and the new charging binary sensor. Update references to the old
   sensor and replace `1` and `0` comparisons with `on` and `off`.
4. After verification, publish an empty retained payload to each old entity
   topic, including the old charging sensor. Repeat for the simulator ID if
   applicable.

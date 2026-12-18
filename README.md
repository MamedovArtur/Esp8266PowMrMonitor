# PowMr8266Monitor

**EN** · [RU](docs/ru/README.md) · [UA](docs/uk/README.md)

Monitor PowMR inverters that use the **WiFi-VM protocol over RS232** with an
ESP8266. View grid, solar, battery, and load readings on the OLED or in your
browser. The dashboard, charts, and history work without a cloud service.
**Home Assistant** automatically discovers the inverter and its sensors via MQTT Discovery.

[Quick start](#quick-start) · [Wiring diagram](#wiring-diagram) ·
[Inverter compatibility](#inverter-compatibility) · [Changelog](CHANGELOG.md)

![PowMR dashboard with live readings, power flow, daily energy totals, and battery history](docs/images/dashboard.png)

## Quick start

### Parts

- HW-364B (Micro-USB) with an ESP8266, 4 MiB flash, 128×64 SSD1306 OLED
  and CH340G. The HW-364A (USB-C) remains untested.
- **SP3232EEN** or **MAX3232** RS232 to UART module powered at 3.3 V.
- Normally open momentary button, hookup wire, a cable for the WiFi-VM
  port and a USB data cable.
- MP1584 and a multimeter if using the inverter’s 12 V output. For USB
  power, omit the MP1584 and all 12 V connections.

### Wiring diagram

**Verify the WiFi-VM (RS232) port and pinout for your revision.** The diagram
shows the author’s inverter. Avoid Ethernet and RS485 ports. Disconnect power
before soldering. Never connect RS232 directly to GPIO.

**Leave 12 V and the MP1584 output disconnected until the bench test is complete.**

![ESP8266 wiring with SP3232EEN, MP1584, D0 button and the RJ45 pinout of the author’s inverter](docs/images/wiring.png)

The photo labeled MAX3232 shows the author’s SP3232EEN module. Connect the
pins in each row. Use **D1 and D2** for data. The board’s TX and RX pins
serve the USB adapter. The `3V` label means 3.3 V.

| HW-364B / HW-364A | MAX3232 / SP3232 | MP1584 | Inverter |
|---|---|---|---|
| `3V3` | `VCC` | — | — |
| `5V` / `VIN` | — | `OUT+` (5 V) | — |
| — | — | `IN+` | `12V OUT` |
| `GND` | `GND` | `GND` (`IN−`, `OUT−`) | `GND` |
| `D1 / GPIO5` (TX) | `T1IN / DIN1 / TTL-RX` | — | — |
| `D2 / GPIO4` (RX) | `R1OUT / ROUT1 / TTL-TX` | — | — |
| — | `T1OUT / DOUT1 / RS232-TX` | — | `RX` (RS232) |
| — | `R1IN / RIN1 / RS232-RX` | — | `TX` (RS232) |

Wire the button between **D0 (GPIO16) and 3V3**. No external resistor is
needed. Leave the inverter cable disconnected for now.

### First installation

Connect only the computer’s USB cable. Install Git and Python 3.10+ with
`venv` and `pip`. The first build needs internet access. Clone the project
and run the block for your OS in the same terminal.

```sh
git clone https://github.com/MamedovArtur/Esp8266PowMrMonitor.git PowMr8266Monitor
cd PowMr8266Monitor
```

**Linux / macOS**

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
./scripts/build
./scripts/flash --list
```

**Windows (PowerShell)**

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\scripts\build.cmd
.\scripts\flash.cmd --list
```

Identify the CH340 port in the list. Close any serial monitor and substitute
your port in one command below. **On an existing installation, `--install`
replaces LittleFS and erases history and counters.** To preserve data, see
the [upgrade guide](BUILD.md).

| OS | First installation |
|---|---|
| Linux | `./scripts/flash --port /dev/ttyUSB0 --install` |
| macOS | `./scripts/flash --port /dev/cu.usbserial-110 --install` |
| Windows | `.\scripts\flash.cmd --port COM4 --install` |

Type `INSTALL` when prompted. The installer backs up flash to `backups/`
and writes the application (`monitor.bin`) and dashboard (`littlefs.bin`).
Wait for `Flash verified. Board restarted.`

### Wi-Fi and bench test

1. Hold D0 for five seconds. Join **PowMR-Setup** and open
   [192.168.4.1](http://192.168.4.1/). Pair in a trusted environment.
   HTTP sends passwords in plain text.
2. Enter your 2.4 GHz Wi-Fi network and password. Set a separate settings
   password (8–32 UTF-8 bytes, excluding `00000000`), repeat it and save.
3. Rejoin your home network. Open [powmr.local](http://powmr.local/) or the
   IP address on the OLED NETWORK page. Viewing is open. Saving requires
   the settings password. Expect `N/A` with the inverter disconnected.
4. Select **Settings → Test scenarios → Day** and save. After restart, check
   for readings and `SIM` on the OLED. Select **None** and save again.
   Simulation disables inverter communication.

### Connect the inverter

1. Unplug USB. If using the MP1584, verify the 12 V supply polarity and current
   rating. With the board disconnected, adjust and measure **5 V** at the
   converter output. Cut power before wiring `OUT+` to the board’s 5 V input
   (`VIN`) and `OUT−` to `GND`. Never apply 5 V to `3V3`.
2. Connect RS232 and turn on one power source. Keep USB disconnected when
   powering the board through the MP1584.
3. Under **Settings → Device → RS232 profile**, select **Poll WiFi-VM profile**
   and save. Defaults are 2400 baud, 8N1 and Modbus address 5. Leave model
   detection on Auto for read-only operation.
4. Check that **Successful requests** increases in Diagnostics. Compare voltages
   and load with the inverter display. For missing replies, check that `SIM`
   is off, then check common ground, TX/RX direction and Modbus settings.

## Inverter compatibility

| Model | Telemetry | Writes | Total, A | Grid, A |
|---|---|---|---:|---:|
| POW-HVM4.2K-24V-E | Compatible | Enabled | 10–120 | 2, 10–100 |
| POW-HVM6.2K-48V-E | Compatible | Enabled | 10–120 | 2, 10–100 |
| POW-HVM1.5H-12V | Compatible | Opt-in | 10–80 | 2, 10–60 |
| POW-HVM2.0H-12V | Compatible | Opt-in | 10–80 | 2, 10–60 |
| POW-HVM2.4H-24V | Compatible | Enabled | 10–80 | 2, 10–60 |
| POW-HVM3.2H-24V | Compatible | Opt-in | 10–80 | 2, 10–60 |
| POW-HVM3.6M-24V | Compatible | Opt-in | 10–120 | 2, 10–60 |
| POW-HVM4.2M-24V | Compatible | Opt-in | 10–140 | 2, 10–100 |
| POW-HVM6.2M-48V | Compatible | Opt-in | 10–120 | 2, 10–60 |
| POW-HVM8.2M | Compatible | Opt-in | 10–160 | 2, 10–140 |
| POW-HVM10.2M | Compatible | Enabled | 10–160 | 2, 10–140 |
| POW-LVM3.6M-24V | Presumed compatible | Opt-in | 10–80 | 10–60 |
| POW-LVM6.2M-48V | Presumed compatible | Opt-in | 10–80 | 10–60 |

“Compatible” refers to WiFi-VM telemetry. Only the HVM4.2K-24V-E was
tested with this monitor. The owner reports the same behavior on the
6.2K-48V-E. Other entries use [ESPHome PowMR] and [powmr_comm]. The
[LVM3.6M project] reads shorter blocks. Both LVM models still need tests
with our 45-register request. Verify the [connector](HARDWARE.md) first.

In **Settings → Inverter profile**, select the exact model and enable polling.
Auto and generic WiFi-VM are read-only. For opt-in models, check **Allow
writes on an unverified model** and save with your password. Changing models
clears consent. Verify the modes and current limits on the inverter first.
Use **Swap apparent and active power** if W and VA are reversed.

The table lists software choices for programs 02 and 11 in 10 A steps.
2 A is a separate choice. Check battery and BMS limits before writing.
See [range sources](API.md#inverter-profile).

### Other models listed by Wi-Fi module vendors

These 13 profiles and both LVM profiles are experimental. Verify RS232
and WiFi-VM on your revision before polling. They share the ESPHome fallback
ranges of 10–80 A total and 10–60 A from the grid in 10 A steps. Writes
are off by default. Check the register map and actual limits before opting in.
This board does not support RS485.

| Models | Telemetry | Evidence |
|---|---|---|
| POW-HVM2H-12V-N, POW-HVM3.2H-24V-N | Presumed compatible | Listed for [WiFi-VM][vm-n]. An [owner][vm-review] reports connection failures on both models. |
| POW-HVM4.2M-24V-N, POW-HVM6.2M-48V-N | Presumed compatible | Listed for [WiFi-VM][vm-n]. Check the [pinout][vm-pins] on the 6.2M-N. |
| VM-3KW, VM-5KW | Presumed compatible | Only versions that support a Wi-Fi module. Listed for both [RS232][vm-232] and [RS485][vm-485] adapters. |
| VM PLUS-3.5KW-WIFI, VM PLUS-5.5KW-WIFI | Presumed compatible | Listed for both [RS232][vm-232] and [RS485][vm-485] adapters. |
| SM-3.2KW-24V, SM-3.2KW-48V, SM-5.2KW-48V | Presumed compatible | Listed for both [RS232][vm-232] and [RS485][vm-485] adapters. |
| MPS-VI1-3500W-24V, MPS-VI1-5500W-48V | Presumed compatible | Listed for both [RS232][vm-232] and [RS485][vm-485] adapters. |

[vm-n]: https://manuals.plus/ae/1005009331761462
[vm-review]: https://powmr.com/de/products/powmr-wifi-module-eco-max
[vm-pins]: https://github.com/leodesigner/powmr_comm/issues/17
[vm-232]: https://www.manomano.de/p/drahtloses-wlan-modul-rs232-kommunikationsschnittstelle-integrierter-solarwechselrichter-fernuberwachungsmodul-per-mobil-app-230383369
[vm-485]: https://manuals.plus/asin/B0BCQ6M4W3
[LVM3.6M project]: https://github.com/stdevPavelmc/esp32-powmr-dongle/blob/main/src/modbus.cpp
[powmr_comm]: https://github.com/leodesigner/powmr_comm#compatibility
[ESPHome PowMR]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter#compatibility

## Features

- Web dashboard in English, Russian, and Ukrainian with light and dark themes.
- Up to seven days of one-minute records in LittleFS, charts, and CSV export.
- OLED with automatic or manual page switching and a screen timeout.
- Passive UART diagnostics and WiFi-VM polling over Modbus RTU.
- MQTT Device Discovery for Home Assistant with a separate simulator profile.
- Application updates over USB and ArduinoOTA.

**Upgrading to 0.6.2 from an earlier version?** Update both the application and
the dashboard. Export the history first. The installer’s `--install` option
backs up the flash, then replaces LittleFS and erases history and counters.
An application-only update leaves the old dashboard in place.

## Documentation

| Task | Guide |
|---|---|
| Choose an image, build it, and flash the board | [Build and update](BUILD.md) |
| Join the setup network and check readings | [First boot](FIRST_START.md) |
| Check RS232, the OLED, and the button | [Hardware](HARDWARE.md) |
| Connect Home Assistant or read data over HTTP | [API and MQTT](API.md) |
| Understand calculations, storage, and export | [History](HISTORY.md) |
| Check registers and frame formats | [Protocol](PROTOCOL.md) |
| Run tests and the browser simulator | [Testing](TESTING.md) |
| Check compatibility and attribution | [Sources](RESEARCH.md) and [dependency licenses](licenses/) |

Find the firmware in [src](src/) and the dashboard assets in [data](data/).
Configure the network and broker on the device. Keep flash dumps, passwords, and
history exports out of the repository.

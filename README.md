# PowMr8266Monitor

**EN** · [RU](docs/ru/README.md) · [UA](docs/uk/README.md)

Monitor PowMR inverters that use the **WiFi-VM protocol over RS232** with an
ESP8266. View grid, solar, battery, and load readings on the OLED or in your
browser. The dashboard, charts, and history work without a cloud service.

[First boot](FIRST_START.md) · [Build and flash](BUILD.md) ·
[Wiring diagram](HARDWARE.md#wiring) · [Changelog](CHANGELOG.md)

Hold the [D0 button](HARDWARE.md#oled-button) for five seconds to start Wi-Fi pairing.
Viewing is open on the local network. Each save requires the settings password.

[Inverter compatibility](#inverter-compatibility)

![PowMR dashboard with live readings, power flow, daily energy totals, and battery history](docs/images/dashboard.png)

## Get started

1. Use an ESP8266 board with 4 MiB of flash and a USB data cable. The target
   board is an HW-364B (Micro-USB) with a 128×64 SSD1306 OLED and a CH340G USB-to-serial
   adapter.
   [HW-364A (USB-C)](HARDWARE.md) is a possible alternative, pending testing.
2. [Build and flash the images](BUILD.md) on Linux, macOS, or Windows. Connect
   only USB for the first test.
3. [Set up Wi-Fi and run a simulation](FIRST_START.md). You can check the
   readings with the inverter disconnected.
4. Before connecting the inverter, check the [module connections](HARDWARE.md)
   and [protocol compatibility](PROTOCOL.md).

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

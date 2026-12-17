# PowMr8266Monitor

**EN** · [RU](docs/ru/README.md) · [UA](docs/uk/README.md)

Monitor PowMR inverters that use the **WiFi-VM protocol over RS232** with an
ESP8266. View grid, solar, battery, and load readings on the OLED or in your
browser. The dashboard, charts, and history work without a cloud service.

[First boot](FIRST_START.md) · [Build and flash](BUILD.md) ·
[Wiring](HARDWARE.md) · [Changelog](CHANGELOG.md)

Hold the [D0 button](HARDWARE.md#oled-button) for five seconds to start Wi-Fi pairing.
Viewing is open on the local network. Each save requires the settings password.

[Inverter compatibility](#inverter-compatibility)

![PowMR dashboard with live readings, power flow, daily energy totals, and battery history](docs/images/dashboard.png)

## Get started

1. Use an ESP8266 board with 4 MiB of flash and a USB data cable. The target
   board is an HW-364B with a 128×64 SSD1306 OLED and a CH340G USB-to-serial
   adapter.
2. [Build and flash the images](BUILD.md) on Linux, macOS, or Windows. Connect
   only USB for the first test.
3. [Set up Wi-Fi and run a simulation](FIRST_START.md). You can check the
   readings with the inverter disconnected.
4. Before connecting the inverter, check the [module connections](HARDWARE.md)
   and [protocol compatibility](PROTOCOL.md).

## Inverter compatibility

| Model | Telemetry |
|---|---|
| POW-HVM4.2K-24V-E | Tested with this monitor |
| POW-HVM1.5H-12V | Protocol tested by other projects |
| POW-HVM2.0H-12V | Protocol tested by other projects |
| POW-HVM2.4H-24V | Protocol tested by other projects |
| POW-HVM3.2H-24V | Protocol tested by other projects |
| POW-HVM10.2M | Protocol tested by other projects |
| POW-HVM3.6M-24V | Potentially compatible |
| POW-HVM4.2M-24V | Potentially compatible |
| POW-HVM5.5K-48V | Potentially compatible |
| POW-HVM6.2M-48V | Potentially compatible |
| POW-HVM8.2M | Potentially compatible |

The other models come from [powmr_comm] and [ESPHome PowMR]. Before connecting
a different revision, verify the [pinout and power supply](HARDWARE.md).
All profiles use the same [register map](PROTOCOL.md). Compare readings
with the inverter display, especially watts and VA.

In **Settings → Inverter profile**, choose **Auto-detect**, generic WiFi-VM,
or the exact model. With polling enabled, Auto tries to read the model name
once after the first valid reply. Support for identification on PowMR is
unconfirmed. If the name is missing or unknown, Auto uses generic WiFi-VM.

**Upgrading to 0.6.0** switches existing installations to Auto. Update both
the firmware and dashboard. Only manual selection of POW-HVM4.2K-24V-E on
that model allows inverter writes. All other profiles are read-only.

[powmr_comm]: https://github.com/leodesigner/powmr_comm#compatibility
[ESPHome PowMR]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter#compatibility

## Features

- Web dashboard in English, Russian, and Ukrainian with light and dark themes.
- Up to seven days of one-minute records in LittleFS, charts, and CSV export.
- OLED with automatic or manual page switching and a screen timeout.
- Passive UART diagnostics and WiFi-VM polling over Modbus RTU.
- MQTT Device Discovery for Home Assistant with a separate simulator profile.
- Application updates over USB and ArduinoOTA.

**Upgrading to 0.6.0 from an earlier version?** Update both the application and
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

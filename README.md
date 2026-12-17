# PowMr8266Monitor

**EN** · [RU](docs/ru/README.md) · [UA](docs/uk/README.md)

Monitor a **PowMR POW-HVM4.2K-24V-E** inverter locally with an ESP8266. View
grid, solar, battery, and load data on the OLED display or in your browser. The
dashboard, charts, and history work without a cloud service.

[First boot](FIRST_START.md) · [Build and flash](BUILD.md) ·
[Wiring](HARDWARE.md) · [Changelog](CHANGELOG.md)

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

## Features

- Web dashboard in English, Russian, and Ukrainian with light and dark themes.
- Up to seven days of one-minute records in LittleFS, charts, and CSV export.
- OLED with automatic or manual page switching and a screen timeout.
- Passive UART diagnostics and WiFi-VM polling over Modbus RTU.
- MQTT Device Discovery for Home Assistant with a separate simulator profile.
- Application updates over USB and ArduinoOTA.

**Updating an existing monitor?** A regular update writes only the application.
Use `--install` for the first installation. It also replaces LittleFS and erases
the history and counters on the device.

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

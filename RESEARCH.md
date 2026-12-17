# Compatibility and sources

**EN** · [RU](docs/ru/research.md) · [UA](docs/uk/research.md) · [Home](README.md)

| Topic | Findings |
|---|---|
| 4.2K-E port | The [model manual](https://manuals.plus/m/dcf4c3a44c280052e5c80d007a19e9aaa46e47bebecb6c4b2d9b09ea3cc67acb) identifies 14 as WiFi/RS232 and 13 as battery/RS485. Stock monitoring uses a separate module and cable. |
| Stock Wi-Fi | The [communication guide](https://manuals.plus/m/3dd9dd87ac1ec2f772384417d25aae9eff7fd7eb0721a30b7579c6220ebb7c1c) references the Wi-Fi Plug Quick Installation Guideline. The module markings and firmware are unknown. The Wi-Fi label alone cannot identify the protocol. |
| Modbus | [leodesigner’s powmr_comm](https://github.com/leodesigner/powmr_comm) provides FC03 captures at 2400 8N1, slave 5, for related models. Its test list omits the exact 4.2K-24V-E suffix. Our tests use a frame from this project. |
| Registers | [odya](https://github.com/odya-kun/esphome-powmr-hybrid-inverter) documents WiFi-VM field variations and byte swapping. The listed 4.2M does not establish 4.2K-E compatibility. See [registers and discrepancies](PROTOCOL.md). |
| Alternative protocol | [syssi’s esphome-pipsolar](https://github.com/syssi/esphome-pipsolar) polls PIP Solar over RS232 with QPIGS-family text commands. Consider this if you capture text. Automatic protocol probing is off. |
| RS232 | Use a cable compatible with your inverter revision. Check the [MAX3232 datasheet](https://www.ti.com/lit/ds/symlink/max3232.pdf) for converter signal names. |
| OLED | A [working HW-364B example](https://trashpanda.cc/blog/2025-01-08-oled-displays/) uses GPIO14 SDA and GPIO12 SCL. [Other boards](https://dynamic.me/electronics/electronics-development-boards/other-development-boards/esp8266-esp-12f-0-96-inch-oled-development-board) list reversed pins or a different USB connector. We lack an original MicroUSB V2.1.0 schematic. Verify the I²C acknowledgment and displayed image. |
| Flash | The layout requires 4 MiB. The [installer](scripts/flash.py) checks capacity with `flash_id` before writing. |

## Licenses and attribution

This project provides its own parser, managers, and UI. The firmware includes no
ESPHome implementations. Tests use a reference packet from leodesigner’s
MIT-licensed project. The odya map also uses MIT. See
[source and dependency licenses](licenses/).

PlatformIO uses [platformio.ini](platformio.ini) to select dependencies. The
build uses ESP8266 Arduino core 3.1.2, ArduinoJson 6.21.5, SSD1306 2.5.13, GFX
2.0.0, BusIO 1.17.4, AsyncMqttClient 0.9.0, and ESPAsyncTCP 2.0.0.

LittleFS includes ten glyphs from
[Bootstrap Icons 1.11.3](https://github.com/twbs/icons/tree/v1.11.3) in WOFF2
format. The board serves the font over HTTP. See the
[MIT license](licenses/Bootstrap-Icons.txt).

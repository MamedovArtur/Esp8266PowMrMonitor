# Modules and wiring

**EN** · [RU](docs/ru/hardware.md) · [UA](docs/uk/hardware.md) · [Home](README.md)

- HW-364B / HW-364A with ESP8266 and built-in SSD1306 OLED (128×64).
- [MAX3232](https://www.ti.com/lit/ds/symlink/max3232.pdf) or
  [SP3232EEN](https://www.maxlinear.com/ds/sp3222e_sp3232e.pdf) for RS232 ↔ 3.3 V UART.
- Optional MP1584 step-down converter for 5 V power instead of USB.

The monitor has been tested on HW-364B (Micro-USB). The [HW-364A (USB-C)](https://github.com/peff74/esp8266_OLED_HW-364A)
is a potential alternative. We have not tested the firmware or the fit in the
Beta 3 enclosure on this board. Check for 4 MiB of flash and test the OLED
over USB. Before wiring, verify the 5 V input, D1/TX, D2/RX and D0/button.
Check the USB-C cutout and mounting holes before printing.

## Wiring

**Verify the RJ45 pinout for your inverter revision.** The diagram shows
the RJ45 pinout of the author’s inverter. Check the connector orientation and supply polarity
before connecting the cable. The board label `3V` means 3.3 V. Set the MP1584
output to 5 V and measure it before connecting `VIN`. Disconnect USB when
using the MP1584.

The author used an **SP3232EEN** module. The diagram labels it MAX3232,
but the photo shows the SP3232EEN module.

![ESP8266 wiring with SP3232EEN, MP1584, D0 button and the RJ45 pinout of the author’s inverter](docs/images/wiring.png)

Use the inverter’s WiFi/RS232 interface through either converter. Connect the
inverter cable to the RS232 side of the converter. Never connect RS232 directly
to GPIO.

Each row connects the listed pins. Before using the inverter’s 12 V output,
verify the pinout, voltage, polarity, and available current for your model.

| HW-364B / HW-364A | MAX3232 / SP3232 | MP1584 | Inverter |
|---|---|---|---|
| `3V3` | `VCC` | — | — |
| `5V` | — | `OUT+` (5 V) | — |
| — | — | `IN+` | `12V OUT` |
| `GND` | `GND` | `GND` (`IN−`, `OUT−`) | `GND` |
| `D1 / GPIO5` (TX) | `T1IN / DIN1` | — | — |
| `D2 / GPIO4` (RX) | `R1OUT / ROUT1` | — | — |
| — | `T1OUT / DOUT1` | — | `RX` (RS232) |
| — | `R1IN / RIN1` | — | `TX` (RS232) |

Some converter boards label `T1IN` as `TTL-RX` and `R1OUT` as `TTL-TX`.
On the RS232 side, `R1IN` may be labeled `RS232-RX` and `T1OUT` as `RS232-TX`.

For passive listening, leave the converter’s RS232 transmitter disconnected.
Power the board via USB for the first test.

**Optional MP1584.** Connect a verified DC supply with sufficient current to
`IN+` and `IN−`. Set and measure 5 V at the output before connecting `OUT+` to
the board’s verified 5 V input and `OUT−` to `GND`. Keep USB disconnected. Never
apply 5 V to `3V3`.

## OLED button

Use any normally open momentary push button. The firmware enables the internal
pull-down. No external resistor is needed.

```text
3V3 ─── button ─── D0 (GPIO16)
```

Hold D0 for five seconds to start or cancel [Wi-Fi pairing](FIRST_START.md).
A short press wakes the OLED or advances the page in manual mode on release.

# WiFi-VM read profile

**EN** · [RU](docs/ru/protocol.md) · [UA](docs/uk/protocol.md) · [Home](README.md)

All [inverter profiles](README.md#inverter-compatibility) share the WiFi-VM
read request. In Auto, after the first good FC03 reply the monitor sends one
[Modbus identification request][id] (43/14, individual access 04, ModelName 05).
Only an exact name with valid framing and CRC counts as a match. An exception
or timeout leaves the normal polling interval unchanged.

[id]: https://www.modbus.org/docs/Modbus_Application_Protocol_V1_1b3.pdf#page=43

**TX is off by default.** The diagnostic image always listens passively. You can
inspect up to 96 raw bytes in hex. A passive FC03 response omits the starting
address. For live measurements, the monitor only publishes replies to its own
requests after you enable polling.

## Frames and values

The
[stock module capture](https://github.com/leodesigner/powmr_comm/blob/7b6013a9f52fbb2e9631fe641bb2b241751c08cb/README.md)
uses Modbus RTU, 2400 bps, 8N1, slave 5. Request `05 03 11 95 00 2d 91 43` reads
45 holding registers starting at decimal address 4501. Expect the ID, 03, 5A, 90
data bytes, and Modbus CRC16 (low byte first).
**Measurements also use low byte first.** The request address and count use high
byte first.

[A] is the active sensor configuration. [B] is an independent implementation for
related models. The firmware skips other words. Tests use a
[published frame](tests/fixtures/wifi-vm.hex) from the
[original log](https://github.com/leodesigner/powmr_comm/blob/7b6013a9f52fbb2e9631fe641bb2b241751c08cb/src/main.cpp).

| Address | Field | Scale | Source |
|---:|---|---|---|
| 4502 | grid_v | 0.1 V | [A], [B] |
| 4503 | grid_hz | 0.1 Hz | [A], [B] |
| 4504 | pv_v | 0.1 V | [A], [B] |
| 4505 | pv_w | 1 W | [A], [B] |
| 4506 | battery_v | 0.1 V | [A], [B] |
| 4507 | soc | 1 %, outside 0–100 → N/A | [A] |
| 4508 | charge_a | 1 A | [A], [B] |
| 4509 | discharge_a | 1 A | [A], [B] |
| 4510 | output_v | 0.1 V | [A] |
| 4511 | output_hz | 0.1 Hz | [A] |
| 4512 | load_va | 1 VA | Profile 4.2K-E |
| 4513 | load_w | 1 W | Profile 4.2K-E |
| 4514 | load_pct | 1 % | [A] |

[A]: https://github.com/odya-kun/esphome-powmr-hybrid-inverter/blob/main/src/modules/inverter.yaml
[B]: https://github.com/leodesigner/powmr_comm/blob/7b6013a9f52fbb2e9631fe641bb2b241751c08cb/src/main.cpp

The
[early register map](https://github.com/odya-kun/esphome-powmr-hybrid-inverter/blob/main/docs/registers-map.md)
differs from current configurations for 4505. This profile follows [A] for 4505.

In the [POW-HVM4.2K-24V-E frame](tests/fixtures/hvm4.2k-24v-e.hex), registers
4512 and 4513 contain 368 and 260. We interpret these as 368 VA and 260 W. The
units still need verification against the LCD.

The monitor computes `*_calc` fields. Battery current equals charge current
minus discharge current. Multiply each current by battery voltage for the
respective power. PV current equals PV power divided by positive PV voltage. At
zero voltage the value is unavailable. Positive charge current indicates
charging. Positive grid voltage and frequency together indicate grid presence.
This estimate cannot establish the bypass relay state.

Fault masks, BMS state, MPPT, active source, temperatures, firmware version, and
active input power remain undecoded. The API returns `null` for them. Simulation has a separate mode indicator.

## Check compatibility

1. Capture the stock module’s request and response on the verified RS232 lines.
   Record the revision, dongle markings, speed, framing, and LCD readings.
2. Compare slave ID, function, address, length, byte order, and CRC. For a text
   protocol or a different register map or range, keep passive mode and add a
   separate profile based on manufacturer documentation.
3. If everything matches, select **Poll WiFi-VM profile**. Compare voltages,
   frequencies, load, and currents with simultaneous LCD readings in several
   operating states.
4. Polling normally runs every 3 s. After a 1.1 s timeout, retries back off to a
   period of up to 12 s. After 10 s without a valid reply, readings become N/A.
   The monitor counts Modbus exceptions separately. A valid reply restores
   polling.

For a user-requested change in the active profile, the monitor checks the
current value via FC03. If it matches, it sends FC06 once, checks the echo, and
reads back via FC03. FC06 sends the address and value high byte first. See
[available settings](API.md).

# First boot

**EN** · [RU](docs/ru/first-start.md) · [UA](docs/uk/first-start.md) · [Home](README.md)

Disconnect the inverter and external power from the ESP8266. Connect the board
to your computer with a USB data cable. If the application or dashboard is
missing, complete the [first installation](BUILD.md#first-installation).

## Pair the monitor

1. Hold the [D0 button](HARDWARE.md#oled-button) for five seconds. The OLED shows the setup
   network, address, and time left. A Wi-Fi outage alone never starts pairing.
2. Join **PowMR-Setup**. The network is open and accepts one client. Stay
   connected even if your phone reports no internet. Open the
   [setup page](http://192.168.4.1/).
3. Scan for your 2.4 GHz network or enter its SSID. Enter its Wi-Fi password.
   Set and confirm a separate settings password of 8–32 UTF-8 bytes.
   The old factory value `00000000` is invalid.
4. Save and rejoin your home network. Open [powmr.local](http://powmr.local/)
   or the address on the OLED NETWORK page. Check the version and uptime
   in **Diagnostics**. With the inverter disconnected, expect `N/A` readings
   and UART timeouts.

**Pair in a trusted place.** HTTP sends passwords without encryption. Pairing
interrupts the home Wi-Fi and MQTT connections. Hold D0 for another five
seconds to cancel, or wait five minutes. Without a save, the board returns to
its previous network.

## Change networks or passwords

To pair again, enter the current settings password to save. Leave the new
password fields blank to keep it. Pairing enables DHCP. Configure a static IP
afterward under **Settings → Wi-Fi** if needed.

Viewing needs no login. For each save or inverter write, enter the current
password without a username. Change it under **Settings → Settings password**.
After restart, ArduinoOTA uses the new password too.

## Test without an inverter

In **Settings → Test scenarios**, select **Day** and save. After restart, check
the sample readings on **Overview** and the `SIM` indicator on the OLED. Try
**Grid** and **Blackout**. Simulation disables UART communication and uses
separate history and MQTT identifiers.

The board remembers the scenario across restarts. To exit, select **None** and
save. UART transmission is off by default. Active polling requires `monitor`.
The `diagnostic` image always listens passively.

## Connect the inverter and MQTT

Check the [module connections](HARDWARE.md) first. Never connect RS232 directly
to ESP8266 GPIO pins. Enable polling only after
[checking compatibility](PROTOCOL.md#check-compatibility). You can check
readings without writing inverter settings.

For Home Assistant, enter the MQTT broker address, port, credentials, and
discovery prefix (default `homeassistant`). After restart, check the PowMR
Inverter device in the MQTT integration. The ESP status and inverter link appear
separately. See [MQTT](API.md#mqtt).

Use a trusted network. HTTP and MQTT operate without TLS. Keep the monitor’s
ports closed to the internet.

## Troubleshooting

| Symptom | Action |
|---|---|
| `PowMR-Setup` is missing | Hold D0 for five seconds and check the OLED timer. |
| HTTP 503 | Check LittleFS. Install both images on a new board. Back up existing history first. |
| Blank display | The OLED sleeps after a minute of inactivity. Press the [D0 button](HARDWARE.md#oled-button) or open the dashboard. |
| Lost password | Send `RESET-ADMIN` and a newline over USB at 115200 baud. After restart, pair again to set a new password. |
| Old settings remain | An update preserves the settings sector. Use the saved address and password. |

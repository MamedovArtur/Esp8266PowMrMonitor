# First boot

**EN** · [RU](docs/ru/first-start.md) · [UA](docs/uk/first-start.md) · [Home](README.md)

Disconnect the inverter and external power from the ESP8266. Connect the board
to your computer with a USB data cable. If the application or dashboard is
missing, complete the [first installation](BUILD.md#first-installation).

## Open the dashboard

1. Wait for the board to boot. With factory settings it creates the
   **PowMR-Setup** network. Join it from your phone or computer with the default
   password `00000000` (eight zeros).
2. Stay connected even if your phone reports no internet access. Open the
   [setup page](http://192.168.4.1/) over HTTP.
3. In **Settings → Account**, change the password and enable
   **Require login to the web panel**. Login is off by default. The initial
   username is `admin`. Choose an 8–32 byte password. The access point and
   ArduinoOTA share this password.
4. Save and wait for the restart. Rejoin `PowMR-Setup` with the new password and
   sign in. If your phone remembers the old password, forget the network first.

## Connect to home Wi-Fi

1. In **Settings → Wi-Fi**, choose a 2.4 GHz network and enter its password.
   Leave the IP field blank for automatic addressing.
2. Save and rejoin your home network. Once connected, the board turns off
   `PowMR-Setup`.
3. Open [powmr.local](http://powmr.local/). If the name does not resolve, find
   the IP on the OLED NETWORK page or in your router’s client list.
4. In **Diagnostics**, check the version, flash capacity (4,194,304 bytes), and
   increasing uptime. Expect `N/A` readings without an inverter.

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
| `PowMR-Setup` is missing | Check the router’s clients. Wait over 30 seconds after loss of the saved network. |
| HTTP 503 | Check LittleFS. Install both images on a new board. Back up existing history first. |
| Blank display | The OLED sleeps after a minute of inactivity. Press the [D0 button](HARDWARE.md#oled-button) or open the dashboard. |
| Lost password | Send `RESET-ADMIN` followed by a newline in the USB console at 115200 baud. After restart, sign in as `admin` with the factory password and change it. |
| Old settings remain | An update preserves the settings sector. Use the saved address and password. |

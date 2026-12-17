#pragma once
#include "DisplayPages.h"
#include "InverterData.h"
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
class DisplayManager {
  Adafruit_SSD1306 oled{128, 64, &Wire, -1};
  bool ready = false, blank = false, pairing = false;
  uint32_t drawn = 0;
  DisplayPages pages;
  static constexpr int buttonPin = 16;
  // The panel's colour boundary is fixed in glass, at y=16.
  static constexpr int bodyTop = 16;
  void value(float reading, const char *unit, int decimals = 1) {
    if (isnan(reading)) {
      oled.print("N/A");
      return;
    }
    oled.print(reading, decimals);
    oled.print(unit);
  }
  const char *wifiLabel() const {
    return WiFi.isConnected()           ? "WiFi"
           : (WiFi.getMode() & WIFI_AP) ? "AP"
                                        : "--";
  }
  static void formatBarValue(char (&text)[12], float reading, char unit) {
    if (isnan(reading))
      snprintf(text, sizeof(text), "N/A %c", unit);
    else
      snprintf(text, sizeof(text), "%ld%c", lroundf(reading), unit);
  }
  void homeBar(const InverterData &d) {
    oled.fillRect(0, 0, 128, bodyTop, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    oled.drawRoundRect(2, 4, 14, 8, 2, SSD1306_BLACK);
    oled.fillRect(16, 6, 2, 4, SSD1306_BLACK);
    const float soc = d.v[Soc];
    if (!isnan(soc)) {
      const int width = lroundf(soc / 10);
      if (width > 0)
        oled.fillRect(4, 6, width, 4, SSD1306_BLACK);
    }
    oled.setCursor(20, 4);
    value(soc, "%", 0);
    // The built-in size-1 font advances six pixels per character.
    char text[12];
    formatBarValue(text, d.v[LoadW], 'W');
    oled.setCursor(64 - 3 * static_cast<int>(strlen(text)), 4);
    oled.print(text);
    formatBarValue(text, d.v[GridV], 'V');
    oled.setCursor(127 - 6 * static_cast<int>(strlen(text)), 4);
    oled.print(text);
    oled.setTextColor(SSD1306_WHITE);
  }
  void row(int x, int y, const char *label, Metric m, const InverterData &d) {
    oled.setCursor(x, y);
    oled.print(label);
    oled.setCursor(x + 56, y);
    const bool temp = m == Temp || m == BatTemp;
    value(d.v[m], temp ? "C" : units[m],
          m == LoadW || m == LoadVA || m == PvW || m == GridW || m == Soc ? 0
                                                                          : 1);
  }

public:
  int sda = -1, scl = -1, address = 0;
  void begin() {
    pinMode(buttonPin, INPUT_PULLDOWN_16);
    for (int pin : {14, 12}) {
      Wire.begin(pin, 26 - pin);
      for (int addr : {0x3c, 0x3d}) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0 &&
            oled.begin(SSD1306_SWITCHCAPVCC, addr, false, false)) {
          sda = pin;
          scl = 26 - pin;
          address = addr;
          ready = true;
          oled.setTextColor(SSD1306_WHITE);
          return;
        }
      }
    }
  }
  bool button(uint8_t mode) {
    const auto now = millis();
    if (pages.tick(mode, digitalRead(buttonPin) == HIGH, now))
      drawn = now - 1000;
    return pages.pairingRequested;
  }
  void tick(const InverterData &d, bool fresh, bool sim, unsigned secondsLeft,
            bool needsSetup) {
    if (!ready) return;
    auto now = millis();
    if (pairing != (secondsLeft > 0)) {
      pairing = secondsLeft > 0;
      drawn = now - 1000;
    }
    if (pages.asleep && !pairing) {
      if (!blank) oled.ssd1306_command(SSD1306_DISPLAYOFF);
      blank = true;
      return;
    }
    const unsigned page = pages.page;
    if (now - drawn < 1000)
      return;
    drawn = now;
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextWrap(false);
    const int x = 1 + (now / 10000) % 3;
    const int y = bodyTop + 2;
    static const char *const titles[] = {"",      "GRID",   "BATTERY", "OUTPUT",
                                         "SOLAR", "ALARMS", "NETWORK"};
    if (pairing || needsSetup) {
      oled.setCursor(x, 4);
      oled.print(pairing ? "PAIRING" : "SETUP REQUIRED");
      oled.setCursor(x, y);
      if (pairing) {
        oled.print("WiFi: PowMR-Setup");
        oled.setCursor(x, y + 12);
        oled.print(WiFi.softAPIP());
        oled.setCursor(x, y + 24);
        oled.printf("%u:%02u  Hold to exit", secondsLeft / 60, secondsLeft % 60);
      } else {
        oled.print("Hold D0 for 5 sec");
        oled.setCursor(x, y + 12);
        oled.print("to pair WiFi");
      }
      show();
      return;
    }
    if (page) {
      oled.setCursor(x, 4);
      oled.print(titles[page]);
      oled.setCursor(72 + x, 4);
      if (sim)
        oled.print("SIM ");
      oled.print(wifiLabel());
    }

    if (!page) {
      homeBar(d);
      oled.setCursor(x, y);
      oled.setTextSize(2);
      value(d.v[LoadW], " W", 0);
      oled.setTextSize(1);
      row(x, y + 18, "Battery", BatV, d);
      row(x, y + 28, "I calc", BatA, d);
      oled.setCursor(x, y + 38);
      if (sim)
        oled.print("SIM ");
      oled.print("GRID ");
      oled.print(isnan(d.v[GridOn]) ? "N/A" : d.v[GridOn] ? "ON" : "OFF");
      oled.setCursor(94 + x, y + 38);
      oled.print(wifiLabel());
    } else if (page == 6) {
      oled.setCursor(x, y);
      oled.print("IP ");
      if (WiFi.isConnected()) oled.print(WiFi.localIP());
      else oled.print("offline");
      oled.setCursor(x, y + 12);
      oled.print("RSSI ");
      if (WiFi.isConnected()) {
        oled.print(WiFi.RSSI());
        oled.print(" dBm");
      } else
        oled.print("N/A");
      oled.setCursor(x, y + 24);
      if (WiFi.isConnected()) oled.print(fresh ? "Data OK" : "Data N/A");
      else oled.print("Hold D0 5s to pair");
    } else {
      struct Field {
        const char *label;
        Metric metric;
      };
      static const Field fields[][4] = {
          {{"Input", GridV},
           {"Freq", GridHz},
           {"Power", GridW},
           {"Bypass", Bypass}},
          {{"Battery", BatV},
           {"I calc", BatA},
           {"SOC", Soc},
           {"Temp", BatTemp}},
          {{"Output", OutV},
           {"Freq", OutHz},
           {"Load", LoadW},
           {"Apparent", LoadVA}},
          {{"PV", PvV}, {"I calc", PvA}, {"Power", PvW}, {"MPPT", Mppt}},
          {{"Fault", Fault},
           {"Warning", Warning},
           {"Temp", Temp},
           {"Mode", Mode}}};
      int lineY = y;
      for (const auto &f : fields[page - 1]) {
        row(x, lineY, f.label, f.metric, d);
        lineY += 12;
      }
    }
    show();
  }

private:
  void show() {
    oled.display();
    if (blank) oled.ssd1306_command(SSD1306_DISPLAYON);
    blank = false;
  }
};

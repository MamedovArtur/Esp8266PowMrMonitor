# Changelog

**EN** · [RU](docs/ru/CHANGELOG.md) · [UA](docs/uk/CHANGELOG.md) · [Home](README.md)

## [Unreleased]

### Added

### Changed

### Deprecated

### Removed

### Fixed

### Security

## [0.6.2] - 2026-12-17

### Added

- Choose from 15 additional experimental RS232 profiles across LVM, HVM-N,
  VM, VM PLUS, SM and MPS. Writes require explicit consent for each model.

## [0.6.1] - 2026-12-17

### Changed

- Both K-E profiles now offer 10–120 A total and 2 A or 10–100 A from the grid.
- [Manual profiles](README.md#inverter-compatibility) now have separate
  current ranges. Writes on seven unverified models require explicit consent.
- The retired HVM5.5K-48V profile switches to generic WiFi-VM with polling off.

### Added

- Select POW-HVM6.2K-48V-E or swap watts and VA for future measurements.

## [0.6.0] - 2026-12-17

### Breaking changes

- [Inverter profiles](README.md#inverter-compatibility) default to read-only
  automatic detection after upgrade. To restore writes on POW-HVM4.2K-24V-E,
  update the dashboard and select the exact model manually.

### Changed

- Both total and grid charging current settings now offer 10–90 A in 10 A steps.

## [0.5.0] - 2026-12-17

### Breaking changes

- Hold D0 for five seconds to [pair over Wi-Fi](FIRST_START.md). The open
  setup network closes after five minutes. Network loss no longer opens it.
- Anyone on the LAN can read the dashboard. Saves require HTTP Basic with
  an empty username. Remove `adminName` and `webAuth` from [API](API.md)
  requests. Use a trusted network because HTTP sends passwords in clear text.
- [Upgrade both the application and dashboard](BUILD.md). Export history
  before `--install` replaces LittleFS. Pair if the password is missing or
  still `00000000` to enable saves and ArduinoOTA.

### Added

- English is now the default language for all guides. Each page links to its
  Russian and Ukrainian versions.

## [0.4.0] - 2026-12-17

### Breaking changes

- MQTT Discovery now publishes a single device announcement for all sensors.
  When upgrading from 0.3.x,
  [migrate existing discovery messages](BUILD.md#mqtt-discovery-migration).
- The `Battery charging` binary sensor replaces the numeric `charging_calc`
  sensor. Update automations to use the new `entity_id` and states `on` and
  `off`.

### Changed

- Updated Home Assistant entity names. JSON keys, the device ID, and `unique_id`
  remain stable. Grid presence uses a binary sensor of class `power`.
- Estimated grid import sensors appear before the first reading. Missing values
  stay unavailable.

### Added

- The device card shows the firmware version and a dashboard link.
- Added a [first boot guide](FIRST_START.md) and
  [build and flash scripts](BUILD.md) for Linux, macOS, and Windows. The
  installer saves and verifies a full flash backup. Regular application updates
  preserve history.

## [0.3.3] - 2026-12-17

### Fixed

- Fixed ESP8266 restarts during MQTT data and Home Assistant Discovery
  publication. From 0.3.2, update only the application. The dashboard and
  archive format are unchanged.

### Added

- [Diagnostics](API.md) now report `min_free_stack`, the minimum free stack
  space in bytes since boot.

## [0.3.2] - 2026-12-14

Connecting to MQTT may restart the board. Install 0.3.3 or later.

### Added

- MQTT and Home Assistant Discovery now expose estimated grid import power and
  energy. See the [calculation rules](API.md#estimated-grid-import).

## Earlier versions

### Added

- ESP8266 monitor with OLED, a trilingual dashboard, Wi-Fi setup, HTTP API, MQTT
  Discovery, and wireless updates.
- Passive diagnostics, WiFi-VM polling, and six simulation scenarios.
- Version 0.3.1 reports loop delays and the stage before a fault reset.

### Changed

- Version 0.3.0 changed CSV and chart columns. Import by column name.
  [LittleFS history](HISTORY.md) holds up to seven days of minute records.

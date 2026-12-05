# V62x — TFT Wi-Fi Manager

- Added asynchronous nearby Wi-Fi scanning to Wi-Fi Settings.
- Added a selectable list of up to 12 networks, showing truncated SSID, RSSI, and secured/open status.
- Added a TFT-only navigable QWERTY password editor with one-shot uppercase, numeric and symbol layouts, space, delete, back, show/hide, and connect controls.
- Added connection progress, success, and failure screens.
- Candidate credentials are committed to the existing configuration only after `WL_CONNECTED` is observed. Failed attempts preserve the previous saved credentials and restore the previous Wi-Fi configuration.
- The existing AP remains available during AP+STA scans and connection attempts. Choosing a station while in AP-only mode upgrades the saved mode to AP+STA after successful connection.
- No `EngineConfig` or EEPROM layout changes. Existing SSID/password fields limit persisted values to 31 characters.
- SSD1306 UI remains unchanged and is deferred to the later OLED phase.

## Validation

- Source-level review and delimiter checks completed.
- ZIP integrity checked.
- Arduino/ESP8266 cross-compilation and hardware scan/connect validation were not available in this environment.

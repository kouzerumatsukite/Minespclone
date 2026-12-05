# V62x — TFT Wi-Fi Manager

## Menu flow

`Main Menu → Wi-Fi Settings → Scan Wi-Fi`

1. The scanner starts asynchronously and keeps the local control AP available in AP+STA mode.
2. Up/down selects a nearby network. Up to 12 results are retained in fixed-size arrays; the scan order from the Wi-Fi driver (normally strongest first) is preserved.
3. Each row shows a truncated SSID, RSSI, and a simple secured/open marker.
4. Selecting a network opens the password editor.
5. The password editor uses a navigable QWERTY layout. Left/right moves between keys; up/down changes keyboard rows; Select activates a key.
6. Keyboard controls provide shift, number/symbol layouts, space, show/hide password, delete, back to results, and connect.
7. The connection result page reports progress, success, or failure.

## Keyboard layouts

- Alphabetic: lowercase QWERTY with one-shot uppercase shift.
- Numeric: digits and common punctuation.
- Symbol: additional punctuation characters.
- Maximum entered password length is 31 characters, matching the existing `EngineConfig::sta_pass[32]` field.

The existing configuration structure is deliberately unchanged. This means credentials longer than 31 characters and SSIDs that need all 32 bytes cannot be represented by the current persisted fields; supporting those would require a separate credential-storage migration.

## Connection and persistence

- Candidate SSID/password remain in fixed-size RAM buffers while connecting.
- The current AP+STA / STA mode is selected for the attempt; AP remains active during AP+STA attempts.
- `pollWifiStatusAsync()` observes the connection without blocking the main loop.
- Credentials are copied into `cfg` and committed through the existing `saveConfig()` only after `WL_CONNECTED` is observed.
- A failed attempt leaves the previously saved credentials untouched and reapplies the previous Wi-Fi configuration.
- Selecting a station while the configured mode was AP-only upgrades the saved mode to AP+STA after successful connection so local control access remains available.

## Memory and compatibility

- Scan list: 12 × 32-byte SSID buffers plus small RSSI/security arrays, all static.
- Password and candidate SSID buffers are static and bounded.
- The scan is asynchronous; the UI polls `WiFi.scanComplete()` from the main loop.
- No `EngineConfig` fields, EEPROM offsets, world storage, or WebSocket protocol fields are changed.
- The Wi-Fi manager's custom screens are TFT-only in this release. SSD1306 rendering and navigation are deferred to the later OLED phase.

## Validation status

- Source review, delimiter checks, and ZIP integrity checks only.
- Arduino ESP8266 cross-compilation and real scan/connect tests have not been performed in this environment.

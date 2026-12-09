# V63bs — runtime display detection

**Timestamp:** 2026-12-09 19:35 WITA (UTC+08:00)

## Why
One firmware should run on whatever is wired: OLED alone, TFT alone, or both, without reflashing.

## Wirings (ESP8266)
| Mode | SSD1306 | ST7735 | Notes |
|---|---|---|---|
| OLED only | SDA = GPIO13 (MOSI, D7), SCL = GPIO12 (MISO, D6) | not wired | GPIO13/14 stay free for a later 2-bit (SPI-FIFO) mode |
| Dual | SDA = GPIO12 (D6), SCL = GPIO2 (D4) | SPI as before | menus on OLED, game on TFT; no 2-bit mode |
| TFT only | none answering | SPI as before | |

ESP32: OLED-only pins are its MOSI 23 / MISO 19; dual pins are the existing `MINESPCLONE_SSD1306_SDA/SCL`.

## Boot sequence
1. `loadConfig()` reads both saved output modes.
2. `displayDetect()`: CS high, probe 0x3C/0x3D on the header pins, then on the dual pins (address byte only; ACK on the 9th clock).
3. `output_on_oled = displayOledOnly()`, `outputModeSelectForDisplay()`.
4. OLED init (`oledMenuAttachPanel()`: `configure(sda, scl, addr)`, init, direct page buffer) only if an OLED was found; TFT init only if the mode has a TFT.

## Build flags
`MINESPCLONE_DISPLAY`: 0 auto (default), 1 TFT, 2 OLED only, 3 dual. Legacy: `MINESPCLONE_SSD1306_MENU_ONLY=1` → 2, `MINESPCLONE_SSD1306_MENU=0` → 1 (and compiles SSD1306 support out).

## EEPROM
Byte +11 OLED output mode (unchanged), +16 TFT output mode, +17 = 0x5F when +16 is valid.

## Files
`display_mode.h` (new), `device_platform.h` (probe, detect, `configure`, runtime pixel sink), `render_output.h`, `renderer.h` (profiler gate), `device_session.h`, `device_app.h`, `device_ui.h`, `menu_pages.h`; mocks `Arduino.h` (GPIO lines with pull-ups, bus-device hook) and `LovyanGFX.hpp` (SSD1306 page buffer, bus-call counter); `tests/cpp/display_detect_test.cpp` (new); `tools/oled_gameplay_check.cpp`; `tools/ppm2png.py`.

## Validation
Source and host tests (see the changelog). Not compiled for ESP8266/ESP32, not run on hardware.

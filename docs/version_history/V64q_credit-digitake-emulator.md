# V64q — Credit digitake's ESP8266 emulator

**Timestamp:** 2026-12-18 17:54 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The emulator used for the ESP8266 boot and gameplay captures is `digitake/esp8266-emulator`. The owner's fork
`esp8266-emulator-gui` and `tools/esp8266emu-hspi-st7735.patch` add HSPI, ST7735 and SSD1306 support on top of it.
It was missing from the credits.

- About > "Thanks to": three new lines after LEST.
- README "Credits": an entry with the upstream and fork links.

## Validation
- host tests: `bash tests/ui/run.sh` (About row count and OLED/TFT goldens checked).
- firmware compile: not done. hardware: not run.

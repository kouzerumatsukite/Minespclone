---
title: Credit digitake's ESP8266 emulator
summary: About > Thanks to and the README credits name digitake/esp8266-emulator, which the emulator boot checks (and the owner's fork) are built on. Host test only.
---
The emulator used for the ESP8266 boot and gameplay captures is `digitake/esp8266-emulator`. The owner's fork
`esp8266-emulator-gui` and `tools/esp8266emu-hspi-st7735.patch` add HSPI, ST7735 and SSD1306 support on top of it.
It was missing from the credits.

- About > "Thanks to": three new lines after LEST.
- README "Credits": an entry with the upstream and fork links.

## Validation
- host tests: `bash tests/ui/run.sh` (About row count and OLED/TFT goldens checked).
- firmware compile: not done. hardware: not run.

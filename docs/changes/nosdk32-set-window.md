---
title: Restore the nosdk32 Pages build
summary: Add the bare-metal ESP32 display shim's missing LovyanGFX setWindow method so the shared TFT pixel path compiles.
---
The shared TFT write path calls `lcd.setWindow(xs, ys, xe, ye)` with inclusive corners. The bare-metal ESP32 shim now converts those to the origin, width, and height expected by its existing `setAddrWindow()`. This matches the ESP8266 shim and preserves the existing panel offsets and SPI commands.

## Validation
- Bare-metal ESP32 build reproduced the missing-member error before the fix.
- Bare-metal ESP32 ELF and flashable image builds passed at 80, 160, and 240 MHz with the Pages Xtensa toolchain.
- Changelog fragment validation passed.
- GitHub Pages redeploy and physical display check pending.

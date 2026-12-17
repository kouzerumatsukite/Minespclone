# V63hx — Dual wiring OLED keeps updating after the TFT starts

**Timestamp:** 2026-12-17 17:55 WITA (UTC+08:00)

## Problem

On the dual wiring (SSD1306 on SDA = D4 / GPIO2, SCL = D6 / GPIO12, ST7735 on its usual pins) the boot log says
`OLED+TFT: SSD1306 on the dual pins` and `menu on OLED, gameplay output on TFT`, but the OLED showed one menu frame
and never changed again.

Found in `esp8266emu` (owner's fork `kouzerumatsukite/esp8266-emulator-gui`): the emulated SSD1306 received only
2,048 data bytes (one frame) in 6 s while the TFT kept drawing. The pin states showed why. The OLED is initialised
first and draws its first frame; then `lcd.init()` runs LovyanGFX's `Bus_SPI::init()`, which calls the core's
`SPI.begin()`. On the ESP8266 that always sets GPIO14, GPIO12 and GPIO13 to their HSPI functions, MISO included,
even though `LCD_MISO` is -1 and the TFT never reads. LovyanGFX's ESP8266 I2C driver sets its pins only in
`init()` and then drives them through the GPIO enable registers, which have no effect on a pin that is not in its
GPIO function. So SCL stopped moving. A real board should behave the same.

## Fix

`displayReclaimOledPins()` (`device_platform.h`) runs right after `lcd.init()` in `device_app.h`, ESP8266 only and
only when both displays are in use. Each OLED pin that is not one of the TFT's (SCK, MOSI, CS, DC) goes back to
GPIO with `pinMode(pin, INPUT_PULLUP)`, which is the released, high state the I2C driver idles in. Nothing else
calls `SPI.begin()` on the dual wiring (the grey mode's SPI transports run only on the OLED-only SPI header wiring).

## Results

- `esp8266emu` (fork at `946c5d2`), 6 s from power on, dual wiring and TFT:
  - before: `ssd1306_data_bytes` 2,048, OLED picture black
  - after: 52,576 bytes, the OLED shows the live main menu; TFT shows its page as before
- ESP8266 Arduino core 3.1.2, d1_mini 160 MHz, 4M2M, against V63hv: IRAM 31,999 B and BSS 34,528 B unchanged,
  IROM +256 B (809,500 → 809,756 B).
- Dual wiring with the New World key script from `AGENTS.md` (25 s): the OLED followed every menu press up to Start New World (22,528 data bytes), then gameplay ran on the TFT.
- `nosdk8266` still builds (`MAIN_MHZ=160`); the fix is ESP8266 Arduino only.
- Host UI tests pass. Not flashed.

# V63fl — I2C speed in the tuning lab (100 kHz … 2 MHz)
**Timestamp:** 2026-12-11 23:43 WITA (UTC+08:00)
Owner's request: an adjustable I2C speed, like the SPI clock.
- **New row "I2C speed"**, right after Transport: 100, 200, 300, 400, 500, 600, 700, 800 kHz, 1, 1.2, 1.5, 2 MHz.
  - The default is 400 kHz, as before. It reads "n/a" on the SPI transports. Holding Up/Down repeats.
- **Each change re-initialises the panel** (I2C transport), as the SPI Clock does: full LovyanGFX init, then the session starts at the new speed. Serial: `[OLED2] I2C clock … kHz`, and `[OLED2] I2C clock changed: panel re-initialised`.
- **Where it applies:** grey sessions on the I2C transport, both the demo and gameplay with the saved settings. When a session ends, the menus get the normal 400 kHz back.
  - It works through LovyanGFX's bus config (`LGFX_SSD1306::setI2cHz`). LovyanGFX passes the frequency with every transaction, so it takes effect at once.
  - How fast the ESP8266's software I2C and the panel really go is for the hardware to show; the HUD's planes/s will tell.
- `Settings::i2c_clock` uses the former spare byte: `/oled2.cfg` version 10, same 28 B. Version 9 files (spare = 0) load with 400 kHz; out-of-range values clamp to it.
- Tests:
  - `oled2_stream_test`: the 12 labels and their order, the default, n/a on SPI, wrap, restart + re-init flags, repeat, row order, clamp.
  - `oled2_menu_test`: a v9 file gets 400 kHz; a session at 1 MHz sets the bus to 1 MHz and logs it; the bus is back at 400 kHz after the session.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); not compiled for the ESP here.

---
title: One I2C speed for every grey OLED transport; transport follows the wiring
summary: Grey Settings' I2C speed row now sets the I2C, SPI and I2S transports alike in SCL units (100 kHz to 3.2 MHz, 1.25 MHz added), SPI capped at 10 MHz, each transport's top enforced; the SPI clock row is gone. /oled2.cfg v15 saves the transport as force-I2C/async bits so SPI and I2S swap with the wiring and the I2C-only pins keep the saved choice. Host-tested and compiled; not run on hardware.
---
The owner's design (2026-12-20) for an I2C OLED (SDA and SCL only): one speed, in real I2C units, whatever carries the bus.

**One speed row.** `I2C speed` (Grey Settings and the tuning demo HUD) is the speed of every transport:
- I2C runs at it, as before.
- SPI (dual-SPI fake I2C) picks the nearest 80 MHz / n SPI clock by its I2C bit rate (`spiI2cRate`, about clock x 9 / 28), never above 10 MHz (`SPI_CLOCK_SAFE_MAX`): the owner's panel froze above 11.25 MHz and 10 MHz is the safe ceiling. `Settings::spi_clock` is now derived from `i2c_clock` (`settingsClamp`, `rowAdjust`); the `SPI clock` row is hidden.
- I2S picks the nearest 5 MHz / n (`i2sSclHzFor`, the same choice as `oled2::i2s::dividersFor`).
- The list is 100, 200, 300, 400, 500, 600, 700, 800 kHz, 1, 1.2, 1.25, 1.5, 2, 2.5, 3, 3.2 MHz (400 kHz default). Each transport has a top (`i2cClockTop`): I2C 2 MHz (the old list's end), I2S 1.25 MHz (5 MHz / 4), SPI 3.2 MHz (= 10 MHz SPI). The row wraps at the top, and a Transport change lowers the speed to the new transport's top (so does a session start that falls back to another transport).
- The row shows what the transport really reaches when it is more than 0.5 % off, as `asked~reached`: `400k~385k` on I2S, `3M~2.86M` on SPI.

**Transport follows the wiring.** `/oled2.cfg` version 15 saves the transport byte as the owner's choice, not a wiring: bit 7 = force I2C, bit 6 = async, bits 0..5 = 0. Loading turns it into SPI or I2S for this board (`transportFromBits`, `fast_family`), and the Transport row and speed row read a saved SPI choice as I2S on the I2S pins and the other way round (`transportForFamily`, shared with `transportForBoard`). On the default I2C pins the Transport row shows `I2C only`, cannot be changed, and the saved SPI/I2S choice stays, so it comes back when the OLED is on the SPI header or the I2S pins again.

**Older files.** Version 10..14 files with an index at or above 10 move up one (1.25 MHz went in at index 10). A version 14 or older file with an SPI transport sets the speed row to the entry nearest its old SPI clock's I2C rate (the old 10 MHz default -> 3.2 MHz -> 10 MHz again).

## Validation
- host tests: `oled2_stream_test` (speed list and texts, wrap at each transport's top, Transport change clamp, `asked~reached`, SPI never above 10 MHz, `transportToBits` / `transportFromBits`, `I2C only` keeps the choice), `oled2_i2s_test` (`i2sSclHzFor` = `dividersFor` for every list entry; Transport row on both families), `oled2_menu_test` (version 15 file, version 14 SPI and I2C migration). `bash tests/ui/run.sh` rc 0.
- firmware compile: nosdk8266 IRAM 5,272 B, nonos8266 IRAM 29,044 B, Arduino ESP8266 core 3.1.2 links.
- espemu (Kouzerumatsukite/espemu 14660d4): grey gameplay over I2C on the SPI-header pins as before (15 planes/s); on the I2S pins the transport set to I2S survives Apply and a reset (loaded back as I2S from the bits). The I2S stream itself needs the word-pairing fix in the open I2S PR.
- hardware: not run.

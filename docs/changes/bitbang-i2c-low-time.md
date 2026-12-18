---
title: Bare-metal bit-banged I2C keeps SCL low long enough
summary: nosdk8266 / nonos8266 OLED I2C (LovyanGFX shim) waits ~1 us with SCL low after setting SDA; at 320 MHz SCL low was 200-340 ns and SDA changed with the SCL rise, so the menu glitched. Capture-analysed, not compiled or flashed.
---
Owner's capture of the main menu on nosdk8266 at 320 MHz (I2C, 8 MS/s): SCL high ~970 ns (the `delayMicroseconds(1)`
after the release) but SCL low only 210–340 ns, because `i2cWriteByte()` in `nosdk8266/shim/LovyanGFX.hpp` set SDA and
released SCL straight after pulling it low. 105,385 samples had SDA and SCL changing together (data setup violated),
and the bit rate was ~770 kHz, above the SSD1306's 400 kHz. At 160 MHz the extra code time hid it.

Now each bit is: SDA set, ~1 µs, SCL released, ~1 µs, SCL low (the ACK clock too), about 2 µs per bit, close to the
Arduino core's 400 kHz. The delay counts CPU cycles at the build's MAIN_MHZ, so it holds at every clock.

## Validation
- host: `g++ -fsyntax-only` of the shim header.
- firmware compile / hardware: not run. Re-capture the menu at 320 MHz: SCL low should be ~1 µs and no SDA change at an SCL edge.

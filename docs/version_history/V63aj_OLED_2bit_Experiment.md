# V63aj - experimental 2-bit OLED (example only)

`examples/oled_2bit_test/` is outside the firmware translation unit.

* `oled_i2c_phase.h`: I2C master traffic as (SDA,SCL) phase pairs; SDA is driven low in the ACK slot so push-pull pins never fight the OLED.
* `oled_async_stream.h`: byte-aligned stream (head, 8 pages of columns at 7 stream bytes per data byte from a 48 B nibble table, tail) that a Timer1 ISR feeds to the SPI FIFO in 63-byte chunks.
* `oled_hexcmd.h`: serial hex console for raw SSD1306 opcodes.
* Sketch players: 0 GPIO bit-bang, 1 SPI dual blocking, 2 SPI dual asynchronous.
* Host tests: `tests/cpp/oled_phase_test.cpp`, `oled_hexcmd_test.cpp`, `oled_async_stream_test.cpp` (independent I2C slave model).

Unverified on hardware: SPI dual-mode bit count and MOSI/MISO order, line state between chunks, 3 MHz I2C tolerance, contrast-switch banding, mux-ratio re-write as scan restart.

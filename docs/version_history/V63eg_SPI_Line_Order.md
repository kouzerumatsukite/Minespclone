# V63eg — Dual SPI line order fixed (measured): high bit of each pair on MISO/SCL
**Timestamp:** 2026-12-11 13:50 WITA (UTC+08:00)
The owner's zoomed analyzer capture (D0 SDA/MOSI, D1 SCL/MISO, D2 SCK) shows the clock and data on the wrong lines. **SDA** carried a perfectly regular square wave, one period per 4 SCK pulses (2 µs at 2 MHz), which is the I2C clock pattern. **SCL** carried the irregular data. So the ESP8266 dual write puts the high bit of each 2-bit pair on **MISO** and the low bit on **MOSI**, the opposite of the order the code assumed. The panel was getting clock as data and data as clock.
- `sda_high_bit` now defaults to 0, and "SPI Lines: Normal" means low bit on MOSI/SDA, the measured order. "Swapped" keeps the old order. The mapping lives in `sdaHighBitFor()` (oled_2bit_core.h), so it is host-tested. A saved /oled2.cfg with "Normal" now gets the correct order; anyone who had saved "Swapped" should set Normal again.
- The SPI Probe comment notes the measured order.
- Burst length confirms 2 bits per clock: 64 bytes in ~127 µs at 2 MHz (256 clocks).
- Tests: `oled2_stream_test` checks that the defaults give Normal = SDA carries the low bit, and Swapped = high bit. The existing stream tests already decode both orders.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware; please re-capture (SCL should now be the regular wave).

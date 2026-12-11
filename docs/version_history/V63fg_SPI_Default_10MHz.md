# V63fg — SPI Clock default 10 MHz (owner's panel receives up to 11.43 MHz)
**Timestamp:** 2026-12-11 22:13 WITA (UTC+08:00)
Hardware (owner, V63ff): the SPI transport works, and the panel still receives at **11.43 MHz** (80/7, I2C ≈ 3.7 MHz). The next step up, 13.33 MHz, failed.
- The SPI Clock default is now **10 MHz** (80/8), one step below that edge, for margin across panels and temperature (was 400 kHz).
  - This affects new settings, Reset in the lab, and version 2 files (whose old clock index is dropped).
  - Saved version 3..8 files keep their clock. The default transport stays I2C.
- Tests: the default value is checked in `oled2_stream_test` and in the settings-file migration test.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); the 11.43 MHz limit is the owner's hardware result; 10 MHz as a default not run on hardware yet.

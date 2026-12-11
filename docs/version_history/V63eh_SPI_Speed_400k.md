# V63eh — SPI speed: slower choices, 400 kHz default
**Timestamp:** 2026-12-11 14:09 WITA (UTC+08:00)
The owner found the 2 MHz SPI phase clock too fast and asked for 400 kHz as the default.
- **SPI speed** choices are now 400 kHz, 800 kHz, 1 MHz, 1.25 MHz, 2 MHz, 4 MHz, 8 MHz and 16 MHz; the default is **400 kHz**. The old list was 1–20 MHz with 2 MHz as the default.
  - Each SPI clock is one I2C phase in dual mode, and a data byte + ACK is 28 phases, so the I2C bit rate is about clock × 9 / 28: 400 kHz → ~129 kHz, 1.25 MHz → ~400 kHz (standard Fast mode), 2 MHz → ~640 kHz.
  - The HUD shows "400 kHz" / "1.25 MHz" / "2 MHz"; the session log line shows the I2C estimate (`spiI2cRate`).
  - One plane takes ~72.8 ms at 400 kHz, so 2-bit grey will flicker there. 1.25 MHz (~23 ms per plane) matches what the I2C transport achieves.
- /oled2.cfg version 3. A version 2 file (V63ed..V63eg) keeps every setting except the SPI speed: its index referred to the old list, so it starts at the 400 kHz default.
- Tests: `oled2_stream_test` checks the 8 row texts, the 400 kHz default, the I2C estimate and the wrap. `oled2_menu_test` checks the version 3 header and the version 2 migration (settings kept, speed reset, gameplay flag kept).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.

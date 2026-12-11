# V63ff — SPI Clock: every exact 80 MHz / n clock (400 kHz … 80 MHz); each clock change re-initialises the panel
**Timestamp:** 2026-12-11 22:01 WITA (UTC+08:00)
Owner's request, after V63fd's SPI transport was confirmed at 400 kHz: offer every SPI clock the ESP8266 can make (80/2, 80/3, 80/4, 80/5 …) and re-init the display at each clock change.
- **SPI Clock row**: 29 choices, all exact divisions of the 80 MHz SPI base clock, ascending:
  - 400 kHz (/200), 500 kHz (/160), 800 kHz (/100), 1 MHz (/80), 1.25 MHz (/64), 1.6 MHz (/50), 2 MHz (/40), 2.5 MHz (/32), 3.2 MHz (/25);
  - then every 80/n from 4 MHz (/20) through 4.21, 4.44, 4.71, 5, 5.33, 5.71, 6.15, 6.67, 7.27, 8, 8.89, 10, 11.43, 13.33, 16, 20, 26.67 and 40 MHz (/2), up to 80 MHz (/1).
  - Values show rounded to 0.01 MHz. Holding Up/Down now repeats on this row.
- On open the firmware logs what the hardware really runs: `[OLED2] SPI clock 80 MHz / n requested, SPI1CLK xxxxxxxx = 80 MHz / n = … Hz`.
- **Each SPI Clock change re-initialises the panel** (while an SPI transport is selected):
  - the session stops with the full LovyanGFX init (as when going back to I2C);
  - then the usual start: bus recovery, ACK probe, clean state, setup.
  - A panel confused by a too-fast clock starts clean at the next one. Serial: `[OLED2] SPI clock changed: panel re-initialised`.
- **Settings file version 8** (same 26 B):
  - version 3..7 files map their old 8-entry clock index to the same frequency in the new list (400k, 800k, 1M, 1.25M, 2M, 4M, 8M, 16M);
  - version 2 files still start at 400 kHz.
- **Timing at high clocks:**
  - phase counts are now capped at 200 (was 60), so the bus-free time meets 1.3 µs at every clock, up to 5 STOP/idle blocks at 80 MHz;
  - STOP setup meets 0.6 µs up to 40 MHz and is capped at 25 phases (0.31 µs) at 80 MHz;
  - data bits (one phase high) and the START hold are as fast as the clock above 1.6 MHz, as before. The SSD1306's I2C is specified for 400 kHz, so expect the panel to stop following somewhere up the list. That is what the list is for.
  - Page-header buffers grew from 112 to 140 B each (+224 B heap for SPI sessions).
- **Async refresh:**
  - the timer period is one 63-byte chunk (252 clocks) + 4 µs, at least 20 µs, so the interrupt rate stays where 16 MHz had it;
  - the chunk time used for holds is now computed for 252 clocks without rounding at fractional clocks.
- Tests:
  - every clock's label, exact value and order; the old-index mapping; wrap, repeat and change flags (restart + re-init);
  - clamp of bad values; version 7 → 8 file migration;
  - the timing and buffer-size checks over all 29 clocks, and the gap/ACK models over every 4th clock.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not compiled for the ESP or run on hardware yet.

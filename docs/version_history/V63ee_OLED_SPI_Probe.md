# V63ee — OLED SPI Probe
**Timestamp:** 2026-12-11 13:22 WITA (UTC+08:00)
The owner has a logic analyzer and wants to check whether the ESP8266's dual-line SPI write actually works (the SPI transports rely on it; it has never been measured).
- New row **Experimental > OLED Special Mode > SPI Probe** (Run; "n/a" without the D7/D6 wiring or off the ESP8266). It shows the wiring on the panel ("SPI PROBE": D5 SCK, D7 MOSI = SDA, D6 MISO = SCL, 1 MHz, "Any key stops (60 s max)"), then the SPI takes the pins and repeats three bursts every 1 ms at 1 MHz, 50 µs apart:
  - **A** dual mode, 4 × `E4` (pairs 11 10 01 00): 16 SCK pulses if the length register counts 2 bits per clock in dual mode (32 if not). The line toggling on every clock carries the low bit of each pair, the one toggling every second clock the high bit → SPI Lines Normal (high bit on MOSI/SDA) or Swapped. MISO never moving = dual mode does not drive it.
  - **B** dual mode, 1 × `1B` (pairs 00 01 10 11): ends with both lines high. The gap after A shows whether the lines hold low between transfers, the gap after B whether they hold high (they must hold for the I2C stream between FIFO chunks).
  - **C** single mode, 1 × `A5`: 8 clocks, MOSI 1 0 1 0 0 1 0 1, MISO not driven (reference).
  - Any key (or 60 s) stops it: dual bit cleared, `SPI.end()`, LovyanGFX panel init again. The menu does not draw while it runs. The serial log lists the bursts and what to look for.
- The second check needs no new code: Tuning Demo with Transport SPI at 1 MHz and the analyzer's I2C decoder on D7 (SDA) / D6 (SCL) should show writes to 0x3C (`00 A8 01`, `00 A8 3F 81 FF 20 00 21 00 7F 22 00 07`, `40` + 1024 bytes) if the whole path works.
- Burst constants in `oled_2bit_core.h` (`PROBE_*`); the probe in `device_oled_2bit_impl.h`. A drawing of the expected traces for both bit orders was sent with this version (spi_probe_expected.png, not in the repo).
- Tests: `oled2_menu_test` — the page has 4 rows; SPI Probe says n/a on the host and selecting it changes nothing (no panel init, no state). The SPI register path only runs on the ESP8266.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.

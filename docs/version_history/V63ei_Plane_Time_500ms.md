# V63ei — Plane time up to 500 ms (slow frame rates to try locking with a low mux)
**Timestamp:** 2026-12-11 14:36 WITA (UTC+08:00)
The owner wants a bigger Plane time range: slower frame rates make it easier to see whether each plane locks to the panel scan with the low-mux pulse.
- **Plane time**: free, then 0.25 ms steps up to 20 ms, 1 ms steps up to 100 ms, 5 ms steps up to **500 ms**. Left from free wraps to 500 ms; right past 500 ms wraps back to free. Shown as "11.50 ms" / "250.0 ms". Moving off a step mark (e.g. a migrated 11.63 ms) snaps to the next mark.
  - Stored as `Settings::plane_t10` in 10 µs units (was `plane_us`, max 20,000 µs), so the Settings size is unchanged. `planeUs()` / `planeTimeStep()` live in oled_2bit_core.h.
  - 2-bit at 500 ms per plane is one full grey frame per second; 4-bit is 2 s.
- Long waits no longer block the ESP: the I2C path's `holdUntil` yields while more than 2 ms remain (the last 2 ms spin, for accuracy). The blocking SPI path yields while the stream is holding and the FIFO is empty. SPI Async was already non-blocking. Plane holds are cycle counts (500 ms × 160 MHz = 80 M cycles, fits in 32 bits).
- /oled2.cfg version 4. Version 2/3 files convert their plane time from µs to 10 µs units (V63eh's version 2 rule for the SPI speed still applies).
- Tests: `oled2_stream_test` checks the step sequence (241 steps from free back to free, every value increasing), the boundaries (20 ms, 100 ms), the snapping, the wrap, the 500 ms limit and the row texts. `oled2_menu_test` checks the version 4 header and the µs → 10 µs conversion.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.

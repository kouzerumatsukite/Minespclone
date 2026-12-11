# V63ek — Mux sync "Park": mux low right after each flush
**Timestamp:** 2026-12-11 14:52 WITA (UTC+08:00)
The owner's idea: a new mux ratio only takes effect when the scan row passes it. So `A8 01` sent while the beam is lower down lets the beam finish the current frame; it then wraps into the 2-row mux and stays there. Sending the low mux right after each flush (mux low → wait → mux high → flush → mux low) parks the panel after every plane. The plane in the buffer is scanned to the end, and the next plane starts from row 0 once the mux goes high again. The owner confirmed on the analyzer that mux sync really does act as a simulated vsync. Accepted risk: the beam can still be mid-flush, which tears at a consistent place.
- **Mux sync: Park** (new, after Pulse; Off → Rewrite → Pulse → Park → Off). Per plane: `A8 3F` + contrast + addressing, the 1024 B, then `A8 (Mux low − 1)`. The next plane waits until **Mux hold** has passed since that park. Time spent outside the transfer (game frame, blocking sends) counts, so it often waits nothing. The first plane of a session does not wait.
  - I2C: `present()` parks after `display()`. On a restart without panel init, `sessionStop` sends `A8 3F` so 1-bit drawing is never stuck at 2 rows.
  - SPI / SPI Async: `PlaneStream::pre_after` puts the mux-low transaction after the tail. `parked` survives `begin()` (blocking sends), and `resetPark()` runs at session start.
  - Plane time holds happen while parked (dark), unlike Pulse.
- **Mux hold** now goes to **20 ms** (was 2 ms): 50 µs steps to 2 ms, then 500 µs, wrapping between 0 and 20 ms; shown as "400 us" / "11.5 ms". In Park mode it should cover the rest of a frame (up to ~11.5 ms at the default 87 Hz) for the beam to be sure to wrap before the next plane.
- The Pulse I2C wait uses `holdUntil` (yields above 2 ms) instead of `delayMicroseconds`. On host builds `holdUntil` returns at once (the mock clock does not run).
- Tests:
  - `oled2_stream_test` decodes Park over two blocking sends: every plane is followed by the `78 00 A8 01` park; the first plane does not wait; the waits between planes are the full hold, except after the 300-tick "game" gap, which only waits the rest. Both line orders, no I2C violations.
  - It also covers the Park row text and wrap, the `muxHoldStep` steps/wrap, and the hold texts.
  - `oled2_menu_test` checks the I2C Park command order per plane (`A8 3F 81 c`, plane, `A8 01`).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.

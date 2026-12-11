# V63eq — Beam Down without the shake: start line one frame after the low mux
**Timestamp:** 2026-12-11 16:17 WITA (UTC+08:00)
With V63ep's Beam Down the owner saw the picture shake up and down. Cause: V63ep sent the start line (`40h|64−N`) in the same transaction as the low mux. A smaller mux ratio only takes effect when the scan reaches its end (the owner's observation), but a start line takes effect at once. So the rest of the frame being scanned was shown shifted by N rows, every plane.
- The start line is now its own transaction, sent one estimated frame after the low mux, once the beam has wrapped into the parked rows:
  - pulse: `A8 (N−1)`, wait, `40|(64−N)`, rest of the hold, then the head `A8 3F 40 …`;
  - park: the plane, `A8 (N−1)`, wait, `40|(64−N)`, then the next head after the hold.
- The wait (`startLineDelayUs`) is the panel refresh estimate (`refreshEstimateHz`: the datasheet's 370 kHz at oscillator 8, ±10 %) × 1.25 + 200 µs, doubled below oscillator 8. At the defaults that is ~14.6 ms.
- If **Mux hold** is shorter than that wait, no start line is sent at all. The parked rows then show the top rows again (the V63en ghost), but nothing shakes. The Mux hold row shows a **"!"** in that case (e.g. "400 us !"), and the session log says which applies and the wait needed.
- SPI / SPI Async: `PlaneStream::mid` / `midLen` / `mid_wait_cycles` (48 B more heap). A park's pending start line survives between blocking sends.
- I2C: the same order with `holdUntil`. In Park mode with game time between frames, the start line often goes out just before the unpark (the CPU is busy drawing meanwhile), so the parked rows can ghost during that time; the SPI Async transport times it exactly.
- Tests:
  - `oled2_stream_test`, with the panel model, for every Mux low 2..16: the start line maps each parked row to its full-mux row. The wait is longer than a frame and within the hold, and is 0 for a 400 µs hold, Beam Up, Rewrite and Off; it doubles at oscillator < 8. "!" appears only when the hold is too short.
  - A pulse and a park stream over two blocking sends: start lines only right after a low mux and at least `mid_wait` later, 4 for pulse, 3 for park (one per gap between parks), no I2C violations.
  - `oled2_menu_test`, I2C Park: with a 400 µs hold no start line is sent; with 20 ms, `7E` precedes each unpark.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.

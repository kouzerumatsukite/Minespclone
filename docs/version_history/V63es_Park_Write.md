# V63es — Mux sync "Park+write": no plane bleed within a scan
**Timestamp:** 2026-12-11 17:01 WITA (UTC+08:00)
The owner sees planes bleed into each other within a single scan, between their brightnesses. Three causes:
1. `81h` takes effect at once while the panel's RAM still holds the previous plane until the flush overwrites it;
2. a flush is longer than a scan, so the beam overtakes the write;
3. a contrast change in the middle of a scan.

Park+write avoids all three by writing only while the panel is parked.
- New **Mux sync: Park+write** (after Park: Off → Rewrite → Pulse → Park → Park+write → Off). Per plane:
  1. wait until the beam has finished the frame after the last park;
  2. with Beam Down, the start line `40|(64−N)`;
  3. **write the plane while parked**: the head is addressing only (`20 00 21 00 7F 22 00 07`), no contrast or mux;
  4. **unpark**: `81 c`, `A8 3F` (+ `40` with Beam Down), all after the write;
  5. stay unparked long enough for the beam to pass row N+2;
  6. **park** with `A8 (N−1)`, which then takes effect at the end of that scan.
  - Each scan shows exactly one plane, written completely, at its own brightness. **Plane time**, if longer, sets the show time (whole extra scans).
- Timing helpers: `parkwGapUs` (park → next write) is 1.25 estimated frames + 200 µs (doubled below oscillator 8), or Mux hold if longer. `parkwShowUs` (unpark → park request) is (N+2)/64 of a 1.25× frame + 300 µs, or Plane time if longer.
- Cost: the panel is dark while each plane is written (I2C ~23 ms, SPI 400 kHz ~73 ms, 4 MHz ~7 ms), so it is dimmer and flickers more on slow transports.
- Applies to I2C, SPI and SPI Async.
  - SPI: `buildDataHead` plus a per-plane unpark transaction (`PlaneStream::unpark`, 72 B each, 288 B more heap) and `show_cycles`. The park and the start line reuse the Park path (`pre_after`, `mid`).
  - The plane-time hold (`hold_cycles`) is 0 in this mode.
- The Mux hold row never shows "!" here (the start line always has time).
- Tests:
  - `oled2_stream_test`: gap more than a frame and at least Mux hold; show time past row N+2 and inside one frame, or Plane time. A 4-plane Park+write stream, with and without Beam Down, decodes to the exact order: [start line], addressing, data, `81 c A8 3F [40]`, `A8 01`. The next write comes at least the gap after the park, the park at least the show time after the unpark; no I2C violations. Mux row wrap and text.
  - `oled2_menu_test`: I2C Park+write sends `7E` (start line), the plane, `81 c A8 3F 40`, `A8 01` per plane.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.

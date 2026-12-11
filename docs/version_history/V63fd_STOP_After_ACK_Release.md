# V63fd — Fix: STOP after the panel lets go of SDA (V63fb capture: no STOP reached the panel)
**Timestamp:** 2026-12-11 21:31 WITA (UTC+08:00)
Hardware: the owner's third capture (V63fb, SPI async, 400 kHz, 0.88 s), decoded with `tools/analyzer_decode.py`.
- **The V63fb block framing works.** 624 of 635 chunks end at "SDA 0, SCL low" as designed. SCL floats high in every gap (about 4 µs after the last clock) and the next chunk continues from there. Data bytes now arrive intact: whole pages decode cleanly, and the panel's RAM shows clean blocks of the test screen.
- **But no STOP ever happened.** Every STOP block went from the last ACK's clock-high straight to SDA high (V63fa introduced this). The panel still pulls SDA low for its ACK until SCL falls, so SDA stayed low through the whole STOP block and through the next START unit's idle phase.
  - So the panel never saw a STOP or a new START. Transactions ran together: data of 698–974 B, page headers taken as pixel data, 454 empty transactions at the panel.
  - The picture is clean blocks written to the wrong places.
- **Fix:** the STOP block is now (0,H) the last ACK's clock, (0,L) SCL low so the panel releases SDA, (0,H) × STOP setup, then (1,H) STOP and bus free. The block boundaries stay as in V63fb.
- **Tests:** the host I2C slave model in `oled2_stream_test` now ACKs like the real panel. It pulls SDA low (wired-AND) one phase after the SCL fall following a byte's 8th bit, until the SCL fall after the ACK clock. With V63fb's STOP the test fails (239 checks: transactions merge); with V63fd every stream, timing and gap test passes, including the 4 gap models.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The cause is confirmed from the hardware capture; not compiled for the ESP or run on hardware yet.

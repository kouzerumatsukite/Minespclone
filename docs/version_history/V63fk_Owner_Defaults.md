# V63fk — The owner's tuned grey setup is the default (a better first impression)
**Timestamp:** 2026-12-11 23:35 WITA (UTC+08:00)
Owner's settings, now `settingsDefault()` (new boards, Reset defaults, and fields an older `/oled2.cfg` lacks):

| Setting | Default | Was |
|---|---|---|
| Demo | 7 Plane bars | 0 Shade bands |
| Bit depth | 2 bit (little flicker at 100 Hz) | 2 bit |
| Plane time | 10.00 ms = 100 planes/s | free |
| Osc freq / Divider | 15 / 1 → ~105 Hz, close to the plane rate | 8 / 1 (~87 Hz) |
| Mux sync | Park, 16 rows (A8 0F) | Pulse, 2 rows |
| Disp offset / Start line | 16 (D3 10) / 48 | 0 / 0 |
| Write order | Bottom pages (page by page; SH1106-compatible) | Top native |
| Release at | page 4 (the middle) | end |
| Precharge 1 / 2 | 2 / 3 | 1 / 15 |
| VCOMH | 00 (brightness steps look right to the owner) | 40 |
| Beam | Up (C0) | Down (C8) |

- **The HUD is the park area.** Mux 16 with display offset 16 and start line 48 makes the 16 parked rows the HUD. The HUD has the same bits in every plane, so a plane mismatch never shows there.
- Unchanged: transport I2C (SPI Clock 10 MHz when SPI is picked), contrasts 255/128/64/32, mux hold 400 µs, Show plane all, single buffer.
- Tests:
  - `oled2_stream_test`: every default field, and each row's text (e.g. "7 Plane bars", "10.00 ms", "Park", "16 rows A8 0F", "16 (D3 10)", "Bottom pages", "page 4", "00", "Up (C0)"; Divider reads "1/1 ~105Hz"). The defaults survive the clamp.
  - `oled2_menu_test`: a grey session with the defaults runs and parks at A8 0F.
  - The older checks now start from the V63fj defaults (`oldDefaults()` in both tests), so they still cover what they were written for.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); not compiled for the ESP here.

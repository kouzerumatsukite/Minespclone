# V63fw — Write order: page by page only ("native" removed)
**Timestamp:** 2026-12-12 09:05 WITA (UTC+08:00)
Owner's request: remove the Top/Bottom native write order so every plane is written page by page.
- `oled_2bit_core.h`: Write order row toggles between forward and reversed pages only. Value 0 (native) from an old /oled2.cfg is clamped to forward pages (same page order); no file version change. `WM_NATIVE` renamed `WM_OLD_NATIVE`.
- `device_oled_2bit_impl.h`: SPI always builds a paged stream; I2C always sends 8 page writes per plane.
- SPI heads are now commands only (≤ 56 B), so their slots shrink from 224 B to 63 B: stream buffer 3,183 B → 2,539 B (−644 B), which also lowers the grey gameplay pool reserve for SPI.
- `buildHead`/`buildDataHead` and the non-paged PlaneStream mode stay in the core for the host stream tests only; the firmware no longer uses them.
- Tests updated: write-order row texts and steps, old native clamps to forward, I2C display counts (8 per plane).
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

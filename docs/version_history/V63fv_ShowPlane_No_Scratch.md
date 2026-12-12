# V63fv — Show plane on I2C without the 1 KB scratch
**Timestamp:** 2026-12-12 08:53 WITA (UTC+08:00)
Owner's note: Show plane only changes what is sent, not the canvas, so the 1,024 B heap scratch is not needed.
- `device_oled_2bit_impl.h`: a hidden plane on I2C is now always sent page by page; each non-HUD page goes out black through one 128 B stack copy (save, clear, send, restore), so the canvas keeps its pixels and `mask_scratch` is gone. With C8h scan (mirrored) the HUD pages are taken at the other end.
- `gameplayHeapReserve()` no longer adds the scratch (4-bit I2C with a hidden plane: 3,120 B instead of 4,160 B).
- Stale comment fixed: the page headers are 8 × 140 = 1,120 B (stream buffer 3,183 B).
- Cost: a hidden plane sent with the single-call write order now takes 8 page writes (extra page-address commands).
- Test: `tests/ui/oled2_menu_test.cpp` also checks a mirrored hidden plane.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

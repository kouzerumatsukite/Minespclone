# V63fy — HUD pages written only when they change
**Timestamp:** 2026-12-12 09:32 WITA (UTC+08:00)
Owner's idea: the HUD is the same in every plane and changes slowly, so the panel RAM can keep it; each plane writes only its 6 game pages.
- `device_oled_2bit_impl.h`: `hudChanged()` = FNV-1a over plane 0's HUD pages, compared with the last HUD sent (reset at each session start). I2C: HUD pages are skipped unless they changed, and then only plane 0 writes them. Blocking SPI: `hud_req` for the next send. Async SPI: `hud_req` (single buffer) or `hud_on_swap` (double buffer: sent with the first plane of the new set).
- `oled_2bit_core.h` (`PlaneStream`): `hud_skip`, `hud_now`, `hud_req`, `hud_on_swap`; a skipped page sends nothing (no header, no data); a request is used by one plane only. Mirrored (C8h) the HUD lies in RAM pages 6-7.
- Effect: 25 % less plane data while the HUD is still (6 of 8 pages); 1,024 B less per 4-bit cycle (4 planes × 256 B).
- Note: with Park/Park+write the release page still counts the 8 write slots, but the two HUD slots now take no time, so a release lands earlier on the clock than before; it may need retuning.
- Tests: stream (HUD pages only on request, once, both mirror states; hud_on_swap after the swap); I2C (8+6+6.. pages when changed, 6 per plane otherwise, no HUD page sent). Older order/timing checks use a test-only hook (`OLED2_TEST_HUD_HOOK`) that writes the HUD with every plane as before.
- Validation: source; host tests `tests/ui/run.sh` rc=0; OLED tests clean under ASan/UBSan; firmware compile and hardware run: not done.

# V63fx — Grey planes 1..3 hold only the game pages (shared HUD)
**Timestamp:** 2026-12-12 09:19 WITA (UTC+08:00)
Owner's idea: the HUD is white or black, so it is the same in every plane; keep it once.
- Layout per set: plane 0 = full 1,024 B (HUD + game; set 0's is the panel buffer), planes 1..3 = 768 B (6 game pages). The HUD pages are buffer pages 0-1 (6-7 when the canvas is stored rotated).
- `device_oled_menu.h`: `OledMenuCanvas` page window (`bindPages`, `pageIn`, `pageRow`): writes outside it are dropped, reads give black; `bindDirect` = all 8 pages as before.
- `oled_2bit_core.h`: `GAME_PAGES`/`GAME_PLANE_BYTES`; `PlaneStream::byteAt` reads a sliced plane's HUD pages from plane 0 of the same set (`sliced`, `game_lo`).
- `device_oled_2bit_impl.h`: planes 1.. allocated at 768 B and bound to the game pages; SPI streams mark them sliced; I2C swaps only the game pages into the panel buffer, so the HUD pages stay plane 0's.
- Heap: 2-bit −256 B, 3-bit −512 B, 4-bit −768 B (single buffer); double buffer saves twice that (set 1 keeps a full plane 0 so its HUD cannot tear). The grey gameplay pool reserve follows (2-bit I2C: 784 B, 4-bit I2C: 2,352 B).
- Tests: sliced stream bytes equal full-plane bytes (both HUD positions, mirrored or not, show masks); windowed canvas drops HUD writes and stays inside 768 B; the menu test reads HUD levels from plane 0. Found by an ASan run: an old 8-byte buffer for the 10 setup commands in the stream test (test-only, fixed).
- Validation: source; host tests `tests/ui/run.sh` rc=0; OLED tests also clean under ASan/UBSan; firmware compile and hardware run: not done.

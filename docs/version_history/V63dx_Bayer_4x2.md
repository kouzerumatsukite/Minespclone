# V63dx — Bayer 4x2
**Timestamp:** 2026-12-11 06:36 WITA (UTC+08:00)
The owner asked for a 4x2 ordered dither in their own order: `1 5 8 4 / 7 3 2 6` for HDDA and the plane renderers, and its transpose `1 7 / 5 3 / 8 2 / 4 6` for the vertical sweep.
- New OLED output mode **"4x2 Bayer"**, appended as index 13 (OLED modes 13 → 14), so every board's saved output mode keeps its meaning. TFT modes are unchanged.
- `render_output.h`: `DITHER_BAYER42` (4 wide × 2 tall) and `DITHER_BAYER24` (2 wide × 4 tall, the transpose; not a menu entry).
- `device_oled_screens.h`: `bayer42Value(col, row)` reads the order from one packed constant (`0x51263740`, rank − 1 per cell); `ditherPixelMode` modes 6 and 7. Tone → 9 levels as `(t * 9) >> 8`, so black lights no cell and white (top tone 254 after the gamma) lights all 8.
- `device_ui_oled.h`: the gameplay dither picks `DITHER_BAYER24` when the 4x2 mode is on and V-Sweep renders. This is read per strip, so changing the renderer in the menu applies on the next frame.
- `tools/oled_modes_sheet.py`, `tools/output_modes_sheet.py`: name list updated.
- Test: new `tests/cpp/bayer42_test.cpp` (in `tests/ui/run.sh`): the matrix cell by cell against the owner's order; for all 256 grey levels the lit cells of a tile are exactly ranks 1..n (n never decreasing, at tile offsets too); all 9 levels occur; black 0 cells, white 8 — for both orientations.
- Host gameplay render (`tools/oled_gameplay_check.cpp` with the renderer forced): 4x2 Bayer lights 2,832 / 6,144 body pixels with HDDA and 2,822 with V-Sweep (4x4 Bayer: 2,857); the HDDA and V-Sweep frames differ in 29,728 of 131,072 preview pixels.
- Not changed, noticed: the 8x8 / 4x4 / 2x2 Bayer modes use `(t + 1) >> k`, and the gamma tops out at tone 254, so at brightness 0 pure white leaves one threshold cell dark (2x2: 3 of 4 lit).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.

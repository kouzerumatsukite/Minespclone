# V63go — OLED Shade: 4x2 Bayer, one level per face
**Timestamp:** 2026-12-12 21:31 WITA (UTC+08:00)
Owner's request: OLED Display Settings > Output Mode > Shade should be sharper and more obvious. It should use only
the 4x2 Bayer (with the transposition as in the 4x2 output mode), one face brightest, the next -1, the next -2, and
the sky dark.

## What changed
- Shade (OLED output mode 5) uses `DITHER_BAYER42` instead of the 4x4 Bayer. While V-Sweep renders, the existing rule
  in device_ui_oled.h switches it to the transposed 2x4 (`DITHER_BAYER24`), as for the 4x2 output mode.
- Face greys come from a new table `style_shade_oled = {255, 200, 152, 88}` (top, X side, Z side, bottom) instead
  of the shared `style_face_mul` (255, 210, 174, 134). Each grey sits in the middle of one 4x2 level after the
  dither's mild gamma, so each face is one exact pattern:

  | Face | Dots in each 4x2 tile |
  |---|---|
  | Top | 8/8 (solid) |
  | X side | 6/8 (brightest −1) |
  | Z side | 4/8 (−2) |
  | Bottom | 2/8 (−3) |

  The levels hold at OLED brightness −1..+1. Top and X side also hold at +2.
- The sky was already black for every non-texture style (`renderSky`), so it stays dark.
- TFT "1x1x1 Shaded" keeps `style_face_mul`, so the TFT is unchanged.
- In grey (multi-bit) gameplay, Shade also uses the 4x2 thresholds between the grey levels.

## Validation
- Source.
- Host tests: `tests/ui/run.sh` rc=0, including the new `shade_mode_test`. It checks the mode's dither, the dot count
  per face at brightness −1/0/+1 in both 4x2 and 2x4, that the sky is black, and that TFT Shaded is unchanged.
- Preview rendered through desktop/device_host.h (4x4 Bayer vs Shade, HDDA and V-Sweep).
- Not compiled for or run on hardware.

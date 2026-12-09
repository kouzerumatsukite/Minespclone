# V63bg — HUD: separator line removed, both text rows one pixel lower, boxes one row taller
**Timestamp:** 2026-12-09 06:36 WITA (UTC+08:00)
OLED gameplay HUD: the line at row 15 is gone; the top row (network / FLASH FULL, fps) is drawn at y=1 and the second row (slots, block, heap) at y=9. The inverted boxes keep their top edge and grow one row down: FLASH FULL rows 0..7 (was 0..6), low-heap rows 7..15 (was 7..14). Version V63bg. Includes V63bf (whose y=0 top row this replaces).
Validation: source; host OLED preview checked (`12_gameplay_low_heap`, `13_gameplay_flash_full`); UI goldens and `oled_gameplay_check.sh` pass; firmware compile and hardware not run.

Files: device_oled_screens.h (gameHud), firmware_version.h.

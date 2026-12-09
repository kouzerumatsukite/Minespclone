# V63bh — low-heap HUD box: rows 8..15
**Timestamp:** 2026-12-09 06:38 WITA (UTC+08:00)
OLED gameplay HUD: the inverted low-heap box is one row shorter and one row lower, rows 8..15 (was 7..15), so it no longer touches the top text row. Text positions unchanged (y=1 / y=9). Version V63bh. Includes V63bg.
Validation: source; host OLED preview checked (`12_gameplay_low_heap`); UI goldens and `oled_gameplay_check.sh` pass; firmware compile and hardware not run.

Files: device_oled_screens.h (gameHud), firmware_version.h.

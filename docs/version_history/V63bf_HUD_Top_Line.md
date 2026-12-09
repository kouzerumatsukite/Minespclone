# V63bf — HUD top line one pixel higher
**Timestamp:** 2026-12-09 06:32 WITA (UTC+08:00)
OLED gameplay HUD: the top line (network or FLASH FULL alert on the left, fps on the right) is drawn at y=0 instead of y=1. The alert's inverted box keeps its size (rows 0..6), so it now has one dark row below the text instead of one above. Second line unchanged (y=8). Version V63bf. Includes V63be.
Validation: source; host OLED preview checked (`13_gameplay_flash_full`); UI goldens, `log_limit_test` and `oled_gameplay_check.sh` pass; firmware compile and hardware not run.

Files: device_oled_screens.h (gameHud), firmware_version.h.

# V63br — splash tweaks: TFT terrain and bigger title, brighter OLED cube top
**Timestamp:** 2026-12-09 18:40 WITA (UTC+08:00)
TFT splash: a dim terrain skyline (same 16-column profile as the OLED one, 5 px steps, dark green grass line over speckled dark dirt) fills the bottom behind the last two text lines; "MINESPCLONE" now uses the bigger Nx8 font. OLED splash: the mini isometric cube is shaded top brightest (solid), left face 50% dither, right face 25% dither. Version V63br. Includes V63bq.
Validation: source; TFT splash rendered from the real `drawSplashScreen()` in the host mock, OLED from `tools/oled_screens_preview.sh` (`0_splash`); UI goldens and `oled_gameplay_check.sh` pass; SSD1306 branch first compiled by the firmware build; hardware not run.

Files: device_ui.h (drawSplashScreen), device_oled_screens.h (splashBlock), firmware_version.h, tools/oled_screens_preview.cpp.

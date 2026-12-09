# V63bp — version in the splash title
**Timestamp:** 2026-12-09 18:21 WITA (UTC+08:00)
The boot splash now shows the firmware version in its title: OLED line "MINESPCLONE V63bp" (centred, y=20), TFT "MINESPCLONE V63bp" in place of the stale "Version v61q". Both come from `MINESPCLONE_VERSION`, so they follow every bump. Version V63bp. Includes V63bo.
Validation: source; host UI tests and `tools/ui_capture.cpp` build (the splash is compiled there but not captured); firmware compile and hardware not run.

Files: device_ui.h (drawSplashScreen), firmware_version.h.

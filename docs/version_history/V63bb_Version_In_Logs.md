# V63bb — firmware version in the logs
**Timestamp:** 2026-12-08 23:55 WITA (UTC+08:00)
New `firmware_version.h` (`MINESPCLONE_VERSION`, bumped with every delivered version). The version appears in `[BOOT] Minespclone V63bb (built <date> <time>) | Reset reason: ...`, `[ESP8266] Minespclone V63bb | Initializing ...`, `[ESP8266] V63bb Ready! ...`, every flash session log header, and `[UI] V63bb gameplay started ...`, so each capture or saved log names its build. The build date/time tells apart two flashes of the same version. Includes V63ba.
Validation: source; UI goldens pass (OLED golden updated for the gameplay-start line only); `tools/oled_gameplay_check.sh` passes; firmware compile and hardware not run.

Files: firmware_version.h (new), platform_flash.h, device_diagnostics.h, device_app.h, device_ui.h, tests/ui/golden/menu_snapshot_oled.txt.
Rule: bump MINESPCLONE_VERSION in firmware_version.h with every delivered version.

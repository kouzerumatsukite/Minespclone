# V63dr — Trace and Restart
**Timestamp:** 2026-12-10 22:08 WITA (UTC+08:00)
From the owner's capture of an Experimental > Factory reset on V63dp (2026-12-10 21:56): it worked (LittleFS reformatted, `used 16384 / 2072576 B`; EEPROM defaults written; `Software/System restart`, previous stage `MENU_INPUT`), and the same boot found the OLED board on D2/D1 (`SSD1306 on the I2C default pins (SDA 4, SCL 5, 0x3C)`). Free heap when ready: 21,984 B. The capture was flooded with `[TRACE] Stage: MENU_RENDER`, one per OLED redraw.
- `device_diagnostics.h`: `[TRACE] Stage:` prints only when the stage differs from the last one printed (`last_logged_stage`). Loud stages alternate with quiet loop stages (`setStageQuiet`), so the old check against `current_stage` printed MENU_RENDER again after every loop. The RTC breadcrumb (crash stage) still follows every change; a failed RTC write still prints.
- Others > **Reset** is now **Restart** (`menu_name_restart`; the log line says "Restart from the menu"), so it is not confused with the resets in Experimental. Item id and action unchanged.
- `docs/DEVELOPMENT.md`: hardware-checked items (OLED on D2/D1, factory reset, Benchmark PX1-K) and an updated waiting list.
- Noted from the capture, not changed: OLED menu render leaves about 1.9 KB of stack at its deepest (`STACK_PROBE_MENU_RENDER after=1872 B`); the boot before the reset had `free=18568 max block=14216` (24% fragmentation) after 105 s.
- Tests: `others_menu_test` checks MENU_RENDER prints twice (not six times) across five render/quiet loops and a page change. Goldens: Others row 2 label "Restart".
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet flashed.

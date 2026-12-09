# V63cq — Old-build compatibility removed

- **Timestamp:** 2026-12-10 06:48 WITA (UTC+08:00)
- **Why:** owner has no legacy boards and no soldered wiring; earlier formats can be refused.
- **Removed:** D6/D4 OLED probe (`device_platform.h`, `display_mode.h`), pre-seed world metadata (`types.h`, `storage.h`), `opts.cfg` v1/v2 (`device_ui.h`), old renderer EEPROM codes and the one-time preset migration (`device_session.h`); README wiring table.
- **Kept:** terrain generator versions; `MINESPCLONE_SSD1306_MENU*` build flags.
- **Tests:** `display_detect_test` (swapped D6/D4 panel not detected), `log_limit_test` (v2 options ignored).
- **Validation:** source ✅ · host tests ✅ · firmware compile ⬜ · hardware ⬜.

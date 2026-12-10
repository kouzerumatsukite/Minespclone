# V63ct — Others page: About, Experimental, Reset

- **Timestamp:** 2026-12-10 07:41 WITA (UTC+08:00)
- **Menu:** `menu_database.h` (pages/items appended), `menu_pages.h`, `menu_tft_descriptions.h`, `device_session.h` (two states appended).
- **About:** `menu_about_text` in `device_ui.h`; `device_log.h` `LogReader` reads built-in texts (`:about`); titles in `device_ui.h`, `device_ui_oled.h`; TFT position counter in `device_ui_tft.h`.
- **Reset:** `maOtReset` flushes the log and calls `ESP.restart()`.
- **Tests:** new `tests/ui/others_menu_test.cpp`; goldens updated; harness/tool state lists extended; mock `ESP.restart()` counts.
- **Validation:** source ✅ · host tests ✅ · firmware compile ⬜ · hardware ⬜.

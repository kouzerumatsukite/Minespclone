# V63cu — Experimental: three resets with confirmation

- **Timestamp:** 2026-12-10 07:51 WITA (UTC+08:00)
- **Menu:** Experimental rows Reset settings / Reset settings+logs / Factory reset; shared `MENU_PAGE_ERASE_CONFIRM` (Cancel, Erase) with `STATE_MENU_ERASE_CONFIRM`; ids appended.
- **Code:** `device_ui.h` `menu_erase_level`, `menuEraseAsk`, `menuEraseAndRestart`; `device_session.h` `CONFIG_EEPROM_BYTES`.
- **Tests:** `others_menu_test` extended; mock `LittleFS.format()`/`end()`; harness lists; goldens updated.
- **Validation:** source ✅ · host tests ✅ · firmware compile ⬜ · hardware ⬜.

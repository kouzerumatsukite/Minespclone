# V63cs — device_ui.h split; OLED highlight centred after going back

- **Timestamp:** 2026-12-10 07:23 WITA (UTC+08:00)
- **New files:** `device_ui_tft.h`, `device_ui_oled.h`, `device_log.h`, `device_player.h` (moved code, unchanged); `device_ui.h` keeps the shared part and includes them in order.
- **Fix:** `menu_scroll_direction` reset to 0 on page enter/leave and Wi-Fi sub-screen returns; `device_oled_menu.h` comment documents the three cases.
- **Tests:** new `tests/ui/menu_back_center_test.cpp` (in `run.sh`).
- **Docs/tools:** `AGENTS.md` names the new files; `tools/gen_code_map.py` describes them.
- **Validation:** source ✅ · host tests ✅ · firmware compile ⬜ · hardware ⬜.

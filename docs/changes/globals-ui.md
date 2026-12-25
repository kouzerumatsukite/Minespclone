---
title: Refactor Phase 5, ui menu and Wi-Fi globals in structs
summary: The menu model and Wi-Fi manager globals are now `MenuState g_menu` and `WifiUiState g_wifi_ui`; no behaviour change. Host tests pass, IRAM unchanged, espemu gameplay frame time unchanged.
---
Refactor v2 Phase 5, ui module (part 1). In `ui/menu_model.h`, 28 file-scope variables (menu console, dirty flags,
log paths and file list, status snapshot, live console rows, memory-diag and memory-view page state, TFT status page)
moved into `struct MenuState` / `g_menu`. In `ui/wifi_manager.h`, 18 variables (scan state, results, keyboard and
caret state, clear-armed, password visibility) moved into `struct WifiUiState` / `g_wifi_ui`. Readers updated in the
other ui files, app, and the host tests. The OLED menu canvas and marquee state (`device_ui_oled.h`) are not grouped yet.
`docs/REFACTOR_V2.md` now lists what render state stays ungrouped and why.

## Validation
- source written: yes
- host tests: `bash tests/ui/run.sh` and `bash tests/cpp/run.sh` pass
- firmware compile: nosdk8266 vs the render-only build: `.text` -8 B, `.data` +48 B, `.bss` -32 B. Arduino ESP8266: IRAM 32,627 B unchanged, `.data` +48 B, `.bss` -40 B, flash -560 B.
- emulator: nosdk image reaches gameplay (147.9 ms frame vs 147.8 ms on main). The Wi-Fi keyboard, saved-log viewer and an edited world after reset were not exercised.
- hardware: not run.

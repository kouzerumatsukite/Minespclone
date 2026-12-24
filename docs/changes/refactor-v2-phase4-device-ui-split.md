---
title: Refactor v2 Phase 4, device_ui.h split into parts
summary: Split firmware/minespclone/src/ui/device_ui.h (2,378 lines) into menu_model.h, log_viewer.h, menu_settings.h, wifi_manager.h and menu_input.h, and moved the heap tracker to device_mem_view.h. Code order changes; tests/ui goldens unchanged, nosdk8266 sections equal except .bss +8 B.
---
Refactor v2 Phase 4 (see docs/REFACTOR_V2.md), `device_ui.h` part, with the cut points the owner chose for D6. Unlike the other four splits this one reorders code, because the old file interleaved its groups.

| Part | Content |
| --- | --- |
| `menu_model.h` | `DeviceMenuItem`, menu and status state, TFT status footer, `menuSetItem`, page/state maps, descriptions, pool and view hints (includes the log headers in its middle) |
| `log_viewer.h` | saved-log viewer, scrolling, log-file window, About screen |
| `menu_settings.h` | `MenuInput` / `MenuSetting`, per-row value and action functions, `menu_settings[]`, `menuSettingFor`, `menuBuildItems` |
| `wifi_manager.h` | Wi-Fi manager state, scan, connect, password keyboard actions, page input |
| `menu_input.h` | page enter/leave, descriptor actions, `handleMenuAction`, serial remote, `updateMenuInput` |
| `device_mem_view.h` | now also starts with the heap tracker (`memDiagTrack`, `memDiagSample`, `memDiagReset`, `menuOpenMemDiag`, `memDiagTick`) |
| `device_ui.h` | keeps the includes, `menuLogSelectionHint`, `menuTitleForState`, `menuRenderDiagFinish`, splash, caret blink, `renderMenuScreen`, `renderFrame` |

No function body changed. Two forward declarations (`memDiagTick`, `menuOpenMemDiag`) were added in `menu_model.h` because the tracker is defined later. `tools/gen_code_map.py` and the Menu changes rule in `AGENTS.md` list the new files.

## Validation
- host tests: `bash tests/ui/run.sh` (menu goldens unchanged).
- firmware compile: nosdk8266 only, see the PR description for section sizes. Arduino and nonos8266 are left to CI.
- hardware: not flashed; needs one board boot.

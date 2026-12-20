---
title: Move Horiz Size to Engine Settings, raise ESP8266 pool/window limits, and report max loadable slots
summary: Move Horiz Size into Engine Settings, raise ESP8266 limits from 48x48/144 slots to 96x96/252 slots, and report live max loadable pool slots on Slab Pool and Horiz Size.
---
- **`firmware/minespclone/menu_pages.h` & `device_ui.h`**: moved `Horiz Size` (`MENU_ITEM_NEW_WORLD_HORIZ_SIZE`) from New World (now 6 rows) to Engine Settings right after `Slab Pool` (now 8 rows), and persisted `cfg.cols_xz` immediately via `saveConfig()` on adjustment.
- **`device_ui.h` (`menuPoolCapacity`, `menuPoolHint`, `menuLogSelectionHint`, `maEnPool`, `maNwSize`)**: added live reporting of how many pool slots can actually be loaded right now (`min(heap_slots, window_limit, manual_cap)`) using the same heap-floor and display-reserve math as `resetPoolAndGrid()`, shown in the TFT/OLED description box under the cursor and logged on selection/adjustment. Also switched `menuLogSelectionHint()` to match by item ID instead of hardcoded cursor indices.
- **`firmware/minespclone/types.h` & `desktop/device_host.h`**: raised the ESP8266 / `ENGINE_SMALL_POOL` limits from `MAX_COLS_XZ = 6` (`48x48`) and `MAX_POOL_SLOTS = 144` to `MAX_COLS_XZ = 12` (`96x96`) and `MAX_POOL_SLOTS = 252` (keeping `PoolSlot = uint8_t` with `INVALID_SLOT = 255` and `MAX_MANUAL_POOL = 252`), and matched the simulator's ESP8266 RAM profiles (`RAM_ESP8266_NOWIFI` / `RAM_ESP8266_WIFI`) so high-DRAM targets like `nosdk8266` can use wider windows and larger pools.

## Validation
- **Host tests:** `bash tests/ui/run.sh` (with updated `tests/ui/ui_harness.cpp` and `tests/ui/golden/`), `bash tools/oled_gameplay_check.sh`, `display_detect_test`, `residency_predict_test`, and `streaming_failure_test` (`-DENGINE_SMALL_POOL`) all passed.
- **Firmware compile / hardware:** not compiled or flashed in this environment (no `xtensa-lx106-elf-gcc` / `arduino-cli` installed).

# V63ga — Others > Memory diag (live heap monitor)
**Timestamp:** 2026-12-12 11:53 WITA (UTC+08:00)
Owner's request: a realtime heap monitor in Others > Memory diag, with bars and % of the most free heap.
- New menu item `MENU_ITEM_OTHERS_MEMORY` ("Memory diag", after About). Select opens it; Left/Right reset peak and lowest to the current value; Select returns.
- Shows free heap, largest free block and lowest free heap, each in B with a bar and % of the peak free heap (the most seen since boot or the last reset), plus peak, free stack (loop task) and heap fragmentation. Refreshed every 250 ms.
- `memDiagTrack()` runs at the top of every `appLoop`, so the lowest value also catches dips during gameplay.
- TFT: header + 3 coloured bars; every refresh repaints only the values and bars (no header redraw, no flicker). OLED: title band with the peak, then Free / Block / Low rows with 3 px bars and a Stack / Frag line.
- `device_platform.h`: `platformMaxFreeBlock`, `platformHeapFragPct`, `platformFreeStack` (ESP8266 calls; ESP32: `getMaxAllocHeap`, fragmentation from free vs largest block, task stack high-water mark).
- Tests: `others_menu_test` opens, tracks, refreshes, resets and closes the diag on TFT and OLED; menu snapshots updated for the new row. Host preview: `memory_diag_preview_V63ga.png`.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

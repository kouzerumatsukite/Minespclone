# V63bi — OLED screen preview renders full frames (interlace off)
**Timestamp:** 2026-12-09 06:41 WITA (UTC+08:00)
`tools/oled_screens_preview.cpp` rendered its gameplay frames with the default config, where interlace is on, so a single still frame had every second line black. The preview now switches interlace off before rendering (`11_gameplay`, `12_gameplay_low_heap`, `13_gameplay_flash_full` and the TFT mode frames). Tool-only change; firmware code is the same as V63bh apart from the version string. Version V63bi. Includes V63bh.
Validation: host preview regenerated and checked; firmware compile and hardware not run.

Files: tools/oled_screens_preview.cpp, firmware_version.h.

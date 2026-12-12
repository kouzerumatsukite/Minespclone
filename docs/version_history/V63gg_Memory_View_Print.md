# V63gg — Memory view: print to log, menu polish
**Timestamp:** 2026-12-12 15:50 WITA (UTC+08:00)
Owner's requests: drop the colon in "Peak free:", make the OLED menu highlight one pixel taller, and print Memory view to the log (current page or all pages) from the Select menu.
- Every page's Select menu now has **Print page to log** and **Print all to log**. One line per row: `[MEMVIEW] <page> | <label> = <value>, <pct>%` (text rows without the %), after a header line with the version and uptime. The [MEMVIEW] tag is not a filtered category, so it always reaches the log.
- "Peak free" without the colon (the only label that had one).
- OLED menu highlight is 10 px tall (was 9).
- The Log page menu has 8 rows now, so both menus scroll: at most 7 rows on the TFT and 5 on the OLED, the window follows the cursor, a thumb shows the position.
- Tests: `others_menu_test` checks the Heap menu order, Print page (Heap lines only) and Print all (every page), the label text, and the Log menu window at the end and after wrapping. Preview: `memory_view_menu_V63gg.png`.
- Review fixes (second Claude's review of V63ge): the Firmware page used `ESP.getFlashChipRealSize()`, which the ESP32 core lacks: now `platformFlashChipSize()` (ESP32: `getFlashChipSize()`). Same kind of break, older: `platformHeapTraceP` called `getMaxFreeBlockSize()` on ESP32 too: now `getMaxAllocHeap()` there. The Heap page shows "This view" (the rows the view keeps on the heap while open, about 650 B), since the free and lowest numbers include them. DEVELOPMENT.md "Next up" no longer starts with the stale "Flash V63cj" item.
- IRAM check against the owner's V63ga map: `_text_end − _text_start` = 32,437 B, the section sizes give 32,435 B (2 B of alignment); still to compare on the board.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

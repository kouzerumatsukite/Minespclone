# V63gd — Memory view: six pages, scroll, per-page menu
**Timestamp:** 2026-12-12 15:16 WITA (UTC+08:00)
Owner's request: Left/Right switch pages of memory use by category, each page scrollable, % and bytes; Select opens a small menu with the page's own options (Heap: reset peak/lowest).
- New `device_mem_view.h` (included after `device_ui_oled.h`). Pages: Heap, World pool, Log, Display, Render, Firmware. Header "MEMORY VIEW" + "n/6", caption "< page >", rows below; Up/Down scroll (scrollbar when a page does not fit).
  - Heap: free heap, largest block, lowest free (bars vs the peak free heap), peak, stack, fragmentation, heap total.
  - World pool: chunk pool bytes, slots used, slot size, region cache, grey reserve (bars vs the heap total).
  - Log: format (PX1 / Text), PX1 writer, console history, logs on flash, flash free.
  - Display: grey session (bits, transport), grey planes, SPI stream, SPI DMA (ESP32), grey total, OLED preview framebuffer.
  - Render: edge buffers, dither errors (heap); strip, palette, sweep, columns (static sizes).
  - Firmware: version, build date/time, sketch (bar vs sketch + free sketch space), flash chip, LittleFS used, IRAM used/free, DRAM static, heap total, CPU MHz.
- Select: page menu (Heap: Reset peak/lowest; every page: Close Memory view, Cancel). Up/Down move, Select runs, Left/Right close it.
- Allocation bars use the heap total (`platformHeapTotal`: 0x3FFFC000 − `_heap_start` on the ESP8266); IRAM and DRAM static come from the linker symbols (`_text_start/_text_end`, `_data_start/_heap_start`).
- The rows (about 650 B) are on the heap only while Memory view is open; no static DRAM added. `MenuConsole::heapBytes`, `oled2::heapPlaneBytes/heapStreamBytes/heapDmaBytes` added.
- Next: V63ge PX1 window "Off" (text logs), V63gf log compress / recompress / uncompress with progress bars.
- Tests: `others_menu_test` walks all 6 pages on both displays (rows valid, scroll to the end and back, draw), the menu (reset, cancel, close by Left/Right, close Memory view frees the rows); also clean under ASan/UBSan. Preview: `memory_view_pages_V63gd.png`.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

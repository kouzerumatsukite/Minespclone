<!-- FIRMWARE_RELEASE_SUMMARIES_START -->
# V63gh — OLED Memory view menu stays out of the yellow band
**Timestamp:** 2026-12-12 16:18 WITA (UTC+08:00)
Owner's report (V63gg preview): the OLED Select menu box reached into the yellow band (rows 0..15).
- The OLED menu shows 4 rows at a time (box 43 px, rows 19..63, top border at row 19); the rest scroll with the cursor as before. It was 5 rows (53 px, from row 10). The TFT keeps 7.
- Test: the box's top border is below row 16; the window follows the cursor with 4 rows. Preview: `oled_menu_V63gh.png`.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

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

# V63gf — Convert logs: compress / recompress / uncompress with progress bars
**Timestamp:** 2026-12-12 15:38 WITA (UTC+08:00)
Owner's request (step 3 of 3): compress all, compress selected, recompress, uncompress; a progress screen with an all-files line ("done/total" files, bytes, %) and a current-file line (bytes processed / total, %); stacked bars [1] output written, [2] source read, [3] total (grey).
- New `device_log_convert.h` (`logconv`): a job runs a slice per loop (15 ms or 48 chunks). Each file goes to `/logs/convert_tmp.px1|.txt`; PX1 output is decoded back and checked (text length + FNV-1a) before the original is removed and the new file takes its name (same session number, new extension). Recompress keeps the original when the new file is not smaller. The open session is never touched; a damaged or version-1 .px1 is skipped; the job stops before flash drops under the 128 KB log reserve. PX1 choice for the job: the smallest output whose writer fits a third of the free heap.
- Menu: Log storage > **Convert logs** (new page): Compress all, Compress selected, Recompress all, Uncompress all, Back. "Compress selected" opens Saved logs in pick mode (title PICK A LOG): a .txt is compressed, a .px1 recompressed. Saved logs now show each file's extension.
- Memory view > Log page Select menu: the same four actions (the view closes, the progress screen opens).
- Progress screen (TFT and OLED): op and PX1 window, all files n/total with bytes and %, current file with bytes and %, stacked bars (OLED: solid / checkered / track line), output written; then Done / Stopped / Failed with the reason, total in -> out, kept and skipped. Select stops the job, then closes the screen.
- Fix during development: a page holds at most 8 rows (fixed arrays in the menu builder); Log storage with the four rows had 11 and overflowed the stack in the host harness, hence the sub-page.
- New AppState `STATE_MENU_LOG_CONVERT` (20; diagnostics mapping updated).
- Tests: new `tests/ui/log_convert_test.cpp` (in run.sh): compress all, recompress with less heap (keeps originals that do not shrink), uncompress all (same bytes), picked file only, cancel mid-file (original kept, no temp file), start from Memory view, nothing-to-do result, open session untouched; also clean under ASan/UBSan. Snapshots updated. Preview: `log_convert_preview_V63gf.png`.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

# V63ge — PX1 window "Off": plain text logs, no compressor heap
**Timestamp:** 2026-12-12 15:24 WITA (UTC+08:00)
Owner's request (step 2 of 3): make logs plain .txt to free the compressor's heap.
- Log storage > PX1 window now cycles 256 / 512 / 1024 / 2048 B, Auto, **Off**. Off: every new session is `/logs/session_NNNNNN.txt`, no PX1 writer is allocated (`logPx1Choose` returns false; the serial log says "PX1 window Off: this session is plain text").
- The live hint on the row says so with the free heap; the static description mentions Off. Memory view > Log shows the window setting.
- `/logs/opts.cfg` version 8 can store Off (index count + 1); v3–v7 files load as before and cannot carry Off.
- Next: V63gf log compress / recompress / uncompress with the progress screen.
- Tests: `log_limit_test` saves and reloads Off, checks a session is .txt with no writer and its text, and that a v7 file with the Off index falls back to Auto; menu snapshot updated for the new description.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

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

# V63gc — Memory view layout (owner's tweaks)
**Timestamp:** 2026-12-12 14:46 WITA (UTC+08:00)
- Title "MEMORY VIEW" on both displays.
- OLED rows use the TFT's names (Free heap, Largest block, Lowest free): name left, value right-aligned before the %, % at the right edge; bottom line "Stack N B" left, "Frag N%" right (was "Stk").
- TFT: "Peak free:" left with its value right-aligned; "Stack N B" left, "Frag N%" right-aligned.
- Host preview: `memory_view_preview_V63gc.png`.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

# V63gb — Memory diagnostics crash fix (Exception 3) + rename
**Timestamp:** 2026-12-12 13:40 WITA (UTC+08:00)
Owner's hardware run of V63ga: opening Others > Memory diag rebooted the board with Exception (3), EPC1 0x40218bb9 in `deviceOledScreens::titleBand`, EXCVADDR 0x402b4d30 = `renderOledMemDiag()::__pstr__` (decoded with the owner's V63ga .elf).
- Cause: V63ga passed flash strings (`platformFlashP`) straight to the text drawing code (OLED `titleBand`, `drawTextClipped`; TFT `menuTftHeader`, `menuFontTextTftRaw`), which reads RAM byte by byte; a byte read from flash faults on the ESP8266. On the host flash and RAM are the same memory, so the tests passed.
- Fix: every such text is copied to a stack buffer with `platformFlashCopy` first (OLED and TFT).
- New lint in `tests/ui/run.sh`: fails on a flash string passed straight to a RAM text function, or a table of `platformFlashP` pointers. It flags all 5 V63ga lines.
- Menu item renamed "Memory diagnostics" (owner's request); screen titles are "MEMORY".
- Owner's V63ga map: DRAM static 44,564 B (−4 B vs the old build); IRAM 32,435 B of 32,768 B (+352 B: **333 B free**); flash +4,424 B.
- Validation: source; host tests `tests/ui/run.sh` rc=0 (lint passes, snapshots updated for the new name); firmware compile and hardware run: not done for V63gb.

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

# V63fz — SPI stream buffer 2,539 B → 1,778 B
**Timestamp:** 2026-12-12 11:36 WITA (UTC+08:00)
Owner picked option 3 (shrink the grey stream buffer).
- The 480 B setup slot is gone: `sendSetup` builds the clean state + setup on the stack (133 B) and sends it as 3-5 transactions of up to 12 command bytes, cut only between commands (`ssd1306CommandLen`, `setupChunkLen`). It is sent only at session start and on setup changes.
- Every slot is now its real worst case at 80 MHz (the START/STOP/idle holds grow with the clock): head 84 B, tail 35, mux pulse 63, start line 56, unpark 84, page header 119. Caps moved to `oled_2bit_core.h`.
- Bug fixed (from V63fw): the 63 B head slot was too small at 40 and 80 MHz with the mux pulse and start line (70/84 B), so those settings were refused ("do not fit the stream buffers"). Both are above the panel's 11.43 MHz limit.
- Correction: the unpark is sent with every plane (Park/Park+write), so it stays in the buffer; I had said otherwise.
- Heap: stream buffer 1,778 B (−761 B). 4-bit SPI: 4,082 B single, 7,410 B async double (plus allocator overhead).
- Tests: every slot fits at every listed SPI clock; the setup chunks cover the list, cut at command boundaries, and reach a simulated panel as the same command bytes.
- Validation: source; host tests `tests/ui/run.sh` rc=0; OLED tests clean under ASan/UBSan; firmware compile and hardware run: not done.

# V63fy — HUD pages written only when they change
**Timestamp:** 2026-12-12 09:32 WITA (UTC+08:00)
Owner's idea: the HUD is the same in every plane and changes slowly, so the panel RAM can keep it; each plane writes only its 6 game pages.
- `device_oled_2bit_impl.h`: `hudChanged()` = FNV-1a over plane 0's HUD pages, compared with the last HUD sent (reset at each session start). I2C: HUD pages are skipped unless they changed, and then only plane 0 writes them. Blocking SPI: `hud_req` for the next send. Async SPI: `hud_req` (single buffer) or `hud_on_swap` (double buffer: sent with the first plane of the new set).
- `oled_2bit_core.h` (`PlaneStream`): `hud_skip`, `hud_now`, `hud_req`, `hud_on_swap`; a skipped page sends nothing (no header, no data); a request is used by one plane only. Mirrored (C8h) the HUD lies in RAM pages 6-7.
- Effect: 25 % less plane data while the HUD is still (6 of 8 pages); 1,024 B less per 4-bit cycle (4 planes × 256 B).
- Note: with Park/Park+write the release page still counts the 8 write slots, but the two HUD slots now take no time, so a release lands earlier on the clock than before; it may need retuning.
- Tests: stream (HUD pages only on request, once, both mirror states; hud_on_swap after the swap); I2C (8+6+6.. pages when changed, 6 per plane otherwise, no HUD page sent). Older order/timing checks use a test-only hook (`OLED2_TEST_HUD_HOOK`) that writes the HUD with every plane as before.
- Validation: source; host tests `tests/ui/run.sh` rc=0; OLED tests clean under ASan/UBSan; firmware compile and hardware run: not done.

# V63fx — Grey planes 1..3 hold only the game pages (shared HUD)
**Timestamp:** 2026-12-12 09:19 WITA (UTC+08:00)
Owner's idea: the HUD is white or black, so it is the same in every plane; keep it once.
- Layout per set: plane 0 = full 1,024 B (HUD + game; set 0's is the panel buffer), planes 1..3 = 768 B (6 game pages). The HUD pages are buffer pages 0-1 (6-7 when the canvas is stored rotated).
- `device_oled_menu.h`: `OledMenuCanvas` page window (`bindPages`, `pageIn`, `pageRow`): writes outside it are dropped, reads give black; `bindDirect` = all 8 pages as before.
- `oled_2bit_core.h`: `GAME_PAGES`/`GAME_PLANE_BYTES`; `PlaneStream::byteAt` reads a sliced plane's HUD pages from plane 0 of the same set (`sliced`, `game_lo`).
- `device_oled_2bit_impl.h`: planes 1.. allocated at 768 B and bound to the game pages; SPI streams mark them sliced; I2C swaps only the game pages into the panel buffer, so the HUD pages stay plane 0's.
- Heap: 2-bit −256 B, 3-bit −512 B, 4-bit −768 B (single buffer); double buffer saves twice that (set 1 keeps a full plane 0 so its HUD cannot tear). The grey gameplay pool reserve follows (2-bit I2C: 784 B, 4-bit I2C: 2,352 B).
- Tests: sliced stream bytes equal full-plane bytes (both HUD positions, mirrored or not, show masks); windowed canvas drops HUD writes and stays inside 768 B; the menu test reads HUD levels from plane 0. Found by an ASan run: an old 8-byte buffer for the 10 setup commands in the stream test (test-only, fixed).
- Validation: source; host tests `tests/ui/run.sh` rc=0; OLED tests also clean under ASan/UBSan; firmware compile and hardware run: not done.

# V63fw — Write order: page by page only ("native" removed)
**Timestamp:** 2026-12-12 09:05 WITA (UTC+08:00)
Owner's request: remove the Top/Bottom native write order so every plane is written page by page.
- `oled_2bit_core.h`: Write order row toggles between forward and reversed pages only. Value 0 (native) from an old /oled2.cfg is clamped to forward pages (same page order); no file version change. `WM_NATIVE` renamed `WM_OLD_NATIVE`.
- `device_oled_2bit_impl.h`: SPI always builds a paged stream; I2C always sends 8 page writes per plane.
- SPI heads are now commands only (≤ 56 B), so their slots shrink from 224 B to 63 B: stream buffer 3,183 B → 2,539 B (−644 B), which also lowers the grey gameplay pool reserve for SPI.
- `buildHead`/`buildDataHead` and the non-paged PlaneStream mode stay in the core for the host stream tests only; the firmware no longer uses them.
- Tests updated: write-order row texts and steps, old native clamps to forward, I2C display counts (8 per plane).
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

# V63fv — Show plane on I2C without the 1 KB scratch
**Timestamp:** 2026-12-12 08:53 WITA (UTC+08:00)
Owner's note: Show plane only changes what is sent, not the canvas, so the 1,024 B heap scratch is not needed.
- `device_oled_2bit_impl.h`: a hidden plane on I2C is now always sent page by page; each non-HUD page goes out black through one 128 B stack copy (save, clear, send, restore), so the canvas keeps its pixels and `mask_scratch` is gone. With C8h scan (mirrored) the HUD pages are taken at the other end.
- `gameplayHeapReserve()` no longer adds the scratch (4-bit I2C with a hidden plane: 3,120 B instead of 4,160 B).
- Stale comment fixed: the page headers are 8 × 140 = 1,120 B (stream buffer 3,183 B).
- Cost: a hidden plane sent with the single-call write order now takes 8 page writes (extra page-address commands).
- Test: `tests/ui/oled2_menu_test.cpp` also checks a mirrored hidden plane.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

# V63fu — Pool leaves room for grey OLED gameplay
**Timestamp:** 2026-12-12 07:21 WITA (UTC+08:00)
Owner's report: with grey gameplay on, Play Game > Continue sized the pool first (Auto: all heap minus the 9,728 B floor on the ESP8266); the grey planes and stream buffer were allocated on the first gameplay frame out of that floor, so grey failed ("ON (failed)") or pushed streaming into swap mode.
- `world.h`: `world_pool_display_reserve_hook`; `resetPoolAndGrid` asks it before sizing the pool and adds the bytes to the Auto-target reserve and to the floor `tryAllocatePoolBuffer` keeps (manual pool sizes too). Logs `[Pool] holding N B for grey OLED gameplay`.
- `device_oled_2bit_impl.h`: `gameplayHeapReserve()`: 0 unless the OLED-only display, grey gameplay on, not server mode and no grey session running (the lab's game demo already has its buffers). Otherwise (sets × bits − 1) planes of 1,024 B, + stream buffer for SPI, + hidden-plane scratch for I2C with Show plane hiding a plane, + ESP32 DMA chunks if not allocated yet; 16 B allocator overhead per block. A world start clears an earlier "ON (failed)" (fresh try).
- Examples: 2-bit I2C 1,040 B; 4-bit I2C 3,120 B.
- Test: `tests/ui/oled2_menu_test.cpp` checks the reserve per case and that an Auto pool gets fewer slots with grey gameplay on.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

# V63ft — TFT footer: URL line only while the name resolves
**Timestamp:** 2026-12-12 07:02 WITA (UTC+08:00)
Owner's request: show http://minespclone.local only when DNS is active; otherwise show "DNS inactive".
- `device_ui.h`: `tftNameLinkOk()` = `net_dns_running || (net_mdns_running && ws_ctrl.sta_connected)`. The DNS catch-all answers the name on the AP; mDNS answers it on the home Wi-Fi.
- `device_ui_tft.h`: footer page 2 shows the URL in yellow when the check holds, else `DNS inactive` in red.
- `menuStatusSync` repaints the footer when the check changes.
- Validation: source; host tests `tests/ui/run.sh` rc=0; host preview frames (DNS on / off); firmware compile and hardware run: not done.

# V63fs — TFT footer: URL line in yellow
**Timestamp:** 2026-12-12 06:55 WITA (UTC+08:00)
Owner's request: make the link (http://minespclone.local) yellow in the TFT footer.
- `device_ui_tft.h`: on page 2 the URL line is `TFT_YELLOW`; the STA/AP lines keep their colours.
- Validation: source; host tests `tests/ui/run.sh` rc=0; host preview frames (`tft_footer_preview_V63fs.png`); firmware compile and hardware run: not done.

# V63fr — TFT menu footer: rotating two-line status with heap
**Timestamp:** 2026-12-12 06:52 WITA (UTC+08:00)
Owner's request: fit the four OLED status lines (STA, AP, URL, clients + heap) on the TFT, as a rotating two-line footer.
- `device_ui.h`: `tftStatusPageTick` flips the footer page every 4 s; `menuStatusSync` marks the footer dirty on each flip.
- `device_ui_tft.h` (`menuRenderConsole`): page 0 = `STA READY: <ip>` / `STA OFFLINE` and `AP READY: <ip>` / `AP OFFLINE`; page 1 = `http://minespclone.local` and `Client: N  Heap free: NKB` (falls back to `Cli: N  Heap: NKB` when `menuFontWidth` says it is wider than 152 px). The old `WS:n FREE:nK` text is gone (replaced by page 1).
- STA is tested with `ws_ctrl.sta_connected`, as on the OLED.
- Validation: source; host tests `tests/ui/run.sh` rc=0; host preview frames rendered with the mock LCD (`/home/claude/out/tft_footer_preview_V63fr.png`); firmware compile and hardware run: not done.

# V63fq — Grey lab HUD: free heap
**Timestamp:** 2026-12-12 06:36 WITA (UTC+08:00)
Owner's request: free heap visible in the OLED grey lab (gameplay already shows it).
- `device_oled_2bit_impl.h` (`demoDrawInto`): the HUD status line ends with the free heap in KB, e.g. `SPI 2b 120pl/s 24fps 23K`; if wider than 114 px the units shorten to `120p 24f`.
- Validation: source; host tests `tests/ui/run.sh` `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.

# V63fp — OLED menu HUD: 4-slide status slideshow with heap
**Timestamp:** 2026-12-12 06:30 WITA (UTC+08:00)
Owner's request: see the free heap on the OLED; slideshow of STA, AP, URL and clients + heap.
- `device_ui_oled.h`: the bottom HUD line now cycles every 4 s through 4 slides: `STA READY: <ip>`, `AP READY: <ip>`, `http://minespclone.local`, `Client: N  Heap free: NKB` (falls back to `Cli: N  Heap: NKB` if wider than 124 px). STA/AP slides keep their DISABLED / CONNECTING / WAITING / INACTIVE texts.
- Slide index = (index + elapsed steps) mod 4 (was a 2-way toggle).
- Validation: source, host tests (`tests/ui/run.sh`) `tests/ui/run.sh` rc=0 (OLED golden hash updated for the added colon); firmware compile and hardware run: not done.

# V63fo — Docs: ESP32 (Lolin32) roadmap
**Timestamp:** 2026-12-12 01:18 WITA (UTC+08:00)
Owner's request: the ESP32 future plans in the roadmap and DEVELOPMENT.md.
- `docs/DEVELOPMENT.md` §7 Roadmap: new "ESP32 (Lolin32)" table with status per step.
  - E0: first build and boot (the ESP32 build has not been compiled in this series).
  - E1: grey SPI by DMA (V63fm). E2: terrain generation on core 0 (V63fn).
  - E3: per-core timing. E4: more streaming work on core 0 (record decode, pyramid, save encoding).
  - E5: bigger worlds on the ESP32's RAM. E6: rendering on both cores.
  - E7: SPI Probe port. E8: S3/C3.
- §5 Next up gets "ESP32 step E0" (compile and boot V63fn on the Lolin32).
- `docs/ROADMAP.md`: an "ESP32 track" section with the same milestones and the rules carried over: block framing + STOP fix for every SPI grey transport, worker results committed by the render core, ESP8266 paths unchanged.
- No firmware change apart from the version string. Validation: `tests/ui/run.sh` rc=0.
# V63fn — ESP32: terrain generation on the second core (generation jobs), steps 1–2 of the owner's dual-core plan
**Timestamp:** 2026-12-12 01:13 WITA (UTC+08:00)
Owner's request: on the dual-core ESP32 (Lolin32), stream chunks on one core while the other renders.
- **What moved:** terrain generation, the pure CPU part of chunk streaming.
  - The streaming tick (physics) still picks the nearest missing sub-chunk and reads stored chunks itself, since flash access stalls both cores' caches anyway.
  - When a sub-chunk has to be generated, it stays LOADING and a job (global chunk coordinates + world epoch) is queued (4 jobs).
  - The worker generates into the job's own SubChunk (voxels + pyramid). It never touches the window, the pool or the files.
  - The next streaming tick commits finished jobs on the render core: pool slot, residency, logs. This is the same code as inline generation (`worldCommitGenerated`, factored out of `loadSubChunkResultImpl`).
- **Safety rules:**
  - Sub-chunks around the player's body (the physics protection box) are still generated at once, so the ground under the player never waits on the queue.
  - Only the per-tick streaming call (`update3DChunkStreamingTick`, used by physics) may queue. Spawn preload, camera restore and the demos stay synchronous.
  - A full queue ends the tick early; the next tick goes on.
  - Stale results are dropped: another world (the epoch; `resetPoolAndGrid` bumps it and waits for a running job), a chunk that left the window, or one already resident.
  - A chunk that left and came back joins its existing job, and a finished result is used even if the chunk is UNLOADED again.
  - Generation failures from the worker mark the chunk failed, as inline failures do; the retry lane treats a queued retry like a busy one.
- **ESP32 worker** (`device_app.h`): a FreeRTOS task "worldgen" on core 0, priority 1, so Wi-Fi and the grey SPI task come first. The loop, renderer and window stay on core 1. It sleeps until a job is queued (task notify, or 20 ms).
- **Stats:** `[STREAM] worker gen queued / reused / committed / stale / busy | worker total ms and max µs per job | queue-to-commit max µs` in the stream report.
- **ESP8266 unchanged:** `MINESPCLONE_GEN_JOBS` is 0 there (no queue, no extra RAM). The ESP32 has 4 jobs, about 1.4 KB.
- Tests (new `tests/cpp/gen_jobs_test.cpp`, in `run.sh`):
  - With jobs run by hand: the queue fills to 4 and stops; the window ends identical voxel for voxel to inline generation, with the same free slots and consistent pool accounting.
  - Ring shifts with jobs pending/done: nothing stays LOADING, no slot leaks, the window equals inline generation.
  - A new world drops all jobs. A re-queued chunk joins its job. Without a worker nothing is queued.
  - Three rounds with a real second thread as the worker (one with a shift while it works): same world as inline.
  - `streaming_failure_test` passes with jobs compiled in.
- Step 3 of the plan (per-core frame timing) is partly here (worker busy time, queue-to-commit time); the render-side split comes with the first hardware numbers.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The ESP32 code (task, notify) is not compiled or run here.
# V63fm — SPI grey transports on the ESP32 (Lolin32): VSPI dual output by DMA
**Timestamp:** 2026-12-12 00:06 WITA (UTC+08:00)
Owner's request: the dual-SPI trick on the classic ESP32 (Lolin32). The owner found the ESP32's I2C slower and unable to go higher.
- **Wiring:** the ESP32 "SPI header" wiring that displayDetect already knows (OLED only): SCK 18, MOSI 23 = SDA, MISO 19 = SCL. These are VSPI's IOMUX pins, so every 80 MHz / n clock of the SPI Clock row is available.
- **Transport:**
  - ESP-IDF `spi_master` on SPI3_HOST (VSPI), half-duplex, `SPI_TRANS_MODE_DIO`: both lines carry data, 2 bits per clock, the same pair layout as the ESP8266's dual write. The "SPI Lines" setting still swaps them if the ESP32 puts the bits the other way round.
  - The same phase stream (7-byte blocks, V63fb–V63fd framing). Chunks are up to 4,032 B (576 blocks, ~16k clocks) from two DMA buffers, two transactions in flight. So the only gaps are between DMA transactions, and each one ends at a block boundary, which keeps a gap harmless if the ESP32 releases MISO like the ESP8266 does.
  - **SPI async:** a FreeRTOS task on core 0 runs the stream. **SPI:** the same loop runs in the caller.
  - Holds (plane time, mux park, start line) are timed from when each chunk will reach the wire (cycle counts).
  - While a hold has nothing to send, the loop waits 20 µs at a time and blocks for a tick every 2 ms, so the idle task and the watchdog still run.
- **On close:** the VSPI device and bus are freed and LovyanGFX's I2C port 0 is released, so the panel init that follows takes 23/19 back for I2C.
- The log shows the clock VSPI really runs (`spi_get_actual_clock`).
- The ESP8266 code is unchanged. **SPI Probe** stays ESP8266-only: it drives ESP8266 registers, so the menu reads n/a on the ESP32 (`probeAvailable()`).
- Validation: the ESP8266 path is unchanged (`tests/ui/run.sh` rc=0). The ESP32 block passes a host syntax check against stubbed IDF types, but it is **not compiled with the ESP32 core and not run on hardware**. As before, the ESP32 build is not host-compilable. To check on the Lolin32:
  - it compiles;
  - the `[OLED2] SPI clock … VSPI runs … Hz` line appears;
  - a logic-analyzer capture decodes with `tools/analyzer_decode.py`: SCK on 18, SDA on 23, SCL on 19.
# V63fl — I2C speed in the tuning lab (100 kHz … 2 MHz)
**Timestamp:** 2026-12-11 23:43 WITA (UTC+08:00)
Owner's request: an adjustable I2C speed, like the SPI clock.
- **New row "I2C speed"**, right after Transport: 100, 200, 300, 400, 500, 600, 700, 800 kHz, 1, 1.2, 1.5, 2 MHz.
  - The default is 400 kHz, as before. It reads "n/a" on the SPI transports. Holding Up/Down repeats.
- **Each change re-initialises the panel** (I2C transport), as the SPI Clock does: full LovyanGFX init, then the session starts at the new speed. Serial: `[OLED2] I2C clock … kHz`, and `[OLED2] I2C clock changed: panel re-initialised`.
- **Where it applies:** grey sessions on the I2C transport, both the demo and gameplay with the saved settings. When a session ends, the menus get the normal 400 kHz back.
  - It works through LovyanGFX's bus config (`LGFX_SSD1306::setI2cHz`). LovyanGFX passes the frequency with every transaction, so it takes effect at once.
  - How fast the ESP8266's software I2C and the panel really go is for the hardware to show; the HUD's planes/s will tell.
- `Settings::i2c_clock` uses the former spare byte: `/oled2.cfg` version 10, same 28 B. Version 9 files (spare = 0) load with 400 kHz; out-of-range values clamp to it.
- Tests:
  - `oled2_stream_test`: the 12 labels and their order, the default, n/a on SPI, wrap, restart + re-init flags, repeat, row order, clamp.
  - `oled2_menu_test`: a v9 file gets 400 kHz; a session at 1 MHz sets the bus to 1 MHz and logs it; the bus is back at 400 kHz after the session.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); not compiled for the ESP here.
# V63fk — The owner's tuned grey setup is the default (a better first impression)
**Timestamp:** 2026-12-11 23:35 WITA (UTC+08:00)
Owner's settings, now `settingsDefault()` (new boards, Reset defaults, and fields an older `/oled2.cfg` lacks):

| Setting | Default | Was |
|---|---|---|
| Demo | 7 Plane bars | 0 Shade bands |
| Bit depth | 2 bit (little flicker at 100 Hz) | 2 bit |
| Plane time | 10.00 ms = 100 planes/s | free |
| Osc freq / Divider | 15 / 1 → ~105 Hz, close to the plane rate | 8 / 1 (~87 Hz) |
| Mux sync | Park, 16 rows (A8 0F) | Pulse, 2 rows |
| Disp offset / Start line | 16 (D3 10) / 48 | 0 / 0 |
| Write order | Bottom pages (page by page; SH1106-compatible) | Top native |
| Release at | page 4 (the middle) | end |
| Precharge 1 / 2 | 2 / 3 | 1 / 15 |
| VCOMH | 00 (brightness steps look right to the owner) | 40 |
| Beam | Up (C0) | Down (C8) |

- **The HUD is the park area.** Mux 16 with display offset 16 and start line 48 makes the 16 parked rows the HUD. The HUD has the same bits in every plane, so a plane mismatch never shows there.
- Unchanged: transport I2C (SPI Clock 10 MHz when SPI is picked), contrasts 255/128/64/32, mux hold 400 µs, Show plane all, single buffer.
- Tests:
  - `oled2_stream_test`: every default field, and each row's text (e.g. "7 Plane bars", "10.00 ms", "Park", "16 rows A8 0F", "16 (D3 10)", "Bottom pages", "page 4", "00", "Up (C0)"; Divider reads "1/1 ~105Hz"). The defaults survive the clamp.
  - `oled2_menu_test`: a grey session with the defaults runs and parks at A8 0F.
  - The older checks now start from the V63fj defaults (`oldDefaults()` in both tests), so they still cover what they were written for.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); not compiled for the ESP here.
# V63fj — Grey gameplay follows the output mode's dither; 8x8 Bayer removed; bigger Apply choices; ▲▼ hint in the lab HUD
**Timestamp:** 2026-12-11 23:06 WITA (UTC+08:00)
Owner's requests.
- **Grey (OLED Special Mode) uses each output mode's own dither between neighbouring grey levels.** Before, every mode was dithered with the 4x4 Bayer.
  - A tone falls between two of the 2^N levels, and the fraction past the lower level is compared with the mode's threshold at (x, y) (`deviceOledScreens::greyLevelMode`).
  - **Threshold:** plain bands, 4 at 2 bits.
  - **2x2 Bayer:** 4 thresholds between each pair of levels. **4x4 Bayer:** 16.
  - **4x2 / 2x4 Bayer** (transposed while V-Sweep renders, as on 1-bit): 4, at ranks 1, 3, 5, 7 eighths.
  - **Blue Noise:** 256.
  - **FS Dither:** Floyd–Steinberg to the nearest of the 2^N levels (`greyDiffuseRow`, same carry rules as the 1-bit rows).
  - Threshold compares the raw luma, the others the mild gamma, both as on 1-bit. Brightness and Invert apply.
  - The style modes (Block ID, Shade, Grid, Silhouette, Vox Bounds/Edges, Distance) use their dither the same way.
- **8x8 Bayer removed** from the OLED output modes (13 now):
  - Blue Noise, 4x4 Bayer, 2x2 Bayer, Threshold, Block ID, Shade, Grid, Silhouette, Vox Bounds, Vox Edges, FS Dither, Distance, 4x2 Bayer. The default stays 4x4 Bayer (index 1).
  - Block ID, Shade and Distance used the 8x8 and now use the 4x4.
  - Saved settings: EEPROM display marker 0x5E for the new list. A 0x5D (old list) index is converted on load: 8x8 → 4x4, later modes one down.
  - `tools/oled_modes_sheet.py` and `output_modes_sheet.py` name lists updated.
- **Apply settings? dialog:** Yes / No / Cancel in the KouzuNx7 font (was Nx6), centred as one row with 8 px between the boxes; the selected box is 11 px tall.
- **Tuning HUD:** a small ▲ ▼ at the right end of the second line, under the value, hints that Up/Down change it (the status text is clipped 14 px earlier). The Apply dialog's HUD has none.
- SRAM: the V63fi build (owner's map) measures 44,576 B static DRAM (+4 against V63fh: the Show plane byte in the four Settings copies).
- Tests:
  - `bayer42_test`: for 1..4 bits and every mode, a tile only mixes two neighbouring levels and never steps back as the grey rises, black/white are solid, and threshold makes exactly 2^N plain bands. At 1..2 bits the partial tiles per step are 2x2: 3, 4x4: 15, 4x2/2x4: 3.
  - `oled2_menu_test`: grey FS rows average to their tone (±6 of 255) at 4 greys.
  - `display_detect_test`: every old (0x5D) index converts, names and count are checked, saves write 0x5E.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); dialog and HUD checked on a host render; not compiled for the ESP here.
# V63fi — Show plane saved as a full byte and used in gameplay; V63fh's SRAM saving measured (−1,712 B)
**Timestamp:** 2026-12-11 22:47 WITA (UTC+08:00)
Owner's request: keep Show plane as a whole byte so going back to a deeper bit depth doesn't lose the choice, and bring it to gameplay to watch single bitplanes in game.
- **Show plane is now a setting** (`Settings::show_mask`, bit k = plane k shown, default 0xFF):
  - It is saved with "Apply settings? Yes" and used by gameplay grey mode on every transport.
  - The demo no longer resets it to "all" at start or exit.
- **Only the low bits apply:** a bit depth of N uses bits 0..N−1 (none of them set = all shown, as before). The Show plane row changes only those bits; the rest of the byte stays as it was.
  - Changing Bit depth no longer touches the mask. Example: planes 0,2,3 chosen at 4 bits → drop to 2 bits (shows 0,1) → back to 4 bits gives 0,2,3 again.
- `/oled2.cfg` version 9, 28 B (show_mask + a spare byte; the struct stays an even size). Version 7..8 files (26 B) load with every plane shown; older ones as before.
- **SRAM, measured:** the owner's V63fh build (ELF + map) against V63ff, with `tools/sram_report.py`:
  - static DRAM 46,284 → **44,572 B (−1,712 B)**;
  - .rodata −1,736 B: switch tables −552, lab texts −369/−139/−137/−124/−105, log colouring −143, SPI tables −145;
  - .bss +24, of which +12 is `transportName`'s buffer;
  - flash +6,120 B; IRAM unchanged.
- `tools/sram_report.py --base` compares all switch tables (CSWTCH) as one item, since GCC renumbers them in every build.
- Tests: mask byte default, row on low bits only, bit-depth round trip keeps the planes, clamp, file v7 → v9 and v9 round trip; I2C hidden-plane path reads the session's mask.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); not compiled for the ESP here.
# V63fh — SRAM hunt, round 1: `tools/sram_report.py` and about 1.6 KB of DRAM moved to flash (estimate)
**Timestamp:** 2026-12-11 22:28 WITA (UTC+08:00)
Input: the owner's V63ff build (`minespclone.ino.elf` + `.map`).
- **V63ff's static DRAM:** 46,284 B of 81,920 B (.bss 34,144, .rodata 9,488, .data 2,592, .noinit 60), which leaves about 35.6 KB for the heap before the SDK/WiFi take their share.
  - The sketch's own part is 13,525 B: bss 7,837, string literals 3,030, other rodata 1,739, data 919.
  - The WiFi SDK's buffers are about 18 KB of the rest and fixed.
  - IRAM: 32,079 of 32,768 B (689 B free).
- **New `tools/sram_report.py`** (standard library + binutils `nm`/`c++filt`):
  - `python3 tools/sram_report.py build.zip [--base older.zip]`, where the zip holds the `.elf` and `.map`.
  - It reports DRAM by section and by object/library, the sketch's biggest DRAM items, every string literal group still in DRAM with its text, and every switch table (CSWTCH) with the function that uses it.
  - `--base` shows what changed between two builds.
- **Moved to flash in this round** (sizes from the V63ff map; the real saving is measured on the next build):
  - Switch tables (−552 B): `stageNameP`, `storageOperationNameP`, `storageContextNameP`. GCC had turned their `switch`es into pointer tables in .rodata = DRAM (CSWTCH 424 + 68 + 60 B). They are now compiled with `#pragma GCC optimize("no-tree-switch-conversion")` (push/pop around those three functions only). Their texts were already in flash.
  - Tuning-lab HUD texts (−369 B): `oled2::rowText` values and formats are `PSTR` + `snprintf_P`/`copyP`/`appendP`.
  - Lab screens and logs (−519 B):
    - `drawPrompt` (Apply dialog; Yes/No/Cancel is now one PROGMEM table shared with the dialog log);
    - the SPI Probe screen; `demoDrawInto`;
    - the `sessionStart` log choices;
    - `transportName` (flash text, RAM copy).
    - `FT("…")` is a new helper: a statement-long RAM copy of a flash text for drawing calls and `%s` arguments.
  - Log colouring (−165 B): `device_log.h`'s red/yellow keyword lists and ANSI codes are in flash.
  - SPI clock tables (−145 B): `SPI_DIVS`/`SPI_CLOCKS` are PROGMEM; the firmware computes 80 MHz / n.
- **Next candidates** (from the report):
  - string literals: block/terrain/region-status names 386 B, the TFT keyboard screen 132 B, the WebSocket/console/admin handlers 300 B;
  - bss: `regionReadScratch` 536, `sweep_slope`/`sweep_inv_slope` 896, `menu_dyn_desc` 320, `pool_slot_physics_tick` 288, `strip_buf` 256, `palette_lut` 256;
  - the LGFX `lcd` and `oled` objects, 456 B each (both always allocated).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The savings are estimates from the map; the next build's ELF + map (`sram_report.py new.zip --base old.zip`) will show the real numbers. Not compiled for the ESP here.
# V63fg — SPI Clock default 10 MHz (owner's panel receives up to 11.43 MHz)
**Timestamp:** 2026-12-11 22:13 WITA (UTC+08:00)
Hardware (owner, V63ff): the SPI transport works, and the panel still receives at **11.43 MHz** (80/7, I2C ≈ 3.7 MHz). The next step up, 13.33 MHz, failed.
- The SPI Clock default is now **10 MHz** (80/8), one step below that edge, for margin across panels and temperature (was 400 kHz).
  - This affects new settings, Reset in the lab, and version 2 files (whose old clock index is dropped).
  - Saved version 3..8 files keep their clock. The default transport stays I2C.
- Tests: the default value is checked in `oled2_stream_test` and in the settings-file migration test.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); the 11.43 MHz limit is the owner's hardware result; 10 MHz as a default not run on hardware yet.
# V63ff — SPI Clock: every exact 80 MHz / n clock (400 kHz … 80 MHz); each clock change re-initialises the panel
**Timestamp:** 2026-12-11 22:01 WITA (UTC+08:00)
Owner's request, after V63fd's SPI transport was confirmed at 400 kHz: offer every SPI clock the ESP8266 can make (80/2, 80/3, 80/4, 80/5 …) and re-init the display at each clock change.
- **SPI Clock row**: 29 choices, all exact divisions of the 80 MHz SPI base clock, ascending:
  - 400 kHz (/200), 500 kHz (/160), 800 kHz (/100), 1 MHz (/80), 1.25 MHz (/64), 1.6 MHz (/50), 2 MHz (/40), 2.5 MHz (/32), 3.2 MHz (/25);
  - then every 80/n from 4 MHz (/20) through 4.21, 4.44, 4.71, 5, 5.33, 5.71, 6.15, 6.67, 7.27, 8, 8.89, 10, 11.43, 13.33, 16, 20, 26.67 and 40 MHz (/2), up to 80 MHz (/1).
  - Values show rounded to 0.01 MHz. Holding Up/Down now repeats on this row.
- On open the firmware logs what the hardware really runs: `[OLED2] SPI clock 80 MHz / n requested, SPI1CLK xxxxxxxx = 80 MHz / n = … Hz`.
- **Each SPI Clock change re-initialises the panel** (while an SPI transport is selected):
  - the session stops with the full LovyanGFX init (as when going back to I2C);
  - then the usual start: bus recovery, ACK probe, clean state, setup.
  - A panel confused by a too-fast clock starts clean at the next one. Serial: `[OLED2] SPI clock changed: panel re-initialised`.
- **Settings file version 8** (same 26 B):
  - version 3..7 files map their old 8-entry clock index to the same frequency in the new list (400k, 800k, 1M, 1.25M, 2M, 4M, 8M, 16M);
  - version 2 files still start at 400 kHz.
- **Timing at high clocks:**
  - phase counts are now capped at 200 (was 60), so the bus-free time meets 1.3 µs at every clock, up to 5 STOP/idle blocks at 80 MHz;
  - STOP setup meets 0.6 µs up to 40 MHz and is capped at 25 phases (0.31 µs) at 80 MHz;
  - data bits (one phase high) and the START hold are as fast as the clock above 1.6 MHz, as before. The SSD1306's I2C is specified for 400 kHz, so expect the panel to stop following somewhere up the list. That is what the list is for.
  - Page-header buffers grew from 112 to 140 B each (+224 B heap for SPI sessions).
- **Async refresh:**
  - the timer period is one 63-byte chunk (252 clocks) + 4 µs, at least 20 µs, so the interrupt rate stays where 16 MHz had it;
  - the chunk time used for holds is now computed for 252 clocks without rounding at fractional clocks.
- Tests:
  - every clock's label, exact value and order; the old-index mapping; wrap, repeat and change flags (restart + re-init);
  - clamp of bad values; version 7 → 8 file migration;
  - the timing and buffer-size checks over all 29 clocks, and the gap/ACK models over every 4th clock.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not compiled for the ESP or run on hardware yet.
# V63fe — Hardware: V63fd's SPI transport confirmed by capture (100 % of transactions intact); decoder snapshot fix
**Timestamp:** 2026-12-11 21:41 WITA (UTC+08:00)
Hardware: the owner's fourth capture (V63fd, 5.6 s: I2C, then SPI async at 400 kHz), decoded with `tools/analyzer_decode.py`.
- **The SPI transport works.** The panel's own decode matches what the ESP sent: **961 of 961** transactions arrive intact.
  - 426 page writes of 128 B, pages 7→0, release, park `A8 0F`, contrasts FF/80/40/20.
  - Only 2 empty START/STOPs, both from idle-boundary gaps, which the panel ignores.
  - The rebuilt panel RAM shows the same test screen as the I2C transport, plane by plane.
- Gap behaviour unchanged and handled:
  - 6818 chunks (6806 of 252 clocks); 6706 end at "SDA 0, SCL low" and 110 at idle.
  - SCL floats high in every gap, about 4 µs after the last clock.
- Speed at a 400 kHz SPI clock: the HUD shows 12 planes/s on SPI against 59 on I2C. Faster SPI clocks are the next thing to try.
- `tools/analyzer_decode.py`: the "panel got" pictures snapshot the panel RAM only at the end of complete (8-page) sent planes. A plane cut off at the end of the capture had mixed two planes into one picture.
- Validation: V63fd's SPI transport on hardware (this capture, 400 kHz, Park + Release at page 4, pages reversed); other SPI clocks and modes not yet captured. V63fe itself: source + host tests (`tests/ui/run.sh` rc=0); firmware unchanged apart from the version string.
# V63fd — Fix: STOP after the panel lets go of SDA (V63fb capture: no STOP reached the panel)
**Timestamp:** 2026-12-11 21:31 WITA (UTC+08:00)
Hardware: the owner's third capture (V63fb, SPI async, 400 kHz, 0.88 s), decoded with `tools/analyzer_decode.py`.
- **The V63fb block framing works.** 624 of 635 chunks end at "SDA 0, SCL low" as designed. SCL floats high in every gap (about 4 µs after the last clock) and the next chunk continues from there. Data bytes now arrive intact: whole pages decode cleanly, and the panel's RAM shows clean blocks of the test screen.
- **But no STOP ever happened.** Every STOP block went from the last ACK's clock-high straight to SDA high (V63fa introduced this). The panel still pulls SDA low for its ACK until SCL falls, so SDA stayed low through the whole STOP block and through the next START unit's idle phase.
  - So the panel never saw a STOP or a new START. Transactions ran together: data of 698–974 B, page headers taken as pixel data, 454 empty transactions at the panel.
  - The picture is clean blocks written to the wrong places.
- **Fix:** the STOP block is now (0,H) the last ACK's clock, (0,L) SCL low so the panel releases SDA, (0,H) × STOP setup, then (1,H) STOP and bus free. The block boundaries stay as in V63fb.
- **Tests:** the host I2C slave model in `oled2_stream_test` now ACKs like the real panel. It pulls SDA low (wired-AND) one phase after the SCL fall following a byte's 8th bit, until the SCL fall after the ACK clock. With V63fb's STOP the test fails (239 checks: transactions merge); with V63fd every stream, timing and gap test passes, including the 4 gap models.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The cause is confirmed from the hardware capture; not compiled for the ESP or run on hardware yet.
# V63fc — Tools: logic-analyzer decoder and picture rebuild (`tools/analyzer_decode.py`, `tools/un7z.py`)
**Timestamp:** 2026-12-11 21:14 WITA (UTC+08:00)
The scripts used to read the owner's two captures (V63fa, V63fb) are now in the repo, so the next capture doesn't need them rewritten. Standard library only (no numpy/OpenCV/Pillow).
- `python3 tools/analyzer_decode.py digital.7z [-o out.png] [--rot180] [--scale 3] [--list N]`
  - Input: the analyzer's CSV export (Saleae "Export Raw Data": SDA, SCL, optional SCK; absolute ISO or relative-seconds timestamps), plain or inside a `.zip` / `.7z`.
  - Splits the capture into SPI segments (SCK toggling) and I2C segments (SCK idle).
  - Decodes I2C two ways in SPI segments: **panel got** (SDA/SCL as on the wire) and **sent** (SDA/SCL sampled just before each SCK rise = the stream as the ESP clocked it out, without the gap glitches).
  - Rebuilds the pictures:
    - replays the transactions into a simulated SSD1306 RAM;
    - groups the data writes into planes (pages from the `22 p p` headers, inferred from the page order where a header is corrupt);
    - labels each plane by its `81` contrast, repairing lost labels from the contrast cycle;
    - stacks the last complete set into a grey picture.
  - "Panel got" is the panel RAM, snapshotted at the end of each sent plane.
  - Report:
    - the transaction mix per segment;
    - SPI clock and chunk lengths;
    - gap lengths, the (SDA, SCL) state after each chunk's trailing SCK fall and whether SCL floats high in the gap;
    - how many sent transactions reached the panel intact;
    - empty START/STOPs and line changes at the same instant.
  - Writes one PNG: a row per segment (grey + each plane; for SPI both "sent" and "panel got"). `--rot180` turns the pictures upright for the lab's C8h/mirrored writes.
- `python3 tools/un7z.py archive.7z out_dir`: minimal 7z extractor (LZMA, LZMA2, copy; no BCJ, no encryption), also used by the decoder for `.7z` input.
- Checked on both captures:
  - V63ez capture: I2C clean; SPI 112 of 449 sent transactions intact (25 %), 9 empty START/STOPs.
  - V63fa capture: I2C clean; SPI 10 of 270 intact (4 %), 1556 empty START/STOPs, SCL rising in 1912 of 1912 gaps about 4.0 µs after the last clock.
  - The rebuilt pictures match the earlier hand-made ones.
- No firmware change apart from the version string. Validation: source + host tests (`tests/ui/run.sh` rc=0) + the tool run on both captures here. V63fb is still not compiled for the ESP or run on hardware.
# V63fb — Fix: SPI chunks cut only between 7-byte blocks that survive the ESP8266's end-of-transfer glitch
**Timestamp:** 2026-12-11 21:03 WITA (UTC+08:00)
Hardware: the owner's second capture (V63fa, SPI async, 400 kHz, 1.76 s), decoded here. V63fa did **not** fix the SPI transport: the panel still received mostly garbage. That capture shows the whole end-of-transfer behaviour; V63fa had a wrong model of it.
- **What the ESP8266 does after every FIFO transfer** (1910 of 1911 gaps):
  - On the trailing SCK fall both MOSI and MISO go **low**.
  - About 3 µs later MISO (= SCL) is released and the pull-up takes it high.
  - The next transfer drives it again.
- So every gap is: SDA → 0, SCL low, SCL high. V63fa ended chunks with SCL high, so the gap still added a full extra clock (low, then high again). The slips now hit other bits: the panel's late ACKs pull SDA low inside the next byte (`21`'s last bit, STOP seen after `20 00`), and the panel decoded 1556 empty transactions.
- **Fix: the stream is built from 7-byte blocks (28 phases), and chunks end only between blocks (63 B).** Every block boundary is one of two kinds:
  - **Inside an ACK:** the stream is at "SDA 0, SCL low" and the next phase is "SDA 0, SCL high". The gap's own SCL rise is then the intended clock (and if a gap is too short to float, the next chunk makes the same rise). Its SDA 0 is the ACK, which the panel also pulls low.
  - **Bus idle** (after a STOP): a stray START and STOP with no byte, which the panel ignores.
- **Block layout:**
  - Byte unit, for every I2C byte (address, control, command, data): (0,H)(0,H) = the previous ACK's clock-high, or (1,H)(0,H) = idle + START for the first byte; then 8 × [(prev,L)(b,L)(b,H)]; then (b0,L)(0,L).
  - STOP block: (0,H) × STOP setup, then (1,H) to the block end, plus idle blocks if the bus-free time needs them.
  - `expandByte` uses 7 small tables (24 B, indexed by bit pairs) that equal the writer's byte unit for all 256 values.
- **FIFO load:** the bits after the chunk are written as 0, so the trailing-edge state is the same whatever the FIFO held before. `spiSendRaw` sends 63-byte pieces and the bus-idle preamble is one block.
- **Timing:**
  - The START hold is one phase (inside the first unit) and SCL high is one phase per bit: within the datasheet up to a 1.6 MHz SPI clock, beyond it as fast as the bits themselves (as before).
  - STOP setup and bus-free time still follow the clock (V63em). The 3-phase data bits make one plane 7280 stream bytes, as before.
- **Tests (`oled2_stream_test`):**
  - Every builder's output is whole blocks with only safe boundaries, at several clocks and both line orders. The tables match the writer.
  - Plain, pulse/start-line and paged park/release streams are decoded with the **measured gap after every chunk**, modelled 4 ways (both edge orders, with and without the float). They decode to exactly the same transactions. Line changes at the same instant happen only at idle boundaries without the float, where they are harmless.
  - The V63em timing test now allows the one-phase START hold above 1.6 MHz.
- The capture's SPI part decodes, as sent (sampled before each SCK rise), to the same test screen as its I2C part, apart from the panel's ACK pull-downs. What the panel stored is still torn, as in the first capture (`capture2_decoded.png`).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The gap behaviour is taken from the hardware capture; the fix is not compiled for the ESP and not run on hardware yet.
# V63fa — Fix: SPI transports corrupted by SCL floating high between FIFO chunks (found in the owner's capture)
**Timestamp:** 2026-12-11 19:55 WITA (UTC+08:00)
Hardware: the owner's logic-analyzer export (`digital.csv`, 8 MS/s, SDA/SCL/SCK, 3.59 s), decoded here.
- **I2C transport part (0–1.5 s): clean.**
  - 1615 transactions decode correctly. It ran Park with Release at page 4: per page `21 00 7F 22 p p` + 128 B (LovyanGFX's band writes, pages 0..7 in order, so `display(0, 8·p, 128, 8)` does address memory pages as assumed), the release `81 c A8 3F` after page 3, and the park `A8 0F`.
  - Contrast cycle FF/80/40/20 (4-bit); 16.0 ms per plane.
  - LovyanGFX's I2C changes SDA within one sample (≤125 ns) of SCL falling, below the datasheet's 0.3 µs hold, but it decodes and the panel accepts it.
- **SPI transport part (1.5–3.6 s, 400 kHz): 378 of 515 transactions arrived corrupted.** Examples: `21→20`, `7F→7E`, `81→80`, `3F→3E`, `0F→0E`, 129-byte data transactions.
  - Cause: between two FIFO transfers the ESP8266 stops driving MISO (= SCL), and the pull-up takes it **high about 2.75 µs after the last clock**, until the next transfer drives it again (~8.8 µs). The capture has such an SCL rise in nearly every gap.
  - Chunks used to end on an ACK phase with SCL low, so every gap added a clock pulse: bit slips and flipped low bits. The earlier V63ee probe bursts all ended high, so it did not show there.
- **Fix:** every point where a FIFO transfer can end now has SCL high, so the float-high only stretches a clock-high phase (valid I2C). MOSI (= SDA) keeps its level between transfers.
  - Command transactions (PhaseWriter): each bit is one 4-phase group — (SDA unchanged, SCL low), (bit, low), (bit, high), (bit, high) — and so is the ACK slot. START, STOP and the bus-free time are padded to whole groups with SCL high. Command bits are 4 phases instead of 3 (commands are ~1 % of the stream).
  - Data bytes (`expandByte`, still 7 stream bytes = 28 phases): (0,low), 8 × [(b,low),(b,high),(b,low)], (0,low), (0,high), (0,high). They start and end in the ACK-high state; chunks split data only between bytes. Tables: `data_head[2]`, `nibA[16][3]`, `nibB[8][3]` (74 B).
  - The SDA hold after every SCL fall is still at least one phase; START/STOP/bus-free still meet the datasheet minimums (V63em timing test, all clocks).
  - SPI buffers grew for the longer command transactions (heap, SPI sessions only): head 160 → 256 B per plane, page header 128 → 160, unpark 72 → 112, pulse 64 → 96, start line 48 → 80, setup 320 → 480.
- Tests: `oled2_stream_test` checks, at several clocks and both line orders, that every command builder's bytes and every data unit end with SCL high. It also runs a plain, a pulse/start-line and a paged park/release stream with **a simulated SCL-high gap after every 64-byte chunk**: they decode to exactly the same transactions with no I2C violations. All earlier stream, decode and timing tests pass with the new encoding.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The cause is confirmed from the hardware capture; the fix is not yet compiled for the ESP or run on hardware. A new capture of the SPI transport should decode cleanly.
# V63ez — Serial trace of every move in the tuning demo ("lab")
**Timestamp:** 2026-12-11 19:32 WITA (UTC+08:00)
The owner asked for every navigation in the experiment menu to be tracked on the serial port.
- The tuning demo now logs:
  - the row the cursor starts on, and every row it moves to, with its value: `[OLED2] lab row: Plane 1 = 128`;
  - every value change, before → after, with "(held)" for auto-repeats: `[OLED2] lab Plane 1: 128 -> 127`;
  - the Apply dialog: when it opens (`[OLED2] lab: Apply settings? (Yes/No/Cancel)`), each highlighted choice (`[OLED2] lab dialog: Cancel`) and the one chosen (`[OLED2] lab dialog chosen: …`).
  - These come on top of the existing lines: menu pages (`[UI]`), session start/settings, `demo closed, …`, and planes/s every 2 s.
- The log goes through `platformLog`, so it also appears in the on-screen log and saved logs, and follows the Log Settings switches. A held key logs each repeat (about 11 lines/s).
- Tests: `oled2_menu_test` checks the row and value-change lines and the dialog lines in the captured serial output.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63ey — Fix: Exception (9) on the tuning HUD's "Release at" row (unaligned literal copy)
**Timestamp:** 2026-12-11 19:24 WITA (UTC+08:00)
Hardware: the owner's crash capture (V63ew, I2C 4-bit, Park) with the matching ELF.
- **Decoded:** `Exception (9)` LoadStoreAlignment, `epc1=0x40235fbd`, which is `oled2::demoDrawInto` → `rowText` at oled_2bit_core.h:625 in V63ew, `snprintf(value, vn, "start")` for **Release at** in Park mode. `excvaddr=0x3ffe9a51` is that "start": the linker had merged it into the tail of "…world start" (`.rodata` at 0x3ffe9a51, an odd address), while GCC expanded the format-less `snprintf` into an inline copy with 16/32-bit loads. The live stack held the "Release at" label. Entering that row in Park ("start" is Park's default) crashed every time.
- **Fix:** new `text_copy.h` with `textCopy` / `textAppend`: noinline copies that read the source one byte at a time.
  - All literal copies that GCC could expand go through them: the 7 format-less `snprintf`s in the tuning HUD, `strcpy` ×2 (device_diagnostics.h), `strncpy` "Disabled" (server.h), `memcpy` ".r55" (region.h, itself a merged tail of "_dirty.r55"), `strcat` "." (device_oled_screens.h).
- **Guard:** `tests/ui/run.sh` now fails on any `snprintf` without format arguments, or `strcpy` / `strcat` / `strncpy` / `memcpy` with a non-empty string literal, in the firmware (as it already does for `pgm_read_word`).
- Validation: source + host tests (`tests/ui/run.sh` rc=0, guard passing). The root cause is confirmed from the ELF on hardware; the fix itself is not yet compiled for the ESP or run on hardware.
# V63ex — Display offset (D3h) and Start line (40h–7Fh) rows; Mux low unlocked to 1..64
**Timestamp:** 2026-12-11 19:17 WITA (UTC+08:00)
The owner asked for Set Display Offset and Set Display Start Line in the tuning demo, and for the whole low-mux range.
- New HUD rows after Beam:
  - **Disp offset**: 0..63, shown as "12 (D3 0C)".
  - **Start line**: 0..63, shown as "12 (4C)".
  - Both auto-repeat and are sent with the session setup (`setupCommands` now: D5, D9, DB, C0/C8, `D3 o`, `40|s`; 10 commands). Changing either re-sends the setup and rebuilds the streams.
- The C8h low-mux start line is now relative to the base start line: `40 | (base + 64 − N)`. Every head, unpark and I2C restore goes back to `40 | base` instead of 40h. The panel model check (each parked row shows its full-mux row) holds for every base and every N.
- **Mux low** is unlocked: **1..64 rows** (`A8 00`..`A8 3F`; the datasheet calls 0..14 invalid, the owner had found 1 row does not work). It wraps 1 ↔ 64; at 64 the "low" mux is the full mux.
- Back to 1-bit without a re-init now also sends `D3 00` (with `A8 3F 40 C0`); a full re-init restores everything anyway (the clean list has `D3 00` and `40`).
- `Settings` +2 bytes (26 B): `disp_offset`, `start_line`. /oled2.cfg version 7; version 6 (24 B) and version 2..5 (22 B) files load with the new fields at 0.
- Tests:
  - `oled2_stream_test`: row texts, wraps, repeat, setup bytes, the relative low-mux start line over a grid of bases and N (1..64), Mux low wrap 1↔64 and the "64 rows A8 3F" text, clamping. The session, setup and head-builder expectations are updated for the 10-command setup and the start-line byte argument.
  - `oled2_menu_test`: version 7 header; the ASan sweep covers the new rows.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63ew — Write order: native, pages forward, pages reversed
**Timestamp:** 2026-12-11 18:36 WITA (UTC+08:00)
The owner saw no difference between the two write orders and asked for three: the native write, page by page in the same direction, and page by page reversed. That way paging itself can be compared separately from the direction.
- **Write order** now cycles through three modes, each named by where the write starts on the glass:
  - **native**: one transaction, RAM page 0..7, as before;
  - **pages** forward: page by page, 0..7 (same direction as native, but with a command transaction per page);
  - **pages** reversed: page by page, 7..0.
  - With Beam Down, RAM page 0 is at the top, so the rows read "Top native", "Top pages", "Bottom pages". With Beam Up the start flips: "Bottom native", "Bottom pages", "Top pages".
- Encoding kept: `Settings::write_rev` 0 = native, 1 = pages reversed (V63et's "Reversed"), 2 = pages forward (`WriteMode`). Saved files keep their meaning; no format change.
- I2C (one `display()` band per page) and SPI (`PlaneStream::paged`, `page_rev`) both handle the forward page mode.
- Why the two orders could look alike: when the write is slower than the scan (I2C: ~2.9 ms per page vs ~1.4 ms of scan per page), the beam crosses the write front in either direction, so the bleed pattern moves but does not go away. Only a write faster than the scan, or Park+write, removes it.
- Tests: `oled2_stream_test` checks the three row texts for both beams, the cycle and reverse cycle, and the clamp. `oled2_menu_test` checks that I2C forward pages are sent as bands y = 0..56, and the ASan sweep covers all three modes.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63ev — Show plane limited to the bit depth; stream-safety fixes after a reported crash
**Timestamp:** 2026-12-11 18:25 WITA (UTC+08:00)
The owner reported: Show plane offers masks beyond the current bit depth, and a crash while navigating the tuning rows around Write order → Reset (the Release at area).
- **Show plane** now follows the bit depth (`showMaskFor`): 1..2^bits−1 (at 2 bits: 1..3), shown only with the planes that exist ("3 (0,1)"). Changing Bit depth drops planes beyond the new depth; if none is left, all are shown. Sending (I2C and SPI) uses the same filtered mask.
- **Crash: not reproduced on the host**. An AddressSanitizer + UBSan build of the tuning-demo test now sweeps every row in every Mux sync mode with both write orders, stepping each value up and down and rendering: no fault. That covers the I2C transport only; the SPI path runs only on the ESP8266. The following could crash the SPI path and are fixed:
  - `demoApply` ignored a failed `buildStreams()`, so a half-built stream (for example a page list with missing headers) could go to the SPI interrupt. Now the previous settings are kept and the error is logged.
  - The page loop now skips a missing (zero-length) page header or tail instead of reading past it.
  - Page-header buffer 96 → 128 B. The worst case is 95 B at 16 MHz, so this one did not overflow, but there is margin now.
  - If it still crashes, the serial output (the exception number and the `epc1` / stack lines) plus the transport and Mux sync mode would pin it down.
- Tests:
  - `oled2_stream_test`: the Show plane range at 2 bits, the wrap 1..3, and Bit depth changes trimming the mask (12 → 4 at 3 bits → all at 2 bits). Every SPI stream piece fits its buffer at all 8 clocks (page headers, command-only and data heads, unpark, start line, low mux, tail, setup). A page list with a missing header finishes without reading past it.
  - `oled2_menu_test`: the full row/value sweep (also run under ASan/UBSan, clean).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63eu — Release at in Park mode; tuning demo keys: Left/Right = row, Up/Down = value
**Timestamp:** 2026-12-11 17:57 WITA (UTC+08:00)
The owner wants **Release at** in Park mode (that is what it is for: race the beam without Park+write's waits) and the tuning demo's keys swapped to match the HUD's "<" ">" markers.
- **Release at** now shows in **Park** as well as Park+write.
  - In Park: **start** (the default, same as before: contrast + full mux right before the write) or **page 1..7**. With a page, the plane is written parked page by page, released (`81 c A8 3F [40]`) after that many pages, and parked again right after the write.
  - "end" exists only in Park+write: Park parks right after the write, so "end" would never show the plane. A saved "end" reads as "start" in Park (`releasePage`).
  - Park+write is unchanged: page 0..7 or end.
- **Keys in the tuning demo:** **Left/Right** choose the HUD row, **Up/Down** change its value (Up = +1). A held Up/Down auto-repeats on the same rows as before (plane brightness still speeds up). The Apply dialog still uses Left/Right for Yes/No/Cancel.
- I2C and SPI both follow the same release logic (`relStyle`: Park+write, or Park with page ≥ 1).
- Tests:
  - `oled2_stream_test`: Park release values (start, wrap to 7, page 1) and the "end" → start reading.
  - `oled2_menu_test`: all tuning-demo keys go through the new mapping (row/value helpers, held Up/Down for repeat and acceleration, held Down on Bit depth acts once). I2C Park with release 2 sends nothing before the first page, then the unpark after exactly 2 pages.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63et — Write order (reversed, page by page) and Park+write "Release at page x"
**Timestamp:** 2026-12-11 17:44 WITA (UTC+08:00)
Hardware: the owner confirmed on the panel that V63es Park+write removes the plane bleed, but it is slow because of the waiting. They asked for a bottom-to-top flush order (natively if possible, otherwise page by page) and, with paging, a "release the low mux at page x" option.
- **Natively?** No. All three SSD1306 addressing modes (horizontal, vertical, page) only increment the page or column, so a reversed order needs one transaction per page (`22 p p`). The cost is 8 short command transactions per plane, a few % of the stream.
  - Note: with both Beam settings the native order already runs with the beam, from the end where the beam starts after a release. Beam Down: RAM page 0 is at the top and the beam runs top to bottom. Beam Up: RAM page 0 is at the bottom and the beam runs bottom to top.
- New tuning-demo row **Write order**: **Normal** (RAM page 0 first) or **Reversed** (page 7 first, page by page).
- New row **Release at** (Park+write only): **page 0..7** or **end** (default).
  - Unpark (`81 c A8 3F [40]`) after that many pages of the plane are written, instead of after all of them. The beam then starts while the rest is still being written, so the release must be late enough that the write stays ahead of the beam.
  - Rough guide at the default ~87 Hz (≈1.4 ms per page of scan): I2C (~2.9 ms per page) needs about page 5 or later; SPI at 4 MHz or faster (≤0.9 ms per page) works from page 0 or 1.
- Page-by-page sending:
  - SPI / SPI Async: `PlaneStream::paged`. Each page is a header (`20 00 21 00 7F 22 p p`, then the data START), 128 data bytes and the tail. The plane head becomes a command-only transaction (`buildHeadCommands`), or nothing in Park+write, and the unpark goes before write slot `release_page`. The 8 page headers take 768 B of heap per SPI session.
  - I2C: one LovyanGFX `display(0, 8·p, 128, 8)` per page in the chosen order, with the unpark between pages. The band coordinates are assumed to be panel-memory pages; unverified on hardware (if LovyanGFX rotates them, the order comes out reversed the other way).
- `Settings` grows by 2 bytes (24 B): `write_rev`, `release_page`. /oled2.cfg version 6; version 2..5 files (22 B) load with the new fields at their defaults.
- Tests:
  - `oled2_stream_test`: paged streams in both orders, plain and Park+write with the release at page 0, 4 and end, decode to the exact transactions: page headers with the right `22 p p`, each page's 128 bytes from the right place, the unpark in the right slot; no I2C violations. Row texts, visibility (Release at only in Park+write), the wrap, repeat and clamping are also covered.
  - `oled2_menu_test`: I2C reversed order sends bands y = 56..0 of height 8; Park+write with release 3 unparks after exactly 3 bands. A 22-byte version 2 file loads with the new fields at their defaults; the version 6 header is 24 B.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware (V63es Park+write itself: confirmed by the owner on the panel).
# V63es — Mux sync "Park+write": no plane bleed within a scan
**Timestamp:** 2026-12-11 17:01 WITA (UTC+08:00)
The owner sees planes bleed into each other within a single scan, between their brightnesses. Three causes:
1. `81h` takes effect at once while the panel's RAM still holds the previous plane until the flush overwrites it;
2. a flush is longer than a scan, so the beam overtakes the write;
3. a contrast change in the middle of a scan.

Park+write avoids all three by writing only while the panel is parked.
- New **Mux sync: Park+write** (after Park: Off → Rewrite → Pulse → Park → Park+write → Off). Per plane:
  1. wait until the beam has finished the frame after the last park;
  2. with Beam Down, the start line `40|(64−N)`;
  3. **write the plane while parked**: the head is addressing only (`20 00 21 00 7F 22 00 07`), no contrast or mux;
  4. **unpark**: `81 c`, `A8 3F` (+ `40` with Beam Down), all after the write;
  5. stay unparked long enough for the beam to pass row N+2;
  6. **park** with `A8 (N−1)`, which then takes effect at the end of that scan.
  - Each scan shows exactly one plane, written completely, at its own brightness. **Plane time**, if longer, sets the show time (whole extra scans).
- Timing helpers: `parkwGapUs` (park → next write) is 1.25 estimated frames + 200 µs (doubled below oscillator 8), or Mux hold if longer. `parkwShowUs` (unpark → park request) is (N+2)/64 of a 1.25× frame + 300 µs, or Plane time if longer.
- Cost: the panel is dark while each plane is written (I2C ~23 ms, SPI 400 kHz ~73 ms, 4 MHz ~7 ms), so it is dimmer and flickers more on slow transports.
- Applies to I2C, SPI and SPI Async.
  - SPI: `buildDataHead` plus a per-plane unpark transaction (`PlaneStream::unpark`, 72 B each, 288 B more heap) and `show_cycles`. The park and the start line reuse the Park path (`pre_after`, `mid`).
  - The plane-time hold (`hold_cycles`) is 0 in this mode.
- The Mux hold row never shows "!" here (the start line always has time).
- Tests:
  - `oled2_stream_test`: gap more than a frame and at least Mux hold; show time past row N+2 and inside one frame, or Plane time. A 4-plane Park+write stream, with and without Beam Down, decodes to the exact order: [start line], addressing, data, `81 c A8 3F [40]`, `A8 01`. The next write comes at least the gap after the park, the park at least the show time after the unpark; no I2C violations. Mux row wrap and text.
  - `oled2_menu_test`: I2C Park+write sends `7E` (start line), the plane, `81 c A8 3F 40`, `A8 01` per plane.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63er — Tuning demo: Show plane (isolate planes)
**Timestamp:** 2026-12-11 16:54 WITA (UTC+08:00)
The owner wants to isolate planes: a bitwise mask, 1..15, where 1 shows plane 1 only and the rest are blacked out.
- New HUD row **Show plane** (right after the plane brightness rows): 1..15, wraps, auto-repeats when held.
  - Bit k shows plane k. The HUD's plane rows count from 0, so 1 = Plane 0, 2 = Plane 1, 4 = Plane 2, 8 = Plane 3; the value reads e.g. "5 (0,2)".
  - Bits beyond the current bit depth do nothing.
- A hidden plane is still sent, with its usual timing, brightness and mux handling, but black below the HUD. The 16 HUD rows stay, so the settings line stays readable. The timing of the remaining planes is unchanged, so what you see is exactly that plane's share of the real picture.
  - I2C: the hidden plane's non-HUD pages are set aside in a 1 KB scratch buffer (allocated on first use in the session, freed with it), zeroed, sent, and put back.
  - SPI / SPI Async: `planeByte` returns 0 outside the HUD pages while streaming (no copy). It also handles the C8h mirror and both canvas layouts (HUD in buffer pages 0–1, or 6–7 when the canvas is stored rotated).
- The mask is a demo-only diagnostic: not part of Settings, never saved, 15 at every demo start and outside the demo (gameplay always shows all planes).
- Tests:
  - `oled2_stream_test`: row text ("15 (0,1,2,3)", "1 (0)", "5 (0,2)"), the wrap 15↔1, repeat. `planeByte` for both HUD layouts, mirrored or not, shown or hidden, against the reference. A 2-plane stream with plane 0 hidden decodes to its HUD pages only and plane 1 unchanged. Row order: Show plane follows the visible plane rows.
  - `oled2_menu_test`: I2C with plane 0 hidden sends it black outside the HUD; the drawing buffer is restored exactly; the mask is back to 15 after the demo.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63eq — Beam Down without the shake: start line one frame after the low mux
**Timestamp:** 2026-12-11 16:17 WITA (UTC+08:00)
With V63ep's Beam Down the owner saw the picture shake up and down. Cause: V63ep sent the start line (`40h|64−N`) in the same transaction as the low mux. A smaller mux ratio only takes effect when the scan reaches its end (the owner's observation), but a start line takes effect at once. So the rest of the frame being scanned was shown shifted by N rows, every plane.
- The start line is now its own transaction, sent one estimated frame after the low mux, once the beam has wrapped into the parked rows:
  - pulse: `A8 (N−1)`, wait, `40|(64−N)`, rest of the hold, then the head `A8 3F 40 …`;
  - park: the plane, `A8 (N−1)`, wait, `40|(64−N)`, then the next head after the hold.
- The wait (`startLineDelayUs`) is the panel refresh estimate (`refreshEstimateHz`: the datasheet's 370 kHz at oscillator 8, ±10 %) × 1.25 + 200 µs, doubled below oscillator 8. At the defaults that is ~14.6 ms.
- If **Mux hold** is shorter than that wait, no start line is sent at all. The parked rows then show the top rows again (the V63en ghost), but nothing shakes. The Mux hold row shows a **"!"** in that case (e.g. "400 us !"), and the session log says which applies and the wait needed.
- SPI / SPI Async: `PlaneStream::mid` / `midLen` / `mid_wait_cycles` (48 B more heap). A park's pending start line survives between blocking sends.
- I2C: the same order with `holdUntil`. In Park mode with game time between frames, the start line often goes out just before the unpark (the CPU is busy drawing meanwhile), so the parked rows can ghost during that time; the SPI Async transport times it exactly.
- Tests:
  - `oled2_stream_test`, with the panel model, for every Mux low 2..16: the start line maps each parked row to its full-mux row. The wait is longer than a frame and within the hold, and is 0 for a 400 µs hold, Beam Up, Rewrite and Off; it doubles at oscillator < 8. "!" appears only when the hold is too short.
  - A pulse and a park stream over two blocking sends: start lines only right after a low mux and at least `mid_wait` later, 4 for pulse, 3 for park (one per gap between parks), no I2C violations.
  - `oled2_menu_test`, I2C Park: with a 400 µs hold no start line is sent; with 20 ms, `7E` precedes each unpark.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63ep — No HUD ghost in the parked rows with the top-down beam
**Timestamp:** 2026-12-11 15:56 WITA (UTC+08:00)
The owner's photo (Mux low 16, Beam Down (C8)) shows the yellow HUD a second time, upright, in the bottom 16 rows. That is exactly the datasheet's remapped-scan behaviour (Table 10-2): with C8h and MUX N, COM k shows RAM row N−1−k. Because the planes are mirrored for C8h, those RAM rows hold the top of the picture, and COM0..N−1 are the physical bottom rows. So during every low-mux phase (pulse or park) the bottom N rows showed the HUD instead of their own content. With the library's C0h scan the low-mux rows already match (COM k shows row k), which is why it never showed before V63en.
- With Beam Down, the low-mux transaction now also sets display start line 64 − N (`lowMuxCommands`): `A8 (N−1) 40|(64−N)`, e.g. `A8 0F 70` for Mux low 16 and `A8 01 7E` for 2. COM k then shows RAM row 63−k, the same row as at full mux, so the parked rows keep their own picture.
- The head that restores full mux also restores start line 0: `A8 3F 40` (SPI `buildHead(…, startLine0)`, I2C command list). An I2C restart without panel init sends `A8 3F 40 C0`; a full re-init restores both anyway.
- Beam Up (C0h) is unchanged (no start-line commands).
- Tests:
  - `oled2_stream_test` models the panel per the datasheet (C8h, MUX N, start line S: COM k shows RAM (N−1−k+S) mod 64). For every Mux low 2..16, every parked COM shows its full-mux row (63−k); the owner's 16 gives `70h`; C0h sends no start line. The head with the start-line reset decodes to `78 00 A8 3F 40 81 c 20 00 21 00 7F 22 00 07`.
  - `oled2_menu_test`: I2C Park with Beam Down sends `A8 3F 40 81 c`, the plane, `A8 01 7E` per plane.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63eo — Running version in the menu titles
**Timestamp:** 2026-12-11 15:42 WITA (UTC+08:00)
The owner wants to see which version is running without navigating anywhere or restarting the board.
- Main menu title: **"Minespclone  Vxxyy"** (two spaces; was "MINESPCLONE MENU").
- Others > About title: **"Minespclone Vxxyy"** (was "ABOUT"), on the OLED and in the TFT header.
- Both come from `MINESPCLONE_VERSION`, built into the flash string, so they follow every release automatically. The title buffer grew from 18 to 24 B (`menuTitleForState`), and so did the OLED About/saved-log title (16 → 24 B). The log-window title band allows 20 characters (was 12; "LOG #000002" still fits).
- Fit on the 128 px OLED: the main title is 98 px with the "1/7" counter at the right; the About title is 95 px, still clear of a "-120" scroll offset (rendered and checked).
- Tests: `others_menu_test` expects the new About title. Both UI goldens were regenerated; the only changes are the main-menu title (`Minespclone  VTEST` with the harness version) and the main page's framebuffer hashes.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63en — Beam direction: top-down scan (C8h) with mirrored planes
**Timestamp:** 2026-12-11 15:36 WITA (UTC+08:00)
With a slow divider the owner watched the beam scan from bottom to top, with the low-mux rows at the bottom rather than under the HUD, and asked to flip the beam order while keeping every pixel in place.
- New tuning-demo row **Beam** (before Reset defaults): **Down (C8)**, the new default, or **Up (C0)**, the library's own scan, as before.
  - Down sends `C8h` (COM scan reversed), which mirrors the image vertically, so each plane is mirrored before it is sent and pixels land where they were drawn.
  - The beam now runs top-to-bottom and ends at the low-mux rows, so in Park mode a frame finishes exactly where the panel parks. A mux ratio change only reverses the order within COM0..N−1, so the parked rows stay the same COM pins (bottom).
  - Toggling it applies at once (setup re-sent, planes redrawn); it does not auto-repeat.
- Sending mirrored:
  - I2C: the plane in the drawing buffer is mirrored in place before `display()` and restored after (512 byte swaps with a 16-entry bit-reverse table).
  - SPI / SPI Async: `PlaneStream::vflip` reads each data byte from its mirrored position (`mirrorByteAt`) while streaming, so no extra buffer.
- `setupCommands` now ends with `C0h`/`C8h` (7 commands). An I2C restart without panel init sends `A8 3F C0` so 1-bit drawing is back on the library's scan; a full re-init restores it anyway.
- `Settings::scan_flip` uses the former padding byte (`static_assert(sizeof(Settings) == 22)`). /oled2.cfg version 5; older files get the default, since that byte was padding.
- Tests:
  - `oled2_stream_test`: `mirrorPlane` maps every pixel (x, y) to (x, 63−y) and undoes itself; `mirrorByteAt` agrees with it; `rev8` checked for all 256 values. A `vflip` stream decodes to exactly the mirrored plane. The Beam row texts, toggle (setup + draw), `C0h`/`C8h` in the setup, no repeat and its place in the row order are covered, and the setup and session command lists are updated.
  - `oled2_menu_test`: the I2C plane is sent mirrored (and the drawing buffer restored); version 5 header; old files get the default.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63em — Loose-handshake safety nets: NOP padding, one real ACK per SPI session, bus recovery, datasheet START/STOP timing
**Timestamp:** 2026-12-11 15:28 WITA (UTC+08:00)
The SPI transports use a loose handshake: in the ACK slot they drive SDA low themselves and never read it. That is electrically safe with this panel (it only ever pulls SDA low and never stretches SCL), and the datasheet notes that ACK often cannot reach a valid low on these modules anyway. The cost is no error detection: a desync goes unnoticed, which is how the fade mode crept in. The owner agreed to three safety nets, plus a timing fix from the SSD1306 Rev 1.5 I2C table.
- **NOP padding.** `ssd1306_clean.h` now starts with 6 × `E3`. A STOP resets the I2C receiver but not a command still waiting for its parameters; the longest one (`26h/27h` scroll setup) takes 6. So a half-received command eats the NOPs, and the clean list is parsed from its first real byte. With nothing pending, they do nothing. The list is 28 B.
- **One real handshake per SPI session.** `oled2::panelAcks()` runs before every SPI / SPI Async session (start or restart):
  - a bus recovery, then the bit-banged probe `displayI2cProbe` on the panel's own pins, which reads the ACK;
  - no answer: the error goes to the log, the pins go back to the library (re-init), and grey mode is refused instead of streaming blind.
- **Bus recovery** (`displayI2cRecover`, device_platform.h; the I2C spec's bus clear): if SDA is held low, clock SCL with SDA released, up to 9 pulses, then send a STOP. It never drives a line high, and gives up if SCL is held low or SDA stays low. It also runs before every library init (`platformBeginSsd1306Menu`). It resets a stuck I2C receiver; the clean list then resets the modes.
- **START/STOP timing to the datasheet** (`phaseTiming`, set from the SPI clock when the streams are built). START hold ≥ 0.6 µs, STOP setup ≥ 0.6 µs and bus-free time ≥ 1.3 µs are now stretched to whole phases. 400 kHz is unchanged (1 phase each). At 2 MHz they are 2/2/3 phases, at 16 MHz 10/10/21; the cost is a few stream bytes per transaction. Data bits stay 3 phases (99 % of the stream), so above ~1.2 MHz the bit cycle (2.5 µs min) and, from 4 MHz, the SDA hold (0.3 µs min) remain faster than the datasheet, as before.
  - Buffers grew to fit 16 MHz: head 128 → 160 B per plane, tail 4 → 16 B, pulse 48 → 64 B, setup 256 → 320 B (heap, SPI sessions only).
- Tests:
  - `oled2_stream_test`, at all 8 SPI clocks: the setup and two pulse/head/plane/tail cycles decode to the same 7 transactions with no I2C violations, nothing overflows, and every START hold, STOP setup and bus-free gap meets 0.6 / 0.6 / 1.3 µs. 400 kHz gives 1/1/1. It also checks the NOP padding.
  - `display_detect_test`: a simulated panel stuck for 5 clocks fails the plain probe, is freed by the recovery (pull released) and then ACKs. A free bus only gets a STOP; 9 stuck clocks is the limit; one stuck for 100 is reported after exactly 9 clocks, with both lines released.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware; `panelAcks()` only runs on the ESP8266 SPI path.
# V63el — Clean SSD1306 state on every init and every grey session
**Timestamp:** 2026-12-11 15:14 WITA (UTC+08:00)
The owner asked whether a "fading opcode" was sent by accident, supplied the SSD1306 datasheet Rev 1.5, and asked to protect against any quirk and always restart clean. The firmware never sends `23h` (Set Fade Out and Blinking, added in Rev 1.2 along with `D6h` Zoom In). But the module has no reset pin, so any mode a stray byte switched on (the most likely source: garbage on the bus with the swapped dual-SPI lines before V63eg) stays until power-off. The library's init does not cover the Rev 1.2+ commands.
- New `ssd1306_clean.h`: one PROGMEM command list, 22 B. In order:
  - `2E` (scroll off; RAM access is prohibited while scrolling);
  - `23 00` (fade/blink off), `D6 00` (zoom off);
  - `A8 3F`, `D3 00`, `40` (64 MUX, no offset, start line 0);
  - `A3 00 40` (full vertical-scroll area);
  - `A4` (display follows RAM), `A6` (normal, not inverse);
  - `D5 80`, `D9 F1`, `DB 40` (timing/drive = the grey-mode defaults);
  - `AF` (display ON).
  - Remap, COM scan, COM pins and the charge pump stay as the library's init sets them.
- **Every panel init** (`platformBeginSsd1306Menu`: boot, the return to 1-bit after a grey session, after the SPI Probe) sends the list right after `oled.init()`, then re-applies the library's own contrast (`setBrightness(getBrightness())`), because grey planes leave `81h` at the last plane's value.
- **Every grey session** sends it before its own D5/D9/DB, in the same command transaction (`sessionCommands`): over I2C on the I2C transport, inside the setup stream on SPI / SPI Async. The SPI setup buffer grew from 96 to 256 B (28 commands encode to well under 256 phase bytes).
- Tests:
  - `oled2_stream_test`: the session command list starts with the clean list and ends with the session's timing, and the list's timing equals the defaults. It encodes into one transaction (both line orders) that decodes to exactly `78 00` + the 28 commands with no I2C violations, within 256 B.
  - `oled2_menu_test`: an I2C session start sends the clean list; `platformBeginSsd1306Menu` sends it first and restores the library contrast.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware. A power cycle clears any mode set before this version; from now on, every init clears it too.
# V63ek — Mux sync "Park": mux low right after each flush
**Timestamp:** 2026-12-11 14:52 WITA (UTC+08:00)
The owner's idea: a new mux ratio only takes effect when the scan row passes it. So `A8 01` sent while the beam is lower down lets the beam finish the current frame; it then wraps into the 2-row mux and stays there. Sending the low mux right after each flush (mux low → wait → mux high → flush → mux low) parks the panel after every plane. The plane in the buffer is scanned to the end, and the next plane starts from row 0 once the mux goes high again. The owner confirmed on the analyzer that mux sync really does act as a simulated vsync. Accepted risk: the beam can still be mid-flush, which tears at a consistent place.
- **Mux sync: Park** (new, after Pulse; Off → Rewrite → Pulse → Park → Off). Per plane: `A8 3F` + contrast + addressing, the 1024 B, then `A8 (Mux low − 1)`. The next plane waits until **Mux hold** has passed since that park. Time spent outside the transfer (game frame, blocking sends) counts, so it often waits nothing. The first plane of a session does not wait.
  - I2C: `present()` parks after `display()`. On a restart without panel init, `sessionStop` sends `A8 3F` so 1-bit drawing is never stuck at 2 rows.
  - SPI / SPI Async: `PlaneStream::pre_after` puts the mux-low transaction after the tail. `parked` survives `begin()` (blocking sends), and `resetPark()` runs at session start.
  - Plane time holds happen while parked (dark), unlike Pulse.
- **Mux hold** now goes to **20 ms** (was 2 ms): 50 µs steps to 2 ms, then 500 µs, wrapping between 0 and 20 ms; shown as "400 us" / "11.5 ms". In Park mode it should cover the rest of a frame (up to ~11.5 ms at the default 87 Hz) for the beam to be sure to wrap before the next plane.
- The Pulse I2C wait uses `holdUntil` (yields above 2 ms) instead of `delayMicroseconds`. On host builds `holdUntil` returns at once (the mock clock does not run).
- Tests:
  - `oled2_stream_test` decodes Park over two blocking sends: every plane is followed by the `78 00 A8 01` park; the first plane does not wait; the waits between planes are the full hold, except after the 300-tick "game" gap, which only waits the rest. Both line orders, no I2C violations.
  - It also covers the Park row text and wrap, the `muxHoldStep` steps/wrap, and the hold texts.
  - `oled2_menu_test` checks the I2C Park command order per plane (`A8 3F 81 c`, plane, `A8 01`).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63ej — Finer plane brightness; Left/Right auto-repeat across the menu
**Timestamp:** 2026-12-11 14:42 WITA (UTC+08:00)
The owner asked for finer plane brightness control, and for holding Left/Right to repeat everywhere in the menu UI, the log viewers included.
- **Plane brightness** (tuning demo, Plane 0..3) now steps by **1** per press (was 8). While held it speeds up: ×1 for the first 7 repeats, then ×4, then ×16 from the 20th, so 0→255 still takes about 3 s. A fresh press starts at 1 again (`contrastStep`).
- **Left/Right auto-repeat** works like Up/Down already did: the first press acts at once, then repeats start after a 500 ms hold, every 75 ms (the existing ≥90 ms gap between menu events applies). It works everywhere the menu takes keys: settings rows, the live and saved log viewers (one page per step), the Wi-Fi keyboard and the OLED tuning demo.
  - Held keys act once only where repeating would be harmful:
    - menu settings repeat only on numeric rows (`menuRowRepeats`: seed, world size, ground, water, slab pool, chunk steps, retry steps, FOV, ray steps, brightness). Toggles, mode cycles (output mode, renderer, cache size…) and actions act once;
    - in the tuning demo, repeats apply to plane brightness, plane time, mux low/hold, precharge 1/2, osc freq and divider (`rowRepeats`). Demo, bit depth, transport, SPI speed/lines, buffering, mux mode and reset act once, because they restart the panel, start the demo world, or are toggles;
    - the Apply dialog does not repeat.
  - `menu_key_repeat` (0 = press, n = n-th repeat) reaches `handleMenuAction` and `oled2::demoInput`.
- Tests:
  - `oled2_menu_test` holds keys through `updateMenuInput` with the mock clock: a press gives +1, nothing before 500 ms, 8 repeats from 500 to 1200 ms give 7×1 + 1×4, a fresh press gives 1 again, and holding Bit depth changes it once. It also checks the repeat allowlists, and the existing brightness step expects 127.
  - `oled2_stream_test` checks `contrastStep`, the clamping at both ends with fast steps, and 1 per press.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63ei — Plane time up to 500 ms (slow frame rates to try locking with a low mux)
**Timestamp:** 2026-12-11 14:36 WITA (UTC+08:00)
The owner wants a bigger Plane time range: slower frame rates make it easier to see whether each plane locks to the panel scan with the low-mux pulse.
- **Plane time**: free, then 0.25 ms steps up to 20 ms, 1 ms steps up to 100 ms, 5 ms steps up to **500 ms**. Left from free wraps to 500 ms; right past 500 ms wraps back to free. Shown as "11.50 ms" / "250.0 ms". Moving off a step mark (e.g. a migrated 11.63 ms) snaps to the next mark.
  - Stored as `Settings::plane_t10` in 10 µs units (was `plane_us`, max 20,000 µs), so the Settings size is unchanged. `planeUs()` / `planeTimeStep()` live in oled_2bit_core.h.
  - 2-bit at 500 ms per plane is one full grey frame per second; 4-bit is 2 s.
- Long waits no longer block the ESP: the I2C path's `holdUntil` yields while more than 2 ms remain (the last 2 ms spin, for accuracy). The blocking SPI path yields while the stream is holding and the FIFO is empty. SPI Async was already non-blocking. Plane holds are cycle counts (500 ms × 160 MHz = 80 M cycles, fits in 32 bits).
- /oled2.cfg version 4. Version 2/3 files convert their plane time from µs to 10 µs units (V63eh's version 2 rule for the SPI speed still applies).
- Tests: `oled2_stream_test` checks the step sequence (241 steps from free back to free, every value increasing), the boundaries (20 ms, 100 ms), the snapping, the wrap, the 500 ms limit and the row texts. `oled2_menu_test` checks the version 4 header and the µs → 10 µs conversion.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63eh — SPI speed: slower choices, 400 kHz default
**Timestamp:** 2026-12-11 14:09 WITA (UTC+08:00)
The owner found the 2 MHz SPI phase clock too fast and asked for 400 kHz as the default.
- **SPI speed** choices are now 400 kHz, 800 kHz, 1 MHz, 1.25 MHz, 2 MHz, 4 MHz, 8 MHz and 16 MHz; the default is **400 kHz**. The old list was 1–20 MHz with 2 MHz as the default.
  - Each SPI clock is one I2C phase in dual mode, and a data byte + ACK is 28 phases, so the I2C bit rate is about clock × 9 / 28: 400 kHz → ~129 kHz, 1.25 MHz → ~400 kHz (standard Fast mode), 2 MHz → ~640 kHz.
  - The HUD shows "400 kHz" / "1.25 MHz" / "2 MHz"; the session log line shows the I2C estimate (`spiI2cRate`).
  - One plane takes ~72.8 ms at 400 kHz, so 2-bit grey will flicker there. 1.25 MHz (~23 ms per plane) matches what the I2C transport achieves.
- /oled2.cfg version 3. A version 2 file (V63ed..V63eg) keeps every setting except the SPI speed: its index referred to the old list, so it starts at the 400 kHz default.
- Tests: `oled2_stream_test` checks the 8 row texts, the 400 kHz default, the I2C estimate and the wrap. `oled2_menu_test` checks the version 3 header and the version 2 migration (settings kept, speed reset, gameplay flag kept).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
# V63eg — Dual SPI line order fixed (measured): high bit of each pair on MISO/SCL
**Timestamp:** 2026-12-11 13:50 WITA (UTC+08:00)
The owner's zoomed analyzer capture (D0 SDA/MOSI, D1 SCL/MISO, D2 SCK) shows the clock and data on the wrong lines. **SDA** carried a perfectly regular square wave, one period per 4 SCK pulses (2 µs at 2 MHz), which is the I2C clock pattern. **SCL** carried the irregular data. So the ESP8266 dual write puts the high bit of each 2-bit pair on **MISO** and the low bit on **MOSI**, the opposite of the order the code assumed. The panel was getting clock as data and data as clock.
- `sda_high_bit` now defaults to 0, and "SPI Lines: Normal" means low bit on MOSI/SDA, the measured order. "Swapped" keeps the old order. The mapping lives in `sdaHighBitFor()` (oled_2bit_core.h), so it is host-tested. A saved /oled2.cfg with "Normal" now gets the correct order; anyone who had saved "Swapped" should set Normal again.
- The SPI Probe comment notes the measured order.
- Burst length confirms 2 bits per clock: 64 bytes in ~127 µs at 2 MHz (256 clocks).
- Tests: `oled2_stream_test` checks that the defaults give Normal = SDA carries the low bit, and Swapped = high bit. The existing stream tests already decode both orders.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware; please re-capture (SCL should now be the regular wave).
# V63ef — Dual SPI confirmed; no more dead time between FIFO chunks
**Timestamp:** 2026-12-11 13:46 WITA (UTC+08:00)
The owner's logic analyzer capture of the dual-SPI transport (D0 SDA/MOSI, D1 SCL/MISO, D2 SCK) shows **dual mode works**: both MOSI and MISO carry data during each SCK burst, and both lines hold their level between bursts. Each burst lasts ~127 µs, which matches 64 bytes in 256 clocks at 2 MHz (2 bits per clock). But a new burst starts only every ~258 µs: ~130 µs of dead time after each chunk, so a plane took about twice as long as it should (~29 ms instead of ~14.6 ms at 2 MHz), more than two panel refreshes, so it still tore.
- Cause: the SPI Async timer fires one chunk + 4 µs after the last fire, but the ISR built the chunk (`PlaneStream::next`, 9 expanded bytes) *before* loading the FIFO, so the transfer started late. The next fire found the SPI still busy and skipped a whole period. The blocking SPI path also built each chunk only after the previous one finished.
- Fix: `ChunkPrefetch` (oled_2bit_core.h). The next chunk is built right after the current one is loaded, while it clocks out; when the SPI goes idle the prebuilt chunk is loaded at once. The prebuilt chunk is timestamped with when it will start on the wire, so the mux hold and plane hold still count from the wire. The timer ISR waits up to 30 µs for the SPI to go idle instead of losing a period to interrupt jitter. Expected: chunks back to back, ~14.6 ms per plane at 2 MHz (~3.6 ms at 8 MHz).
- Tests: `oled2_stream_test` drives `ChunkPrefetch` the way `spiPump` does (a chunk takes D ticks on the wire): same 6 transactions for 2 planes with the mux pulse, both line orders, no I2C violations, exactly one wire gap ≥ the hold per plane and no other dead time.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware; please re-capture.
# V63ee — OLED Special Mode: SPI Probe for a logic analyzer
**Timestamp:** 2026-12-11 13:22 WITA (UTC+08:00)
The owner has a logic analyzer and wants to check whether the ESP8266's dual-line SPI write actually works (the SPI transports rely on it; it has never been measured).
- New row **Experimental > OLED Special Mode > SPI Probe** (Run; "n/a" without the D7/D6 wiring or off the ESP8266). It shows the wiring on the panel ("SPI PROBE": D5 SCK, D7 MOSI = SDA, D6 MISO = SCL, 1 MHz, "Any key stops (60 s max)"), then the SPI takes the pins and repeats three bursts every 1 ms at 1 MHz, 50 µs apart:
  - **A** dual mode, 4 × `E4` (pairs 11 10 01 00): 16 SCK pulses if the length register counts 2 bits per clock in dual mode (32 if not). The line toggling on every clock carries the low bit of each pair, the one toggling every second clock the high bit → SPI Lines Normal (high bit on MOSI/SDA) or Swapped. MISO never moving = dual mode does not drive it.
  - **B** dual mode, 1 × `1B` (pairs 00 01 10 11): ends with both lines high. The gap after A shows whether the lines hold low between transfers, the gap after B whether they hold high (they must hold for the I2C stream between FIFO chunks).
  - **C** single mode, 1 × `A5`: 8 clocks, MOSI 1 0 1 0 0 1 0 1, MISO not driven (reference).
  - Any key (or 60 s) stops it: dual bit cleared, `SPI.end()`, LovyanGFX panel init again. The menu does not draw while it runs. The serial log lists the bursts and what to look for.
- The second check needs no new code: Tuning Demo with Transport SPI at 1 MHz and the analyzer's I2C decoder on D7 (SDA) / D6 (SCL) should show writes to 0x3C (`00 A8 01`, `00 A8 3F 81 FF 20 00 21 00 7F 22 00 07`, `40` + 1024 bytes) if the whole path works.
- Burst constants in `oled_2bit_core.h` (`PROBE_*`); the probe in `device_oled_2bit_impl.h`. A drawing of the expected traces for both bit orders was sent with this version (spi_probe_expected.png, not in the repo).
- Tests: `oled2_menu_test` — the page has 4 rows; SPI Probe says n/a on the host and selecting it changes nothing (no panel init, no state). The SPI register path only runs on the ESP8266.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.
# V63ed — OLED tuning demo: real mux pulse (vsync trick), also on I2C
**Timestamp:** 2026-12-11 12:12 WITA (UTC+08:00)
The owner saw tearing in the demo and asked whether the mux trick was used. It was not, really: V63dz–V63ec only re-wrote `A8 3F` before each plane, and only on the SPI transports (Mux sync said n/a on I2C). The trick is a pulse: drop the mux ratio to a few rows for a moment so the row counter wraps, then restore 64 rows, so the frame restarts with the plane. The owner notes the panel needs at least 2 rows (mux 0, i.e. 1 row, does not work); the datasheet only lists 16..64.
- **Mux sync** (demo HUD): Off / Rewrite (`A8 3F` before each plane, the old behaviour) / **Pulse** (new default). Pulse, before each plane: `A8 (rows - 1)`, wait **Mux hold**, then `A8 3F` with the plane's contrast and addressing.
  - New rows, shown only in Pulse mode: **Mux low** 2..16 rows (default 2 = `A8 01`), **Mux hold** 0..2000 µs in 50 µs steps (default 400 µs: a 2-row scan at the default timing is about 2 × 180 µs, so the counter wraps at least once).
  - Applies to every transport now. I2C: `A8 xx`, `delayMicroseconds(hold)`, then `A8 3F 81 cc` before `display()`. SPI / SPI async: the pulse is its own command transaction at the start of each plane, and the stream holds (CPU cycle count, like Plane time) before the head; the hold runs from when the pulse bytes are queued, so it includes up to one FIFO chunk still shifting out.
- `/oled2.cfg` version 2 (the settings grew): a V63ea..V63ec file is ignored once and the defaults load (with Mux Pulse); Apply saves version 2.
- `[OLED2]` session log describes the mux mode on every transport (`mux pulse before each plane: A8 01 (2 rows), hold 400 us, then A8 3F`).
- Tests: `oled2_stream_test` — pulse mode decodes as [addr 00 A8 01], head with A8 3F, data, per plane, both line orders, and the head waits at least the hold after the pulse; mux rows (default Pulse/2/400, low and hold rows only in Pulse, ranges, texts), clamp of bad values. `oled2_menu_test` — the I2C demo sends A8 01 and A8 3F; the file is version 2.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP. Whether the pulse removes the tear on this panel is for the board to tell: try Pulse vs Off on Motion left/right, then Mux hold (shorter until it breaks).
# V63ec — OLED tuning demo: Live game and Screenshot demos
**Timestamp:** 2026-12-11 09:16 WITA (UTC+08:00)
Owner request: a gameplay demo rendered in real time (no game control, the demo HUD still works), "Realtime game demo failed" if it cannot start, and a screenshot of random gameplay rendered once and refreshed when the bit depth changes.
- New demos 8 **Live game** and 9 **Screenshot** (Demo row of the tuning demo HUD). The game renderer (`engineRenderViewport`, the 48-row gameplay crop, current renderer and output mode) draws into rows 16..63 of the grey planes; the demo HUD keeps rows 0..15, so every setting still applies live.
  - Live game: the camera stands at a random spot and turns 0.03 rad per frame; interlaced like gameplay (the planes are cleared once when the demo world starts, then each frame redraws every other row).
  - Screenshot: a new random spot each time the demo is picked; one complete frame (interlacing off for it), kept in the planes and rendered again only when the planes are new — bit depth, transport, SPI speed/lines, buffering or Reset defaults. HUD moves and other settings do not re-render.
- Demo world: generated in RAM for the game demos only. Stored regions are ignored (`world_ignore_stored_regions`), so nothing is read from or written to the save slot (generated chunks are not dirty, and the demo never edits). The pool is capped at 24 slots (3x3 spawn area + edit reserve) so the grey planes still fit; a random spot in the middle half of the world, up to three tries, then the centre. Released (`releaseWorldMemoryAfterSave`) and the player position/camera restored when another demo is picked or the demo is left. `[OLED2] game demo world at x, y, z (n pool slots, free B)` is logged.
  - It is refused while a world is already in memory (pool allocated): the picture then says "Realtime game demo failed" / "Screenshot demo failed" with "(see the [OLED2] log line)", and an `[OLED2]` line gives the reason (world in memory, no pool, spawn area not loaded). Picking the demo again retries.
- `drawPlanes()` has an override so the renderer's pixels land in the plane set being drawn (double buffering).
- Tests (`oled2_menu_test`): Live game starts a demo world (pool ≤ 24 slots), draws at least two grey levels, renders once per pass and turns the camera; Screenshot starts its own world, does not re-render on service passes or HUD moves, re-renders after a bit-depth change; switching to Shade bands releases the pool and restores the player; 30 seeds all load; with a world in memory the demo refuses, leaves that pool alone and shows the failure text; leaving with No releases everything. Host renders of both demos checked by eye (after fixing the striped first version: the demo cleared the planes before each interlaced frame).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.
# V63eb — OLED tuning demo: "Apply settings?" in plain 1-bit; fewer panel restarts
**Timestamp:** 2026-12-11 08:59 WITA (UTC+08:00)
Owner question: does the OLED restart when entering and leaving the grey modes? It did: every exit re-ran the LovyanGFX panel init, and in the demo so did every Bit depth / Transport / SPI speed / SPI lines / Buffering change. And the Apply prompt has to be normal 1-bit: it was drawn inside the grey HUD, so settings that broke the picture also hid the question.
- Select in the demo now stops the grey session, sets the panel up for 1-bit again (LovyanGFX init: contrast, timing, addressing, I2C pins), and shows **APPLY SETTINGS?** as an ordinary 1-bit screen: a summary of what would be applied (bit depth, transport, plane contrasts; D5 / D9 / DB codes; plane time hold/free), the three options with the selected one inverted, and what it does ("Save, back to the menu" / "Drop changes, back to menu" / "Back to the demo"). Left/right move, Select picks. Cancel starts the grey demo again with the same settings and position; Yes and No go to the menu (already 1-bit). The menu stays blocked while the prompt is up.
- Demo restarts keep the panel as it is unless the transport goes from SPI back to I2C (LovyanGFX has to take the pins back): no blank flash when changing bit depth on I2C, or speed / lines / buffering / bit depth between SPI modes. Entering the demo never re-initialised the panel and still does not.
- Leaving the demo or grey gameplay still re-runs the panel init once, so the menu always comes back with the normal settings.
- Tests: `oled2_menu_test` — an I2C bit-depth restart leaves the panel's init count unchanged; Select stops the session, re-initialises the panel once, rebinds the canvas, sends one plain frame with the prompt drawn and keeps the menu blocked; Cancel restarts the grey session. Host render of the prompt checked by eye.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.
# V63ea — OLED Special Mode: tuning demo (1-4 bit planes, live HUD, Apply dialog)
**Timestamp:** 2026-12-11 07:44 WITA (UTC+08:00)
Owner request after trying V63dz: adjust while watching several demos, including motion (to see tearing); HUD in the top 16 rows (the yellow band), up/down pick a setting, left/right change it, Select asks "Apply settings? [Yes] [No] [Cancel]"; nothing is saved unless confirmed; bit depth 1..4 with a brightness per plane (255/128/64/32), pre-charge, oscillator, divider, SPI speed, vsync timing and other tweakables, reset defaults, the list wraps.
- **Tuning Demo** (Experimental > OLED Special Mode): rows 0..15 HUD (line 1 `< setting   value >`, line 2 transport, bits, planes/s, frames/s), white in every plane; rows 16..63 the picture.
  - Rows: Demo, Bit depth (1..4), Plane 0..3 (contrast, step 8; only planes in use), Transport (I2C / SPI / SPI async; SPI only with the OLED on D7/D6), SPI speed (1, 2, 4, 5, 8, 10, 16, 20 MHz phase clock; I2C ≈ a third), SPI lines (Normal/Swapped), Buffering (single/double, SPI async), Plane time (0 = free, 250 µs steps to 20 ms: each plane lasts at least this long — the manual vsync), Mux sync (A8 3F before each plane), Precharge 1 and 2 (D9, 1..15), Osc freq (D5 high nibble, 0..15), Divider (D5 low nibble, 1..16, with a refresh estimate: 370 kHz / (divider × (P1 + P2 + 50) × 64), the datasheet's typical oscillator at setting 8, so only a guide for other settings), VCOMH (DB: 00/20/30/40), Reset defaults (left/right; keeps the chosen demo). Up/down wrap.
  - Demos: Shade bands (2^N levels), Gradient, Grad left, Grad right (1 px per frame), Motion left, Motion right (every 32 px a black column next to a white column on mid grey, 1 px per frame), Motion + gradient, Plane bars (one bar lit in each plane alone, then all; to compare plane brightness, with reference bands above).
  - Changes apply at once: plane contrast and plane time with the next plane, D5/D9/DB sent immediately, bit depth / transport / speed / lines / buffering restart the session. If the planes do not fit in the heap the previous setup is kept.
  - Select → "Apply settings?" with left/right: **Yes** saves to `/oled2.cfg` and returns to the menu (gameplay uses these), **No** drops the changes and returns to the menu, **Cancel** goes back to the demo. Without Yes nothing is saved. "Reset settings" in Experimental also deletes `/oled2.cfg`.
  - Motion pacing: blocking transports draw one frame per refresh; SPI async with single buffering draws once per full plane cycle into the planes being shown (tearing visible), with double buffering into the other set, which the interrupt switches to only between full cycles.
- **Grey Gameplay** (was 2-bit Gameplay): uses the applied settings (bit depth, transport, contrasts, timing); every output mode is dithered to 2^N levels (4x4 ordered dither between levels); HUD and crosshair drawn into every plane each frame. The ON/OFF choice is saved in `/oled2.cfg`; its value shows e.g. "ON 2b I2C". Each extra plane is 1 KB of heap while playing; if they do not fit, gameplay stays 1-bit and the row says "ON (failed)".
- The Transport / SPI Clock / SPI Lines / Dim Contrast rows of V63dz moved into the demo; the page is Grey Gameplay, Tuning Demo, Back.
- I2C transport: contrast and setup now through LovyanGFX `writeCommand()` (0x81 per plane, D5/D9/DB per session) instead of `setBrightness()`.
- Core (`oled_2bit_core.h`): N planes, `PlaneStream` with two plane sets (swap between full cycles) and a plane hold in CPU cycles, `buildCommands`, `levelOf(tone, bits, x, y)`, `Planes`, demos, HUD, `Settings` with the row list, texts and adjust rules (texts in PROGMEM).
- Tests: `tests/cpp/oled2_stream_test.cpp` (1..4 planes, both line orders, with/without mux: exact bytes per plane and contrast order; set swap only at a cycle end; plane time; setup transaction D5/D9/DB; levels at every depth; demo pictures: bands, motion pair moving 1 px per frame, plane bars; HUD row visibility, wrap and ranges; refresh estimate). `tests/ui/oled2_menu_test.cpp` (menu rows; demo start sends planes at 255 then 128 and D5 80 / D9 F1 / DB 40; HUD white or black only; menu blocked; rows wrap; bit depth 2→3 sends three planes with plane 2 at 64; contrast change sent with the next plane; Precharge sends D9 F2; a hidden plane row moves the cursor; moving demo draws a frame per pass; Cancel / No / Yes, the file written and read back; gameplay toggle saved; a session with the saved 3-bit settings sends 3 planes and ends on the first menu frame; dual board refused). Host renders of all demos, 4-bit and the dialog were checked by eye.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP; the SPI/Timer1 code has never run, and LovyanGFX `writeCommand()` on the SSD1306 I2C bus is assumed, not yet compiled.
# V63dz — Experimental > OLED Special Mode (2-bit demo and gameplay)
**Timestamp:** 2026-12-11 07:10 WITA (UTC+08:00)
Owner request: an "OLED Special Mode" under Experimental, OLED boards only, with "enable 2-bit mode in gameplay" and a "2-bit mode demo" (gradient test). The menu stays ordinary 1-bit; only the demo and gameplay use 2-bit. Asked which way to send the planes, the owner chose to have every transport selectable in the menu, to compare them on the board.
- How 2-bit works: two bit planes shown in turn, H (bit 1) at contrast CF and L (bit 0) at a lower "Dim Contrast" (default 68), so the 4 levels read dark / dim / mid / bright. H is the menu canvas itself (LovyanGFX page buffer); L is 1 KB of heap, only while a 2-bit session runs.
- New page **Experimental > OLED Special Mode** (only when the display is OLED-only; `menu_items_experimental_oled`): **2-bit Gameplay** (OFF/ON), **2-bit Demo** (Run; any key returns), **Transport** (I2C / SPI / SPI Async), **SPI Clock** (1/2/4/8 MHz phase clock; I2C bit rate is a third), **SPI Lines** (Normal/Swapped: which bit of each SPI dual-line pair drives SDA), **Dim Contrast** (08..C8 in steps of 10), Back. Settings are RAM only: a restart is back to normal 1-bit. New `STATE_MENU_OLED_SPECIAL` (19, traced as MENU_MAIN; assert updated) and `MENU_PAGE_OLED_SPECIAL`, title "OLED SPECIAL".
- Transports (`device_oled_2bit_impl.h`):
  - **I2C**: LovyanGFX as for the menu, `setBrightness(CF)` + `display()`, then L swapped into the page buffer, `setBrightness(dim)` + `display()`, swapped back. Works on every OLED wiring; each plane takes as long as a menu frame (~22 ms on the owner's board), and in gameplay the planes only change between frames.
  - **SPI** (OLED on D7/D6 only): the V63aj idea in the firmware. SPI1 in dual-line write mode (MOSI = SDA, MISO = SCL, `SPI1U` bit 12) shifts a pre-encoded I2C phase stream from the 64-byte FIFO; per plane a command transaction (A8 3F mux re-write, 81 contrast, 20 00 horizontal addressing, 21 00 7F, 22 00 07) and a data transaction with the 1024 plane bytes. Blocking (polling).
  - **SPI Async**: the same stream, chunks refilled by a Timer1 interrupt (IRAM, touches RAM only); it keeps alternating H and L by itself, so both planes get equal time while the game renders. One plane = 7,280 stream bytes: 14.6 ms at 2 MHz (69 planes/s), 3.6 ms at 8 MHz.
  - Leaving a session (demo key, or the first menu frame after gameplay) stops the SPI/timer, re-runs the LovyanGFX panel init (contrast, addressing, I2C pins) and binds the menu canvas to its buffer again (`oledMenuReattach`). Anything that flushes the canvas during a session (save screens) goes to the 2-bit planes.
- Demo: status line (transport, planes/s, dim contrast), four bands of levels 0..3 in a white frame, and a 0..255 ramp dithered to 2 bits (4x4 ordered dither between levels: 13 steps). `[OLED2]` log lines: session start (transport, clock, lines, contrasts, free heap), planes/s every 2 s, session end.
- Gameplay: every output mode is dithered to 4 levels (`oled2::levelOf`, brightness and invert applied); HUD and crosshair are drawn into both planes (white = level 3).
- `oled_2bit_core.h` (portable, host-tested): phase writer (runtime SDA bit), nibble table, plane heads/tail, `PlaneStream` (blocking pass or loop until `requestStop()`, which ends after a whole plane), tone → level, `drawDemo`.
- Host: `tests/ui/mock/Arduino.h` defines `MINESPCLONE_HOST_MOCK` (keeps the SPI/Timer1 code out of host builds); the LovyanGFX mock has `setBrightness` and records the contrast and first byte at each `display()`.
- Tests: `tests/cpp/oled2_stream_test.cpp`: the stream decoded by a model I2C slave, both line orders, with and without the mux re-write: exact command bytes, 1024 data bytes per plane, H at CF then L at the dim contrast, looping alternation and a clean stop on a whole plane, chunks ≤ 64 B, every ACK low, no SDA change while SCL is high except START/STOP; tone mapping solid at 0 and 255 and rising. `tests/ui/oled2_menu_test.cpp`: row only on OLED-only boards; page rows and title; transport stays I2C without the D7/D6 wiring; demo sends H at CF then L at 68 with the right buffer each time; band levels; menu does not draw over the demo; any key ends it, the panel is initialised again and the canvas is back on the panel buffer; a gameplay session ends on the first menu frame; a dual board cannot start one. Host renders of the demo and a 2-bit gameplay frame were checked by eye.
- Noticed during checks: `tools/oled_gameplay_check.sh` crashed once (segfault after mode 0) right after this change; 16 runs since (ASan, Valgrind and 14 plain) were clean and V63dy's tool ran clean. Not reproduced; reported, not explained.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP (the SPI/Timer1 code is ESP8266-only and has never been compiled or run). Hardware order: I2C demo first (grey bands should be visible, with flicker); then SPI at 1-2 MHz (if nothing or garbage: try SPI Lines Swapped); then SPI Async; then gameplay.
# V63dy — 4x2 Bayer: revised order
**Timestamp:** 2026-12-11 06:42 WITA (UTC+08:00)
The owner checked V63dx's order and replaced it: `1 5 7 3 / 7 3 1 5` for HDDA and the plane renderers, `1 7 / 5 3 / 7 1 / 3 5` (the transpose) for V-Sweep.
- `device_oled_screens.h`: `bayer42Value` returns the rank itself (packed `0x51373751`). The ranks are thresholds in eighths: a cell turns on once the tone passes rank/8 (`t * 8 > rank * 255`). So the 1s light at 1/8, the 3s at 3/8, the 5s at 5/8 and the 7s at 7/8, and a tile shows 0, 2, 4, 6 or 8 dots (5 levels, switch points centred between them). White is solid: rank 7 turns on at tone 224, below the gamma's top tone 254.
- `tests/cpp/bayer42_test.cpp`: the new matrices cell by cell; for all 256 grey levels the lit cells are exactly the ranks ≤ an odd R (even dot counts only, never decreasing), at tile offsets too; black 0, white 8; all 5 levels occur. Grey inputs per dot count 0/2/4/6/8: 56 / 68 / 52 / 48 / 32 (uneven because of the shared mild gamma in front of every dither mode).
- Host gameplay render: 4x2 Bayer lights 2,762 (HDDA) and 2,772 (V-Sweep) of 6,144 body pixels (4x4 Bayer 2,857).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.
# V63dx — 4x2 Bayer output mode (OLED)
**Timestamp:** 2026-12-11 06:36 WITA (UTC+08:00)
The owner asked for a 4x2 ordered dither in their own order: `1 5 8 4 / 7 3 2 6` for HDDA and the plane renderers, and its transpose `1 7 / 5 3 / 8 2 / 4 6` for the vertical sweep.
- New OLED output mode **"4x2 Bayer"**, appended as index 13 (OLED modes 13 → 14), so every board's saved output mode keeps its meaning. TFT modes are unchanged.
- `render_output.h`: `DITHER_BAYER42` (4 wide × 2 tall) and `DITHER_BAYER24` (2 wide × 4 tall, the transpose; not a menu entry).
- `device_oled_screens.h`: `bayer42Value(col, row)` reads the order from one packed constant (`0x51263740`, rank − 1 per cell); `ditherPixelMode` modes 6 and 7. Tone → 9 levels as `(t * 9) >> 8`, so black lights no cell and white (top tone 254 after the gamma) lights all 8.
- `device_ui_oled.h`: the gameplay dither picks `DITHER_BAYER24` when the 4x2 mode is on and V-Sweep renders. This is read per strip, so changing the renderer in the menu applies on the next frame.
- `tools/oled_modes_sheet.py`, `tools/output_modes_sheet.py`: name list updated.
- Test: new `tests/cpp/bayer42_test.cpp` (in `tests/ui/run.sh`): the matrix cell by cell against the owner's order; for all 256 grey levels the lit cells of a tile are exactly ranks 1..n (n never decreasing, at tile offsets too); all 9 levels occur; black 0 cells, white 8 — for both orientations.
- Host gameplay render (`tools/oled_gameplay_check.cpp` with the renderer forced): 4x2 Bayer lights 2,832 / 6,144 body pixels with HDDA and 2,822 with V-Sweep (4x4 Bayer: 2,857); the HDDA and V-Sweep frames differ in 29,728 of 131,072 preview pixels.
- Not changed, noticed: the 8x8 / 4x4 / 2x2 Bayer modes use `(t + 1) >> k`, and the gamma tops out at tone 254, so at brightness 0 pure white leaves one threshold cell dark (2x2: 3 of 4 lit).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.
# V63dw — stack headroom for the log viewers; menu stages traced
**Timestamp:** 2026-12-11 06:20 WITA (UTC+08:00)
The owner's V63dv build (`.map`/`.elf`) and capture (2026-12-11 06:12). Static RAM 46,088 → 44,256 B (.rodata 10,208 → 8,304, .bss 33,480 → 33,552): −1,832 B, estimate was ~1.65 KB. Since V63dr: 52,548 → 44,256 B (−8,292 B). V63dv ran: two gameplay sessions, Log to Flash with PX1 Auto picking window 1024 + Scan (37,740 B of text → 8,234 B, 21%), the saved-log viewer, About and Benchmark PX1-K.
The capture's problem: the boot before it stopped during `STACK_PROBE_MENU_RENDER` (reset reason External System), and in this session opening the saved log `session_000018.px1` (1,855 rows) left **576 B** of stack (peak 2,996 B above the loop baseline). Frame sizes read from the ELF's function prologues: `renderOledMenuScreen` 768 B and `renderOledSpecialScreen` 624 B. The menu page's locals (8 items, 8 × 20 values, a 160 B description) were reserved before the special screens were even tried, so the viewer decoded the file and went through LittleFS reads on top of about 770 B it never used. The About arrays (5 sprite copies, 5 × 28 big-title rows, logo/slice) sat under every saved log too.
- `device_ui_oled.h`: `renderOledMenuScreen` only dispatches. The plain page is `renderOledMenuPage`; the special screens are `renderOledWifiPage`, `renderOledSavedLog`, `renderOledLiveLog`, and About's extras are `renderOledAboutWindow`, each `noinline` with only its own locals. While the saved-log viewer reads the file, it now holds just its 5 text rows and alert flags.
- `device_ui_tft.h`: same split. `renderMenuPageTft` (items, values, rows) and `menuTftHeader` (title bar, shared); the live and saved log viewers draw the header and return before any menu item is built.
- Expected: about 0.8–1.1 KB more stack headroom while viewing logs, About and the Wi-Fi pages (the next capture's `STACK_PROBE_MENU_RENDER` lines show the real number).
- `device_diagnostics.h`: menu states 11..18 (display, log categories/storage/trim, Wi-Fi mode, Others, Experimental, erase confirm) map to `MENU_MAIN` and no longer trace as "Stage: UNKNOWN"; `device_session.h` asserts `STATE_MENU_ERASE_CONFIRM == 18`, so a new state fails to compile until it is mapped.
- `device_ui.h`: Log to Flash "Instant" logs "Flash flush instant (every line)" (was "every 0 s").
- Checks: goldens unchanged; `tools/ui_capture.sh` 83 TFT and 146 OLED frames (log viewers and About included) pixel-identical to V63dv.
- Validation: V63dv compiled and run on the ESP8266 by the owner (gameplay, logging, viewers, benchmark); V63dw source + host tests (`tests/ui/run.sh` rc=0), not yet compiled.
# V63dv — menu, save-screen, TFT and OLED texts in flash
**Timestamp:** 2026-12-10 23:38 WITA (UTC+08:00)
The owner's V63du build (`.map`/`.elf`, 2026-12-10 23:33): .rodata 10,988 → 10,208 B (−780 B; estimate was ~680 B), .bss and .data unchanged; static RAM 46,868 → 46,088 B. This version continues the string sweep through the next four files (literals still in DRAM per the V63dt ELF: `device_ui.h` 714 B, `device_ui_tft.h` 456 B, `device_oled_screens.h` 428 B, `storage.h` 259 B).
- `device_ui.h`: `MENU_STR("…")` copies a fixed row value into the row's buffer (ON/OFF, modes, renderer names, "current", "[x]"…). Dynamic labels (`MenuSetting::label`) now take a buffer too, filled into `menu_label_pool[row]` ("Continue (New)", "Max Depth", the erase labels; "No Saved Logs", "Session"). `menuTitleForState` copies the page title from flash into an 18 B buffer. Log lines that passed literals through `%s` (Wi-Fi mode, recording on/off, "(not saved)", pool Manual/Auto, the three resets, Wi-Fi sub-screens) are split into one flash format per case; the text written is unchanged. `menuRenderDiagFinish` takes a flash name.
- `storage.h`: save-screen texts via `SAVE_UI_P("…")` (one 28 B buffer); `saveEnterFlashFull` takes a flash reason.
- `device_ui_tft.h`: `deviceUiDrawTextf` is a macro over `deviceUiDrawTextfP` with a flash format (`vsnprintf_P` on the ESP8266); fixed Wi-Fi manager texts are drawn through it; "Unable to open log file" is copied before drawing.
- `device_oled_screens.h`: includes `platform_flash.h`; `OLED_P("…")` (one 26 B buffer, one use per call) for the Wi-Fi scan/connect/keyboard texts and the splash; `platformSnprintf` for its formats; the 9×9 crosshair is a `PROGMEM` char table read with `pgm_read_byte`.
- Estimated saving about 1.65 KB (1,719 B of literals, minus 72 B of new buffers); the next `.map` gives the number.
- Checks: TFT and OLED goldens unchanged; `tools/ui_capture.sh` (83 TFT and 146 OLED menu frames) and `tools/oled_screens_preview.sh` (46 screens) render pixel-identical before and after the change.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP.
# V63du — /files messages in flash; VTables: Flash recorded
**Timestamp:** 2026-12-10 23:19 WITA (UTC+08:00)
The owner's V63dt build (`.map`/`.elf`, 2026-12-10 23:10) compiles; static RAM 52,548 → 46,868 B (−5,680 B): .rodata 15,372 → 10,988, .bss 34,776 → 33,480, .data 2,340 unchanged. Of that, V63dt's code −1,651 B (`menu_px1_hint` −640, `menu_px1_bench_hint` −160, `menu_dyn_desc` +320, `wifi_scan_ssids` −380, benchmark buf/reader/files −440 (+4 pointer), snapshot zero −256, `SPRITES` −100); all 59 vtables (−3,460 B) moved to flash with the IDE's **VTables: Flash** option; about −570 B from a smaller rebuilt core (`schedule_recurrent_function`, UdpContext `__PRETTY_FUNCTION__`, `__func__` strings). The earlier ".map" sent as V63ds was a V63dr build (version string); V63ds added no static RAM.
- `device_files.h`, first file of the string sweep (it had ~1 KB of literals in DRAM): the 19 upload failure messages (`FilesUpload::fail` now takes a flash string and copies it with `platformFlashCopy`), the 10 file-operation results (`what`, copied once into a 56 B stack buffer) and the /files/api/list JSON formats (`platformStreamPrintf`, `print(platformFlash(...))`) are in flash. About 680 B.
- `platform_flash.h`: `platformStreamPrintf(stream, "fmt", ...)` = `printf_P(PSTR(fmt), ...)` on the ESP8266, plain `printf` elsewhere.
- Fix: an upload whose path is a folder ("A folder has that name") was answered 423 Locked, because the reply code was 423 for any message starting with 'A' (meant for "A world is running"). The upload state now carries the code (`errCode`): 423 only for a running world, 400 otherwise.
- README (ESP8266 build steps and the `arduino-cli` FQBN, `vt=flash`) and DEVELOPMENT (Decisions) record VTables: Flash as the build setting.
- Tests: `handlers_test` — uploading onto a folder name gives 400 with "A folder has that name"; into a missing folder gives exactly "Upload failed: Target folder missing" (the flash copy is checked end to end). `tests/ui/run.sh` fails if `device_files.h` gets a plain `u.fail("`, `what = "` or `s->printf("` again.
- Validation: V63dt compiled for the ESP8266 by the owner (not yet run); V63du source + host tests (`tests/ui/run.sh` rc=0), not yet compiled.
# V63dt — static RAM quick wins (from the V63ds .map/.elf)
**Timestamp:** 2026-12-10 22:56 WITA (UTC+08:00)
The owner sent the V63ds build's `.map`/`.elf`: static RAM .data 2,340 + .noinit 60 + .rodata 15,372 + .bss 34,776 = 52,548 B. Our string literals in .rodata are about 4.5 KB (next pass, file by file); this version moves the buffers that only one screen or feature uses.
- `device_ui.h`: one `menu_dyn_desc[320]` replaces `menu_px1_hint[2][320]` and `menu_px1_bench_hint[160]` (800 → 320 B). The live hints (heap, % of text, benchmark progress) are built only for the selected row; the other PX1 rows show their static flash text. Log lines build the window/table name in a 16 B stack buffer.
- `device_ui.h`: the Wi-Fi scan list (`wifi_scan_ssids`, 12 × 32 = 384 B) is malloc'd when a scan finishes and freed on cancel, Back, leaving Wi-Fi settings and the serial exit (`wifiScanRelease`). If the allocation fails the list shows no networks.
- `device_px1_bench.h`: the source/output files, the `LogReader` and the 256 B copy buffer are one `Work` struct allocated by `start()` and deleted by `cleanup()` (about 300–430 B, only while the benchmark runs); new stop reason "not enough heap".
- `storage.h`: the 256 B zero block used to check an empty snapshot is a byte loop.
- `about_sprites.h`: the `SPRITES` table is `PROGMEM`; `marker(line, slice, out)` copies the sprite with `memcpy_P` and returns bool (OLED and TFT About viewers and `tools/about_sprites/gen_about_sprites.py` updated; the generator reproduces the header byte for byte).
- Expected saving about 1.5 KB of .bss/.data; the next build's `.map` gives the exact number.
- Tests: `others_menu_test` marker checks use the copy; UI harness and `tools/ui_capture.cpp` allocate the scan list. Golden `menu_snapshot.txt`: the unselected PX1 window/table rows show their static descriptions.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or flashed.
# V63ds — failed New World keeps the old save; regrow for manual pools
**Timestamp:** 2026-12-10 22:35 WITA (UTC+08:00)
From the owner's V63dr capture (2026-12-10 22:24, OLED, Wi-Fi STA, "I can't play while Log to Flash is on"): Engine pool set to a manual cap ("Slab cap: 9 KB", about 28 slots), Log to Flash on with the PX1 writer (Auto: 512 B + Scan, 1,380 B). The pool got only 20 of its 28 slots; the spawn area needed 18 data slots + 4 kept for edits; `Spawn preload FAILED chunk=3,1,3 … free=4/20` four times in a row (`Pool too small for the spawn area: 20 slots …`). After Restart and Log to Flash off the pool got 24 slots and the world started.
- **Regrow skipped manual pools:** `worldRegrowPoolForSpawn` (V63cp) returned at once when `cfg.max_pool_slots` was set, so the PX1 writer was never released. Now it only skips a manual pool that already has its cap (freeing heap cannot add slots to it); one below its cap is rebuilt like an Auto pool, up to the cap.
- **A failed New World deleted the previous save:** `initNewWorld` called `deleteSavedWorldSlot` before the spawn preload (the comment assumed pool allocation was the only failure). In the capture, attempt 1 said "Slot will be replaced" and attempt 2 "New slot": the old world was gone with no new one. Now `world_ignore_stored_regions` makes `loadSubChunkResultImpl` skip the slot's region files (and their access log line) during the new world's preloads; the slot is deleted only after both preloads succeed, right before the first save. On failure the flag is cleared and the message says the previous save is kept.
- Heap after the pool across the four failed attempts: 10,144 / 9,360 / 9,472 / 9,360 B. The first drop (784 B) happened while Wi-Fi STA kept retrying (it allocates and frees buffers); this capture does not show whether it is a leak. A capture with Wi-Fi STA off would tell.
- Tests (`spawn_pool_retry_test`): 8. manual cap above what the heap allows regrows to the cap after the hook frees heap; 9. world A saved, New World B one slot short fails, A is still on flash and continues with its seed, then a successful B replaces it. Case 7 (manual pool already at its cap is not regrown) unchanged.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet flashed.
# V63dr — quieter [TRACE], Others > Restart
**Timestamp:** 2026-12-10 22:08 WITA (UTC+08:00)
From the owner's capture of an Experimental > Factory reset on V63dp (2026-12-10 21:56): it worked (LittleFS reformatted, `used 16384 / 2072576 B`; EEPROM defaults written; `Software/System restart`, previous stage `MENU_INPUT`), and the same boot found the OLED board on D2/D1 (`SSD1306 on the I2C default pins (SDA 4, SCL 5, 0x3C)`). Free heap when ready: 21,984 B. The capture was flooded with `[TRACE] Stage: MENU_RENDER`, one per OLED redraw.
- `device_diagnostics.h`: `[TRACE] Stage:` prints only when the stage differs from the last one printed (`last_logged_stage`). Loud stages alternate with quiet loop stages (`setStageQuiet`), so the old check against `current_stage` printed MENU_RENDER again after every loop. The RTC breadcrumb (crash stage) still follows every change; a failed RTC write still prints.
- Others > **Reset** is now **Restart** (`menu_name_restart`; the log line says "Restart from the menu"), so it is not confused with the resets in Experimental. Item id and action unchanged.
- `docs/DEVELOPMENT.md`: hardware-checked items (OLED on D2/D1, factory reset, Benchmark PX1-K) and an updated waiting list.
- Noted from the capture, not changed: OLED menu render leaves about 1.9 KB of stack at its deepest (`STACK_PROBE_MENU_RENDER after=1872 B`); the boot before the reset had `free=18568 max block=14216` (24% fragmentation) after 105 s.
- Tests: `others_menu_test` checks MENU_RENDER prints twice (not six times) across five render/quiet loops and a page change. Goldens: Others row 2 label "Restart".
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet flashed.
# V63dq — Scan uses the word scan; Auto may pick Scan (after the on-device benchmark)
**Timestamp:** 2026-12-10 21:51 WITA (UTC+08:00)
The owner flashed V63dp (first ESP8266 build since V63co: compiled and ran) and sent Benchmark PX1-K. CPU 160 MHz, free heap 18,952 B; input 32,768 B, but only 210 B from saved logs (the rest built-in filler lines, which compress worse than real logs: 33–49% here vs 12–30% on the host corpus), so the timings matter more than the sizes. Every read-back ok; scan-w ran stable.
- Encode per 256 B block: hash tables 2.1–3.4 ms; Scan 5.6 / 6.2 / 9.0 / 13.5 ms at 256 / 512 / 1024 / 2048 B; **scan-w 4.3 / 4.2 / 5.4 / 7.1 ms** (23 / 32 / 40 / 47% less, same output; the ~40% estimate held).
- Flash write: plain text 3.7 ms per 256 B on average; PX1 blocks (about 80–120 B) 1.4–2.2 ms; LittleFS spikes of 30–74 ms in every row, close 12–20 ms (one 165 ms). A hashed PX1 session costs about the same time per byte of text as plain text (≈2.6 ms encode + 1.7 ms write vs 3.7 ms) and puts 2–3× less on flash; 2048 + scan-w is about 9 ms per 256 B (≈35 µs per text byte).
- Read-back (decode + flash read): 122–154 ms for 32 KB, about 4 µs per byte.
- Writer heap on the ESP: 1,124 B (256 + Scan) to 3,940 B (2048 + 1024 B table).
- Changes:
  - `LOG_PX1_TABLES[0]` (Scan) is now sets 0, ways 1: the word scan. Benchmark rows keep both: "scan" forces the byte scan, "scan-w" the word scan.
  - Auto may pick Scan (the V63dj exclusion is gone). Scan has the smallest writer and the smallest logs at each window, so Auto now chooses Scan with the biggest window that fits free heap / 12: on host 15 KB → 256 B, 20 KB → 512 B, 30 KB → 1024 B, 40 KB+ → 2048 B; still plain text when even 256 + Scan does not fit. At the owner's boot heap (18,952 B, budget ≈1,580 B) that is 512 + Scan (≈1,380 B) instead of 256 + 256 B table (1,380 B, the worst row of the benchmark).
- Tests: `log_limit_test` expects Auto to pick Scan, checks the menu's Scan writer uses the word scan; goldens: the Auto hints at 20,000 B free now read "window 512 B auto, table scan auto", 1,392 B, 17.2%.
- Validation: V63dp on hardware (above); V63dq source + host tests (`tests/ui/run.sh` rc=0), not yet flashed.
# V63dp — PX1 v3 speed-ups (same output)
**Timestamp:** 2026-12-10 20:57 WITA (UTC+08:00)
The owner asked to compare v1 / v2 / v3 encode speed (host, 1024 B window, 128×4 table, best of 5): logs 22.7 / 36.8 / 44.7 ns/B encode, 21.7 / 11.9 / 15.3 decode; voxels Plains 7.5 / 29.1 / 44.5 encode; Mountains 20.7 / 64.8 / 94.1. Then a QOI-style hashed pair index (pairs stored at hash(first 3 copied bytes)) was tried in the lab: 1.5–2.5× faster encode, ~25% faster decode, but bigger output than v2 on voxels and most of v3's gain lost on logs (15.0–15.2% vs 14.43%; same-prefix log lines and air/stone runs collide). Not taken; encoder/decoder-only work instead, **byte-identical output** (checked on the 21 captures and three voxel presets at five settings):
- `PairList`: each pair packed in one 32-bit word (`d(k)`, `l(k)` accessors), found with one compare per entry and moved to the front with one `memmove`. Same size (256 B), same order.
- Encoder pair check: skips pairs that cannot beat the best so far, tests the first byte first, compares only the pair's length (was a full `lenAt` measure per pair).
- `Lru::find`: 4 entries per 32-bit word with an exact SWAR byte test (the first hit is the lowest index; valid only below `n`).
- Relative search: first byte tested before the full measure.
- Host result, v3 before → after: logs encode 45 → 41–42 ns/B, decode 15.2–15.7 → 11.6–11.7 (v2: 11.9); voxels Plains encode 45–59 → 29 (v2: 29–31); Mountains 95 → 78 (v2: 64–76). Profile (callgrind) before: main loop 31%, `lenAt` 17%, LRU 27% (find + touch). The ESP8266 runs one instruction at a time, so the word-wise LRU lookup should matter more there than on the host; not measured.
- Validation: source + host tests (`tests/ui/run.sh` rc=0; JS still byte-identical to the C++ encoder). Firmware compile and hardware not run.
# V63do — PX1 format version 3 (hybrid: two op layouts picked by the window)
**Timestamp:** 2026-12-10 19:59 WITA (UTC+08:00)
From the owner's op-by-op session (RLE as LZ at distance 1, tiny `110` ops, long LZ length-first, every short-LZ split, short LZ without long LZ, uses for the freed `110`), the owner chose the hybrid: the stream's window (header byte 5, already there) selects the layout, so nothing is added to the stream.
- **Near layout** (window 256 / 512 / 1024 B): short LZ `10` + 14 bits split as log2(window) distance bits / the rest length (8/6, 9/5, 10/4); `110sssss` = pair slots 32..63; 64 pairs. No long LZ: a longer match is cut to the short op's longest length and continue (`111`) carries it on.
- **Far layout** (2048 B): short LZ 9/5; `110` = long LZ, distance in count form (`110qdddd qddddddd`) then VLQ length: 2 bytes up to distance 16, 3 up to 2048 (was 4); 32 pairs.
- **No RLE** in either: a run is a literal and LZ at distance 1.
- Result on the 21 captures, % of the text, v2 → v3: 256 Scan 30.15 → 29.70; 512 Scan 17.56 → 17.29; 1024 Scan 14.33 → 13.89; **1024 + 1024 B table (default) 14.77 → 14.43**; 2048 Scan 12.73 → 12.18; 2048 + 1024 B table 13.35 → 13.08. All outputs decoded back exactly.
- Cost: +128 B in the log writer and in each decoder (64 pairs; the firmware always reserves 64); host encode +17% with the hashed table, +4% with Scan; decode unchanged.
- `px1.h`: `VERSION 3`, `Layout::forWindow`, `PairList` with a runtime capacity, `EncoderCore::usableLen` / member `shortOk` / `lzCost`, decoder layout from the header. RLE kind removed from the encoder and decoder.
- `/files` page JS: `px1Layout`, decoder for both layouts, encoder ported to the near layout (1024 B), still byte-identical to `px1::Encoder` (`sample_cpp.px1` regenerated with the C++ encoder; `page_test.js` checks it). `tools/px1log.py`: both layouts.
- Old logs: a version 1 or 2 `.px1` shows "Old PX1 log (format before V63do): not readable. Delete it in /files." (now a flash string); `px1log.py` and the page refuse it with a message.
- `LOG_PX1_PERCENT` (Auto's choice and the menu hints) re-measured for version 3.
- Lab: `tools/px_lab/px1_v2.h` is a frozen copy of the version 2 codec; `px1_4n_gen.py` and `px1_4n_bench.cpp` now build on it (results unchanged).
- `docs/PX1_SPEC.md`: rewritten for version 3 (layout table, ops, worked examples re-checked with `px1log.py` for both layouts, section 11 with the lab history).
- Tests: `px1_codec_test` refuses version 2 as well as 1, writes a stream per window; `run.sh` decodes all four (both layouts) with Python and JS and compares; `px1_window_js_test.js` also checks the version-2 refusal; `log_limit_test` updated for the new note and percentages. Goldens: writer +128 B, new percentages in the hints.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run. **Download any version 2 `.px1` logs you want before flashing.**
# V63dn — string literals out of RAM (ESP8266)
**Timestamp:** 2026-12-10 17:46 WITA (UTC+08:00)
The owner asked where the firmware's debug strings live. Formats given to `platformLog`, `platformSerialPrintf`, `platformSnprintf` and `MENU_FMT` are `PSTR()` (flash) and menu texts are `PROGMEM`; the formatted text is on the stack only during the call. But a plain literal that is not a format (a `%s` argument, a path, a `static const char x[]`) stays in RAM for the whole run on the ESP8266. Those were moved to flash:
- `platform_flash.h`: `platformAppendf(buf, cap, pos, "fmt", ...)`, append with a flash format, so optional words are formats of their own instead of `cond ? "word" : ""` arguments. (`%S` for flash-string arguments is not used: not documented for the ESP8266 core, and it means a wide string on host and ESP32.)
- PX1 log settings: `logPx1TableName(ti, buf, n)` builds "scan" / "N B" in the caller's buffer (was a RAM table); the session-start serial line and both PX1 menu hints are built with `platformAppendf`.
- Session log header: `PROGMEM`, copied to the stack with `platformFlashCopy` for the write.
- Benchmark PX1-K: file paths from `px1bench::path(id)` (stack buffer), stop/fail reasons are codes (`Why`) turned into text with flash formats, the column-header line and ok/MISMATCH are formats, `runTableName` writes to a buffer.
- Splash title, version and subtitle: `PROGMEM` + `platformFlashCopy`.
- The two raw `Serial.printf` calls (LittleFS format result, display detection) now use `platformSerialPrintf`; the display line is built with `platformAppendf` (its wiring names and suffixes were RAM literals).
- Estimated RAM saved: about 0.9 KB of `.rodata` (not measured: needs an ESP8266 build's map file). Not covered: the rest of the firmware's non-format literals (`device_files.h`, `server.h`, `world.h` and others have some); a full audit is a separate job.
- Validation: source + host tests (`tests/ui/run.sh` rc=0; the host build defines `ESP8266`, so the `PSTR`/`snprintf_P` macro path compiles and runs against the mock). Firmware compile and hardware not run.
# V63dm — PX1-4n lab branch (distances in 4-byte steps), not adopted
**Timestamp:** 2026-12-10 17:32 WITA (UTC+08:00)
The owner asked for a branch copy of the encoder where every PX1 distance is a multiple of 4 (short LZ then reaches 2048 B, and the scan tries a quarter of the distances).
- `tools/px_lab/px1_4n_gen.py` generates `tools/px_lab/px1_4n.h` (namespace `px1n`, stream version 3) from the firmware's `px1.h`: short LZ field d/4 − 1, long LZ VLQ of d/4, relative LZ in 4-byte steps (encoder ±8 steps), `lenAt` refuses d % 4 ≠ 0, the hash table is keyed by (prefix, position mod 4), Scan steps by 4, word scan off. Decoder changed to match. Firmware untouched.
- `tools/px_lab/px1_4n_bench.cpp`: firmware codec vs 4n on the 21 captures at every window × table, every output decoded back (all exact).
- Result, % of the text, any distance → 4n: Scan 30.15 → 42.47 (256), 17.56 → 34.92 (512), 14.33 → 27.21 (1024), 12.73 → 20.28 (2048); 1024 B table at 1024: 14.77 → 28.52. Logs repeat at arbitrary byte offsets, so only about one repeat in four is 4n away; the longer short-LZ reach does not make up for it, and host encode time does not drop (fewer matches leave more positions to scan). Not adopted; table in `tools/px_lab/README.md`.
- `firmware_version.h` bumped to V63dm per the per-version rule; firmware code unchanged.
- Validation: lab bench (round trips exact) + `tests/ui/run.sh` rc=0.
# V63dl — PX1 Scan: word scan (benchmark-only)
**Timestamp:** 2026-12-10 17:25 WITA (UTC+08:00)
The owner asked whether Scan compares per byte or per dword, then to try a word version and measure it.
- Answer: per byte, every distance, nearest first; most distances fail on the first byte, so it is about one byte load per distance. A plain 32-bit load at `buf + i - d` cannot be used on the ESP8266 (unaligned loads fault).
- Tried in the lab (`/tmp`, not kept): a rolling 24-bit word (one load and shift per distance). Identical output, but slower on the host (each step waits for the last) and about the same instruction count on the LX106, so dropped.
- Kept: **word scan**, `EncoderCore::scanWords`, selected by `sets == 0 && ways == 1`. Aligned 32-bit loads (`memcpy` + `__builtin_assume_aligned`), an exact SWAR zero-byte test against the first byte repeated 4 times, then only the hits are checked, highest address first. So candidates and their order are the byte scan's, and the output is identical. Host: same speed (the compiler already vectorises the byte loop). LX106 cycle model on the 21 captures, per byte of text: 676 → 403 at 1024 B, 1,085 → 644 at 2048 B (about 40% less); about 14% of words hold the first byte. Not measured on the ESP.
- Benchmark PX1-K: 4 more runs, "scan-w" at each window (21 runs), so the board decides. Menu Scan still uses the byte scan.
- Tests: `px1_codec_test` checks word scan output == byte scan output at every window on every test input plus 4 KB random and 4-letter text (inputs capped at 16 KB); `px1_bench_test` expects 21 runs, 20 read-backs ok, and scan-w size == scan size at each window. Lab check before that: identical on the 21 captures + 3 stress inputs × 4 windows, ASan clean.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run (the aligned-load path is the part to watch on the ESP).
# V63dk — Experimental > Benchmark PX1-K (on-device)
**Timestamp:** 2026-12-10 16:59 WITA (UTC+08:00)
The owner asked for a benchmark of every PX1 option on the real hardware, covering not just encode time and heap but also flash write time, with the results to send back.
- New `device_px1_bench.h` (namespace `px1bench`, included after `device_log.h`), first row of Others > Experimental: **Benchmark PX1-K**. Select starts it, selecting again stops it, leaving the page stops it. Value: Run / Text / n/17 / Done / Stopped / Failed; the description shows the current step, then where the results are.
- Steps: Log to Flash is paused (the open session is closed and becomes input); up to 32,768 B of text is copied from the newest session logs through `LogReader` into `/logs/px1bench_src.txt`, topped up with built-in log-like lines if needed. Then 17 runs: plain text, and each window (256 / 512 / 1024 / 2048 B) × table (Scan / 256 / 512 / 1024 B). Each run allocates the same `LogPx1Writer` as a session, reads the input 256 B at a time, and times `encodeBlock` and each `File::write` separately (average and worst per block), plus the final flush+close. Every PX1 output is then read back through `LogReader` and compared with the input (timed). Work is spread over `loop()` calls (at most 15 ms or 16 blocks per call, `platformYield` between blocks), so the menu stays live.
- Results: `/logs/px1bench.txt` (header with version, CPU MHz, free heap and input makeup, then one line per run: output B and %, writer heap with free heap before/after the malloc, encode avg/max us, write avg/max us + close us, read-back us and ok/MISMATCH). Progress lines go to serial; when done, the file is replayed through `platformLog`, so it lands in the new session log too. Temporary files are removed; logging resumes as it was. It refuses to start with less free flash than 64 KB + the log reserve.
- `device_app.h`: `px1bench::service()` after `filesServiceOps()`.
- Tests: new `tests/ui/px1_bench_test.cpp` (ASan): a full run on a recorded session plus built-in text (17 lines, all 16 read-backs ok, Scan ≤ 1024 B table at every window, temporary files gone, logging resumed with the results in the new session), stop by leaving the page, stop by selecting again, run with logging off. `others_menu_test` updated for the new row. `run.sh` now uses `set -o pipefail`: `others_menu_test` had been failing behind `| tail -1` while the suite still passed. Goldens: Experimental has 5 rows.
- Host timings in the test are 0 (the mock clock does not move inside a step); the numbers only mean something on the board.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run.
# V63dj — PX1 Scan table option (no hash table)
**Timestamp:** 2026-12-10 16:42 WITA (UTC+08:00)
The owner asked how a hash-table-less encoder would do, especially at small windows, and then to add it ("flash write is slow anyway, so cpu use better trade"). Bench on the 21 captures with `px1.h`, findMatch trying every distance in the window (nearest first), round trips exact, % of the text:

| Window | Scan (0 B) | 64×2 | 128×2 | 128×4 | Scan compares per byte (logs / random) | Worst 256 B block (steps) |
|---|---|---|---|---|---|---|
| 256 | **30.15** | 31.54 | 30.84 | 30.24 | 71 / 253 | 59,421 |
| 512 | **17.56** | 20.23 | 18.60 | 17.88 | 76 / 506 | 118,297 |
| 1024 | **14.33** | 18.55 | 15.64 | 14.77 | 113 / 1,008 | 236,569 |
| 2048 | **12.73** | 17.85 | 14.34 | 13.35 | 181 / 2,000 | 473,113 |

Scan gives the smallest logs at every window and needs no table: 1024 B window + Scan is about 1.8 KB of writer for 14.33%, against 2.8 KB for 14.77% with the 1024 B table. Host time is 2–3.5× the hashed encoder (about 0.09–0.12 us per byte of logs); an ESP8266 estimate at about 6 cycles per compare and 160 MHz is about 1–2 ms per 256 B block for logs at 1024–2048 B, worst blocks around 9–18 ms. Not measured on the ESP yet.
- `px1.h`: `sets == 0` selects the scan in `findMatch` (3-byte check, then extend; stops early once a match reaches the end of the input); `insertUpTo` keeps no table. `tableBytes(0, 0)` is 0. Format and decoders unchanged.
- `device_log.h`: `LOG_PX1_TABLES[0]` is Scan (`LOG_PX1_TABLE_SCAN`), `LOG_PX1_PERCENT` gained its column, `logPx1TableName`. Auto still picks only hashed tables, until ESP encode times are in. The writer times each block (`encUs`, `encMaxUs`, `blocks`); the session-closed serial line now gives window, table and `encode N us/block avg, M us max (K blocks)`.
- `opts.cfg` v7: table index 0 is Scan; v5/v6 table indices are shifted by one on load.
- Menu: PX1 table cycles Scan / 256 / 512 / 1024 B / Auto; value "Scan"; the live hint adds "Scan tries every distance: no table, more CPU per block."
- Tests: `px1_codec_test` round-trips Scan (synthetic log at 1024 B: 38,802 B vs 40,204 B with 128×4); `log_limit_test` records and reads back a Scan session at 2048 B, checks writer size (no table), value, hint, v7 round trip, v6 index shift, and that Auto never picks Scan. Goldens: writer +8 B for the timing fields.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run.
# V63di — PX1 window/table Auto and heap hints
**Timestamp:** 2026-12-10 16:27 WITA (UTC+08:00)
The owner asked for a hint of the heap a change will use, and for an Auto option.
- **Auto** (after the largest size on both rows, and the new default): when a session starts, the writer gets at most free heap / `MINESPCLONE_LOG_PX1_AUTO_DIV` (12). Among the window × table combinations that fit (the other row's value if it is not Auto), it takes the one with the smallest log in the V63dh bench (`LOG_PX1_PERCENT`). If nothing fits: with both on Auto the session is plain `.txt`, so a low heap is left alone; with one fixed, the smallest writer for it. Host picks: 15,000 B free → .txt; 20,000 → 512 B window + 256 B table (1,512 B); 30,000 → 1024 + 512 (2,280 B); 40,000 → 2048 + 512 (3,304 B); 60,000 and up → 2048 + 1024 (3,816 B).
- **Hints:** the PX1 window and PX1 table rows get a live description (TFT box, OLED marquee): the heap a session started now would take, the window and table it would use (marked auto), the log size from the bench, the free heap (the open writer counted as free) and Auto's cap. In the plain-text case it says so. The static descriptions remain as the fallback.
- Serial: each PX1 session prints its window, table (auto marked), writer bytes and free heap.
- `opts.cfg` v6 (8 B) can store Auto; v3–v5 load with Auto for what they lack or hold out of range.
- `menuSetTftDescription` (unused since it was added) now serves the live rows; `logPx1WriterBytesOf` replaces the two copies of the writer-size sum; `logPx1WindowIndex`/`logPx1TableIndex`/`logPx1WriterBytes` became `logPx1WindowSetting`/`logPx1TableSetting`/`logPx1WriterBytesFor`.
- Tests (`log_limit_test`): Auto's choice at seven heaps checked against every combination within the budget, fixed halves, a session on Auto using the choice, the plain-text case and its hint, both hint texts, v6 round trip, v5 fallback. The fixed-size loops now pin the other row. Goldens: the two PX1 rows show Auto and the live text.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run. The Auto divisor and the plain-text cut-off are untested on the ESP's real heap: watch the `[LOG] PX1 window … free heap` line.
# V63dh — selectable PX1 match-finder table
**Timestamp:** 2026-12-10 16:15 WITA (UTC+08:00)
The owner asked where the rest of the PX1 writer's heap goes (512 B window: table 1,024 B, window 512 B, block buffer 263 B, input chunk 256 B, pair slots 130 B, the rest under 70 B) and then for the table size as a setting. Bench on the 21 captures (2,873,283 B of text, `px1.h`, round trips exact), % of the text:

| Table | Bytes | 256 B | 512 B | 1024 B | 2048 B window |
|---|---|---|---|---|---|
| 32×4 | 256 | 31.74 | 22.04 | 21.36 | 21.23 |
| 64×2 | 256 | 31.54 | 20.23 | 18.55 | 17.85 |
| 64×4 | 512 | 30.51 | 18.45 | 15.79 | 14.96 |
| 128×2 | 512 | 30.84 | 18.60 | 15.64 | 14.34 |
| 128×4 | 1,024 | 30.24 | 17.88 | 14.77 | 13.35 |
| 64×8 | 1,024 | 30.19 | 17.79 | 14.68 | 13.34 |
| 256×4 | 2,048 | 30.18 | 17.77 | 14.61 | 13.10 |

Offered: 64×2 (256 B), 128×2 (512 B), 128×4 (1,024 B, default, as before). At equal heap a bigger window beats a bigger table; 32 sets is too few for any window; 256×4 buys 0.2% for another 1 KB.
- `px1.h`: `EncoderCore` takes the table at runtime: `attach(storage, window, sets, ways)` puts the table first in the storage, `storageBytes(window, sets, ways)`, `tableBytes`. The set index is `& (sets - 1)` (sets must be a power of two, same result as the old `%`). The fixed `Encoder` keeps a `PX1_HASH_SETS × PX1_HASH_WAYS` table inside, so `/files` output and the JS port are unchanged.
- `device_log.h`: `LOG_PX1_TABLES`, `log_px1_table_index`, `logPx1WriterBytesFor(window, table)`; the writer records its table for the release message. `opts.cfg` v5 (8 B) adds the table index; v3 and v4 files keep the default table.
- Menu: Log storage > **PX1 table** (`MENU_ITEM_LOG_PX1_TABLE`, id 84), cycles 256 / 512 / 1024 B, saves options and starts a new session while recording. The PX1 window description now says its heap figures are for the 1024 B table.
- Writer heap (host build, 64-bit pointers; the ESP is a little smaller), windows 256 / 512 / 1024 / 2048 B: 256 B table 1,256 / 1,512 / 2,024 / 3,048 B; 512 B table 1,512 / 1,768 / 2,280 / 3,304 B; 1024 B table 2,024 / 2,280 / 2,792 / 3,816 B.
- Tests: `px1_codec_test` checks the default table on an `EncoderCore` gives the same bytes as `Encoder`, and that all three tables round-trip (synthetic log at 1024 B: 49,351 / 42,902 / 40,204 B); `log_limit_test` records a session with each table, reads it back, checks the writer size, the saved option and the v4 fallback. Goldens: Log storage has one more row.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run.
# V63dg — selectable PX1 log window
**Timestamp:** 2026-12-10 16:01 WITA (UTC+08:00)
The owner asked for the PX1 window to be settable (256, 512, 1024, 2048 B) after a benchmark. Benchmark on the 21 captured logs (all round trips exact):

| Window | Log size (of text) | Writer heap while recording | Decoder |
|---|---|---|---|
| 256 B | 30.24% | 1,975 B | 1,232 B (old ring) |
| 512 B | 17.88% | 2,231 B | 1,232 B |
| 1024 B | 14.77% | 2,743 B | 1,232 B |
| 2048 B | 13.35% | 3,767 B | 2,256 B |

Encode speed is about the same for all four. 1024 B stays the default.
- `px1.h`: `MIN_WINDOW` 256, `MAX_WINDOW` 2048. `EncoderCore` takes its history buffer and window at runtime (`attach`); `Encoder` keeps the fixed 1024 B store for `/files`. Header byte 5 is log2(window), 8..11; the decoder reads it, checks LZ distances against it and keeps a 2048 B ring (now 2,256 B, allocated only while reading a log or an upload).
- `device_log.h`: `LogPx1Writer` is one malloc of struct + window + CHUNK. `opts.cfg` v4 (7 B) stores the window index; v3 files load with the default. The pool-release message sizes the writer before the session restarts.
- Menu: Log storage > **PX1 window** (`MENU_ITEM_LOG_PX1_WINDOW`, id 83), cycles 256 / 512 / 1024 / 2048 B, saves options and starts a new log session when recording.
- `/files` JS decoder and `tools/px1log.py` read the window from the header (8..11).
- Tests: `px1_codec_test` round-trips all four windows, checks header byte and size order, refuses a forged header and window 4096; Python and `tests/files/px1_window_js_test.js` decode the 2048 B stream byte-exact; `log_limit_test` records a session at every window, reads it back through `LogReader`, checks the saved option and v3 fallback. OLED/TFT goldens: Log storage has one more row.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run.
# V63df — /files handler test fixtures back in git
**Timestamp:** 2026-12-10 15:49 WITA (UTC+08:00)
V63db reported `tests/ui/run.sh` stopping in `tests/files/handlers_test.cpp` with `std::out_of_range` (`substr(100)` on a 48 B string) and called it pre-existing. Cause: `.gitignore` has `*.r55`, which also matched the five region-file fixtures in `tests/files/fixtures/w0/`. They never reached the repo, so any checkout from git has only `meta.bin` (48 B), and the test, which picks the largest file there, ran its offset-100 checks on it. Working copies built from the owner's first full archive still had the fixtures, which is why the suite passed there through V63da.
- `.gitignore`: `!tests/files/fixtures/**/*.r55` after `*.r55` (checked in a scratch repo: the fixtures are tracked, other `.r55` files stay ignored).
- The five fixtures (`r_0_0`, `r_0_1`, `r_1_0`, `r_1_1`, `r_2_0_dirty`, 296–848 B) restored from the earlier archive.
- `handlers_test.cpp`: if no fixture is over 100 B it now fails with a message naming the missing `.r55` fixtures instead of throwing.
Version V63df. Includes V63de. Firmware unchanged except the version string.
Validation: source; host `tests/ui/run.sh` passes end to end again (with the fixtures; without them the handler test now fails with the message). Firmware compile and hardware not run. After committing, `git status` should list the five `.r55` files as new.

# V63de — Log viewers and About: no footer on the TFT, Nx7 text on the OLED
**Timestamp:** 2026-12-10 15:35 WITA (UTC+08:00)
Owner request: hide the HUD in About and the log viewers, and use the same font on both displays.
- **TFT:** the live log ("Show Session Log"), saved sessions and About no longer draw the two-line STA/AP footer; the text runs to the bottom edge, 13 rows instead of 11 (`menuLogViewRows()` = (SCREEN_H − 18) / 8). A status change alone (IP, WS clients, free heap) no longer redraws these screens; new log lines still redraw the live view.
- **OLED:** `renderLogWindow()` draws its rows in `font_kouzuNx7` (`drawTextClipped`, was Nx6 small), the font the TFT viewer uses. Same 5 rows of 9 px. A 24-column row of wide characters can be clipped at 123 px, as on the TFT (120 px); the widest About row is 101 px.
Version V63de. Includes V63dd.
Validation: source; host `tests/ui/run.sh` passes; TFT golden unchanged; OLED golden updated for this change only (the three saved-log viewer hashes; text, scroll limits and alerts unchanged); TFT and OLED About captures checked. Firmware compile and hardware not run.
Details: [V63de_Viewer_Footer_And_Font.md](version_history/V63de_Viewer_Footer_And_Font.md)

# V63dd — About: splash logo and big title
**Timestamp:** 2026-12-10 15:26 WITA (UTC+08:00)
Owner request: a fancier About header, the cube from the splash above "MINESPCLONE" in the bigger font, centred.
- **Logo:** four marker rows `@L0..@L3` draw the splash block. TFT: the V63bq grass block at 32 px wide (half 16, faces 12, with its shadow), 8 px per row. OLED: the splash cube drawn 2x (30x28), centred in its four 9 px rows; the dither is taken per output pixel, so the faces keep the fine texture.
- **Title:** `@T<text>` draws the text centred in `font_kouzuNx8` (TFT: `menuFontDrawTft`; OLED: `drawTextBig`). The About text now starts `@L0..3`, `@TMINESPCLONE`, a blank row, then the page hint. On the OLED the first screen is exactly the logo and the title.
- **Shared code:** the TFT splash block moved into `tftGrassBlock(cx, y0, half, side, yMin, yMax)` in `device_ui_tft.h`; `drawSplashScreen()` calls it with the old numbers (splash framebuffer hash unchanged on host). OLED `splashBlock()` is now `splashBlockScaled(..., 1, ...)`.
- The cube sprite (`@SC`, Claude's V63cw mascot) is no longer shown; its data is still in `about_sprites.h` (about 300 B of flash) until the owner decides to drop it.
Version V63dd. Includes V63dc.
Validation: source; host `tests/ui/run.sh` passes, goldens unchanged; `others_menu_test` checks the new header rows and the two marker parsers; host captures of the TFT and OLED About screens and the TFT splash checked. Firmware compile and hardware not run.
Details: [V63dd_About_Logo.md](version_history/V63dd_About_Logo.md)

# V63dc — About screen polish (cube logo, page hint, ChatGPT note placeholder)
**Timestamp:** 2026-12-10 14:56 WITA (UTC+08:00)
Text-only changes to the About screen (`menu_about_text`), from Claude's review of V63da:
- **Cube as logo:** Claude's voxel cube (`@SC0..2`) moved from the end of the text to right under "MINESPCLONE"; the beaver stays Claude's portrait.
- **Page hint:** "Up/Down: line, L/R: page" under the logo (118 rows; the OLED shows 5).
- **Build time:** "at HH:MM:SS (local)" under "Built <date>" (`__TIME__`, compiling PC's clock).
- **Thanks to:** `* name` + indented purpose, so no word sits alone on a row.
- **ChatGPT's note:** "- A note from ChatGPT -" between Gemini's and Claude's notes (order of arrival), with ChatGPT's own six-line note (each line ≤ 24 columns, avoiding OLED alert substrings).
Version V63dc. Includes V63db.
Validation: source; host `tests/ui/run.sh` passes, goldens unchanged; `others_menu_test` checks the new order, the logo position, the hint and the build-time row (118 rows, all ≤ 24 columns). Firmware compile and hardware not run.
Details: [V63dc_About_Polish.md](version_history/V63dc_About_Polish.md)

# V63db — WASM CI build fixed (freestanding `platform_flash.h`)
**Timestamp:** 2026-12-10 14:46 WITA (UTC+08:00)
The "Build WebAssembly" GitHub Action had failed on every push since `b6934b7` (V63v, 2026-12-08 03:51 WITA) with `'stdio.h' file not found` in `platform_flash.h`. The browser build (`engine/simulator.cpp`) is `-nostdlib` with no libc headers, and V63v made `device_diagnostics.h`, `world.h`, `storage.h` and `region.h` include `platform_flash.h`, which pulled in `<stdio.h>`/`<string.h>`.
- `platform_flash.h`: under `ENGINE_FREESTANDING` it no longer includes `<stdio.h>`/`<string.h>`; it declares the two libc functions its inline helpers use (`strncpy`, `strcmp`), which the simulator already defines. The simulator's own `snprintf` and `Serial` shim serve the other macros. ESP8266, ESP32 and desktop builds take exactly the same includes as before.
- `MINESPCLONE_VERSION` → V63db.
Version V63db. Includes V63da.
Validation: source; WASM build (`sh build-wasm.sh`, same command as CI) passes; the new `engine.wasm` loads in Node, creates a scene and renders, `console_command_test.js` passes; desktop `native_smoke` builds; `tests/ui/run.sh` gives the same result as V63da (both stop at the same pre-existing `std::out_of_range` in `tests/files/handlers_test.cpp`, the step after PX1). `web/engine.wasm` in the repo is not rebuilt. ESP compile and hardware not run.

# V63da — About: Gemini's own portrait and note
**Timestamp:** 2026-12-10 10:52 WITA (UTC+08:00)
The owner asked Gemini to design itself (Claude drafted nothing for it). Gemini sent a 24×24 drawing and a note; both are used as written:
- **Portrait** (`tools/about_sprites/gemini.txt`, sprite id `M`, markers `@SM0..2` under "* Gemini / UI designer, there from the first plan"): a celestial chibi with a blue-to-pink hair gradient, sapphire eyes, a floating 4-point star crest and a star emblem on its collar, using colours already in the generator's table. Regenerated with `gen_about_sprites.py`; the pixel and palette bytes match the hex Gemini computed by hand exactly, and so does its OLED mask (0x023A).
- **"A note from Gemini"**, 15 rows, above Claude's note (all rows within 24 columns, no OLED alert words).
All four collaborators now have a portrait. The About text is 100 rows on the TFT.
Version V63da. Includes V63cz.
Validation: source; host `tests/ui/run.sh` passes, goldens unchanged; `others_menu_test` checks the markers under Gemini's entry, five sprites, and the note order; TFT and OLED captures checked. Firmware compile and hardware not run.

# V63cz — About: Claude as a beaver
**Timestamp:** 2026-12-10 10:14 WITA (UTC+08:00)
Owner asked how Claude would draw itself as a furry, then said to add it. A **beaver** (it builds things, keeps them standing and fusses over how water flows through them): chestnut fur, cream muzzle and chest, two front teeth, the voxel cube's yellow hard hat and a bandana in the cube's blue, and a flat tail with a graph-paper grid. 24×24 under "* Claude / Structural engineer" (markers `@SB0..2`), matching CutieGPT under Companion; the cube stays at the end of the note. Drawing in `tools/about_sprites/beaver.txt`, regenerated with `gen_about_sprites.py` (three new colours in its palette table).
Version V63cz. Includes V63cy.
Validation: source; host `tests/ui/run.sh` passes, goldens unchanged; `others_menu_test` checks the new markers sit under Claude's entry and that there are four sprites; TFT and OLED captures checked. Firmware compile and hardware not run.

# V63cy — About: CutieGPT redrawn from ChatGPT's illustration
**Timestamp:** 2026-12-10 10:08 WITA (UTC+08:00)
ChatGPT's V63cx portrait was meant to look like a small Kouzy (its illustration shows Kouzy hugging CutieGPT), but at 24×24 it was nearly identical to Kouzy's portrait and used placeholder colours (pure magenta `#FF00FF`, pure yellow, `#31DA31`) with little lit on the OLED. Redrawn from the illustration, with the owner's agreement:
- **CutieGPT**: blue-rimmed glasses (Kouzy's are black), happy closed eyes, cream cheek fluff, an open smile, a dark green scarf with a yellow star, and the halo tilted with its star on the side. Colours from the owner's palette, plus blue for the glasses and a deeper pink for the tongue. The OLED lights the outline, glasses, scarf shade and halo.
- `Sprite` gains a `colors` field; the test checks every index against it (replacing V63cx's per-sprite constant).
- New `tools/about_sprites/`: the three drawings as text (one character per pixel) and `gen_about_sprites.py`, which regenerates `about_sprites.h` (checked: same output for the Kouzy and cube sprites).
- Docs: the V63cx CHANGELOG entry moved below the release marker, and its timestamp marked as unknown.
Version V63cy. Includes V63cx.
Validation: source; host `tests/ui/run.sh` passes (V63cx archive also passes it here: the ASan problem it reported was its environment), goldens unchanged; TFT and OLED captures checked. Firmware compile and hardware not run.

# V63cx — About: CutieGPT's companion portrait
**Timestamp:** 2026-12-10 07:35 WITA (UTC+08:00) as written by ChatGPT; it cannot be right (V63cw was 08:09), the real time is unknown. Entry moved below the release marker in V63cy.
Owner supplied the V63cw archive and invited ChatGPT to add its own portrait to the About screen.
- Added an original 24×24 CutieGPT mascot sprite: golden fox, glasses, green scarf, star halo and pink accents; 4 bits per pixel in flash with RGB565 palette and OLED lit mask.
- Added three `@SG0..2` marker rows beneath the existing `ChatGPT / Companion :3` credit, between Gemini and Claude's entry. Existing portraits and collaborator order remain unchanged.
- Extended `others_menu_test` to require the new marker and validate sprite coverage and OLED mask through the shared sprite table.
Version V63cx. Includes V63cw.
Validation: source + host tests; firmware compile and hardware pending.

# V63cw — About: Kouzy's portrait and Claude's mascot
**Timestamp:** 2026-12-10 08:09 WITA (UTC+08:00)
Owner: shared his character sheet (golden fox, glasses, green scarf, star halo, 16-colour palette) and gave the V63cv fox to Claude as its own mascot. Since a golden fox is the owner's look, and Claude's real logo is Anthropic's brand mark, Claude drew an original mascot instead: a blue voxel cube in a yellow hard hat (the "structural engineer", made of what Minespclone renders).
- **Kouzy**: 24×24 portrait under "Created by Kouzeru Matsukite", in colours from his palette (gold shades, pink inner ears, black glasses with brown eyes, green scarf, yellow halo and star).
- **Claude's cube**: 24×24 at the end of the note, replacing the fox.
- `about_sprites.h` replaces `about_fox.h`: palette sprites, 4 bits per pixel (index 0 = transparent), palettes as RGB565 byte pairs, an OLED lit mask per sprite (outlines, glasses, scarf shade and halo for Kouzy; outline and eyes for the cube). Marker rows are now `@S<id><k>` (`@SK0..2`, `@SC0..2`). 288 B of pixels + palette per sprite in flash; no RAM besides a 2-entry table.
Version V63cw. Includes V63cv.
Validation: source; host `tests/ui/run.sh` passes, goldens unchanged; `others_menu_test` checks the markers, parsing, and each sprite's coverage and OLED mask; TFT and OLED captures checked. Firmware compile and hardware not run.

# V63cv — About: AI collaborators, Thanks to, and a fox
**Timestamp:** 2026-12-10 08:01 WITA (UTC+08:00)
From ChatGPT's review of the About screen, agreed by the owner:
- The helper list is headed **"AI collaborators, in order of arrival"**, which keeps the owner's authorship and the AIs' assistance apart. Titles unchanged (ChatGPT asked to stay "Companion :3").
- New **Thanks to** section: LovyanGFX (both displays), ESPAsyncWebServer and ESPAsyncTCP (the web side), LittleFS and the ESP8266/ESP32 Arduino cores, and LEST by Jonathan Field (MIT), whose README gave ideas for the renderer (already credited in DEVELOPMENT.md).
- A **golden fox** at the end. ASCII art did not survive the proportional fonts (checked on both screens), so it is a 32×24 bitmap in `about_fox.h` with two layers: body (gold on the TFT, lit on the OLED) and white (cheeks, chest, tail tip; white on the TFT, dark on the OLED). The About text holds three marker rows `@FOX0`..`@FOX2`; the viewers draw an 8-row (TFT) or 9-row (OLED) slice of the bitmap on each, only while the About screen is open. 192 B of flash for the bitmap.
Version V63cv. Includes V63cu.
Validation: source; host `tests/ui/run.sh` passes, goldens unchanged; `others_menu_test` also checks the marker rows and that the two bitmap layers never overlap; TFT and OLED rendering checked on host captures. Firmware compile and hardware not run.

# V63cu — Experimental: three resets with confirmation
**Timestamp:** 2026-12-10 07:51 WITA (UTC+08:00)
Owner request: a factory reset under Experimental, then "all three" levels. The Experimental page now lists:
| Row | Erases | Keeps |
|---|---|---|
| Reset settings | EEPROM settings (incl. the saved Wi-Fi network: reach the board at 192.168.4.1 afterwards) and the log options `/logs/record.cfg`, `ws.cfg`, `opts.cfg` | worlds, session logs, other files |
| Reset settings+logs | the above, plus every session log | worlds, other files |
| Factory reset | settings, plus `LittleFS.format()` (worlds, logs, every file) | nothing |
Each opens one shared confirmation page (`MENU_PAGE_ERASE_CONFIRM`) titled "RESET SETTINGS?", "SETTINGS+LOGS?" or "FACTORY RESET?", with Cancel first (the cursor starts there) and "Erase settings" / "Erase settings+logs" / "Erase everything". Cancel returns to the row that asked. Erase logs what it does, closes the session log, fills the settings EEPROM bytes with 0xFF (`CONFIG_EEPROM_BYTES`, now one named constant also used by `EEPROM.begin`; a blank EEPROM boots with defaults), removes the files or formats, then `ESP.restart()`. Left/right on Erase do nothing.
Version V63cu. Includes V63ct.
Validation: source; host `tests/ui/run.sh` passes with goldens updated for this change only; `others_menu_test` covers each level on a mock file system (exactly the listed files go, EEPROM blank, one restart, format only for factory reset), titles and Erase labels, Cancel erasing nothing; screens checked for title fit on TFT and OLED. The UI snapshot harness resets the pending level between actions, so no snapshot step can erase. Firmware compile and hardware not run; how long `LittleFS.format()` takes on the 2 MB partition is unmeasured (the screen does not change while it runs).

# V63ct — Others page: About, Experimental, Reset
**Timestamp:** 2026-12-10 07:41 WITA (UTC+08:00)
Owner request: a way to restart without pulling power (for example after a world failed to start and left memory fragmented), plus an About page. The main menu gains **Others** (last row):
- **About** opens a scrollable text screen: version and build date, "Created by Kouzeru Matsukite", the three AI helpers in order of arrival (Gemini — UI designer, there from the first plan; ChatGPT — Companion :3; Claude — Structural engineer), the project's journey from V1 (27 Nov 2026) to PX1-K, and a short note from Claude. It reuses the saved-log viewer: `LogReader` now reads a built-in flash text for paths starting with `:` (`log_virtual_text` hook), so TFT and OLED both show it with up/down scrolling; it opens at the top and Select returns. Rows are at most 24 characters, so nothing wraps inside a word (the test checks it). TFT header shows the position (`1/55`), OLED the usual offset.
- **Experimental**: an empty page with Back, for later.
- **Reset**: Select logs `[UI] Reset from the menu (free heap ...)`, flushes the session log, then calls `ESP.restart()`. `restart()` rather than `reset()`: the SDK shuts Wi-Fi down cleanly first, and ESP32 has only `restart()`. Left/right do nothing on that row.
New ids are appended (`MENU_PAGE_OTHERS`, `MENU_PAGE_EXPERIMENTAL`, `STATE_MENU_OTHERS`, `STATE_MENU_EXPERIMENTAL`, six `MENU_ITEM_` ids), so saved values and earlier ids keep their numbers. The mock `ESP.restart()` counts calls.
Version V63ct. Includes V63cs.
Validation: source; host `tests/ui/run.sh` passes with goldens updated for this change only (main menu now 7 rows, OTHERS and EXPERIMENTAL pages; OLED main-menu hashes change with the "1/7" page counter); new `others_menu_test` (main row, About text fits 24 columns and opens at the top on TFT and OLED, scrolling limits, Experimental Back, Reset only on Select, Back returns to the Others row); `tools/oled_gameplay_check.sh` passes with the two new pages. Firmware compile and hardware not run.

# V63cs — device_ui.h split; OLED highlight centred after going back
**Timestamp:** 2026-12-10 07:23 WITA (UTC+08:00)
**Split (owner's plan):** `device_ui.h` (3,105 lines) now holds only what both displays share; the rest moved, unchanged, into files by what they drive. One translation unit, so the include order is part of the design (each file uses what the ones before define):
| File | Lines | Contents |
|---|---|---|
| `device_ui.h` | 1,387 | menu model and settings table, page changes, Wi-Fi manager logic, saved-log viewer logic, input, splash, frame/menu dispatchers |
| `device_log.h` | 578 | Log to Flash state and limits, PX1 writer, sessions, trimming, options, `LogReader`, `platformLogImpl` |
| `device_ui_tft.h` | 632 | save progress screen, descriptions and console, saved-log page, Wi-Fi manager and keyboard, menu screen, gameplay HUD |
| `device_ui_oled.h` | 373 | menu canvas, panel and TFT preview, special screens, menu screen, OLED-only gameplay |
| `device_player.h` | 162 | gameplay input to `engineStepPhysics` |
Every original line is in exactly one of the five files (checked); only the file headers and the include lines are new. The existing helpers (`device_oled_menu.h`, `device_oled_screens.h`, `device_ui_keyboard_renderer.h`, `menu_*.h`) are unchanged.
**OLED menu (owner report):** after going back from a submenu, the highlight could sit on the top row instead of the middle. The 3-row OLED window follows the last move (down: middle row, up: top row), and that direction carried over into the next page. Opening a page, going back, and returning from the Wi-Fi scan/password screens now reset it (`menu_scroll_direction = 0`), so the highlight is centred unless the list ends. Moving up and down within a page behaves as before. The TFT uses the same value: after a page change its focus row is 1 of 4.
Version V63cs. Includes V63cr.
Validation: source; host `tests/ui/run.sh` passes (TFT and OLED goldens unchanged; new `menu_back_center_test`: 7 submenu rows on four pages, fails on V63cr and passes now), `tools/oled_gameplay_check.sh` and `tools/oled_screens_preview.sh` run. ESP32 builds cannot be compiled on the host; their device_ui lines (Wi-Fi API differences) were checked by hand. Firmware compile and hardware not run. Not touched: `tools/device_ui_canvas_preview.cpp` already failed to build before this version; `tools/_splash_tmp.cpp` looks like a leftover temp file.

# V63cr — PX1 format version 2 (PX1-K) replaces version 1
**Timestamp:** 2026-12-10 07:03 WITA (UTC+08:00)
The owner's PX1-K layout is now the only PX1 format, in all four implementations: firmware `px1.h` (encoder + decoder), the `/files` page JS (decoder for downloads and the live log view, encoder for uploads), and `tools/px1log.py` (now a self-contained decoder; `tools/px1_decoder.py` removed). Header `"PX1L" 2 10`. Ops: `000` relative LZ (Δ8 + count), `001` RAW, `010` LRU stream (even counts), `011` pair slot (32 recent distance/length pairs), `10` short LZ (dist 9 + len 5), `110` RLE / long LZ, `111` continue at the last distance; count groups 1 + 7 bits, so every op is a whole number of bytes and blocks need no padding. Owner rules: no shared dictionary or tables; no version 1 compatibility.
- **Logs:** 14.77% of the text on the 21 captures (v1: 20.01%); 1 KB window. Encoders try relative distances −8..8 only (`PX1_REL_SEARCH`): 14.77% instead of 14.65% for about half the encode time.
- **RAM:** log writer 2,743 B (encoder 2,480 + block 263; v1 2,607); decoder 1,232 B (v1 1,120).
- **Speed (host, `tools/px1_bench.sh`):** encode 0.010 frames per 256 B block (v1 0.006), decode 0.013 frames per KB. Not measured on the ESP8266.
- **Version 1 refused:** a pre-V63cr `.px1` log shows one line in the OLED/TFT log viewer ("Old PX1 v1 log (before V63cr): not readable. Delete it in /files."), `/files` reports "old PX1 v1 stream", `px1log.py` exits with a message. Nothing is deleted automatically.
- **Docs:** `docs/PX1_SPEC.md` rewritten for version 2 (state, fields, ops, verified worked examples, container, encoder choices); the lab history is section 10; section 9 points to the v1/PX2 lab code. `tools/px_lab/px1_v1.h` is a frozen copy of the v1 codec that the lab generators now patch (all lab results reproduce).
- **Tests:** `px1_codec_test` (ASan/UBSan, fuzz, every op byte-aligned, v1 refusal) is now in `tests/ui/run.sh`, and so are the `/files` handler test and `page_test.js` (JS encoder byte-identical to the firmware; fixture `sample_cpp.px1` regenerated). The handler test's torn-upload case now cuts relative to the stream (PX1-K packed its 5,000 B input into 152 B, under the old fixed 200 B cut). `log_limit_test` checks the v1-log line.
Version V63cr. Includes V63cq.
Validation: source; host `tests/ui/run.sh` passes; JS encoder = firmware encoder byte for byte and JS/Python decoders = firmware on captures up to 447 KB; `streaming_failure_test`, `deferred_verify_test`, `flash_full_test` pass. Firmware compile and hardware not run.

# V63cq — Old-build compatibility removed
**Timestamp:** 2026-12-10 06:48 WITA (UTC+08:00)
Owner: there are no legacy boards and nothing is soldered, so earlier formats and wirings can be refused. Removed:
- **D6/D4 OLED wiring** (pre-V63bs): no longer probed at boot; `WIRING_LEGACY` and `MINESPCLONE_OLED_LEGACY_SDA/SCL` are gone. The kept wirings: D7/D6 (OLED only, 2-bit capable), D4/D6 + TFT (dual), D2/D1 (I2C default, OLED only), none = TFT only. An OLED left on D6/D4 is not found and the board runs TFT only.
- **Pre-seed world metadata** (V59-era `meta.bin` without seed/generator, `LEGACY_WORLD_MAGIC`): refused like any unknown file.
- **Log options** `opts.cfg` v1/v2: ignored (defaults kept); only v3 is read.
- **Renderer EEPROM codes** 3/4/5 and 0xA7–0xA9 from older builds: read as mode 0. Only the codes `saveConfig` writes are accepted.
- **One-time preset migration** (EEPROM +6 marker 0x59 that re-applied preset 0 once): removed; the byte is unused.
Kept on purpose: terrain generator versions (they decide how existing saved worlds continue to generate; dropping them would need a decision about current saves) and the `MINESPCLONE_SSD1306_MENU*` build flags (build options, not device data).
Version V63cq. Includes V63cp.
Validation: source; host `tests/ui/run.sh` passes (display detect for all four build modes now checks that a D6/D4 panel is not answered and auto mode falls back to TFT; `log_limit_test` checks a v2 `opts.cfg` is ignored); `streaming_failure_test`, `deferred_verify_test`, `flash_full_test`, `save_map_test` pass. Firmware compile and hardware not run.

# V63cp — World entry with Log to Flash on; PX1-K aligned codec lab
**Timestamp:** 2026-12-10 06:23 WITA (UTC+08:00)
**Fix (firmware):** owner capture on V63co (TFT, Log to Flash on, Auto pool): `[chunk] generation deferred 3,1,5 reason=pool-reserve free=4`, `Spawn preload FAILED ... free=4/20`. The PX1 log writer (2,607 B) left room for only 20 slots; the spawn area needed 18 plus the 4 kept for edits. Now, when a spawn preload runs out of slots on an Auto pool, the engine calls a device hook (`world_pool_release_hook`): the open `.px1` session is closed (kept), logging continues in a new `.txt` session (`[LOG] PX1 log writer released ...`), the pool is rebuilt (`[Pool] regrown for the spawn area: 20 -> 27 slots`) and the preload retried, for new worlds and Continue. Sessions stay `.txt` until Log to Flash is turned on again or the device reboots. If nothing can be freed, one line explains it: `[World] Pool too small for the spawn area: N slots, 4 kept for edits, heap ... B`. Manual pools are never regrown. Pool sizing now reads free heap through `worldFreeHeap()` (same value on the device; a test seam on the host).
**Lab (tools + spec):** the owner's PX1-K layout, built with encoder **and** decoder (`tools/px_lab/px1_k_gen.py` → `px1k.h`, `px1_k_bench.cpp`), round trips exact on 21 captures (2,873,283 B): `10` short LZ (dist 9 + len 5, 2 bytes), `111` continue at the last distance, `000` relative distance, `011` pair slots (recent dist+len pairs), and an aligned mode where every op is a whole number of bytes (count groups 1+7 bits, relative Δ8, even LRU streams, 32 slots).
| Setup | 1 KB window | 512 B window |
|---|---|---|
| v1 (today) | 20.01% | 23.06% |
| + short + continue | 15.64% | 18.47% |
| + relative + 32 slots (bit-packed) | 14.58% | 17.66% |
| **aligned** | **14.65%** | **17.79%** |
Alignment costs under 0.15%. `docs/PX1_SPEC.md` section 11 rewritten as "PX1-K" (opcode map, state, numbers, device costs); px_lab README section. The firmware codec is unchanged. Version V63cp. Includes V63co.
Validation: source; host `tests/ui/run.sh` passes with the new `spawn_pool_retry_test` (spawn needs 18 data slots: one slot short fails with the new message, a hook that frees nothing is called once, a hook that frees heap regrows 21 -> 29 and the world starts, Continue retries the same way, no call when the pool fits, manual pool never regrown) and `log_limit_test` case 10 (release keeps the `.px1` file, continues in `.txt`, rotation stays `.txt`, re-enabling brings PX1 back); `streaming_failure_test`, `deferred_verify_test`, `flash_full_test` pass. `tests/cpp/native_test.cpp` does not build (missing `millis`), also on V63co: pre-existing, not fixed here. Firmware compile and hardware not run.

# V63co — PX1 v2 token candidates measured (tools + spec only)
**Timestamp:** 2026-12-10 02:04 WITA (UTC+08:00)
Owner ideas: a short LZ opcode, a "keep going with the same distance" opcode, two remembered distances for alternating line types, and sequence tokens (literal count merged into the next match). New lab: `tools/px_lab/px1_v2_gen.py` (generates `px1v2lab.h` from the firmware's `px1.h` with switches `V2_SHORT`, `V2_REP` 0/1/2, `V2_SEQ`) and `px1_v2_bench.cpp`. **Size-only**: exact bit lengths, no decoder for the new tokens yet.
| Setup (21 captures, 2,873,283 B) | Output | Ratio |
|---|---|---|
| v1 today | 575,019 B | 20.01% |
| short LZ (`011`, 18 bits) | 502,224 B | 17.48% |
| + 1 repeat slot (`111`, 8 bits) | 460,850 B | 16.04% |
| + 2 repeat slots (`rep0`/`rep1`, 9 bits) | **448,871 B** | **15.62%** |
| + 2 slots + sequence tokens | 448,828 B | 15.62% |
Two slots: 4 in 10 matches reuse a remembered distance (21,817 `rep0`, 6,079 `rep1`). Sequence tokens moved ~36 KB of literals inline, but the 2-bit count on every token cancels the gain, so they are dropped. Written up as `docs/PX1_SPEC.md` section 11 "Format v2 candidates" together with the dictionary (parked), patch-then-resume and delta-at-distance results. The firmware is unchanged except the version string. Version V63co. Includes V63cn.
Validation: host experiment only (size-only); no firmware change.

# V63cn — PX1 log dictionary experiment (tools only)
**Timestamp:** 2026-12-10 01:29 WITA (UTC+08:00)
Owner idea: the log encoder never uses 5 of PX1's 8 opcodes, so a log-specific feature could use them. First candidate measured: a **persistent dictionary** of frequent log fragments that LZ can reference at any time (distances above the 1 KB window point into it). On a device it would be flash data (dictionary + its hash table); encoder and decoder RAM stay the same. No opcode needed. Lab only: `tools/px_lab/px1_dict_build.py`, `px1_dict_gen.py` (generates `px1dict.h` from the firmware's `px1.h`), `px1_dict_bench.cpp`, `log_dict_v63cn.bin`. The firmware is unchanged.
Honest split: dictionary built from 11 of the 21 captures, scored on the other 10 (1,293,284 B); all round trips exact.
| Encoder | No dictionary | 256 B dict | 512 B | 1 KB | 1.6 KB |
|---|---|---|---|---|---|
| 1024 B window (2,607 B RAM) | 22.86% | 22.07% | 21.57% | 20.52% | **20.21%** |
| 512 B window (2,095 B RAM) | 26.12% | 24.19% | 23.43% | 21.92% | **21.58%** |
The 1.6 KB dictionary makes logs about 12% smaller (in-sample 12.6%, held-out 11.6%: little overfitting). Small files gain most (a 15 KB capture: 7,092 → 6,387 B with the 512 B window). **512 B window + dictionary (21.58%) beats today's 1 KB window without one (22.86%) while using 512 B less RAM.** Costs: about 1.7 KB flash for the dictionary plus a hash table (2 KB at 256x4; could be smaller), ~30% slower encoding on the host, and a format change (version byte 2) that the /files page JS and `px1log.py` would have to follow; a dictionary built from today's logs loses value as log formats change. Version V63cn. Includes V63cm.
Validation: host experiment only; no firmware change.

# V63cm — PX1 without LZ measured (`PX1_LZ`), window sweep
**Timestamp:** 2026-12-10 01:23 WITA (UTC+08:00)
`px1.h` gets `PX1_LZ` (default 1, unchanged): with 0 the encoder keeps no history and no hash table, only RAW, RLE and 4-bit LRU runs (the parts PX1 shares with the voxel codec). `tools/px1_window_bench.cpp` prints whether LZ is on. Same 21 logs (2,873,283 B), all round trips exact:
| Encoder | Logger RAM | Ratio |
|---|---|---|
| LZ, 1024 B window (current) | 2,607 B | 20.01% |
| LZ, 512 B | 2,095 B | 23.06% |
| LZ, 256 B | 1,839 B | 35.49% |
| LZ, 128 B | 1,711 B | 40.37% |
| no LZ | 559 B | 100.43% (larger than the text) |
Log text uses far more than 16 distinct bytes, so LRU runs of 4+ are rare; nearly all the gain is from LZ. Below 512 B the ratio drops fast while RAM barely moves (the 1 KB hash table stays). The PX1 log encoder emits RAW, RLE, LRU runs and LZ only; the adaptive group and delta streams are in the format and the decoder but unused by it. Version V63cm. Includes V63cl.
Validation: source; `px1_codec_test` passes with `PX1_LZ=0` and at the default; `tests/ui/run.sh` passes. No firmware behaviour change.

# V63cl — PX1 encoder window as a build option, window benchmark
**Timestamp:** 2026-12-10 01:13 WITA (UTC+08:00)
Owner question while looking at heap (Log to Flash on, Auto pool): what does the 1 KB window cost versus 512 B? `px1.h` gets `PX1_ENC_WINDOW` (default 1024, so nothing changes): the encoder's history size, separate from the format's `WINDOW`, which the decoder keeps at 1024 so every file stays readable. New `tools/px1_window_bench.cpp` encodes files like the logger (line by line, 256 B blocks, optional periodic flush via `PXW_FLUSH`), decodes them back and prints sizes.
Results on 21 serial captures/session logs (2,873,283 B), all round trips exact:
| Encoder window / hash | Logger RAM | Packed | Ratio |
|---|---|---|---|
| 1024 B / 128x4 (current) | 2,607 B | 575,019 B | 20.01% |
| 512 B / 128x4 | 2,095 B | 662,623 B | 23.06% |
| 1024 B / 64x4 | 2,095 B | 673,565 B | 23.44% |
| 512 B / 64x4 | 1,583 B | 716,826 B | 24.95% |
With a flush every 2 KB of text: 1024 B 20.31%, 512 B 23.36%. Encode speed about the same (22–26 µs/KB on the host). Version V63cl. Includes V63ck.
Validation: source; `px1_codec_test` passes at the default and with `PX1_ENC_WINDOW=512` (its 1024-window decoder reads the 512-window files); `tests/ui/run.sh` passes. No firmware behaviour change.

# V63ck — docs: DEVELOPMENT.md header brought up to date
**Timestamp:** 2026-12-10 01:02 WITA (UTC+08:00)
Review by the owner's ChatGPT session: the header of `docs/DEVELOPMENT.md` still named the archive `Minespclone-V63br-full.zip`, "last updated 2026-12-09 18:40" and V63bd as the last flash, although every version since updated the tables below it. Header rewritten (version, hardware state: V63ce last flashed on the TFT, OLED re-run pending) and the "Where things stand" summary extended (first compile since V63bd, Wi-Fi work). `tests/ui/run.sh` now fails when the header does not name the version in `firmware_version.h` (checked by running it against the old header). No firmware change. Version V63ck. Includes V63cj.

# V63cj — web login as #defines
**Timestamp:** 2026-12-10 00:53 WITA (UTC+08:00)
The HTTP Basic login (pages `/`, `/admin`, `/bench`, `/files` and the WebSocket) is now `MINESPCLONE_HTTP_USER` ("admin") and `MINESPCLONE_HTTP_PASS` ("change-this-admin") in `net_names.h`, next to the AP name and host name, with a warning to change the password. The user name was a literal "admin" in two places and the password a `#define ADMIN_PASSWORD` in the middle of `server.h`; `ADMIN_PASSWORD` still works as an override (used when `MINESPCLONE_HTTP_PASS` is not set). The captive-portal landing page shows the configured user name (never the password). Version V63cj. Includes V63ci.
Validation: source; `wifi_menu_test` checks the credentials the HTTP handler and the WebSocket use, the user name on the landing page and that the password is not on it; the renamed build in `tests/ui/run.sh` now also sets `MINESPCLONE_HTTP_USER="kouzy"` and the old `ADMIN_PASSWORD` (both reach the login). `tests/ui/run.sh` passes. Firmware compile and hardware not run.

# V63ci — network names as #defines, AP name in white
**Timestamp:** 2026-12-10 00:50 WITA (UTC+08:00)
New `net_names.h`: `MINESPCLONE_AP_SSID` ("ESP8266-MineCraft"), `MINESPCLONE_AP_PASS`, `MINESPCLONE_HOSTNAME` ("minespclone", giving `MINESPCLONE_LOCAL_NAME` = "minespclone.local") and `MINESPCLONE_AP_IP_TEXT` (the ESP core's default AP address, used only in texts). Each can be overridden with -D. The softAP, mDNS, the captive-portal host check and landing page, and the Wi-Fi menu descriptions are built from them (the descriptions by string-literal concatenation, still one PROGMEM string each), so renaming the AP no longer leaves stale text. The AP name is drawn in bright white (`\033[97m`) in the TFT descriptions; addresses stay bright yellow. Version V63ci. Includes V63ch.
Validation: source; `tests/ui/wifi_menu_test.cpp` now also checks softAP name/password, mDNS name, descriptions and landing page against the defines, and `tests/ui/run.sh` builds it a second time with `MINESPCLONE_AP_SSID="Rename-Test-AP"` and `MINESPCLONE_HOSTNAME="voxelbox"` (passes: the renamed names reach the AP, mDNS, portal and menu text). TFT golden updated (white codes only); OLED golden unchanged. Firmware compile and hardware not run.

# V63ch — addresses highlighted in the Wi-Fi descriptions
**Timestamp:** 2026-12-10 00:44 WITA (UTC+08:00)
`192.168.4.1` (AP+STA, AP only) and `minespclone.local` / `http://minespclone.local` (STA only, Portal + DNS) are drawn in bright yellow (`\033[93m`) in the TFT descriptions so they stand out from the cyan heading and grey text. The OLED descriptions are plain text and unchanged. Version V63ch. Includes V63cg.
Validation: source; TFT golden updated (only those four descriptions), OLED golden unchanged, `tests/ui/run.sh` passes; TFT render checked. Firmware compile and hardware not run.

# V63cg — Wi-Fi Mode page, captive portal + DNS + minespclone.local
**Timestamp:** 2026-12-10 00:25 WITA (UTC+08:00)
Owner: a stray press on Wi-Fi Mode switched the mode at once (e.g. to AP only), cutting the browser off the home Wi-Fi and the internet and changing the address to use.
- **Wi-Fi Mode is now its own page** (WI-FI MODE) with three items: AP+STA, AP only, STA only. The cursor starts on the current mode (shown as "current"); picking it again just returns, so entering by accident changes nothing. Picking another mode saves it, applies it, logs `[WIFI] Mode set to ...` and returns to the Wi-Fi Mode row. Left/right on the Wi-Fi Settings row no longer change the mode. Each item's description says what AP (Access Point) and STA (Station) mean and what the mode does (own network ESP8266-MineCraft at 192.168.4.1, home Wi-Fi, no internet in AP only, AP fallback in STA only).
- **Portal + DNS** (new Wi-Fi Settings row, on by default, EEPROM byte +18 with marker 0xC0; older EEPROMs read as on): while the AP is up a DNS server answers every name with 192.168.4.1, so a phone that joins ESP8266-MineCraft gets a "sign in to network" page; mDNS announces `minespclone.local` (also on the home Wi-Fi). Any HTTP request for another host name (OS connectivity checks, typed sites) gets a small landing page with links to the controller, /files and /admin, the AP address, the STA address and minespclone.local. It is served by the existing router (no route added; 15 of 16 used). DNS follows the AP (stopped in STA only, restarted on the AP fallback); `netPortalService()` runs in the main loop.
- Code that returned to the Scan row by number (`menu_cursor = 1`) now looks the row up (`menuRowOfItem`), since the Wi-Fi page gained a row.
Version V63cg. Includes V63cf. Correction to V63cf: the keyboard run on hardware was V63ce.
Validation: source; host `tests/ui/wifi_menu_test.cpp` (in `tests/ui/run.sh`): left/right on the row change nothing; the cursor starts on each current mode; picking the current mode returns without applying; AP only / STA only / AP+STA applied (WiFi mode, log line, return row); descriptions name AP (Access Point) and STA (Station); DNS on port 53 for "*" with the AP address and NoError replies, mDNS "minespclone" with http/tcp; DNS stops in STA only and returns with the AP; service polls both; foreign host names (connectivitycheck.gstatic.com, captive.apple.com) get the landing page, the AP address (with :80), minespclone.local (any case) get normal routing; route count unchanged; switch off stops both and foreign names get 404; the switch survives loadConfig, an unwritten byte reads as on. UI goldens updated (Wi-Fi page rows, new page); captures and `oled_gameplay_check.sh` include the new page (0 TFT calls in OLED-only mode). Firmware compile not run: first use of `DNSServer` and `ESP8266mDNS` in this project. Heap cost of DNS + mDNS on the ESP8266 not measured (the boot log has a `[HEAP] portal: after apply` line). Hardware not run.

# V63cf — docs: Wi-Fi keyboard validated on hardware
**Timestamp:** 2026-12-10 00:12 WITA (UTC+08:00)
Owner's hardware run (ESP8266 + ST7735, TFT only; V63ce build, photo 2026-12-10 00:04): the Wi-Fi password keyboard works end to end. Seen: all icons drawn whole (shift, backspace, |← ← → →|; the V63cd `pgm_read_word` fix holds), the SYM layout (`[\]` on the first line, 3·1·1·1·3 px cursor row, CLR above →|, del above backspace), the caret after the text, CLR arming to red "OK?", the second press clearing, the 3 s timeout, |← and →| moving the caret, DONE connecting to the owner's Wi-Fi. No code change; version bumped for the docs. Version V63cf. Includes V63ce.
Still open on hardware: OLED boot (V63cd splash fix) and the four OLED wirings; Debug Trace loop fix (V63ce) not explicitly checked.

# V63ce — fix: Wi-Fi pages flicker, Debug Trace render loop
**Timestamp:** 2026-12-09 23:56 WITA (UTC+08:00)
Owner's V63cc capture (TFT, Debug Trace on): on the Wi-Fi scan page the screen kept blinking and the log filled with `[TRACE] Stage: MENU_RENDER` and nothing else. Cause, a feedback loop: every menu render with anything pending logged that trace line; the line went into the on-screen console and set `menu_console_dirty`; that caused the next render. The main menu only repaints its console strip (cheap, but the loop still ran, see the repeated trace lines on Log Settings in the same capture); the Wi-Fi pages repainted the whole screen for any console or status change although they show neither.
- Wi-Fi pages (scan list, keyboard, connect) redraw only on `menu_dirty` (scan finished, connect state, key press); console/status flags are cleared without drawing.
- `[TRACE] Stage: MENU_RENDER` is logged only when `menu_dirty` is set; console/status-only renders record the stage quietly. A trace line can no longer cause the render that logs the next one.
- OLED: a log line no longer forces a full OLED menu redraw (about 22 ms of I2C per line); only the live log viewer, the one OLED screen that shows the console, redraws for new lines.
Version V63ce. Includes V63cd.
Validation: source; host `keyboard_layout_test`: on Wi-Fi pages 1 and 2 a log line plus a status update cause 0 TFT calls (a page change still draws); with the OLED, a log line leaves `menu_dirty` clear unless the live log is open. `tests/ui/run.sh` (goldens unchanged), `tests/cpp` set, `oled_gameplay_check.sh`, captures pass. The trace-logging change in `device_app.h` is not covered by a host test. Firmware compile and hardware not run.

# V63cd — fix: crashes from pgm_read_word (keyboard icons, OLED splash)
**Timestamp:** 2026-12-09 23:50 WITA (UTC+08:00)
Hardware capture (V63cc, TFT): opening the Wi-Fi keyboard froze the TFT half-way through the backspace icon, then Exception 9 (`epc1=0x4021b0a2`, `excvaddr=0x402880ba`, a flash address), `rst cause:2`. The stack held the icon colour (0xF7DF) and the icon's left x (110 = 106 + 9 − 5): the fault is in `kb::drawIcon`, which read the PROGMEM icon rows with `pgm_read_word` (V63bx). This project already learned in V63aq that `pgm_read_word` faults on its ESP8266 build (`menuDatabaseReadU16` reads two bytes instead); V63bx and V63bq repeated it.
- `kb::drawIcon` now reads icon rows with `kb::readU16` (two `pgm_read_byte`); the `pgm_read_word` fallback macro in `keyboard_layout.h` is removed.
- `splashBit` (the OLED splash cube, V63bq) had the same `pgm_read_word`. The splash is drawn only when an SSD1306 is found, so every boot with an OLED crashed: very likely the owner's "keeps restarting whenever OLED is detected". Same two-byte read now.
- `tests/ui/run.sh` fails if `pgm_read_word(` appears in `firmware/minespclone` outside `#define` fallbacks and comments (checked by planting one).
Version V63cd. Includes V63cc.
Validation: source; host: `tests/ui/run.sh` passes (with the new check), keyboard test passes, OLED splash cube pixel-identical to V63br (only the version text differs); remaining PROGMEM tables added since V63bd checked (log-limit table is in RAM, `/files` page goes through `send_P`). Firmware compile: V63cc compiled and ran on the owner's ESP8266 (TFT); V63cd not yet compiled. Hardware: the crash cause is inferred from the dump and the stack values, not yet confirmed by a V63cd run or by addr2line.

# V63cc — SYM third line spacing, narrower CLR
**Timestamp:** 2026-12-09 23:10 WITA (UTC+08:00)
SYM page, owner's spacing: |← moved 2 px right (x 24), ← 1 px right (x 44), →| 1 px left (x 84); → stays at x 64. The four cursor keys are now 1 px apart, with 3 px to shift and to backspace (the different-category keys), instead of 1 px after shift and 2 px elsewhere. CLR shrunk by 4 px, centred (x 84, 19 px), so it sits exactly above →|. Version V63cc. Includes V63cb.
Validation: source; host `keyboard_layout_test` (new check: gaps 3/1/1/1/3 px on that line, CLR aligned with →|; the abc `v` → SYM snap now lands on ← because ← and → are equally near and ties go left); `tests/ui/run.sh`, previews, `oled_gameplay_check.sh` pass. Firmware compile and hardware not run.

# V63cb — CLR key with confirmation (SYM)
**Timestamp:** 2026-12-09 23:04 WITA (UTC+08:00)
The last free place on the SYM page (second line, x 82, 23 px, between `~` and del) holds CLR, which empties the password. Because one stray press would lose a long password, it takes two presses: the first arms it (label "OK?", red key on the TFT), the second clears and puts the cursor at 0. Any other key, moving off it, or 3 s without the second press (`WIFI_CLEAR_ARM_MS`, checked in the menu tick, which then redraws) disarms it. Opening the keyboard starts disarmed. Version V63cb. Includes V63ca.
Validation: source; host `keyboard_layout_test`: SYM 29/29 keys reachable on both displays, navigation identical; ~ → CLR → del, CLR ↓ →|, →| ↑ CLR; arm then clear; another key, a move and the 3 s timeout each disarm (2999 ms still armed, 3001 ms disarmed and redrawn); a press after disarming only arms; TFT label "OK?" with the red fill when armed, "CLR" otherwise; snapping k → CLR. `tests/ui/run.sh`, `tests/cpp` set, previews, captures, `oled_gameplay_check.sh` pass. Firmware compile and hardware not run.

# V63ca — |← and →| on SYM, del above backspace
**Timestamp:** 2026-12-09 22:59 WITA (UTC+08:00)
SYM page, owner's layout: the third line is ⇧ |← ← → →| ⌫ with four 19 px cursor keys (x 22, 43, 64, 85; same width as shift and backspace), and "del" moved to the second line at x 106, directly above backspace (forward delete above, backspace below). |← puts the cursor at the start of the password, →| at the end. New key kinds `HOME`/`END` with 9x7 icons (bar + arrow) in PROGMEM. The second line's last three character keys are now marked abc/123 only (SYM has 6 there), so "del" can share x 106 with `l` / `)`. The table in `keyboard_layout.h` is regrouped one screen line per block. abc and 123 are unchanged. Version V63ca. Includes V63bz.
Validation: source; host `keyboard_layout_test`: SYM 28/28 keys reachable on both displays, navigation identical on TFT and OLED, new direction cases (⇧→|←→←→→→→|→⌫, ~ → del across the gap, del ↓ ⌫, ⌫ ↑ del, →| ↑ ~, |← ↓ ?123/abc, ← ↓ SPACE, { ↓ |←), no overlapping keys on a page, all printable ASCII typeable once, |← and →| move the cursor to both ends, snapping between pages (l ↔ del, ← → c, del → )). `tests/ui/run.sh`, `tests/cpp` set, previews, captures, `oled_gameplay_check.sh` pass. Firmware compile and hardware not run.

# V63bz — TFT keyboard: key text 1 px higher
**Timestamp:** 2026-12-09 22:51 WITA (UTC+08:00)
TFT keyboard key labels (characters and SHOW/HIDE, ?123/abc, SPACE, BACK, DONE, del) are drawn at y+3 instead of y+4 inside their 14 px keys. Icons (shift, backspace, ←, →) keep their positions; the OLED is unchanged. Version V63bz. Includes V63by.
Validation: source; host `keyboard_layout_test` passes (its password-row check now ignores the SHOW label, which shares y=33 with the password text); `tests/ui/run.sh` passes; TFT render checked. Firmware compile and hardware not run.

# V63by — blinking caret, characters stay in place
**Timestamp:** 2026-12-09 22:49 WITA (UTC+08:00)
Owner: the caret should blink; white on the TFT; on the OLED two pixels taller (upwards) so it is not mistaken for `|`; characters must not shift around it; the blink restarts on every key press.
- The V63bx 2 px split at the cursor is gone: the password is drawn in one piece and the caret sits in the 1 px gap before the character at the cursor (a column glyphs never use).
- Blink: 500 ms on / 500 ms off (`WIFI_CARET_HALF_MS`); every keyboard key press restarts it in the on phase (also opening the keyboard). `wifiCaretBlinkTick()` (called from `renderMenuScreen`) redraws only when the phase changes: the OLED canvas is redrawn; the TFT gets only the 1x9 caret column (`deviceUiKeyboard::drawCaret`, erased with the field colour), so the screen does not flicker.
- TFT caret white (1x9 px, y 32–40). OLED caret 1x9 px from 2 px above the text (rows 16–24).
Version V63by. Includes V63bx.
Validation: source; host `keyboard_layout_test`: TFT caret white at the gap column with the text drawn in one call, no caret in the off phase; OLED caret 9 px tall starting at row 16, and its column empty in the off phase (no glyph pixels there); blink phases at 0/499/500/999/1000 ms, restart on a key press that changes nothing; the tick draws nothing while the phase is unchanged and only a caret column (not the screen) on a change. UI goldens unchanged; `tests/cpp` set unchanged; previews, captures, `oled_gameplay_check.sh` pass. Firmware compile and hardware not run.

# V63bx — password cursor keys on SYM, backspace icon, [\] on SYM's first row
**Timestamp:** 2026-12-09 22:42 WITA (UTC+08:00)
Owner's choice for SYM's empty slots (option B: editing keys). Changes, all in the layout table `keyboard_layout.h` plus the handler:
- The password has a cursor (`wifi_password_cursor`). Typing and SPACE insert at the cursor; ← and → (icons) move it; backspace (icon, replaces "DEL" on every page) deletes before it; the new "del" key deletes after it. A cursor beyond the text (the password cleared elsewhere) is clamped.
- SYM page: `[\]` moved from the second row to the end of the first (`"'*/:<>[\]` / `^`{|}~`), and the third line holds ← → del (23 px keys at x 22, 46, 82) between shift and backspace. abc and 123 are unchanged.
- Keys now carry a page mask (`pages`): the third character row is abc/123 only, ← → del are SYM only, so two keys may share a place on different pages. `kb::present` checks it; after a page switch the selection moves to the nearest key (by x) on the same line.
- Password field (TFT and OLED): scrolled so the cursor stays visible (tail while typing at the end); the text is split at the cursor with a 2 px gap and the caret in it, so the caret never touches a glyph.
- Icons (backspace 10x7, arrows 7x7) are 7-row bitmasks in PROGMEM drawn through the same span callback as the shift icon.
Version V63bx. Includes V63bw.
Validation: source; host `keyboard_layout_test` (in `tests/ui/run.sh`): new direction cases (SYM: shift → ← → → → del → backspace, { ↓ ←, ← ↓ ?123; abc: z ← shift), every shown key reachable on all pages and both displays (SYM now 26/26), TFT and OLED navigation identical, highlights equal the table rectangles, keys sharing a page never overlap, every printable ASCII character typeable from exactly one key, labels match typed characters, cursor editing (insert, ← →, backspace, del, ends, clamping), TFT caret position, long-password scrolling (start visible at cursor 0, tail at the end), OLED caret moves; snapping between pages. UI goldens unchanged; `tests/cpp` set unchanged; previews, captures, `oled_gameplay_check.sh` pass. Firmware compile and hardware not run.

# V63bw — one keyboard layout table for TFT and OLED, shift icon on the TFT
**Timestamp:** 2026-12-09 22:27 WITA (UTC+08:00)
Owner: "the purpose of having spatial navigation is to eliminate positional hardcoding, and make it easy to redesign the layout"; the OLED adopts the TFT layout; the TFT gets the OLED's shift icon. New `keyboard_layout.h` (replaces V63bv's `keyboard_nav.h`) is now the only place the keyboard is defined: `kb::KEYS` (33 keys, 5 B each in PROGMEM) holds x, width, line, kind (char, shift, del, mode, space, back, done, show) and, for characters, which character of the page. Both displays are 128 px wide, so they share x and width; each has only its line table (`kb::TFT_LINES`, `kb::OLED_LINES`: y and height of 5 bands). The page characters (`kb::ROWS`) are also shared.
- The TFT renderer (`device_ui_keyboard_renderer.h`) and the OLED renderer (`deviceOledScreens::renderKeyboard`) loop over the table; no key positions remain in either. The OLED keyboard now has the TFT arrangement (SHOW/HIDE beside the password, 11 px keys on a 12 px pitch, bottom row ?123/SPACE/BACK/DONE; "JOIN" became "DONE").
- The selection is a key index (`wifi_keyboard_key`); the handler acts on the key's kind, not on row/column numbers.
- Navigation: up/down goes to the next line that has a key on this page and picks the nearest x (a tie keeps the character column); left/right stays on the line. It depends only on x and line order, so both displays move identically (V63bv used distances, which on the flatter OLED could jump two lines, e.g. `}` up → SHOW on SYM).
- Shift icon (`kb::shiftIcon`, drawn through a span callback): hollow = off, filled = on, bar = locked, on both displays; replaces "SFT"/"CAP" on the TFT.
To redesign the keyboard: edit `kb::KEYS` (and a line table if a band moves); `keyboard_layout_test` checks the rest. Version V63bw. Includes V63bv.
Validation: source; host `tests/cpp/keyboard_layout_test.cpp` (replaces `keyboard_nav_test`, in `tests/ui/run.sh`): direction cases on both displays; every shown key reachable and no hidden key selectable on abc/123/SYM; TFT and OLED navigation identical for every key, direction and page; the TFT highlight is exactly the table rectangle and every key has a label; the OLED highlight changes pixels only inside the key's rectangle; keys on a line never overlap and fit 128 px; every character key types the character drawn; DEL/SHOW/?123/abc/shift/SPACE/BACK act as labelled; the shift icon differs for off/on/locked on both displays; snapping after a page switch. UI goldens unchanged; `tests/cpp` set unchanged; previews, captures, handlers tests, `oled_gameplay_check.sh` pass. Firmware compile and hardware not run.

# V63bv — spatial keyboard navigation back, TFT keyboard fixed
**Timestamp:** 2026-12-09 22:15 WITA (UTC+08:00)
Owner report: the TFT Wi-Fi keyboard no longer picks keys by position. The spatial navigation came from a V63k-era branch ("Minespclone-Spatial-Keyboard-Navigation", owner's zip) that never reached the V63n merge; this tree's TFT keyboard was a copy of that renderer from before the change, with index navigation (up/down kept the column number). Ported the method into `keyboard_nav.h`: every key has its screen rectangle (PROGMEM tables for the ST7735 and the SSD1306 layout) and its logical row/col. Up/down picks the nearest key centre in that direction (sideways offset weighted ×4; a tie between half-offset keys keeps the column), left/right stays in the same visual row, and keys missing on a page (SYM rows) are skipped. After abc/123/SYM switches, a vanished selection snaps to a shown key.
TFT keyboard fixes found on the way (drawing and handler disagreed): DEL was drawn on row 2 but answered at row 1; the bottom row's drawn order was ?123/SPACE/BACK/DONE but the handler read BACK/SPACE/SHOW/DONE (the "?123" key toggled SHOW, the drawn SHOW button could not be selected); the SYM page drew digits and `"'*/:<>` but typed `"'*/:<>` and nothing. The TFT now uses the OLED's logical layout (the handler's TFT-only branches are gone), SHOW/HIDE is selectable above the keys (Up from the top row), DEL is on row 2, the mode key reads "abc" on 123/SYM, and SYM rows are the ones typed. Version V63bv. Includes V63bu.
Validation: source; host `tests/cpp/keyboard_nav_test.cpp` (in `tests/ui/run.sh`): the old branch's cases (l↓DEL, m→DEL, DONE↑DEL, q↑SHOW) and more on both displays; every shown key reachable and no hidden key selectable on abc/123/SYM for TFT and OLED; the highlighted rectangle on screen equals the table rectangle for every key and page on both displays; every TFT character key types the character drawn on it, DEL/SHOW/?123/abc/SPACE/BACK act as labelled; snapping after a page change. UI goldens unchanged; `tests/cpp` set unchanged; `oled_gameplay_check.sh` passes. Firmware compile and hardware not run.

# V63bu — compile fix: `bit` macro clash in px1.h
**Timestamp:** 2026-12-09 21:55 WITA (UTC+08:00)
The ESP8266 build failed in `px1.h` (owner's Arduino IDE log, core 3.1.2, LovyanGFX 1.3.0): the core's `Arduino.h` defines `#define bit(b) (1UL << (b))`, which replaced the decoder's `bit()` method. Renamed `px1::Decoder::bit()` → `readBit()` (7 lines; same logic). The host mocks (`tests/ui/mock/Arduino.h`, `tests/files/mock.h`) now define the same core macros (`bit`, `_BV`, `lowByte`, `highByte`, `bitRead/Set/Clear/Write`), so this kind of clash fails on the host: checked by building the old `px1.h` against the new mock (fails like the device build). No other firmware identifier uses a core macro name. This is the first firmware compile of anything since V63bd; the compiler stopped at this error, so later files (V63be–V63bt) may still have errors of their own. Version V63bu. Includes V63bt.
Validation: source; `tests/ui/run.sh` (goldens, routes, oled_direct, log filter/limit, display detection ×4), `tests/cpp` (same pass/fail set), handlers tests ESP8266/ESP32, page JS, `oled_gameplay_check.sh`, previews, captures, px1 bench pass; firmware compile: V63bt failed here (owner), V63bu not yet compiled; hardware not run.

# V63bt — four OLED wirings on the D1 mini (owner's pin plan)
**Timestamp:** 2026-12-09 20:49 WITA (UTC+08:00)
Boot detection now follows the owner's pin plan. Probe order and result (ESP8266 / Wemos D1 mini):
- OLED SDA D7 (GPIO13) / SCL D6 (GPIO12), the SPI header → **OLED only, 2-bit capable** (special mode later).
- OLED SDA D4 (GPIO2) / SCL D6 (GPIO12) → **dual**: OLED menus, TFT game (TFT on D7 MOSI, D5 SCK, D2 CS, D1 DC).
- OLED SDA D6 (GPIO12) / SCL D4 (GPIO2), the pre-V63bs wiring → **OLED only** (kept so the current board boots unchanged).
- OLED SDA D2 (GPIO4) / SCL D1 (GPIO5), the board's I2C default = TFT CS/DC → **OLED only**, no special mode.
- nothing answers → **TFT only**.
CS is held high for the first three probes; the D2/D1 pair goes last, and no probe ever toggles the TFT's SCK, so a connected TFT clocks in nothing. New `display_wiring` and `displayOled2BitCapable()` (true only for the SPI-header wiring); the boot line names the pins, e.g. `[DISPLAY] OLED: SSD1306 on the SPI header (SDA 13, SCL 12, 0x3C), 2-bit capable`. Dual default pins changed from SDA 12 / SCL 2 to SDA 2 / SCL 12. ESP32: dual SCL default fixed to 22 (was 2, against the README); ESP32 has no legacy or separate default pair. Forced `MINESPCLONE_DISPLAY=2` with nothing answering uses D2/D1. Renamed `MINESPCLONE_OLED_ONLY_SDA/SCL` → `MINESPCLONE_OLED_SPECIAL_SDA/SCL`; new `MINESPCLONE_OLED_LEGACY_*`, `MINESPCLONE_OLED_I2C_*`. Version V63bt. Includes V63bs.
Validation: source; host `tests/cpp/display_detect_test.cpp` rewritten for the four wirings: the real bit-banged probe against a simulated SSD1306 on each wiring, at 0x3C, 0x3D and a foreign address, in all four build modes. Exactly one panel answers per boot, including D4/D6 vs D6/D4 (the same wires swapped). No pin other than CS/DC moves once CS has gone low, SCK never moves, and the bus is released. The dual-mode screen routing and per-display output modes also pass. `tests/ui/run.sh` and `oled_gameplay_check.sh` pass (0 TFT calls in OLED-only mode; frames identical to V63bs). The ESP32 variant does not build against the host mock (untested). Firmware compile and hardware not run. Not covered: whether LovyanGFX's ESP8266 SPI leaves GPIO12 alone in dual mode (MISO is -1).

# V63bs — one firmware for every display wiring (boot-time OLED detection)
**Timestamp:** 2026-12-09 19:35 WITA (UTC+08:00)
The display is now chosen at boot instead of by build flag. `displayDetect()` (device_platform.h) sends only an I2C address byte (0x3C, then 0x3D) by bit-banging, with the TFT's CS held high:
- SSD1306 answers on the SPI header pins (SDA = MOSI GPIO13, SCL = MISO GPIO12; ESP32: 23/19) → **OLED only**: menus and the game on the OLED, TFT never touched. This keeps GPIO13/14 usable for the later 2-bit mode.
- else it answers on the original I2C pins (SDA 12, SCL 2) → **dual**: menus on the OLED, game on the TFT (no 2-bit mode in this wiring).
- else → **TFT only**.
The result is printed as `[DISPLAY] OLED: SSD1306 on the SPI header (SDA 13, SCL 12, 0x3C)` and shown on the splash ("OLED", "OLED+TFT" or "TFT"). Build flag `MINESPCLONE_DISPLAY` forces a mode (0 auto = default, 1 TFT, 2 OLED only, 3 dual); the old `MINESPCLONE_SSD1306_MENU_ONLY=1` / `MINESPCLONE_SSD1306_MENU=0` still force OLED only / TFT. SSD1306 support is now compiled into every build (`MINESPCLONE_SSD1306_MENU` defaults to 1).
Former compile-time OLED/TFT branches are runtime checks (`displayOledOnly()`, `displayHasOled()`, `displayHasTft()`): pixel sink, menu target, Display Settings list, output-mode list, splash, save UI, gameplay HUD. The render profiler counts only while the game is on the OLED. EEPROM keeps one output mode per display kind (byte +11 OLED as before, +16 TFT, marker +17), so swapping panels keeps each choice; an older EEPROM keeps its OLED mode and the TFT starts at Normal.
**Wiring change:** an OLED still on SDA 12 / SCL 2 with no TFT is now taken as dual (the game would go to a missing TFT). For OLED only, move it to SDA → GPIO13 (D7), SCL → GPIO12 (D6), or build with `MINESPCLONE_DISPLAY=2`.
Also: `tools/ppm2png.py` no longer stops on frames without a `_cN` suffix (the `--oled` capture failed since before V63br); `tools/oled_screens_preview.cpp` takes the splash version from `MINESPCLONE_VERSION` (it was fixed at "V63br"). Version V63bs. Includes V63br.
Validation: source; host `tests/cpp/display_detect_test.cpp` (the real bit-banged probe against simulated SSD1306s on the mock GPIO: 7 wirings × 4 build modes, both addresses, a panel on one wiring never answers the other's probe although GPIO12 is shared, TFT CS never low, bus released; per-display output modes and an old EEPROM; dual mode sends menus to the OLED and game frames to the TFT) passes, also from `sh tests/ui/run.sh`; `oled_gameplay_check.sh` now boots like the device (panel attached) and checks splash + 11 menu pages + all gameplay frames make 0 TFT calls in OLED-only mode; its 13 frames and the 30 `oled_screens_preview` frames are byte-identical to V63br apart from the version text on the splash; UI goldens unchanged except the header line; `tests/cpp` pass/fail set unchanged; handlers tests (ESP8266/ESP32, ASan/UBSan), page JS, px1 bench, desktop smoke build pass. Firmware compile not run (no ESP toolchain here): `LGFX_SSD1306::configure()` against the real LovyanGFX `Bus_I2C` and the probe timing on the ESP8266 are unverified; flash/RAM cost of compiling SSD1306 support into TFT builds not measured; hardware not run.

# V63br — splash tweaks: TFT terrain and bigger title, brighter OLED cube top
**Timestamp:** 2026-12-09 18:40 WITA (UTC+08:00)
TFT splash: a dim terrain skyline (same 16-column profile as the OLED one, 5 px steps, dark green grass line over speckled dark dirt) fills the bottom behind the last two text lines; "MINESPCLONE" now uses the bigger Nx8 font. OLED splash: the mini isometric cube is shaded top brightest (solid), left face 50% dither, right face 25% dither. Version V63br. Includes V63bq.
Validation: source; TFT splash rendered from the real `drawSplashScreen()` in the host mock, OLED from `tools/oled_screens_preview.sh` (`0_splash`); UI goldens and `oled_gameplay_check.sh` pass; SSD1306 branch first compiled by the firmware build; hardware not run.

# V63bq — new boot splash (OLED and TFT)
**Timestamp:** 2026-12-09 18:35 WITA (UTC+08:00)
OLED: the splash is now drawn with the menu canvas and the project fonts (`deviceOledScreens::renderSplash`, shown with `oledMenuPresent()`), instead of LovyanGFX's built-in font: yellow band with a 15x14 isometric block (outlined top, solid left face, dithered right face, masks in PROGMEM), "MINESPCLONE" in the 8-row font and the version right-aligned; blue body with "ESP voxel engine", "OLED  N KB free" ("OLED+TFT" on dual builds) and a blocky terrain skyline along the bottom. TFT: dark background with a 48 px isometric grass block (speckled grass top, jagged grass fringe, two-tone dirt faces, shadow line), "MINESPCLONE" centred, the version in a green pill, "ESP voxel engine" and "N KB free  loading...". Both read `MINESPCLONE_VERSION`. `drawSplashScreen()` moved below the OLED canvas helpers; `OledMenuCanvas::textWidthBig()` added. The OLED preview tool gains `0_splash`. Version V63bq. Includes V63bp (replaces its splash layout).
Validation: source; TFT splash rendered from the real `drawSplashScreen()` in the host mock; OLED splash rendered by `tools/oled_screens_preview.sh` (`0_splash`); UI goldens, `oled_gameplay_check.sh` pass. The SSD1306 branch of `drawSplashScreen()` is not compiled on the host (the mock has no I2C panel), so the first firmware compile is its first build; hardware not run.

# V63bp — version in the splash title
**Timestamp:** 2026-12-09 18:21 WITA (UTC+08:00)
The boot splash now shows the firmware version in its title: OLED line "MINESPCLONE V63bp" (centred, y=20), TFT "MINESPCLONE V63bp" in place of the stale "Version v61q". Both come from `MINESPCLONE_VERSION`, so they follow every bump. Version V63bp. Includes V63bo.
Validation: source; host UI tests and `tools/ui_capture.cpp` build (the splash is compiled there but not captured); firmware compile and hardware not run.

# V63bo — /files bundles: many small files in one request
**Timestamp:** 2026-12-09 18:15 WITA (UTC+08:00)
Mass downloads (Export ZIP, Export map JSON) no longer make one request per file. New `GET /files/api/bundle?dir=&start=[&small=16384][&max=64][&limit=131072]` streams the regular files of one folder as a single PX1 stream of records (`'F'` u8 name length, name, u32 LE size, data; then `'E'` u32 LE next entry index, 0xFFFFFFFF when the folder is done). Files larger than `small`, sub-folders, and folders with fewer than 3 wanted small files are still fetched one by one; a bundle stops after `max` files or `limit` raw bytes and the page resumes with `start=next`. Small files share one compression window, so they also pack better than one by one (fixture world folder: 6 files, 2,555 B -> 1,367 B in one request). If a bundle fails (e.g. 503 low heap: ~2.7 KB needed) the rest of that folder falls back to single downloads. Route table 15 of 16 used. Also in this archive since V63bn: `docs/PX1_SPEC.md`, the PX lab `rep=` / `short_len=` experiments and their results in DEVELOPMENT.md, and the parked rendering ideas credited to LEST (Jonathan Field). Version V63bo. Includes V63bn.
Validation: source; host `tests/files/handlers_test.cpp` (whole folder in one bundle equals the files, paging by 2 resumes correctly, `small` filter, sub-folders skipped, 404, 503 on low heap; ESP8266 and ESP32 variants, ASan/UBSan) passes; `tests/files/page_test.js` (getFiles through bundles with no single downloads, fallback to single downloads on 503, truncated bundle rejected) passes; `web_routes_test` (15 routes) passes; firmware compile and hardware not run. Transfer speed on the ESP is not measured.

# V63bn — DEVELOPMENT.md brought up to date; PX lab prototypes in the repo
**Timestamp:** 2026-12-09 10:45 WITA (UTC+08:00)
`docs/DEVELOPMENT.md` rewritten from the current state: a "where things stand" summary (OLED ~2 -> ~15 fps median from the V63ax-V63bc captures, the full-flash cause of the 1 fps lock, the V63be-V63bm safeguards), stale rows fixed (V63ba and V63bd marked as hardware runs, OLED-only gameplay and V63at-V63aw as running on hardware, V63aq confirmed by later boots, "OLED never interlaced" reversed by V63az, V63p/q no longer blocked on a compile), validation rows for V63be-V63bm, open issues for flash/logs/PX1/files Stage 2, a hardware checklist for the next flash, new decisions, and a Codec lab table (PX1, PX2, next ideas). The Python PX prototypes (`px1_decoder.py`, `px1_encoder.py`, `px_codec_enc.py`, `px_codec_dec.py`) move from the scratch area into `tools/px_lab/` with a README. No firmware change apart from the version string. Version V63bn. Includes V63bm.
Validation: docs; the lab scripts round-trip 8- and 16-bit symbols from their new folder and `px_codec_enc` with 8-bit symbols still matches `px1_encoder` byte for byte.

# V63bm — /files Stage 2: file operations, PX1 transfers, live log view
**Timestamp:** 2026-12-09 10:35 WITA (UTC+08:00)
(1) **File operations**, refused with 423 while a world is running (the page greys the buttons and shows "read-only: world running"): Rename, Copy, Move, Delete (folders recursively), New folder. `POST /files/api/op` validates and queues one operation (202), the main loop runs it (`filesServiceOps()` in appLoop) and `GET /files/api/opstatus` reports the result, so a long copy never runs inside the web callback. Guards: no target overwrite, no folder into itself, nothing on `/`, the session log being recorded (and its folder) cannot be deleted or moved, a copy must leave the 128 KB flash reserve free, and an operation queued just before a world starts does nothing. (2) **PX1 in flight**: `GET /files/api/download` now sends a PX1 stream of the file (`X-PX1: 1`, encoder ~2.6 KB on the heap for the transfer; falls back to raw with `X-PX1: 0` if that does not fit); `.px1` logs go as they are. `POST /files/api/upload?path=&size=[&overwrite=1]` takes a PX1 body that the page encodes; the ESP decodes it block by block while it arrives (decoder + one block, ~1.8 KB), writes `/.upload.part` and renames it onto the target only if the decoded size matches. Torn, corrupted or non-PX1 bodies are rejected and leave nothing behind. The page's JS encoder produces exactly the firmware encoder's bytes. (3) **View** (any file as text) with **Follow (live)**: a `.px1` log is fetched from the last offset as raw PX1 into one persistent decoder; other files as a fresh PX1 stream of the new tail; following the open session first posts `/files/api/logflush`, which makes the main loop flush the log, so lines appear within about 2 s. **Download** of a `.px1` log saves the decoded text (the `.px1` button keeps it packed); ZIP and map-JSON exports also use PX1 downloads. The file list shows free space and which session is being recorded. Route table 12 -> 16 entries (14 used). Version V63bm. Includes V63bl.
Validation: source; host `tests/files/handlers_test.cpp` (ESP8266 and ESP32 variants; PX1 download incl. offset, raw fallback, .px1 as is; every operation and guard, busy queue, world started after queueing, reserve check; uploads: good, overwrite rules, binary, corrupted, torn, size mismatch, not PX1, empty, active log, page-encoded sample) passes, also under ASan/UBSan; `tests/files/page_test.js` (JS decoder on firmware output, JS encoder byte-identical to firmware, round trips, corrupt/torn detection, live viewer on a growing .px1 split anywhere and on a plain file, getFile decoding) passes; `tests/ui/web_routes_test.cpp` (14 routes, op POST-only, 423 while playing, logflush flag) passes; UI goldens unchanged; page checked in Chrome with mocked endpoints; firmware compile and hardware not run. Not covered on hardware: chunked responses and request bodies on the real ESPAsyncWebServer, LittleFS directory rename/rmdir behaviour on the ESP8266 core.

# V63bl — PX1 timing reference against one engine frame
**Timestamp:** 2026-12-09 10:20 WITA (UTC+08:00)
New `tools/px1_bench.sh [log files...]` (host, -O2) times `engineRenderViewport` (default renderer and OLED output, interlace off and on) and the PX1 log encoder/decoder on the same machine, and prints the encode/decode cost in frames, so it can be scaled by the device's own [RENDER-SPLIT] render time. Host result on the 19 captures (2,855,076 B): frame 0.95-0.97 ms with interlace (1.86-1.99 ms without); encode 5.5 us per 256 B block = 22 us/KB = 0.023 frames per KB; decode 22-28 us/KB = 0.022-0.029 frames per KB. Scaled by a ~50 ms interlaced render on the ESP8266: about 0.3 ms per 256 B block, about 1.2 ms per KB of log text, and about 1.1-1.5 ms per KB when the viewer decodes. Rough: the renderer and the codec do different kinds of work, so treat this as an estimate until the device prints [LOG-TIME]. Tool-only change; firmware the same as V63bk apart from the version string. Version V63bl.
Validation: tool built and run twice on the host (numbers above); firmware compile and hardware not run.

# V63bk — session logs are PX1-compressed on flash
**Timestamp:** 2026-12-09 07:20 WITA (UTC+08:00)
New sessions are written as `/logs/session_NNNNNN.px1` with the owner's PX1 bitstream (`px1.h`). Measured on the 19 serial captures on hand (2,855,076 B of log text): 566,796 B, 19.9% of the original (7%-52% per capture), so the default 256 KB Log Limit now holds roughly 1.2 MB of text. The limit, the rollover at half the limit, Logs Use and the 128 KB log reserve all count compressed bytes on flash.
Format: `PX1L` + version 1 + log2(window)=10, then blocks of 24-bit header (0xA | raw length - 1 | payload bytes) + PX1 payload padded to a byte. Text is encoded in 256 B chunks; a block also ends at every log flush (the Log to Flash interval, or at once for error/fail/crash lines), so a crash still keeps everything up to the last flush and a torn last block only loses itself. The LZ window and both LRU caches carry over between blocks. The encoder uses RAW, fixed 4-bit LRU streams, RLE and LZ (1024 B window, 128 x 4-way hash of 3-byte prefixes, lazy matching); the decoder implements every PX1 op.
RAM: the encoder (2,344 B) plus a 263 B block buffer are allocated while recording, i.e. about 2.6 KB of heap for as long as Log to Flash is on; if that allocation fails the session falls back to plain `.txt`. The OLED/TFT saved-log viewers read `.txt` and `.px1` through one reader that decodes on the fly (decoder 1,120 B, only while a log is open). Old `.txt` sessions still list, open, count toward the limit and get trimmed. Web `/files` downloads the raw `.px1` for now; `tools/px1log.py` (with `tools/px1_decoder.py`, the owner's decoder) turns it back into text. When a session closes, serial shows `[LOG] session closed: T B of text stored as P B PX1 (R%)`. Build with `-DMINESPCLONE_LOG_PX1=0` for plain text. Version V63bk. Includes V63bj.
Validation: source; host `tests/cpp/px1_codec_test.cpp` (new: round trips of synthetic logs, spaces, random bytes and given files with flushes after every line / every 300 B / never, torn tail keeps the earlier blocks, 4,000 corrupted or random streams end cleanly; passes under ASan/UBSan); every capture round-trips through the C++ encoder/decoder and decodes identically with the owner's Python decoder (`tools/px1log.py`); `tests/ui/log_limit_test.cpp` updated (sessions are .px1, compressed-byte limit, viewer reader round trip incl. rewind, old .txt still readable) and passes; UI goldens unchanged; firmware compile and hardware not run. Encode time per 256 B block on the ESP8266 and viewer speed on a large .px1 are unmeasured.

# V63bj — Log Limit steps grow with the flash size
**Timestamp:** 2026-12-09 07:00 WITA (UTC+08:00)
Log Limit steps are now 32 / 64 / 128 / 256 / 512 / 768 / 1024 / 1536 / 2048 / 3072 / 4096 / 6144 / 8192 / 12288 / 16384 KB, and the menu only offers the steps that fit the LittleFS partition minus the 128 KB log reserve: a 2 MB partition (2,072,576 B) goes up to 1536 KB, a larger ESP32 partition goes further, and an unknown size stops at 1024 KB. A stored limit larger than the current flash allows is used at the largest step that fits. Default still 256 KB. The 128 KB log reserve and 48 KB save floor are unchanged, so a large log limit still cannot take the space saves need. `/logs/opts.cfg` v3 stores the limit in KB (V63be's v2 index and V63ba's v1 still load). The boot `[FLASH]` line shows `log limit L B (max M B)`. Version V63bj. Includes V63bi.
Validation: source; host `tests/ui/log_limit_test.cpp` gains case 8 (largest step 1536 KB on the 2 MB mock, wrap from the largest step, clamping of a stored 6144 KB, unknown size up to 1024 KB, v3 round trip, v2 index 5 -> 1024 KB) and passes; UI goldens updated (Log Limit description only); firmware compile and hardware not run.

# V63bi — OLED screen preview renders full frames (interlace off)
**Timestamp:** 2026-12-09 06:41 WITA (UTC+08:00)
`tools/oled_screens_preview.cpp` rendered its gameplay frames with the default config, where interlace is on, so a single still frame had every second line black. The preview now switches interlace off before rendering (`11_gameplay`, `12_gameplay_low_heap`, `13_gameplay_flash_full` and the TFT mode frames). Tool-only change; firmware code is the same as V63bh apart from the version string. Version V63bi. Includes V63bh.
Validation: host preview regenerated and checked; firmware compile and hardware not run.

# V63bh — low-heap HUD box: rows 8..15
**Timestamp:** 2026-12-09 06:38 WITA (UTC+08:00)
OLED gameplay HUD: the inverted low-heap box is one row shorter and one row lower, rows 8..15 (was 7..15), so it no longer touches the top text row. Text positions unchanged (y=1 / y=9). Version V63bh. Includes V63bg.
Validation: source; host OLED preview checked (`12_gameplay_low_heap`); UI goldens and `oled_gameplay_check.sh` pass; firmware compile and hardware not run.

# V63bg — HUD: separator line removed, both text rows one pixel lower, boxes one row taller
**Timestamp:** 2026-12-09 06:36 WITA (UTC+08:00)
OLED gameplay HUD: the line at row 15 is gone; the top row (network / FLASH FULL, fps) is drawn at y=1 and the second row (slots, block, heap) at y=9. The inverted boxes keep their top edge and grow one row down: FLASH FULL rows 0..7 (was 0..6), low-heap rows 7..15 (was 7..14). Version V63bg. Includes V63bf (whose y=0 top row this replaces).
Validation: source; host OLED preview checked (`12_gameplay_low_heap`, `13_gameplay_flash_full`); UI goldens and `oled_gameplay_check.sh` pass; firmware compile and hardware not run.

# V63bf — HUD top line one pixel higher
**Timestamp:** 2026-12-09 06:32 WITA (UTC+08:00)
OLED gameplay HUD: the top line (network or FLASH FULL alert on the left, fps on the right) is drawn at y=0 instead of y=1. The alert's inverted box keeps its size (rows 0..6), so it now has one dark row below the text instead of one above. Second line unchanged (y=8). Version V63bf. Includes V63be.
Validation: source; host OLED preview checked (`13_gameplay_flash_full`); UI goldens, `log_limit_test` and `oled_gameplay_check.sh` pass; firmware compile and hardware not run.

# V63be — Log Limit with trim confirmation, FLASH FULL mode in gameplay, low-flash quit compaction
**Timestamp:** 2026-12-09 06:20 WITA (UTC+08:00)
After V63bd the cause was confirmed: session logs had filled LittleFS (2,072,576 / 2,072,576 B used), so every region append failed. Three changes so that cannot repeat and so a full flash is survivable:
(1) **Log Storage** page (Log Settings > Log Storage, replaces the Wipe Logs row there): **Log Limit** 32 / 64 / 128 / 256 / 512 / 1024 KB, default 256 KB, total of all `session_*.txt`; **Logs Use** and **Flash Free** (KB, select to recount); **Wipe Logs** (moved here). Oldest sessions are deleted to stay under the limit, and a session that reaches half the limit rolls over to a new file, so the newest half is always kept. Lowering the limit below what is stored opens **DELETE OLD LOGS?** with *Keep Old Logs* (limit unchanged) or *Delete Oldest*. Logs also stop writing while free flash is under 128 KB (`MINESPCLONE_FLASH_LOG_RESERVE`), re-checked every 30 s. Stored in `/logs/opts.cfg` v2 (5th byte); v1 files still load.
(2) **FLASH FULL mode**: when free flash is under 48 KB (`MINESPCLONE_FLASH_SAVE_FLOOR`), or an append fails with flash that low, gameplay saves stop without touching flash (free space re-read every 10 s), the HUD shows an inverted **FLASH FULL** (TFT: red "FLASH FULL - quit to save"), and `[save] FLASH FULL (...)` is logged once. Edits stay in RAM: a ring shift whose outgoing edge has unsaved edits is refused and the player is kept 2 blocks inside the loaded window (new clamp in physics.h); clean edges still shift and load normally, and dirty chunks are never evicted.
(3) **Quit with low flash**: the quit save may use the space under the floor. If free flash is under 128 KB it first compacts the existing on-disk overlays ("Low flash: compacting...") to free room for flushing the RAM edits. Each region's compaction now checks first that its new snapshot (+12 KB margin) fits; if not, the region is skipped untouched (still loads from snapshot + overlay) and retried in a later pass after other regions freed space, up to 8 passes. Skipped regions no longer fail the quit: "Saved - low flash" and `[save] saved; N region(s) not compacted ...`. Free flash is read with `LittleFS.info()` (`flash_guard.h`), cached and refreshed every 16 KB written, after failures, at boot (`[FLASH] LittleFS used U / T B, free F B (probe N us) ...`) and at world start.
Version V63be. Includes V63bd.
Validation: source; host `tests/cpp/flash_full_test.cpp` (new: gate refuses saves under the floor without writing, recovery after the probe interval, quit save in flash-full mode with pre-compaction, compaction deferral leaves no temp file and data readable, two-pass compaction where freeing one region lets the other fit, nothing-fits case keeps both regions readable) passes; `tests/ui/log_limit_test.cpp` (new: confirm page, keep, delete oldest, raise without confirm, rollover at half the limit, reserve pause/resume, opts v1/v2) passes; UI goldens regenerated (Log Settings row 6 is now Log Storage, two new pages); `deferred_verify_test`, `streaming_failure_test`, `save_map_test`, `oled_gameplay_check.sh` pass; OLED preview gains `13_gameplay_flash_full`; firmware compile and hardware not run. `LittleFS.info()` cost on the ESP8266 is unmeasured (printed in the boot line).

# V63bd — save failures no longer lock the game at 1 fps; failure stage and flash usage logged
**Timestamp:** 2026-12-09 00:30 WITA (UTC+08:00)
V63bc capture: after `[save] failed chunk ... reason=append` the game fell to 0.6-0.9 fps for minutes. Ring shift (and eviction) must save the outgoing dirty column first; the save failed, the shift was refused, and it was retried every frame, each attempt re-indexing the region log for ~420 ms (`ring-shift took 398-756 ms`, `evict took 423-440 ms`). The earlier unexplained ~510 ms frames line up with background autosaves (`[save] committed older snapshot ...`).
Changes: (1) after an append failure, saves fail fast for 5 s (`MINESPCLONE_SAVE_BACKOFF_MS`) without touching flash; edits stay dirty in RAM and are retried after the pause, so a broken region costs one ~420 ms frame per 5 s instead of every frame. (2) The failure line now says why and how full flash is: `reason=append stage=<key|index|corrupt-log|repair-open|repair-trim|size-limit|open|size-mismatch|write> in N ms | flash used U / T B | fail #n, saves paused 5 s`. (3) `[save] slow append ... took N ms` and `[save] slow verify ... took N ms` for any save step of 100 ms or more, to confirm the 510 ms autosave frames. (4) UI host goldens pin `MINESPCLONE_VERSION` to "VTEST" so they stop changing every release. Version V63bd. Includes V63bc.
Validation: source; host `tests/cpp/deferred_verify_test.cpp` gains case 6 (corrupt region log: stage=corrupt-log recorded, back-off active, second save fails fast without a new attempt, chunk stays dirty, retry after the window) and passes; `streaming_failure_test`, UI goldens and `tools/oled_gameplay_check.sh` pass; firmware compile and hardware not run. Root cause of the append failure on the device is not yet known (flash full is the main suspect; the new line will show it).

# V63bc — Stream Budget: time limit for chunk loads per game tick
**Timestamp:** 2026-12-09 00:05 WITA (UTC+08:00)
V63bb capture: 24 `stream-tick took 100-189 ms` stalls; the slow seconds (7-11 fps) all line up with them. A tick runs up to Chunk Steps (4) loads and some chunks take 33-45 ms to generate, so 3-4 of them stack into one frame. New Engine Settings item **Stream Budget**: Off / 5 / 10 / 15 / 20 / 30 / 50 ms, default 15 ms. After the first load of a physics tick, no further load starts once the budget is used, so the rest waits for the next frame. One load always runs (streaming never stops); a single heavy chunk can still take ~45 ms. Camera-restore relocation keeps no limit. `[STALL] window` now ends with `(n=…, K cut by budget)`. Saved in EEPROM byte +15 (0xA0 | index). Version string bumped to V63bc. Includes V63bb.
Validation: source; UI goldens regenerated (Engine page gains one row; ids appended); `tools/oled_gameplay_check.sh` passes; the budget cut itself is not exercised on host (mock micros() only advances with millis()); firmware compile and hardware not run. Expected effect: fewer 100+ ms ticks, slower world fill while moving.

# V63bb — firmware version in the logs
**Timestamp:** 2026-12-08 23:55 WITA (UTC+08:00)
New `firmware_version.h` (`MINESPCLONE_VERSION`, bumped with every delivered version). The version appears in `[BOOT] Minespclone V63bb (built <date> <time>) | Reset reason: ...`, `[ESP8266] Minespclone V63bb | Initializing ...`, `[ESP8266] V63bb Ready! ...`, every flash session log header, and `[UI] V63bb gameplay started ...`, so each capture or saved log names its build. The build date/time tells apart two flashes of the same version. Includes V63ba.
Validation: source; UI goldens pass (OLED golden updated for the gameplay-start line only); `tools/oled_gameplay_check.sh` passes; firmware compile and hardware not run.

# V63ba — Log Settings: logging switch, flash flush interval, log categories
**Timestamp:** 2026-12-08 23:40 WITA (UTC+08:00)
V63az capture: per-chunk lines (`[slot]` `[pool]` `[chunk]`) cost 85-139 ms of serial time per second while moving, and the menu prints `[TRACE] Stage: MENU_RENDER` every frame. Log Settings now has: **Logging** ON/OFF (master switch for serial, flash, WebSocket and the on-screen console); **Log to Flash** OFF / Instant / 1s / 2s / 5s / 10s / 15s / 20s / 30s / 45s / 60s (replaces Record Logs; the time is the flush interval, used in menu and gameplay; default 15 s); **Log Categories** page with checkboxes Chunk, Slot, Pool, FPS / Timing, OLED, Debug Trace, Other. A line's category comes from its leading `[tag]` (`log_filter.h`); lines containing error / fail / crash always pass, even with Logging OFF. The filter covers both `platformLog` and `platformSerialPrintf`, so `[TRACE]`, `[STACK-PROBE]`, `[FPS]`, `[OLED-TIME]` and friends are switchable too. Settings persist in `/logs/opts.cfg`; defaults keep earlier behaviour (all on). Page order: Logging, Log to Flash, Log to WebSocket, Log Categories, Show Session Log, See Logs, Wipe Logs, Back. Includes V63az.
Validation: source; host `tests/ui/log_filter_test.cpp` (tag mapping, mask, switch, error bypass) passes; UI goldens regenerated (diff limited to the Log Settings page, the new Log Categories page and shifted cursors); `tools/oled_gameplay_check.sh` passes; firmware compile and hardware not run.

# V63az — interlace is available on the OLED again
**Timestamp:** 2026-12-08 23:15 WITA (UTC+08:00)
`loadConfig` forced `cfg.interlaced_lcd = false` on every boot in OLED-only builds, so the Display > Interlace toggle was overwritten at each start. The override is removed: the toggle now persists. V-Sweep traces every second column per frame (phase alternates, the canvas keeps the other columns), which should roughly halve the ~50 ms trace. The OLED Display page had no Interlace entry (`menu_pages.h` listed only Output Mode, Brightness, Invert); it now lists Output Mode, Interlace, Brightness, Invert. A config saved by earlier OLED builds holds OFF; switch Display > Interlace to ON once. Includes V63ay.
Validation: source; host `tools/oled_gameplay_check.sh` new check: two interlaced frames (phase 0 then 1) of a static view equal one full frame for V-Sweep in all output modes, and for HDDA/plane sweeps in all modes except Vox Edges (HDDA) and FS Dither, which depend on neighbouring rows and are inherently different when rows are skipped; UI goldens pass; firmware compile and hardware not run. Gain and moving-camera look unmeasured.

# V63ay — `[RENDER-SPLIT]`: where the frame time goes
**Timestamp:** 2026-12-08 22:55 WITA (UTC+08:00)
V63ax capture: HUD 87 -> 0.3-0.9 ms, render median 75 ms, flush 22.4 ms, but `[FPS]` frame time (~135 ms median) is well above render+HUD+flush. New line after each `[OLED-TIME]`: `[RENDER-SPLIT] trace | shade | dither | sky | yield ms/frame | other(loop outside render) ms/frame`. shade/sky/yield/dither are measured with the CPU cycle counter inside V-Sweep (`RPROF_*` macros in renderer.h, OLED-only builds; about 1 ms/frame overhead), trace = render minus those four, "other" = gap between frame starts minus time spent in the previous `renderOledWorld` (input, physics, streaming, WiFi). Other renderers report dither only. Includes V63ax.
Validation: source; host `tools/oled_gameplay_check.sh` and UI goldens pass (print path compiled, host Serial mock discards output); firmware compile and hardware not run. Instrumentation cost on hardware unmeasured.

# V63ax — HUD and fonts draw straight into the SSD1306 page framebuffer
**Timestamp:** 2026-12-08 22:30 WITA (UTC+08:00)
The ~87 ms HUD was per-pixel LovyanGFX `drawPixel` calls (function pointer + RGB565 + rotation per pixel). `OledMenuCanvas` can now bind the panel's own page buffer (`bindDirect(fb, flip180)`): `fillRect`/`hline` write whole page columns with one mask per 8-row page, and the 1 byte/column fonts (LSB = top row, same as the page layout) are shifted by `y&7` and OR-ed into at most two page bytes per glyph column (`blitGlyph`/`blitString`; used by `drawText`, `drawTextBig`, `drawTextClipped`, `drawTextClippedSmall`, `drawTextMarqueeSmall`). Rotation 2 is handled by mirroring (bit-reversed glyph columns). `setPixel` (dither, 6144 calls/frame) is also direct now. At boot `platformOledDirectProbe()` draws one pixel through LovyanGFX and checks where it lands; unknown layout falls back to the old pixel sink, and the log prints `[OLED] direct page framebuffer (flip180|identity)` or `direct probe failed`. Includes V63aw.
Validation: source; host `tests/ui/oled_direct_test.cpp` (1200 random rect/hline/text ops, identity and flip180, pixel-identical to the sink path) and UI goldens unchanged; `tools/oled_gameplay_check.sh` passes; firmware compile and hardware not run. HUD gain unmeasured until the next `[OLED-TIME]` capture.

# V63aw — V-Sweep (column renderer) now honours the 48-row OLED window
**Timestamp:** 2026-12-08 21:58 WITA (UTC+08:00)
V63at only windowed HDDA and the plane sweeps; V-Sweep (column by column, the TFT-style path) still resolved all 112 rows, so on hardware in V-Sweep V63at gave no gain. `sweepColumn` now marks only rows inside `render_row_lo/hi` as pending, so each column's depth march ends once the visible rows are resolved. Includes V63av.
Validation: source; host `tools/oled_gameplay_check.sh` window-equivalence now covers renderers 0-3 x all output modes (identical canvas); UI goldens pass; firmware compile and hardware not run. Gain on hardware unmeasured.

# V63av — gameplay log flush deferred; `[LOG-TIME]` and CPU/flash clock print
**Timestamp:** 2026-12-08 21:40 WITA (UTC+08:00)
V63au capture: each pool eviction showed ~320 ms with no column save in the log (no `[chunk] saved` lines), so the cost sits in the log line inside the eviction. `platformLog` appends to the LittleFS session log, and the periodic `flush()` (every 2 s) is charged to whichever line triggers it. During gameplay the periodic flush is now every 15 s (`MINESPCLONE_LOG_FLUSH_PLAY_MS`); error/fail/crash lines still flush at once. New line after `[OLED-TIME]`: `[LOG-TIME] N lines | serial X ms (max us) | file Y ms (max ms) | F flushes | cpu C MHz flash M MHz`, to confirm the cause and to show whether the build runs at 160 MHz / 80 MHz (chunk generation was ~2x slower than in V63ar). Includes V63au.
Validation: source; host `tools/oled_gameplay_check.sh` and UI goldens pass; firmware compile and hardware not run. Cause of the 320 ms is a hypothesis until `[LOG-TIME]` is read on hardware.

# V63au — serial `[OLED-TIME]`: render time vs flush time
**Timestamp:** 2026-12-08 19:52 WITA (UTC+08:00)
New once-per-second line printed right after `[FPS]` in OLED-only builds: `[OLED-TIME] render X ms avg (max Y) | hud Z ms | flush W ms avg (max V) | N frames`. `render` = engine trace plus dithering into the 1-bit canvas (the time to write pixels into the buffer; it includes the `platformYield()` calls inside the renderer, so Wi-Fi work shows up here); `hud` = HUD and crosshair draw; `flush` = the I2C transfer of the canvas to the SSD1306 (`oledMenuPresent`). Server mode is not counted. Includes V63at (48-row render window).
Validation: source; host `tools/oled_gameplay_check.sh` and UI goldens pass; firmware compile and hardware not run.

# V63at — OLED gameplay: trace only the 48 visible rows (fps)
**Timestamp:** 2026-12-08 19:45 WITA (UTC+08:00)
Measured on hardware (V63ar): about 1.8 fps in 4x4 Bayer, about 1.2 fps in Vox Bounds, around 440 ms per frame with no chunk streaming. The OLED shows a 48-row centre crop of the 112-row view, but all 112 rows were traced and 64 were discarded in `oledGameplayPixels`. New row window `render_row_lo/hi` in `renderer.h`: `renderOledWorld` sets it to the visible rows (32..79) around `engineRenderViewport()` and restores it afterwards. HDDA (`renderStripsSpecialized`) and both plane sweeps (SoA, AoS) start and stop inside the window; the projection, FOV and image are unchanged. Edge styles (Vox Bounds/Edges) trace one extra row above the window so the first visible row keeps its top edge. V-Sweep still produces every row (it resolves whole columns); it is not the default. TFT builds never set the window and are unchanged.
Rays per frame drop from 14336 to 6144 (43%). Host timing of HDDA 4x4 Bayer, indicative only: 2.17 ms to 1.03 ms per frame (2.1x). ESP8266 gain not measured; the ~30-50 ms per chunk generation and stream-tick stalls (up to ~300 ms) are untouched.
Validation: source; host `tools/oled_gameplay_check.sh` now also renders every output mode with renderers 0, 2 and 3, once with the window and once with the full frame, and compares the visible canvas rows (identical); UI goldens unchanged; cpp menu/oled tests pass. Native/WASM, firmware compile and hardware: not run.

# V63as — keyboard: shift typed lowercase on rows 1-2; caps lock; shift icon on 123/SYM
**Timestamp:** 2026-12-08 18:30 WITA (UTC+08:00)
Bug (hardware report, OLED keyboard): with shift on, keys on the first two letter rows still typed lowercase. In `wifiManagerKeyboardAction()` only the third row converted to uppercase; rows 1 and 2 (and, in the TFT keyboard, the same rows) used the raw character. Fixed. The same function serves the TFT keyboard, so it gets the fix too. New behaviour: the left key is a shift key on every page. Press once = one-shot (ABC: next letter capital; 123: opens SYM for one symbol, then back to 123); press again while on = locked (title shows `CAPS` on ABC; SYM stays until pressed again); press a third time = off. Leaving a page with `?123`/`abc` or the right-hand key clears the lock. On the OLED the `sym`/`123` text label is now the shift icon (filled when active; a bar under the arrow means locked, with a shorter stem so the bar reads even on the selected cell); the TFT button reads `CAP` while locked. State: `wifi_keyboard_lock` (1 B), `KeyboardView::lock` and `deviceUiKeyboard::State::lock` appended with defaults. Validation: source yes; host tests yes (new harness section drives the real action function: shift once, double shift, caps typing on all three rows, third press off, 123 to SYM one-shot, SYM locked with two symbols, back to 123, and five shift states render differently; TFT golden unchanged 39720 B; OLED golden 9171 B to 10301 B; OLED-only build compiles); firmware compile NOT done; hardware run NOT done; hardware validated NO. Behaviour change to know: SYM no longer sticks after one press; double-press it to stay.

# V63ar — fix: OLED Wi-Fi scan page and log viewers mixed with the plain menu page
**Timestamp:** 2026-12-08 18:13 WITA (UTC+08:00)
Hardware report (V63ak/aq line): the Wi-Fi Settings page and the Wi-Fi Scan page overlapped on the OLED. Cause found in the code: `renderMenuScreen()` clears `menu_dirty` and then calls `renderOledMenuScreen()`, whose first step `renderOledSpecialScreen()` returned early unless `menu_dirty`, `menu_status_dirty` or `menu_console_dirty` was set. So the special screens (Wi-Fi scan, password keyboard, connecting, live log, saved log) were drawn only when a status or console update happened to be pending (selection hints and logging set those), and otherwise the plain menu page was drawn instead; the screen flipped between the two. The dirty test is removed from `renderOledSpecialScreen()`. The new V63an/V63ao log viewers had the same bug (their host tests called the render function directly with `menu_dirty` set, so they passed). New host check through the real call path (`renderMenuScreen()`): the scan page equals the direct scan render and differs from the Wi-Fi Settings page; the live log screen differs from the Log Settings page (this check printed NO before the fix). Validation: source yes; host tests yes (TFT golden unchanged, 39720 B; OLED golden 8955 B to 9171 B, new section `OLED special screens through renderMenuScreen`; OLED-only build compiles); firmware compile NOT done; hardware run NOT done; hardware validated NO. The cause fits the report (a screen that flips depending on log traffic) but I have not seen the screen, so the next hardware run decides.

# V63aq — fix: boot loop on the first menu render (V63ak..V63ap)
**Timestamp:** 2026-12-08 18:04 WITA (UTC+08:00)
Hardware capture of V63ak (ESP8266): every boot reached `MENU_MAIN`, then `Exception (3)` (LoadStoreError) in `STACK_PROBE_MENU_RENDER`, `epc1=0x40206bf3 excvaddr=0x40279d28`, and reset (boot loop; V63ap reported crashing too). The stack dump holds the just-copied `MenuPageDef` for the Main page (words `00000601 40279d28`: page 1, count 6, items pointer 0x40279d28), and the fault address is exactly that items pointer: `menuPageItemAt()` read the page's item-id table with `pgm_read_word()`, which on this core is a direct 16-bit load from flash and faults. `menuDatabaseReadU16()` now reads two bytes with `pgm_read_byte()` (the same way `fonts.h` already reads 16-bit values from flash). It was the only `pgm_read_word` use in the firmware. Cause is inferred from the dump and the code, not from a decoded backtrace (no ELF here); the test of record is the next hardware run. Why the host tests missed it: the host build defines `PROGMEM` as nothing and reads tables directly. Validation: source yes; host tests yes (goldens unchanged, 39720 B and 8955 B; `menu_pages_test` both variants; an ESP-path build against a mock `pgmspace.h` reads the Main page and a name correctly); firmware compile NOT done; hardware run NOT done; hardware validated NO.

# V63ap — serial `[UI]` trace of what is being tested
**Timestamp:** 2026-12-08 17:12 WITA (UTC+08:00)
New serial and console lines so a capture shows which UI parts were used on hardware (until now only a few `[CONFIG]` lines existed). Format: `[UI] <OLED|TFT> menu | ...`, where the first word is the menu build and `gameplay output on` names the screen that shows the game (OLED for OLED-only builds, TFT otherwise). Lines: `[UI] boot: menu on OLED, gameplay output on TFT`; `[UI] OLED menu | page ENGINE SETTINGS`; `... | viewing live log`; `... | viewing saved log /logs/session_000003.txt (12 rows)`; `... | Wi-Fi scan list` / `password keyboard` / `connecting`; `... | setting Chunk Steps: 4/tick -> 5/tick` (only when the shown value changed); `... | action Show Session Log` (select on a row without a value); `[UI] gameplay started, shown on TFT screen, output mode 0 Normal`; `[UI] gameplay stopped, back in the OLED menu`. Implementation: `uiTrace()` in `device_ui.h` called once per `appLoop()` (reports state changes, so no hook per page), plus a before/after value comparison around the setting handler. Scrolling inside a log is not logged. Validation: source yes; host tests yes (TFT golden unchanged, 39720 B; OLED golden 8322 B to 8955 B: new `UI trace (serial)` section and a changed live-log hash because the live console now holds `[UI]` lines; OLED-only build compiles); native build n/a; WASM build n/a; firmware compile NOT done; hardware run NOT done; hardware validated NO. The lines also go into recorded session logs and the on-screen console.

# V63ao — OLED menu: one-line description + one-line HUD; log viewer scrolling
**Timestamp:** 2026-12-08 16:23 WITA (UTC+08:00)
OLED menu pages (Main included) now end with two lines: the selected item's description on one line with a marquee (y=48), and a one-line HUD under it (y=56) that alternates STA and AP status every 4 s on every page (before: Main showed a two-line HUD, submenus a two-row description; the `WS:n FREE:nK` line is gone). The description is no longer split into two rows, so long texts scroll further (about 200 px at most). Log viewers (live and saved, OLED): no row highlight, only the scroll bar; Up/Down scroll one line, Left/Right one page (5 lines); Left = older, Right = newer; select leaves. On a TFT build Left/Right now also page the log (before they did nothing there). Validation: source yes; host tests yes (TFT golden unchanged, 39720 B; OLED golden 8042 B to 8322 B: description lines are now whole, plus page-scroll checks in the log section; `oled_marquee_test` and `oled_transport_test` pass; OLED-only build compiles; `oled_menu_test` still fails on the pre-existing assertion that expected the old two-row layout); native build n/a; WASM build n/a; firmware compile NOT done; hardware run NOT done; hardware validated NO.

# V63an — log viewers on the OLED (live and saved sessions)
**Timestamp:** 2026-12-08 15:08 WITA (UTC+08:00)
The OLED builds can now open both full-screen log viewers; before, "Show Session Log" and a saved session only printed "requires TFT display". The 5-row, 24-column OLED window (`renderLogWindow`, already used for the live log in the previews) is wired for both: Log Settings > Show Session Log shows the live console, and selecting a session in Log Files shows that file (title `LOG #nnnnnn`, right side END or -N lines back, scroll thumb on the right edge, rows with error/fail/crash drawn inverted). Up/Down scroll, select returns. Saved files are read row by row from LittleFS (`menuLogFetchSavedWindow`, no whole-file buffer), so no extra heap. Shared helpers: `menuLogViewRows()` (5 on OLED, the TFT row count otherwise, so the scroll limit matches what is drawn), `menuLogOpenSaved()` (replaces the open-file block in the Log Files handler, used by TFT and OLED). TFT behaviour is unchanged. Validation: source yes; host tests yes (TFT golden unchanged, 39720 B; OLED golden 7255 B to 8042 B, append-only: new section `OLED log viewers` opens each saved session, checks the 5 text rows, alert flags, scroll limits, return-on-select, and the live viewer open/close; `menu_pages_test` both variants; OLED-only build compiles in `tools/oled_gameplay_check.sh`); the host mock directory iterator lists no files, so the test fills the file list by hand; native build n/a; WASM build n/a; firmware compile NOT done; hardware run NOT done; hardware validated NO. Not checked on hardware: LittleFS read speed with a large log (the file is re-read on each scroll step; a long session may feel slow), and what the viewer looks like on the two-colour panel.

# V63am — table-driven menu, step 3 (setting table keyed by item id)
**Timestamp:** 2026-12-08 14:50 WITA (UTC+08:00)
Row values and adjust/execute behaviour move from per-page, per-row-index code into one flash table `menu_settings[]` in `device_ui.h`: `{item id, value formatter, action handler, optional dynamic label}`. The handler bodies were moved from `handleMenuAction` unchanged (they now receive `MenuInput {delta, adj_dir, select}`); `menuBuildItems` is one loop over the page's item ids (values and the two dynamic labels `Continue (New)` and `Max Depth` come from the table) and only the saved-log list stays special-cased. `handleMenuAction` is now: navigation, descriptor action, then the table lookup for the selected row; the old Play/New World/Engine/Render/Display/Wi-Fi/Log Settings/Wipe blocks are gone. Reordering or adding a row no longer touches any cursor number. Validation: source yes; host tests yes (`sh tests/ui/run.sh` goldens unchanged, 39720 B and 7255 B; `menu_pages_test` both variants, `menu_tft_descriptors_test`, `menu_database_test`; OLED-only build compiles in `tools/oled_gameplay_check.sh`); the goldens also press select, adjust-left and adjust-right on every row of every page and dump the config afterwards, so the moved handlers are covered (a deliberately wrong FOV step fails the golden); only the two world-starting rows are skipped on host; native build n/a; WASM build n/a; firmware compile NOT done (function pointers in a PROGMEM table are read with `memcpy_P` on ESP); hardware run NOT done; hardware validated NO. RAM effect not measured.

# V63al — table-driven menu, step 2 (all pages: names, enter and back)
**Timestamp:** 2026-12-08 14:38 WITA (UTC+08:00)
Every static menu page now takes its labels from the flash descriptor table and runs its enter and back rows from descriptors: Play, New World, Engine, Render, Wi-Fi, Log Settings, Log Files (Back row) and Wipe Confirm join Main and Display. New actions per row: `ENTER_MENU` (New World, See Logs, Wipe Logs), `BACK` (all Back rows and Cancel), `EXECUTE` (Continue, Start New World, Scan, Reconnect, Show Session Log, Wipe All Logs, Session entry), `ADJUST` (settings). Entering Log Files refreshes the file list from the enter hook. The hard-coded Back/enter branches and cursor numbers are gone from `handleMenuAction`; the adjust and execute code still switches on row index (next step: a setting table keyed by item id). Two labels stay dynamic in code (`Continue (New)` when no world is saved, `Max Depth` in V-Sweep). The empty saved-log list now gives its Back row item id `MENU_ITEM_LOG_FILES_BACK` instead of 0 (it had none before), so `tests/ui/golden/menu_snapshot.txt` changed in exactly those two `id=` fields (39718 B to 39720 B); all labels, values, descriptions and state transitions are identical; the OLED golden is unchanged (7255 B). Validation: source yes; host tests yes (`sh tests/ui/run.sh`; a deliberately wrong Back target fails the golden; `tests/cpp/menu_pages_test.cpp` for both display variants now checks that every row has a name and an action; `menu_tft_descriptors_test`, `menu_database_test`; OLED-only build compiles in `tools/oled_gameplay_check.sh`); native build n/a; WASM build n/a; firmware compile NOT done; hardware run NOT done; hardware validated NO. RAM effect not measured (more literals leave `.rodata`; the 160 B label pool is already counted in V63ak).

# V63ak — table-driven menu, step 1 (Main and Display pages)
**Timestamp:** 2026-12-08 11:27 WITA (UTC+08:00)
Menu structure moves into flash tables. New `menu_pages.h`: `MenuPageDef` per page (ordered item ids, PROGMEM), replacing the per-page `static const MenuItemId` arrays and count switch in `device_ui.h` (all static pages; the saved-log list stays dynamic; the Display page has its TFT and OLED-only variants by `MINESPCLONE_SSD1306_MENU_ONLY`). `menu_tft_descriptions.h` now carries a name, an action and a parameter for the six Main rows (`ENTER_MENU` + page) and the Display rows (`ADJUST`, plus a `DISPLAY_BACK` row with `BACK` + page); `menuDescriptorForId()` and `menuNameForId()` read them from flash. `menuBuildItems` builds the Main and Display labels from those names (copied into an 8x20 B RAM label pool, 160 B), and `handleMenuAction` runs ENTER_MENU / BACK from the selected row's descriptor: BACK puts the cursor back on the row that leads to the page, so the hard-coded cursor numbers are gone for these pages; the Display adjust code now switches on item id, not row index. Other pages still use their legacy label and action code; their names and actions are the next steps. Validation: source yes; host tests yes (`sh tests/ui/run.sh`: both goldens unchanged, 39718 B and 7255 B; a deliberately wrong page parameter makes the golden fail; new `tests/cpp/menu_pages_test.cpp` for both display variants; `menu_tft_descriptors_test` and `menu_database_test` pass; OLED-only build compiles in `tools/oled_gameplay_check.sh`); native build n/a; WASM build n/a; firmware compile NOT done; hardware run NOT done; hardware validated NO. RAM effect not measured: the six Main and four Display name literals leave `.rodata`, the label pool adds 160 B of `.bss`, and the net gain arrives only when the other pages move too.

# V63aj — experimental 2-bit OLED test (example only, not part of the firmware)
_Times in the V63ai and V63aj update notes were corrected 2026-12-08 11:16 WITA to the real session clock (the first stamps were ahead of it); minutes are approximate._
**Timestamp:** 2026-12-08 10:52 WITA (UTC+08:00)
New `examples/oled_2bit_test/`: `oled_i2c_phase.h` encodes I2C traffic as (SDA,SCL) phase pairs (3 phases per bit, SDA driven low in the ACK slot), played either by GPIO writes or by an SPI dual-line FIFO (MOSI=SDA, MISO=SCL); the sketch shows four gray bands and a white and a black line moving 1 px per frame using two planes at full and half contrast, with an optional `0xA8` re-write as a scan-sync experiment. Validation: source yes; host test `tests/cpp/oled_phase_test.cpp` decodes the stream with an independent I2C slave model and passes (1 KB plane = 27711 phases, 2.77 ms at a 10 MHz phase clock); native build n/a; WASM build n/a; firmware compile NOT done; hardware run NOT done; hardware validated NO (SPI dual bit-count and MOSI/MISO order, 3 MHz I2C tolerance, contrast-switch banding and mux-sync effect are all unverified).

**Update 2026-12-08 10:59 WITA (UTC+08:00):** serial console in the example: hex bytes are sent as one SSD1306 command transaction (for tuning `D5`, `D9`, `DB`, ...), `:p :i :h :l :s` control the sketch. Parser host-tested (`tests/cpp/oled_hexcmd_test.cpp`); sketch syntax-checked on the host against mock Arduino headers only; firmware compile NOT done; hardware run NOT done.

**Update 2026-12-08 11:14 WITA (UTC+08:00):** asynchronous plane flush (`PLAYER 2`): `oled_async_stream.h` builds a byte-aligned stream (head, 8 pages of columns at 7 stream bytes per data byte via a 48 B nibble table, tail) that a Timer1 ISR feeds to the SPI FIFO in 63-byte chunks while `loop()` renders the next frame. Host test `tests/cpp/oled_async_stream_test.cpp` decodes the chunked stream with the independent I2C slave model and passes (7280 stream bytes, 116 chunks, 2.91 ms of shifting at a 10 MHz phase clock). Sketch syntax-checked for PLAYER 0/1/2 against mock Arduino headers only; firmware compile NOT done; hardware run NOT done; hardware validated NO (ISR timing, line state between chunks, FIFO byte order and dual-mode bit count are unverified).

# V63ai — Display Settings menu and output modes
**Timestamp:** 2026-12-08 08:40 WITA (UTC+08:00)
New main-menu entry **Display Settings** (`STATE_MENU_DISPLAY`, appended to `AppState`): **Output Mode**, **Interlace** (moved from Render Settings, which now has 7 rows), and on OLED-only builds **Brightness** (-4..+4) and **Invert**. New `render_output.h`: the ray tracer and sweep shaders call `renderStyleHit()` at their single shading point and `renderSky()` for misses, each behind one `render_style != RS_TEXTURE` compare (default path unchanged). TFT modes: Normal, Grid (voxel face borders in block colour, 1/16 face edge as `faceWireEdge` in simulator.cpp), Block ID, 1x1x1 Shaded, Raysteps (heat map; HDDA renderer only, sweep renderers report 0), Depth, Face Axis. OLED modes (when `MINESPCLONE_SSD1306_MENU_ONLY`): Blue Noise (16x16 void-and-cluster table, 256 B flash), 8x8 / 4x4 / 2x2 Bayer, Threshold, Block ID (unique gray per block, same on all faces), Shade (untextured, per-face gray, 8x8 Bayer), Grid (white lines), Silhouette. Output mode, brightness and invert persist in EEPROM (+11..+14, marker 0x5D; EEPROM size +16). Menu ids shifted (main menu 6 rows), goldens regenerated; UI harness and capture tools include the new page.
**Validation:** source, host tests (menu database/descriptions/console, streaming, deferred verify, UI snapshots TFT+OLED regenerated, native smoke PASS), host renders of all 7 TFT modes (real renderer) and all 9 OLED modes (`sh tools/oled_gameplay_check.sh`, `sh tools/oled_screens_preview.sh`). Not validated: SSD1306 firmware compile, hardware run, on-device fps/IRAM impact of the extra branch, EEPROM persistence on hardware.
**Update 2026-12-08 09:39 WITA:** two more output modes appended to both lists (saved indices unchanged): **Voxel Bounds** (line wherever the hit voxel face differs between neighbouring pixels) and **Voxel Edges** (line only where the supporting plane changes, so coplanar faces merge), as in the lab's modes 27/28. TFT draws lines in the block colour, OLED in white, interior black. Implemented in the classic ray renderer only: the tracer records the hit face key and distance (`styleEdgeHit`), the strip loop compares each pixel with its left neighbour and the row above (768 B malloc'd only while an edge mode is active, freed when leaving it; falls back to Grid if it cannot be allocated); the nearer pixel of a differing pair carries the line, and for the row above the current pixel is marked. Other renderers show flat shaded blocks for these modes. Best with Interlace off.
**Update 2026-12-08 09:55 WITA:** OLED list gains **FS Dither** (Floyd-Steinberg: serpentine-free left-to-right, error carried to the next processed row, 520 B malloc'd only while selected, falls back to threshold for column-strip renderers) and **Distance** (depth ramp through 8x8 Bayer). Appended at indices 11 and 12. Preview tools now use the same default scene as the TFT frames; `python3 tools/output_modes_sheet.py <tft_dir> <oled_dir> <out.png>` builds the single all-modes picture.

**Update 2026-12-08 10:05 WITA (UTC+08:00):** OLED gameplay crosshair is now a 9x9 sprite (black outline, white cross, corners left untouched). Source and host check only; not compiled for SSD1306, not run on hardware.

**Update 2026-12-08 10:12 WITA (UTC+08:00):** OLED gameplay HUD uses `font_kouzuNx6`: left = `STA <ip>` / `AP <ip>` alternating every 4 s plus `SLOT used/total` (slab pool); right = fps and heap (heap inverted when low). Block name removed from the HUD. Source and host check only; not compiled for SSD1306, not run on hardware.

**Update 2026-12-08 10:14 WITA (UTC+08:00):** HUD line 2 is now `Slot used/total [id] BlockName` (selected block restored, clipped before the heap text). Source and host check only; not compiled for SSD1306, not run on hardware.

**Update 2026-12-08 10:17 WITA (UTC+08:00):** OLED-only builds never interlace: `cfg.interlaced_lcd` is forced off at config load and the Interlace row is removed from Display Settings there (OLED page is Output Mode, Brightness, Invert, Back; TFT builds unchanged). New `tools/oled_modes_sheet.py` makes a labelled picture of all 13 OLED modes. Source and host check only; not compiled for SSD1306, not run on hardware.

# V63ah — OLED screens: Wi-Fi scan, keyboard, log viewer, gameplay frame
**Timestamp:** 2026-12-08 07:24 WITA (UTC+08:00)
New `device_oled_screens.h` with 128x64 1-bit renderers that keep rows 0-15 for the yellow band (title in menus, HUD in gameplay, separator y=15): Wi-Fi scan list (4 rows of 12 px, RSSI bars, lock icon, scroll thumb), password keyboard (title = SSID, page tag on the right, password field, key rows with BACK/SPACE/SHOW/JOIN on the bottom pixel rows; same grid/columns as the TFT keyboard so `wifiManagerKeyboardAction` is untouched), connect status, live log viewer (5 rows, red alert rows inverted, scroll thumb), and a gameplay frame converter (centre 128x48 crop, 1-2-1 vertical blur, mild gamma, 4x4 Bayer dither, crosshair, HUD in the band: block, fps, heap). `renderOledMenuScreen` routes Wi-Fi pages and the live log through `renderOledSpecialScreen`; present code split into `oledMenuPresent`. Gameplay in OLED-only builds (`MINESPCLONE_SSD1306_MENU_ONLY`): the block on entering gameplay is removed; the renderer's `platformPixels` strips go through `oledGameplayPixels` (integer luma, gamma, 4x4 Bayer dither) into the 1-bit canvas rows 16-63 (48-row centre crop of the 128x112 view; interlaced lines persist between frames), HUD in the yellow band at 4 Hz (block, fps, heap; heap inverted when low), own crosshair, server-mode page, save-progress TFT calls become no-ops, panel flush once per frame. Not wired: saved-file log viewer. OLED keyboard layout (compile-time `WIFI_KB_OLED`, TFT unchanged): row 2 = shift icon + 7 letters + del, row 3 = ?123 / SPACE / BACK / JOIN, SHOW/HIDE is row 4 at the right end of the unboxed password text (up from row 0); handler navigation and actions updated to match. Preview: `sh tools/oled_screens_preview.sh`, `sh tools/ui_capture.sh --oled`.
**Validation:** source, host preview render (PNG), UI harness TFT/OLED goldens unchanged, host run of the OLED-only gameplay path (`sh tools/oled_gameplay_check.sh`, real engine frame, ESP8266 flags, no TFT). Not validated: SSD1306 firmware compile, hardware run, on-device fps (dither cost and ~1 KB I2C flush per frame unmeasured).

# V63ag — Engine Settings: Chunk Steps and Retry Steps
**Timestamp:** 2026-12-08 07:13 WITA (UTC+08:00)
Engine Settings has two new rows (before Back): **Chunk Steps** (load attempts per physics tick, 1-8, default 4) and **Retry Steps** (failed-chunk retries per tick, 0-4, default 2; 0 = off). Left/right changes the value and wraps. Saved in spare EEPROM bytes (+8, +9, marker +10 = 0x5B; `EEPROM.begin` grows from +8 to +12), so existing configs stay valid and load the defaults. `stream_steps_per_tick`/`stream_retry_per_tick` (world.h) feed `update3DChunkStreaming` from `physics.h`. The retry budget is the setting capped at (steps - 1), minimum 1, so retries leave a step for healthy chunks when steps > 1; in the low-heap soft band retries stay off. Defaults reproduce the old behaviour (4 steps, 2 retries). New menu ids `MENU_ITEM_ENGINE_CHUNK_STEPS`/`_RETRY_STEPS` (later ids shift by two).
**Validation:** source, host tests (`streaming_failure_test` new scenario: retry 0 never retries, default retries and recovers; UI harness TFT/OLED goldens updated; menu descriptor/database tests). **Not validated:** ESP8266 compile, EEPROM round trip on hardware, the OLED panel layout with five Engine rows.

# V63af — deferred save read-back
**Timestamp:** 2026-12-08 07:07 WITA (UTC+08:00)
V63ad capture: each background `[chunk] saved ... verify=ok` took 66-120 ms (append plus read-back in one frame), with frames of 300-370 ms around them. `storage.h`: the background queue (`serviceDirtySaveQueue`) now appends in one call and verifies 250 ms later in another (`verifyPendingSave`). State is 24 B (`pending_verify`: chunk coords, FNV-1a checksum of the written bytes, due time), no 256 B copy. The dirty bit stays set until the read-back matches the checksum and the live chunk still matches it; a mismatch keeps the chunk dirty (it is rewritten later), an edit in between keeps it dirty ("committed older snapshot"). Eviction, ring shift and explicit saves are unchanged and still verify synchronously; a pending verify for a chunk that was saved that way is dropped. Background save cadence is unchanged (one append per 1500 ms).
**Validation:** source, host tests (new `tests/cpp/deferred_verify_test.cpp`: append-only first call, early call does nothing, late call clears dirty, synchronous save during pending, edit between append and verify, failed read-back; `streaming_failure_test`; UI harness). **Not validated:** ESP8266 compile, hardware. **Measure:** `[chunk] saved ... (deferred)` and `[STALL]`/`[FPS]` max during a session with edits; each save should split into two shorter steps.

# V63ae — logging uses one stack buffer
**Timestamp:** 2026-12-08 07:04 WITA (UTC+08:00)
`device_ui.h` `platformLogImpl`: a log call held `message[192]` plus `ws_message[200]` (392 B of stack) at the deepest point of every call chain. It now formats once into a single 200 B buffer with the WebSocket `O|` prefix in front, and passes `buf+2` to Serial, the recorder and the console. Saves about 190 B of stack per log call; no heap or static RAM added. Lines are cut at 198 characters instead of 191.
Stack readings on V63ad hardware: `STACK_PROBE_MENU_INPUT after=560 B` (world start, peak 3076 B) and `STACK_PROBE_ADMIN_SERVICE after=640 B` (leaving gameplay, peak 3004 B). Host `-fstack-usage` (x86, rough): `loadSubChunkResultImpl` 1072 B, `saveOneDirtySubChunk` 1120 B, `scanDetailedImpl` 496 B.
**Validation:** source, host tests (UI harness, `streaming_failure_test`). **Not validated:** ESP8266 compile, hardware. **Measure:** same two `STACK_PROBE` lines; expect `after=` to rise by about 190 B.

# V63ad — gray console text, STA status keeps refreshing
**Timestamp:** 2026-12-08 06:51 WITA (UTC+08:00)
`menu_console.h`: normal console text is light gray (`0xC618`, 192/192/192) instead of white; red alert text unchanged.
`server.h`/`device_ui.h`: after the first connection attempt timed out, `pollWifiStatusAsync()` stopped polling, so the HUD stayed on "Failed/Timeout" even though the SDK keeps retrying and later connects. New `ws_ctrl.sta_failed` keeps polling after a timeout; when `WL_CONNECTED` arrives the IP is shown and the HUD redraws. A manual connect or a config change clears the flag.
**Validation:** source, host tests (`menu_console_test` updated to the gray value, UI harness unchanged). **Not validated:** ESP8266 compile, hardware (needs a router that connects late, or a timeout followed by a successful reconnect).

# V63ac — log recording no longer flushes every line
**Timestamp:** 2026-12-08 06:44 WITA (UTC+08:00)
V63aa `[STALL]` capture: streaming ticks of 4 loads took 0.6-2.5 s, evictions 120-960 ms, while the work itself (chunk generation 2-20 ms) was tiny; steady frames with no logging showed `tick=0`. Recording was ON (`File recording enabled`) and `menuLogAppend` flushed LittleFS after every line (about 10 lines per streaming tick). Now writes are buffered and flushed at most every 2 s, immediately for lines containing error/fail/crash, and on close. Trade-off: a power cut can lose up to 2 s of non-error log lines.
**Validation:** source, host UI harness unchanged. **Not validated:** ESP8266 compile, hardware. **Measure:** same walk with recording ON; compare `[STALL] stream-tick` and `[FPS]` max with the V63aa capture (and with recording OFF).

# V63ab — "Log to WebSocket" switch
**Timestamp:** 2026-12-08 06:33 WITA (UTC+08:00)
Log Settings has a new item, "Log to WebSocket" (ON/OFF, third row; the later rows move down one). OFF stops live `O|` log lines going to web clients; Serial, the console and flash recording are unaffected. Saved in `/logs/ws.cfg`, default ON (missing file = ON). New ids: `MENU_ITEM_LOG_WS` (later menu ids shift by one); description added to `menu_tft_descriptions.h`.
**Validation:** source, host tests (UI harness TFT and OLED goldens updated for the new row, `menu_tft_descriptors_test`, `menu_database_test`). **Not validated:** ESP8266 compile, hardware, a real WebSocket client with the switch off.

# V63aa — stall timers
**Timestamp:** 2026-12-08 06:31 WITA (UTC+08:00)
`world.h`: times the three operations that can freeze a frame: eviction (includes the column save), ring shift, and the whole streaming tick. Any single one at or above 100 ms logs `[STALL] <op> took N ms (a,b) heap=...` at once; each `[POOL]` report is followed by `[STALL] window max ms: evict=.. (n= avg ..) shift=.. (n=..) tick=.. (n=..)`. No behaviour change, no new heap.
**Validation:** source, host tests (`streaming_failure_test`, UI harness unchanged). **Not validated:** ESP8266 compile, hardware. **Measure:** gameplay capture; compare the `[STALL]` maxima with the `[FPS]` max frame time.

# V63z — streaming keeps swapping on low heap
**Timestamp:** 2026-12-08 04:36 WITA (UTC+08:00)
`types.h`/`world.h`: the old all-or-nothing "heap-low, streaming paused" gate is now two bands. Free heap at or above 8192 B: normal. From 6144 B up to 8192 B (soft band): swap mode, one load per tick, nearest unloaded chunk first and farthest loaded chunk evicted, so you can keep moving. In swap mode the failed-chunk retry lane is skipped so it cannot take the only step. Below 6144 B (`STREAM_HARD_FREE_HEAP_BYTES`): full pause as before. ESP8266 pool sizing now keeps 1536 B above the 8192 B floor (about 4 fewer slots), so runtime allocations stop dipping below it.
**Expected effect:** no permanent pause in gameplay; slightly smaller pool (about 54 slots instead of 58).
**Validation:** source, host tests (`streaming_failure_test`: new soft-band scenario, old hard-pause scenario still passes). **Not validated:** ESP8266 compile, hardware run. **Measure:** gameplay capture; look for "[pool] heap-low" lines and chunk pop-in.

# V63y — one web handler instead of eleven
**Timestamp:** 2026-12-08 04:24 WITA (UTC+08:00)
New `route_table.h`: plain routes (`/`, `/bench`, `/admin`, `/admin/status`, `/admin/command`, `/files`, `/files/api/{list,stat,read,download}`) are entries in a fixed 12-slot table (12 B each, path text kept in flash through `MSC_ROUTE`), served by ONE `MscRouter : AsyncWebHandler` (`server.h`). Before, each `http_server.on()` allocated a handler object, a URI `String` and a `std::function` (about 140 B of heap each; the V63v log shows 136 B for `/`, 136 B for `/bench`, 1248 B for the other eight). Matching is on the exact path and method; one trailing `/` is ignored. Behaviour change: the old handlers also matched sub-paths (`/files/anything` returned the page); now only the exact path does, anything else is 404. Registration order no longer matters.
**Expected effect:** about 1.3 KB more free heap at boot (about 1.5 KB heap, minus about 170 B static). **Measure:** compare "after admin routes" and "Ready! ... Free Heap" in the next boot log.
Tests: `tests/cpp/route_table_test.cpp`; `tests/ui/web_routes_test.cpp` (the real `initWifiAndWebSocket()` against the mock: 10 routes, one router handler, methods, 404s); `tests/files/handlers_test.cpp` updated. **Validation:** host only. **Not validated:** ESP8266 compile against your ESPAsyncWebServer (the ELF shows `canHandle() const` and `isRequestHandlerTrivial() const`, which the router overrides), hardware.

# V63x — console history: one byte per cell
**Timestamp:** 2026-12-08 04:09 WITA (UTC+08:00)
`menu_console.h`: the rolling console kept a character plane and a colour plane (2 x 768 B). It now keeps one 768 B plane; bit 7 of a cell marks the alert colour (red), bit 7 clear is normal white. The block allocated at the first `platformLog` drops from 1544 B to 776 B, so about 768 B more heap is free from boot. Red-dominant SGR colours (31, bold 31, true colour and 256-colour reds) set the alert bit; every other colour is drawn white. The only visible change in the firmware: warnings that used yellow (`warn`, `retry`, `fallback`, `cancel`, `not implemented`, `did not complete`) are now white; errors stay red (same shade). `tests/cpp/menu_console_test.cpp` was rewritten for the two-colour behaviour and now passes (it failed before on an old colour assertion).
**Validation:** host tests (`menu_console_test`, UI harness TFT and OLED snapshots unchanged, screenshot checked). **Not validated:** ESP8266 compile and the heap figure on hardware.

# V63w — OLED menu reuses the shared table, with marquee
**Timestamp:** 2026-12-08 03:59 WITA (UTC+08:00)
The OLED menu now takes its description from the same flash table as the TFT menu (`menu_tft_descriptions.h`, by item ID). `menuPlainDescription()` strips the colour codes and collapses spaces; `oledMenuSplitDescription()` splits the text at the space nearest half the width into two 6-px rows; `OledMarqueeState` (`device_oled_menu.h`) scrolls them together: hold 1.2 s, 1 px per 30 ms, hold 1.5 s, restart. A row that fits stays still; a longer row stops with its end visible. The main menu keeps its HUD. Removed: the four legacy OLED description strings per item (45 `menuSetItem` call sites now take label and value only) and `DeviceMenuItem::description[4]` (16 B less per item, all builds). Removed the old reveal-from-right scroll variables.
Tests: `tests/ui/run.sh` now also builds the OLED preview and compares `golden/menu_snapshot_oled.txt`; new `tests/cpp/oled_marquee_state_test.cpp` (passes); `tools/ui_capture.sh --oled` captures start and end marquee frames. TFT snapshot unchanged.
**Validation:** host compile and run (ESP8266 include chain, OLED preview build). **Not validated:** the real SSD1306 build (`MINESPCLONE_SSD1306_MENU=1`; the mock has no `Panel_SSD1306`), ESP8266 compile, hardware. Stack use of `renderOledMenuScreen` is about 200 B higher (row buffers), only in OLED builds.

# V63v — remaining string literals to flash
**Timestamp:** 2026-12-08 03:46 WITA (UTC+08:00)
New `platform_flash.h` (macros `platformSnprintf`, `platformFlash`, `platformWsFlash`, `platformFlashP`, `platformFlashCopy`; plain C on non-ESP8266 targets). Applied to: 88 `snprintf` formats, heap-trace labels (`platformHeapTrace` now copies the label from flash), WebSocket `text`/`textAll` replies, HTTP `send(...,"text/plain",...)` replies (now `send_P`), and the `stageName`, `storageOperationName` and `storageContextName` tables in `device_diagnostics.h` (141 names; each wrapper returns a small static RAM buffer filled from flash, one buffer per table). Not changed: menu labels and values, `strcmp` command words, library strings.
**Estimated saving:** about 2.4 KB of `.rodata` (host measurement of the harness build: string sections 5350 B to 2940 B; real ELF will differ a little). **Validation:** host harness (ESP8266 include chain, golden snapshot unchanged), host tests as before (same four known failures), `/files` handler test passes. **Not validated:** ESP8266 compile and hardware run. If `textAll(F(..))` does not compile in your ESPAsyncWebServer copy, change `platformWsFlash` in `platform_flash.h` to `String(F(s))`.

# V63u — menu text fix
**Timestamp:** 2026-12-08 03:33 WITA (UTC+08:00)
`menu_tft_descriptions.h`: the main-menu "Log Settings" description was missing a space ("console.Manage"). The golden snapshot `tests/ui/golden/menu_snapshot.txt` was updated; that line is the only difference. Validation: host harness only; no firmware compile.

# Tools — menu screenshot capture (no firmware change)
**Timestamp:** 2026-12-08 03:31 WITA (UTC+08:00)
Adds `tools/ui_capture.cpp`, `tools/ui_capture.sh` and `tools/ppm2png.py`. `sh tools/ui_capture.sh [outdir] [scale]` runs the real menu renderer against the host mocks and writes one PPM and PNG per menu state and cursor position (41 frames), plus `contact_sheet.png`. It shows what the code draws into the 128x128 framebuffer; it does not model panel colour order, byte swap or offsets.

# Tests — host UI harness for the TFT menu (no firmware change)
**Timestamp:** 2026-12-08 03:24 WITA (UTC+08:00)
Adds `tests/ui/`: mock Arduino, LittleFS, WiFi, web server and LovyanGFX headers, and `ui_harness.cpp`, which compiles the real ESP8266 firmware headers in the `minespclone.ino` include order (`device_platform.h` through `device_scheduler_diagnostics.h`) on the host. It snapshots every menu page (labels, values, description IDs), the result of Select and Left/Right on every item, cursor wrap, and a render smoke test, and compares them with `tests/ui/golden/menu_snapshot.txt`. Run `sh tests/ui/run.sh` (`--update` rewrites the golden file). It also asserts that a TFT-only build carries no legacy OLED description text. This is a host compile with mocks, not an ESP8266 compile. Checked by mutation: changing a label and changing a Select target both fail the comparison.

# V63t — Legacy OLED menu text kept out of RAM on TFT builds
**Timestamp:** 2026-12-08 03:12 WITA (UTC+08:00; patch built in this session)
`menuBuildItems` (inlined into `renderMenuScreenTft`) copied the four legacy OLED description lines of every menu item into the item list, but only `renderOledMenuScreen()` reads them, and that is unreachable unless `MINESPCLONE_SSD1306_MENU` or `MINESPCLONE_OLED_MENU_PREVIEW` is set. Their 143 unique literals (2776 B) were still in DRAM in the V63r ELF. When neither flag is set, `menuSetItem(...)` is now a macro that drops those four arguments, so the literals are not compiled in. The TFT menu already reads its descriptions from `menu_tft_descriptions.h` in flash; labels and values are unchanged. OLED and preview builds keep the original function. This ZIP also contains V63s. Not yet compiled for ESP8266; no host test includes `device_ui.h`, so the macro was checked by running the preprocessor over all 46 call sites.

# V63s — Log format strings moved to flash (ESP8266 RAM)
**Timestamp:** 2026-12-08 03:04 WITA (UTC+08:00; patch built in this session)
The V63r ELF showed `.rodata` at 26768 B in the 81920 B of DRAM, of which 19918 B is the sketch's string literals; free heap at boot had shrunk from about 22 KB to 12.5 KB over many builds. `platformLog()` now stores its format with `PSTR()` and reads it with `vsnprintf_P` (new `platformLogImpl_P`, ESP8266 only), and every `Serial.printf` goes through the new `platformSerialPrintf()` (`Serial.printf_P` on ESP8266); `Serial.println("...")` uses `F()`. 142 unique literals, 8158 B, leave RAM (estimate from the source; the new ELF will give the real figure). ESP32 and the desktop and browser builds are unchanged. One call used `ok ? "a" : "b"` as its format and is now an `if/else`. Pass a string literal as the first argument of `platformLog`. Not yet compiled for ESP8266.

# V63r — /files and /admin route-order fix, ESP8266 heap gate
**Timestamp:** 2026-12-08 02:39 WITA (UTC+08:00; fix built in this session)
Fixes `/files` showing "Unexpected token '<'" on hardware. ESPAsyncWebServer matches a handler for `/files` against `/files/...` too, and the first registered handler wins, so the page route answered every `/files/api/*` request with HTML. The page route is now registered last. `/admin` had the same ordering and shadowed `/admin/status`, which is why the admin page rejects HTML as an "Invalid status response". The host mock now dispatches with the library's prefix rule, so the test reproduces the bug (15 failures) and passes with the fix. Hardware check after the first flash showed the next blocker: `503 Low heap; retry`. The gate in `device_files.h` required 9000 B free, but the ESP8266 menu idles at about 9.3-10 KB and a request dips lower. The ESP8266 floor is now 5000 B and the 503 message reports the free heap. Not yet re-flashed.

# Docs — status board, code map, roadmap (no firmware change)
**Timestamp:** 2026-12-08 01:56 WITA (UTC+08:00)
Adds `docs/DEVELOPMENT.md` (live status board with validation levels, shown at `web/status.html` through the new `web/doc.html` Markdown viewer), `docs/MAP.md` with `tools/gen_code_map.py`, `docs/ROADMAP.md` and `AGENTS.md`; updates the README (project status, /files, diagnostics switch, document links). Changelog entries now carry WITA timestamps. The merged V63o/p/q tree was re-tested on the host and as a WASM build; firmware compile and hardware runs remain pending.

# V63q — Read-only filesystem browser (/files, Stage 1)
**Timestamp:** 2026-12-07 23:34 WITA (UTC+08:00; patch ZIP build time)
Adds an admin-authenticated `/files` page for browsing LittleFS, viewing file properties and hex, inspecting R55 records and `meta.bin`, downloading files, and exporting ZIP or simulator map-JSON. Read-only while a world runs; exports are complete or fail explicitly. Independent of V63p. Host and mock tests pass; ESP8266/ESP32 compilation and hardware validation pending.
Details: [V63q_File_Browser_Stage1.md](version_history/V63q_File_Browser_Stage1.md)

# V63p — Streaming scale and diagnostics
**Timestamp:** 2026-12-07 22:29 WITA (UTC+08:00; patch ZIP build time)
Replaces the failure table with per-column failure bytes, excludes failed chunks from nearest-first loading, adds a rate-limited retry lane with exponential backoff, and preserves corrupt records until an intentional save. Adds `MINESPCLONE_STREAM_STATS` diagnostics with heap and stack probes. Native stress tests pass; ESP compilation and hardware validation pending.
Details: [V63p_Streaming_Scale_And_Diagnostics.md](version_history/V63p_Streaming_Scale_And_Diagnostics.md)

# V63o — Streaming failure handling
**Timestamp:** 2026-12-07 21:10 WITA (UTC+08:00; patch ZIP build time)
Adds explicit load results, distinguishes storage errors from decode errors, limits eviction fallback to pool exhaustion, and adds retry/backoff bookkeeping. Superseded in scale by V63p. Native tests pass; hardware validation pending.
Details: [V63o_Streaming_Failure_Handling.md](version_history/V63o_Streaming_Failure_Handling.md)

# V63n — OLED description marquee and Wi-Fi HUD rotation
**Timestamp:** 2026-12-07 12:24 WITA (UTC+08:00; from its release note)
Adds nonblocking horizontal scrolling for the two OLED description rows and alternates the main-menu STA/AP status HUD every four seconds. The existing 128x64 layout, TFT word wrapping, and feature guard defaults are preserved.
Details: [V63n_OLED_Marquee_STA_AP_HUD.md](version_history/V63n_OLED_Marquee_STA_AP_HUD.md)

# V63n — TFT description word wrapping
**Timestamp:** 2026-12-07 11:28 WITA (UTC+08:00; ZIP timestamp)
Fixes description wrapping to keep words intact where possible, while preserving ANSI formatting, explicit newlines, and long-word fallback. OLED and console/HUD layout remain unchanged.
Details: [V63n_TFT_WORD_WRAPPING.md](version_history/V63n_TFT_WORD_WRAPPING.md)

# V63m — TFT variable-length menu descriptions
**Timestamp:** 2026-12-07 03:05 WITA (UTC+08:00; ZIP timestamp)
Moves TFT menu descriptions to flash-resident, ID-keyed strings with ANSI parsing, explicit newlines, wrapping, and an optional description panel. Leaves the OLED four-slot path unchanged.
Details: [V63m_TFT_VARIABLE_MENU_DESCRIPTIONS.md](version_history/V63m_TFT_VARIABLE_MENU_DESCRIPTIONS.md)

# V63k — Remote controller console UI
**Timestamp:** 2026-12-06 00:22 WITA (UTC+08:00; ZIP timestamp)
Makes the ESP remote-control console toggle more visible and adds a draggable/keyboard-accessible width splitter.
Details: [V63k_CHANGELOG.md](version_history/V63k_CHANGELOG.md) · [V63k_Remote_Console_Resizer.md](version_history/V63k_Remote_Console_Resizer.md)

# V63j — Two-thumb browser touch layout
**Timestamp:** 2026-12-05 21:50 WITA (UTC+08:00; ZIP timestamp)
Moves the movement joystick to the left and all five action buttons (Copy, Mine, Place, Jump, Sneak) to the right, keeping the block palette below.
Details: [V63j_Two_Thumb_Touch_Layout.md](version_history/V63j_Two_Thumb_Touch_Layout.md)

# Firmware release summaries (V62d–V63i)

Concise firmware-focused summaries. Detailed per-release notes and validation records are kept in [`version_history/`](version_history/), not beside the firmware source.

## V63i — Level free-fly movement
**Timestamp:** 2026-12-05 21:19 WITA (UTC+08:00; ZIP timestamp)
Decouples horizontal free-fly movement from camera pitch; Space and Shift remain the explicit vertical controls. Adds regression coverage for level flight while looking down.
Details: [V63i_CHANGELOG.md](version_history/V63i_CHANGELOG.md) · [V63I_LEVEL_FREE_FLY.md](version_history/V63I_LEVEL_FREE_FLY.md)

## V63h — Vertical free-fly, WebSocket console, and touch layout
**Timestamp:** unknown (no ZIP for this release in the history archive)
Allows elevated free-fly and teleporting up to Y=30,000; adds the simulator remote WebSocket console and reorganizes touch controls.
Details: [V63h_WASM_Console_And_Altitude.md](version_history/V63h_WASM_Console_And_Altitude.md)

## V63g — Free-fly, noclip, and player commands
**Timestamp:** 2026-12-05 13:05 WITA (UTC+08:00; ZIP timestamp)
Adds runtime free-fly/noclip modes, double-Space flight toggle, player teleport/mode commands, and slash-command entry over serial and browser WebSocket.
Details: [V63g_CHANGELOG.md](version_history/V63g_CHANGELOG.md) · [V63g_Free_Fly_And_Player_Commands.md](version_history/V63g_Free_Fly_And_Player_Commands.md)

## V63f — Residency protection and FPS window correction
**Timestamp:** 2026-12-05 12:53 WITA (UTC+08:00; ZIP timestamp)
Protects collision-relevant and recently physics-loaded subchunks from emergency eviction; corrects FPS measurement to use the actual reporting-window duration.
Details: [V63f_CHANGELOG.md](version_history/V63f_CHANGELOG.md) · [V63f_Residency_Protection_FPS.md](version_history/V63f_Residency_Protection_FPS.md)

## V63e — Debug chunk command interface
**Timestamp:** 2026-12-05 12:12 WITA (UTC+08:00; ZIP timestamp)
Adds runtime chunk-stream freeze/resume/status commands with bounded line parsing and residency/pool diagnostics.
Details: [V63e_CHANGELOG.md](version_history/V63e_CHANGELOG.md) · [V63e_Debug_Chunk_Commands.md](version_history/V63e_Debug_Chunk_Commands.md)

## V63d — Spawn safety preload and residency-aware collision
**Timestamp:** 2026-12-05 12:04 WITA (UTC+08:00; ZIP timestamp)
Preloads the spawn area before gameplay, blocks startup on incomplete preload, and permits collision reads only from RESIDENT_DATA subchunks.
Details: [V63d_CHANGELOG.md](version_history/V63d_CHANGELOG.md) · [V63d_Spawn_Safety_And_Residency_Collision.md](version_history/V63d_Spawn_Safety_And_Residency_Collision.md)

## V63c.1 — Pool residency diagnostics and FPS telemetry
**Timestamp:** 2026-12-05 11:42 WITA (UTC+08:00; ZIP timestamp)
Adds periodic FPS/pool reports, recent-eviction reload detection, request-source and eviction-reason annotations, and quiet render checkpoints.
Details: [V63c.1_CHANGELOG.md](version_history/V63c.1_CHANGELOG.md) · [V63c.1_Pool_Residency_And_FPS.md](version_history/V63c.1_Pool_Residency_And_FPS.md)

## V63c — Dirty tracking and verified persistence
**Timestamp:** unknown (no ZIP for this release in the history archive)
Adds incremental dirty-subchunk commits with read-back verification, clears dirty state only after verified persistence, and retains dirty data on failure or live-data changes.
Details: [V63c_CHANGELOG.md](version_history/V63c_CHANGELOG.md) · [V63c_Dirty_Tracking_And_Persistence.md](version_history/V63c_Dirty_Tracking_And_Persistence.md)

## V63b — Cooperative loading and diagnostic logs
**Timestamp:** 2026-12-05 11:25 WITA (UTC+08:00; ZIP timestamp)
Adds incremental/cooperative chunk work and storage/pool lifecycle telemetry for tracing slot and loading behavior.
Details: [V63b_CHANGELOG.md](version_history/V63b_CHANGELOG.md) · [V63b_Cooperative_Loading_And_Logs.md](version_history/V63b_Cooperative_Loading_And_Logs.md)

## V63a — Packed subchunk residency state machine
**Timestamp:** 2026-12-05 10:55 WITA (UTC+08:00; ZIP timestamp)
Introduces explicit packed residency states for subchunks as the foundation for sparse chunk residency.
Details: [V63a_CHANGELOG.md](version_history/V63a_CHANGELOG.md) · [V63a_Residency_State_Machine.md](version_history/V63a_Residency_State_Machine.md)

## V62x — TFT Wi-Fi manager
**Timestamp:** 2026-12-05 10:45 WITA (UTC+08:00; ZIP timestamp)
Adds a TFT Wi-Fi manager for configuring and managing wireless connectivity from the device UI.
Details: [V62x_CHANGELOG.md](version_history/V62x_CHANGELOG.md) · [V62x_WiFi_Manager.md](version_history/V62x_WiFi_Manager.md)

## V62w — Log settings and persistent session logs
**Timestamp:** 2026-12-05 09:53 WITA (UTC+08:00; ZIP timestamp)
Adds configurable logging behavior and persistent session-log support.
Details: [V62w_CHANGELOG.md](version_history/V62w_CHANGELOG.md) · [V62w_Log_Settings.md](version_history/V62w_Log_Settings.md)

## V62v — Startup heap trace
**Timestamp:** unknown (no ZIP for this release in the history archive)
Adds startup heap tracing to capture memory availability during initialization.
Details: [V62v_CHANGELOG.md](version_history/V62v_CHANGELOG.md) · [V62v_Startup_Heap_Trace.md](version_history/V62v_Startup_Heap_Trace.md)

## V62u — One-byte web-safe menu console colors
**Timestamp:** 2026-12-05 08:31 WITA (UTC+08:00; ZIP timestamp)
Changes menu-console color storage to one-byte web-safe color values to reduce memory use.
Details: [V62u_CHANGELOG.md](version_history/V62u_CHANGELOG.md) · [V62u_MenuConsole_WebSafe_Colors.md](version_history/V62u_MenuConsole_WebSafe_Colors.md)

## V62t — Menu console heap storage
**Timestamp:** 2026-12-05 08:28 WITA (UTC+08:00; ZIP timestamp)
Moves menu-console history storage to heap allocation rather than permanent static storage.
Details: [V62t_CHANGELOG.md](version_history/V62t_CHANGELOG.md) · [V62t_MenuConsole_Heap.md](version_history/V62t_MenuConsole_Heap.md)

## V62s — Heap-allocated optional OLED framebuffer
**Timestamp:** 2026-12-05 08:25 WITA (UTC+08:00; ZIP timestamp)
Allocates the optional OLED menu framebuffer from the heap, reducing permanent static RAM use.
Details: [V62s_CHANGELOG.md](version_history/V62s_CHANGELOG.md) · [V62s_OLED_Heap_Framebuffer.md](version_history/V62s_OLED_Heap_Framebuffer.md)

## V62r — Compaction map progress and heap floor
**Timestamp:** 2026-12-05 08:06 WITA (UTC+08:00; ZIP timestamp)
Restores compaction map fill/progress behavior while retaining the 8 KiB ESP8266 heap-floor policy.
Details: [V62r_CHANGELOG.md](version_history/V62r_CHANGELOG.md) · [V62r_Compaction_Map_Progress.md](version_history/V62r_Compaction_Map_Progress.md)

## V62q — Save-world progress UI
**Timestamp:** 2026-12-05 07:55 WITA (UTC+08:00; ZIP timestamp)
Restores visible save-world progress reporting in the device UI.
Details: [V62q_CHANGELOG.md](version_history/V62q_CHANGELOG.md) · [V62q_Save_Progress_UI.md](version_history/V62q_Save_Progress_UI.md)

## V62p — Experimental 4 KiB ESP8266 heap floor
**Timestamp:** 2026-12-05 07:52 WITA (UTC+08:00; ZIP timestamp)
Introduces an experimental lower pool heap-floor threshold for comparison with the 8 KiB policy.
Details: [V62p_CHANGELOG.md](version_history/V62p_CHANGELOG.md) · [V62p_Pool_Heap_Floor.md](version_history/V62p_Pool_Heap_Floor.md)

## V62o — 8 KiB ESP8266 pool heap floor
**Timestamp:** 2026-12-05 07:45 WITA (UTC+08:00; ZIP timestamp)
Adds an 8 KiB free-heap floor to constrain pool allocation and protect runtime memory headroom.
Details: [V62o_CHANGELOG.md](version_history/V62o_CHANGELOG.md) · [V62o_Pool_Heap_Floor.md](version_history/V62o_Pool_Heap_Floor.md)

## V62n — Heap-scoped quit-only compaction
**Timestamp:** 2026-12-05 07:00 WITA (UTC+08:00; ZIP timestamp)
Moves the dedicated compaction workspace to guarded heap allocation and limits world snapshot compaction to the quit-save path.
Details: [V62n_CHANGELOG.md](version_history/V62n_CHANGELOG.md) · [V62n_Storage_Compaction.md](version_history/V62n_Storage_Compaction.md)

## V62m — Compaction stack budget and probe nesting fix
**Timestamp:** 2026-12-05 06:20 WITA (UTC+08:00; ZIP timestamp)
Fixes nested stack-probe measurement and moves large compaction/snapshot working buffers off the constrained continuation stack into guarded static workspaces.
Details: [V62m_CHANGELOG.md](version_history/V62m_CHANGELOG.md) · [V62m_Stack_Budget.md](version_history/V62m_Stack_Budget.md)

## V62l — Save and compaction stack isolation
**Timestamp:** 2026-12-04 22:43 WITA (UTC+08:00; ZIP timestamp)
Adds nested continuation-stack probes and RTC phase breadcrumbs throughout world save, dirty-region collection, and compaction operations.
Details: [V62l_CHANGELOG.md](version_history/V62l_CHANGELOG.md) · [V62l_Stack_Probe.md](version_history/V62l_Stack_Probe.md)

## V62k — Isolated continuation-stack probes
**Timestamp:** 2026-12-04 21:38 WITA (UTC+08:00; ZIP timestamp)
Replaces lifetime-only sampling with isolated per-call stack probes across admin, menu, rendering, and scheduler paths.
Details: [V62k_CHANGELOG.md](version_history/V62k_CHANGELOG.md) · [V62k_Stack_Probe.md](version_history/V62k_Stack_Probe.md)

## V62j — Continuation-stack watermark
**Timestamp:** 2026-12-04 19:42 WITA (UTC+08:00; ZIP timestamp)
Adds persistent continuation-stack high-water snapshots at menu/game render and scheduler boundaries.
Details: [V62j_CHANGELOG.md](version_history/V62j_CHANGELOG.md) · [V62j_Continuation_Stack_Watermark.md](version_history/V62j_Continuation_Stack_Watermark.md)

## V62i — Cooperative render boundaries
**Timestamp:** 2026-12-04 18:24 WITA (UTC+08:00; ZIP timestamp)
Routes scheduler yields through the platform adapter, closes TFT transactions before yielding, and adds bounded checkpoints to traversal-heavy renderers.
Details: [V62i_CHANGELOG.md](version_history/V62i_CHANGELOG.md) · [V62i_Cooperative_Render_Boundaries.md](version_history/V62i_Cooperative_Render_Boundaries.md)

## V62h — Menu render yield diagnostics
**Timestamp:** 2026-12-04 17:59 WITA (UTC+08:00; ZIP timestamp)
Adds menu-render RTC phase breadcrumbs and completion timing/heap diagnostics; routes the final TFT font transaction boundary through the platform-yield adapter.
Details: [V62h_CHANGELOG.md](version_history/V62h_CHANGELOG.md) · [V62h_Menu_Render_Yield_Diagnostics.md](version_history/V62h_Menu_Render_Yield_Diagnostics.md)

## V62g — SYS-safe platform yield
**Timestamp:** 2026-12-04 16:40 WITA (UTC+08:00; ZIP timestamp)
Uses ESP8266 `esp_yield()` in the shared platform-yield adapter while retaining ordinary `yield()` on other targets.
Details: [V62g_Safe_Platform_Yield.md](version_history/V62g_Safe_Platform_Yield.md)

## V62f — Skip compaction progress map scan
**Timestamp:** 2026-12-04 16:29 WITA (UTC+08:00; ZIP timestamp)
Disables progress-callback map-status scans by default and tags optional scans with a distinct storage diagnostic context to isolate compaction failures.
Details: [V62f_CHANGELOG.md](version_history/V62f_CHANGELOG.md)

## V62e — Quiet compaction LCD experiment
**Timestamp:** 2026-12-04 16:10 WITA (UTC+08:00; ZIP timestamp)
Adds switches to suppress TFT drawing during compaction and optionally skip progress-only map reads, isolating LCD/SPI activity from storage reads.
Details: [V62e_CHANGELOG.md](version_history/V62e_CHANGELOG.md)

## V62d — LittleFS operation diagnostics
**Timestamp:** 2026-12-04 12:14 WITA (UTC+08:00; ZIP timestamp)
Records the last in-flight/completed LittleFS operation in RTC memory, tags storage contexts, and reports the previous boot’s final operation at startup.
Details: [V62d_CHANGELOG.md](version_history/V62d_CHANGELOG.md)

<!-- FIRMWARE_RELEASE_SUMMARIES_END -->

<!-- PLATFORM_TRACK_SUMMARIES_START -->
## Native desktop migration (D0–D5) — independent development track
See [version_history/DESKTOP_MIGRATION.md](version_history/DESKTOP_MIGRATION.md)

This track is independent of firmware `V` release numbering.

- **D0 — Native engine adapter — verified (2026-12-06 07:45 WITA, ZIP timestamp; persistence follow-up 10:13):** native Windows/UCRT64 C++17 build without Arduino or SDL2; world initialization and spawn preload; framebuffer hash recorded; persistence save/reload voxel round-trip verified.
- **D1 — SDL2 presentation frontend — mostly verified (2026-12-06 10:28 WITA, ZIP timestamp):** presents the shared RGB565 framebuffer with nearest-neighbor scaling and preserved aspect ratio; window resizing and console output were user-tested.
- **D2 — Desktop input — partial:** WASD movement and mouse look reported working; mining and placement still need validation. Escape-to-shared-menu/resume behavior is not implemented.
- **D3 — Desktop runtime — partial:** initialization, update/render loop, and resource cleanup exist; full gameplay/menu lifecycle and scheduling validation remain outstanding.
- **D4 — World persistence — planned/integration outstanding:** D0 proves the native adapter save/load round-trip, but desktop runtime integration for new world, continue, and save-on-quit is not verified.
- **D5 — Desktop UI — planned:** adapt browser/remote-control UI concepts while reusing shared UI logic.

Milestone status follows the evidence recorded in the migration note; code presence alone does not mean a milestone is verified.

## Browser WebAssembly development (W0–W1) — independent development track

- **W0 (2026-12-05 13:31 WITA, ZIP timestamp) — Build recovery:** restore a freestanding browser adapter for the current shared engine, including timing, logging, command parsing, math, diagnostics, and region-file APIs. Add browser host truncation and `r+` handling for torn-tail repair. Preserve all 52 existing WASM exports. Build, storage, scene, native diagnostic, plane trace, and broad engine regression tests pass, with known pre-existing/harness-specific caveats documented. See [WASM_W0_BUILD_RECOVERY.md](WASM_W0_BUILD_RECOVERY.md).
- **W1 (2026-12-05 13:44 WITA, ZIP timestamp) — Gameplay controls:** synchronize browser free-fly input with firmware gameplay while retaining shared `engineStepPhysics()`. Add firmware-matching double-Space toggle (350 ms), Shift sprint/descent behavior, independent free-fly/noclip flags, scene-reset handling, and `labPlayerMode()` / `labSetPlayerMode()` exports. WASM build and automated free-fly controls tests pass; manual browser interaction remains outstanding. See [WASM_W1_GAMEPLAY_CONTROLS.md](WASM_W1_GAMEPLAY_CONTROLS.md).

**W2–W5:** no milestone specifications are recorded in this archive yet. Do not infer or assign milestone scope until the original plans are recovered and documented. Browser console and remote-console work is recorded under the relevant V63 and browser UI entries, not labeled as W2 here.

<!-- PLATFORM_TRACK_SUMMARIES_END -->


## Browser simulator UI (2026-12-05) — Consolidated HTML changelog
See [web/CHANGELOG.md](../web/CHANGELOG.md)
- Record the accumulated simulator HTML/UI history separately from firmware and engine changes, including the console workspace, viewport/inspector behavior, responsive layout, UI scaling, touch controls, and saved scene preferences.

## V63i (2026-12-05 21:19 WITA, ZIP timestamp; reorganized docs 21:33) — Level free-fly movement
See [V63I_LEVEL_FREE_FLY.md](version_history/V63I_LEVEL_FREE_FLY.md)
- Decouple horizontal flight from camera pitch: forward/back and strafing remain level regardless of look angle.
- Keep Space and Shift as the explicit ascend/descend controls.
- Add regression coverage for looking down while flying forward without altitude drift.

## V61s (2026-12-04 01:36 WITA, ZIP timestamp) — OLED title band and footer placement
See [V61S_OLED_TITLE_BAND_FOOTER.md](version_history/V61S_OLED_TITLE_BAND_FOOTER.md)
- Reserve rows 0–15 for the yellow title band and draw its only separator at y=15.
- Keep the two-row menu selection below the title band.
- On the main menu, pin the two-line HUD to the bottom edge without a separator.
- Inside submenus, show the two-line selected-item description and hide the HUD.
- Update framebuffer and transport regression tests for the exact pixel positions.
- OLED menu, OLED transport, and menu console native tests pass. ESP target build and physical OLED validation remain pending.

## V61r (2026-12-04 01:12 WITA, ZIP timestamp) — Contextual OLED footer
See [V61R_CONTEXTUAL_OLED_FOOTER.md](version_history/V61R_CONTEXTUAL_OLED_FOOTER.md)

## V61q (2026-12-04 01:08 WITA, ZIP timestamp) — Shared LCD/OLED menu model
See [V61Q_SHARED_LCD_OLED_MENU.md](version_history/V61Q_SHARED_LCD_OLED_MENU.md)
- Share page titles, menu labels, values, and description text between LCD and OLED through the common menu model.
- Keep two OLED menu rows and show the identical two-line STA/AP HUD used by the LCD, with the selected item's description in the two rows above it.
- Enable the TFT-based OLED preview and update the 128x64 layout regression tests.

## V61p.7 (2026-12-04 00:16 WITA, ZIP timestamp) — Show Log HUD and held-key scrolling
See [V61P7_SHOW_LOG_HUD_KEY_REPEAT.md](version_history/V61P7_SHOW_LOG_HUD_KEY_REPEAT.md)
- Keep the two-line pinned STA/AP HUD visible at the absolute bottom of the TFT while Show Log is open; the scrollable history viewport now ends above the HUD instead of occupying its pixels.
- Show Log now uses the available area between the title and bottom HUD, retaining the full-screen history experience while preserving the status display.
- Up/down navigation keys move once immediately, then begin repeating after a 1-second hold at 120 ms intervals. Releasing the key stops repetition; simultaneous opposing directions cancel it. Serial keyboard navigation remains one-shot.
- All eight native C++ test programs and the WebAssembly build pass. ESP8266 target compilation and physical TFT validation remain pending.

## V61p.6 (2026-12-04 00:07 WITA, ZIP timestamp) — Cursor-sized description panel and adaptive live console
See [V61P6_ADAPTIVE_TFT_MENU.md](version_history/V61P6_ADAPTIVE_TFT_MENU.md)
- Description text now supports ANSI SGR foreground colors (16-color, 256-color, and true color); ANSI control bytes do not affect cursor position.
- The optional description panel is hidden when no visible text is drawn. Its height follows the final text-rendering cursor position, including line breaks and wrapping, rather than reserving four fixed rows.
- The rolling diagnostic console uses the remaining space above the HUD and shows as many retained lines as fit, with the newest line at the bottom.
- Move the pinned STA/AP status rows to the absolute bottom of the 128×128 TFT. Preserve the full-screen Show Log view and the SSD1306 128×64 layout.
- All eight native C++ test programs and the WebAssembly build pass. ESP8266 target compilation and physical display validation remain pending.

## V61p.5 follow-up (2026-12-03 23:55 WITA, ZIP timestamp) — Stateless save-progress map rendering
See [V61P5_SAVE_MAP_STATELESS.md](version_history/V61P5_SAVE_MAP_STATELESS.md)
- Remove the 3,456-byte packed `save_progress_map` and the 3,456-byte `save_ui_previous_map`; the save UI no longer keeps current/previous map framebuffers in static RAM.
- Derive each chunk-column rectangle from its world position and `SaveMapLayout`, then draw its current status directly to the TFT. Region-file record status remains the source of truth; the LCD retains the already-rendered pixels between updates.
- Preserve the 96×96 adaptive map, status colors, progressive discovery, RAM-dirty red priority, per-region yellow/green compaction transitions, title and progress bar. Full map refreshes clear and repaint from region-file state plus live dirty columns.
- Native C++ tests and the WASM build pass. Source inspection confirms both 3,456-byte static map arrays are gone; ESP8266 target compilation and physical LCD validation remain pending.

## V61p.5 follow-up (2026-12-03 23:31 WITA, ZIP timestamp) — Scrollable console history
See [V61P5_CONSOLE_HISTORY.md](version_history/V61P5_CONSOLE_HISTORY.md)
- Expand the rolling console's retained history to eight rows while preserving the two-row live footer view and pinned STA/AP status.
- Reuse the four-row description panel as a history viewer when the selected menu entry has no description; Back entries use this mode. The newest four lines are shown with the newest at the bottom.
- Browse older/newer history with horizontal input (left/A = older, right/D = newer), without moving the menu selection.
- Keep 24-column word-aware wrapping, ANSI colors, and automatic scroll-up. Native console tests pass for ring rollover, live view, history pages, offsets, and ANSI/wrapping behavior. ESP8266 compilation and hardware validation remain pending.

## V61p.5 follow-up (2026-12-03 23:14 WITA, ZIP timestamp) — Menu context hints and Wi-Fi lifecycle logs
See [V61P5_MENU_HOVER_WIFI.md](version_history/V61P5_MENU_HOVER_WIFI.md)
- Highlighting notable menu entries now emits one contextual console hint: save-slot flash/metadata state, new-world replacement warning, slab-pool memory estimate/free heap, region-cache capacity, or Wi-Fi mode/status.
- Hints are keyed to menu state and cursor changes, so they do not repeat every render frame.
- Wi-Fi configuration now logs connection attempts, successful connection with STA IP, disconnect/reconnect transitions, timeout failures, and AP fallback activation. The missing menu dirty/sync update on disconnect is fixed.
- The two-row console now wraps whole words when possible, while oversized tokens still hard-wrap at the 24-character boundary. No Wi-Fi passwords or credentials are logged; the connection timeout and state-machine behavior are unchanged.
- Native menu-console regression test passes, including word-wrap and ANSI-color cases. ESP8266 target compilation and physical hardware validation remain pending.

## V61p.5 follow-up (2026-12-03 23:00 WITA, ZIP timestamp) — Cooperative yields inside save codec work
See [V61P5_SAVE_CODEC_YIELDS.md](version_history/V61P5_SAVE_CODEC_YIELDS.md)
- The outer save/compaction stages already yielded between region files and records, but an individual subchunk encode/decode or record checksum could still run without yielding.
- Add optional yield callbacks to codec encode/decode and R55 checksum loops; firmware region append, record-read, and decode paths pass `platformYield` at roughly 64 voxel values or payload bytes.
- Preserve codec output, record format, and crash-safe temp/base/backup rename ordering. No yields are inserted in the critical rename sequence.
- All native C++ tests pass, including save/compaction fault injection and metadata recovery. ESP8266 target compilation and hardware validation remain pending.

## V61p.5 (2026-12-03 22:49 WITA, ZIP timestamp) — Directional menu and incremental diagnostics

- Directional viewport focus: TFT selection rests on visible row 3 while moving down and row 2 while moving up; OLED selection rests on row 2 while moving down and row 1 while moving up. Viewports clamp naturally at menu boundaries; OLED geometry is unchanged.
- TFT pinned network status and the two-line rolling console now refresh independently without clearing the menu body. Menu selection/configuration changes still redraw the menu screen.
- Slab Pool changes report old/new mode, requested slot-cap memory estimate, and current free heap. The message states that the setting applies on next world initialization; actual pool allocation logs report total allocated bytes and heap.
- Metadata writes yield after closing the temporary write, after closing the verification read, and after the rename/rollback transaction completes. No yield is inserted between the critical rename operations.
- Validation: all native C++ tests pass, including directional OLED menu tests. ESP8266 target compilation and hardware validation remain pending.

# Changelog

## V61p.4 (2026-12-03 22:10:00 WITA (UTC+08:00)) — Byte-wise flash font-offset reads
See [V61P4_FONT_FLASH_READ.md](version_history/V61P4_FONT_FLASH_READ.md)
- Replace all four 16-bit `pgm_read_word()` reads of the active font position table with a forced-inline helper that reads two flash bytes using `pgm_read_byte()` and reconstructs the little-endian 16-bit offset.
- Retain V61p.3's 4-byte alignment declaration as a harmless layout constraint; the latest hardware crash showed that alignment alone did not resolve the LoadStoreError.
- Extend the native font-adapter regression test to validate representative offsets, including the table entries corresponding to the previously faulting character range.
- Native regression tests pass; ESP8266 target compilation and physical TFT validation remain pending.

## V61p.3 (2026-12-03 14:10:20 WITA (UTC+08:00)) — Align active font position table
See [V61P3_FONT_ALIGNMENT.md](version_history/V61P3_FONT_ALIGNMENT.md)
- Give the active `font_kouzuNx7_pos` flash-resident glyph-offset table an explicit 4-byte alignment requirement. Leave the font reader's `pgm_read_word()` accesses and the V61p.2 TFT `writePixel()` transaction path unchanged so this remains a controlled alignment experiment.
- Extend the native font-adapter regression test to assert that the active position table address is 4-byte aligned.
- The four native UI regression tests (`font_adapter_test`, `oled_menu_test`, `oled_transport_test`, and `menu_console_test`) pass. Native source-level validation confirms the declared alignment, but only the ESP8266 link map and a physical menu test can establish the final target address and whether this changes the reported exception.

## V61p.2 (2026-12-03 21:50:16 WITA (UTC+08:00)) — TFT font pixel transaction fix
See [V61P2_TFT_FONT_TRANSACTION.md](version_history/V61P2_TFT_FONT_TRANSACTION.md)
- Replace `lcd.drawPixel()` with `lcd.writePixel()` in the TFT font callback because the renderer already holds an explicit LovyanGFX `startWrite()` transaction while emitting glyph pixels.
- Extend the native font-adapter mock to distinguish high-level `drawPixel()` calls from transaction-level `writePixel()` calls and assert that glyph rendering uses only `writePixel()`.
- This targets the reported post-splash Exception 3 occurring after menu rectangles but before any text appears. Hardware runtime confirmation is pending; if the crash persists, decode against the exact Arduino `.elf` and `.map` artifacts.

## V61p.1 (2026-12-03 21:35:00 WITA (UTC+08:00)) — Arduino min/max overload compile fix
See [V61P_COMPILE_FIX.md](version_history/V61P_COMPILE_FIX.md)
- Remove the local `min()` and `max()` compatibility templates from `device_oled_menu.h`; the font renderer no longer depends on unqualified calls to either helper.
- Rewrite `font_setClip()` with equivalent conditional expressions, preserving the original lower/upper clipping behavior without colliding with `std::min` / `std::max` made visible by Arduino cores.
- Add a compile regression test that imports `std::min` and `std::max` before including the OLED menu header, then verifies default, bounded, and reset clipping values.
- All four strict native UI tests and the existing codec, engine, small-pool engine, noise, and save-map native tests pass. ESP8266/ESP32 Arduino target compilation and physical hardware validation remain pending.

## V61p (2026-12-03 21:27:58 WITA (UTC+08:00)) — Shared font renderer and live menu diagnostics
See [MENU_FONT_DIAGNOSTICS_V61P.md](version_history/MENU_FONT_DIAGNOSTICS_V61P.md)
- Integrate the project's variable-width `font_kouzuNx7` renderer into both TFT and SSD1306 menus, replacing the OLED's duplicate fixed glyph drawer and the TFT menu's built-in font calls. Keep the full font collection available while selecting only Nx7 assets for firmware to limit flash usage.
- Keep STA and AP addresses pinned on the TFT footer, alongside WebSocket client count and free heap; reserve the other two footer rows for the latest diagnostic messages. `platformLog()` now mirrors diagnostics to Serial and the screen, with red errors and yellow warnings.
- Replace the optional Adafruit SSD1306 backend with LovyanGFX `Panel_SSD1306` + `Bus_I2C`; bind the OLED canvas directly to the panel's 1-bit buffer and explicitly flush the full panel once per menu redraw. Preserve the TFT CS/DC pins and existing feature defaults.
- Add native tests for font rendering/clipping, pinned-status line fit, rolling diagnostics, and direct OLED panel-buffer binding. All native C++ tests and the WASM build pass. The legacy JS suite is unchanged from V61o and reports 25 pass / 13 stale-or-fixture failures / 1 skipped. ESP Arduino target compilation and physical display validation remain pending.

## V61o (2026-12-03 20:42:25 WITA (UTC+08:00)) — Unified four-row menu and ANSI status console
See [MENU_UI_V61O.md](version_history/MENU_UI_V61O.md)
- Replace separately positioned TFT menu screens with a shared layout: four full-width scrollable menu rows, four selected-item description lines, and a four-line rolling console.
- Add a portable per-character ANSI-style console supporting 16-color, 256-color, and true-color foreground sequences. Main Menu initializes it with STA, AP, Free Memory, and WS Client status; later status changes append only the changed line.
- Use one menu-item-count function for both rendering and input navigation. Shorten all menu return labels to `Back` without changing cursor indices or navigation behavior.
- Add native console tests for color parsing, line wrapping, chronological display, and rolling output. Native, compact-pool, codec, noise, save-map, OLED, and WASM checks pass; ESP8266 firmware compilation and physical LCD validation remain pending.

## V61n (2026-12-03 20:27:53 WITA (UTC+08:00)) — Compile-time flash texture atlases
See [TEXTURE_ATLAS_CONSTEXPR.md](version_history/TEXTURE_ATLAS_CONSTEXPR.md)
- Replace the mutable side and top texture arrays with C++11 `constexpr` atlas tables stored in `ENGINE_FLASH`; the two tables move 7,168 bytes of source-level storage out of BSS and into program flash.
- Make `hash2d` constexpr and generate the wood top-face ring with a constexpr integer square root, preserving the previous per-pixel values exactly.
- Read flash-resident atlas bytes through `platformReadByte()` on ESP targets; native and WASM adapters use direct reads. `initTexturesAndPalette()` now initializes only the shaded palette LUT.
- Added a regression test comparing all 7,168 side/top atlas bytes against the previous runtime generator. Native, compact-pool, codec, save-map, and WASM checks pass; old/new WASM texture values and rendered pixels are byte-identical. ESP target linker confirmation remains pending.

All notable changes to Minespclone are documented below in reverse chronological order. Timestamps taken from conversation records retain their recorded timezone; timestamps recovered from ZIP entry metadata are explicitly labelled `ZIP timestamp (timezone unspecified)` because ZIP DOS timestamps do not encode a timezone. Do not interpret a ZIP-derived file modification time as a confirmed release time. Earlier single-file sketches and releases through V59b are archived in [HISTORY_through_v59b.md](version_history/HISTORY_through_v59b.md) and [HISTORY_IMPORT.md](version_history/HISTORY_IMPORT.md).

## V61m (2026-12-03 19:20:27 WITA (UTC+08:00)) — Release voxel memory before position commit on quit
See [QUIT_MEMORY_RELEASE.md](version_history/QUIT_MEMORY_RELEASE.md)
- Split save behavior between ordinary in-game saves and quit saves. Ordinary saves retain the active voxel pool; quit saves release the sub-chunk pool, renderer plane lanes, and resident grid references immediately after all dirty RAM columns have been flushed to `_dirty.r55`.
- Perform the release before `Saving metadata...` and before overlay compaction, so metadata commit and compaction run with the voxel working set returned to the heap.
- If metadata commit or compaction fails after release, attempt to reconstruct the active world from the durable overlay and last committed metadata. If reconstruction fails, return to the menu instead of leaving gameplay active with a null pool.
- Added a native regression observer that verifies the pool and renderer lanes are released at the exact `Saving metadata...` callback; ordinary save tests continue to verify the pool remains resident.

---

## V61l (2026-12-03 18:07:30 WITA (UTC+08:00)) — World-start pool allocation guard
See [WORLD_START_POOL_GUARD.md](version_history/WORLD_START_POOL_GUARD.md)
- Make pool reset/allocation transactional: acquire a valid allocation before clearing the active grid, retain an existing usable pool when resizing fails, and return an explicit failure when no usable pool exists.
- Gate both Continue and New World on successful pool initialization and initial resident-subchunk streaming. New World now allocates before deleting the selected save slot; Continue restores its prior configuration if allocation fails.
- Check pool-reset failure during camera-window relocation before changing stream offsets. Save format and metadata layout are unchanged.
- Added native regression coverage for allocation failure, the zero-capacity state, and preservation of existing world metadata. Native tests pass in normal and `ENGINE_SMALL_POOL` builds; target Arduino compilation and device validation remain pending.

## V61k (2026-12-03 16:49:31 WITA (UTC+08:00)) — Durable metadata checkpoint and interruptible compaction
See [SAVE_CHECKPOINT.md](version_history/SAVE_CHECKPOINT.md)
- Reordered world saving into three phases: flush resident RAM changes to `_dirty.r55`, commit the latest player/world metadata, then compact pending overlays into `.r55` snapshots.
- The RAM flush and metadata commit are non-interruptible. Pressing M again during phase 3 requests cancellation only after the currently active region finishes its crash-safe compaction transaction; remaining dirty overlays are preserved for a future save.
- Metadata now writes to `meta.tmp`, flushes and verifies it, then swaps through `meta.bak` before committing `meta.bin`. Startup recovery promotes a valid temporary file or restores a valid backup after an interrupted rename sequence.
- Added native tests for metadata-before-compaction ordering, early compaction cancellation with pending overlays retained, and interrupted metadata-commit recovery. R55 region storage format is unchanged.
- **Earlier engine and renderer archives integrated (2026-12-03 17:20:01 WITA (UTC+08:00)):** Expanded the historical record with project V1–V10 and renderer experiment V8–V49 single-file source snapshots in [LEGACY_ENGINE_HISTORY_V1_V10.md](version_history/LEGACY_ENGINE_HISTORY_V1_V10.md) and [LEGACY_RENDERER_EXPERIMENTS_V8_V49.md](version_history/LEGACY_RENDERER_EXPERIMENTS_V8_V49.md), based on adjacent source-snapshot comparisons, exact cross-archive hash matches, and explicitly labelled ZIP timestamps.

## V61j (2026-12-03 07:49:04; ZIP timestamp, timezone unspecified; likely UTC = 2026-12-03 15:49 WITA, consistent with the history archive) — Four-stage save-map lifecycle
See [SAVE_MAP_LIFECYCLE.md](version_history/SAVE_MAP_LIFECYCLE.md)
- Added a distinct orange state for records already present in `_dirty.r55`, separating them from resident RAM edits and active compaction. The map now shows red (RAM), orange (pending overlay), yellow (currently compressing), and green (committed compaction); historical snapshots remain black.
- Compaction progress callbacks now carry the active region coordinates. The map paints only that region yellow while its transaction runs, then green only after the compact operation succeeds and its overlay has been removed.
- Rebuild the map once after resident RAM columns are flushed so red cells transition cleanly to orange before compaction. Red has priority over other states when coarse map pixels aggregate multiple chunk columns, keeping unsaved RAM edits visible.
- Expanded map packing from 2 bits to 3 bits per pixel (3,456 bytes for 96×96) to represent the additional state. The R55 storage format and metadata layout remain unchanged. Added map-packing, lifecycle, and native save-callback assertions.

## V61i (2026-12-03 07:26:18; ZIP timestamp, timezone unspecified; likely UTC = 2026-12-03 15:26 WITA, consistent with the history archive) — Progressive save preparation and phase-colored progress
See [SAVE_PROGRESS_PHASES.md](version_history/SAVE_PROGRESS_PHASES.md)
- Draw `Preparing save... xx%` immediately when M is pressed, before LittleFS enumeration. The preparation bar is red and advances while the detailed pass inspects every saved snapshot/dirty-overlay region file; the square map progressively fills from black as records are discovered.
- Use a lightweight filename-count/bounds pass followed by one detailed map pass. Read all 64 record-presence states in one open/sequential inspection per file instead of reopening a region file for every record key.
- Change to `Saving world... xx%` after discovery. The green bar follows the same overall percentage as the title across resident flush, compaction, and metadata completion. Completed regions refresh the map individually rather than in groups of three.
- Collect and sort dirty region coordinates in a bounded temporary list for nearest-first compaction, avoiding a full directory rescan per region when memory permits. If the list cannot be allocated within the heap budget, retain the constant-memory nearest-first fallback.
- Preserve V61f–V61h history and the R55 on-disk format. Added tests for batch region-map status reads, progressive red/green phase callbacks, nearest-first sorting, and low-heap fallback.

## V61h (2026-12-03 06:54:44; ZIP timestamp, timezone unspecified; likely UTC = 2026-12-03 14:54 WITA, consistent with the history archive) — Chunk-column resolution in LCD save map
See [SAVE_MAP_CHUNK_COLUMNS.md](version_history/SAVE_MAP_CHUNK_COLUMNS.md)
- Replaced region-sized color tiles with per-horizontal-chunk-column map cells. At 1 voxel/pixel, each 8x8 voxel chunk column occupies an 8x8 pixel cell; coarser scales aggregate those cells using the existing `Yellow > Red > Green > Black` priority.
- Read individual R55 record keys to distinguish pending dirty-overlay records from compacted snapshot records, rather than coloring an entire region based only on the presence of a `_dirty.r55` or `.r55` file.
- Fold the four vertical subchunk records at each XZ chunk-column coordinate into one map cell, preserving the strongest status. RAM dirty columns are also painted at chunk-column granularity.
- Kept the adaptive square map, incremental LCD diff renderer, and R55 storage format unchanged. The later V61j lifecycle update expands the map buffer to 3 bits per pixel. Added native tests for 8x8 cell geometry, negative coordinates, coarse aggregation, and dirty-overlay versus snapshot record status.

## V61g (2026-12-03 06:26:46; ZIP timestamp, timezone unspecified; likely UTC = 2026-12-03 14:26 WITA, consistent with the history archive) — Incremental LCD save-map updates
See [SAVE_MAP_INCREMENTAL.md](version_history/SAVE_MAP_INCREMENTAL.md)
- Changed the shutdown map renderer from full-map retransmission on every map refresh to packed-map comparison against the last transmitted frame.
- Only changed map pixels are sent to the ST7735, grouped into contiguous horizontal runs of identical new status; unchanged rows produce no LCD writes.
- Full-screen/map redraw remains available for the initial saving screen or a changed map geometry. The title strip and progress bar update independently without clearing the map.
- Added host tests for changed-run grouping and unchanged-row detection. V61f's original save/compaction behavior and changelog entry are retained.

## V61f (2026-12-03 06:12:46; ZIP timestamp, timezone unspecified; likely UTC = 2026-12-03 14:12 WITA, consistent with the history archive) — LCD world-save progress & spatial compaction map
See [SAVE_PROGRESS_LCD.md](version_history/SAVE_PROGRESS_LCD.md)
- Added a shutdown/save overlay to the 128x128 ST7735 LCD: full-width `Saving world... xxx%` strip, square region map (up to 96x96 map pixels), and a 100x12 compaction progress bar.
- Map scale adapts by powers of two from 1 voxel/pixel upward without a fixed aggregation ceiling; the square map is centered on the affected-region bounding-box midpoint.
- Initial V61f region colors used `Yellow > Red > Green > Black` for pending overlay, resident dirty data, compacted snapshot, and unstored gaps. V61j later replaces this with four live save stages and black historical snapshots.
- Resident dirty columns and region compaction are processed nearest the player's region first. The progress bar measures compacted dirty regions; the title percentage covers flush, compaction, and metadata save.
- Added watchdog yields throughout append/index/compaction work and lightweight progress-only redraws between less frequent full map refreshes. R55 storage layout is unchanged.
- Added native tests for map scaling, square centering, status priority, nearest-first compaction, and full-world save progress; rebuilt WASM and verified save/reload. Arduino hardware compilation and physical LCD/watchdog validation remain pending.

## V61e (2026-12-02 17:09:24; ZIP timestamp, timezone unspecified; likely UTC = 2026-12-03 01:09 WITA, consistent with the history archive) — Adafruit SSD1306 menu backend (software integration)
See [SSD1306_MENU_UI.md](version_history/SSD1306_MENU_UI.md)
- Added an optional 128x64 SSD1306 I2C backend using the maintained `Adafruit_SSD1306` and `Adafruit_GFX` libraries.
- Reuses the existing 1-bit page-major menu framebuffer; OLED-only mode binds directly to `getBuffer()` to avoid a duplicate 1 KiB framebuffer, while dual-display mode copies it before flushing.
- Added configurable I2C pins, address and clock, plus an OLED-only menu mode that skips ST7735 initialization.
- The OLED-only menu mode blocks gameplay start because gameplay framebuffer conversion is not part of this milestone.
- Added host transport tests for framebuffer byte parity and one-flush behavior.
- Physical OLED/I2C validation and Arduino firmware compilation with the Adafruit dependencies remain pending.

## V61d (2026-12-02 16:55:06; ZIP timestamp, timezone unspecified; likely UTC = 2026-12-03 00:55 WITA, consistent with the history archive) — SSD1306 menu UI foundation
See [SSD1306_MENU_UI.md](version_history/SSD1306_MENU_UI.md)
- Added a portable 128x64, 1-bit SSD1306-style menu canvas with the 16-row yellow HUD band, row-15 divider, two visible menu entries, menu/info divider, and two contextual information rows.
- Adapted all existing device menu pages to the compact layout while preserving existing input and menu-action handling.
- Added a yellow/blue ST7735 preview of the OLED layout and a host-side framebuffer/layout test.
- SSD1306 I2C transport and physical OLED validation are still pending; this is a UI foundation, not completed hardware support.

## v61c (2026-12-02 23:23) — Map & Volumetric Inspector Controls
See [V61C.md](version_history/V61C.md)
- Enabled read-only loading of the simulator working world (`minespclone:v59:*` + `minespclone:lab-preferences:v1`) in `web/map.js` via `SceneCodec.fromLegacy`, while keeping working-world write-back disabled.
- Refined volumetric inspector controls: left-drag orbit, right-drag pan clamped to selected chunk bounds, cursor-anchored wheel zooming, WebGL `pan` uniform support, and a **Reset view** button / canvas double-click reset (`volPan`, zoom, and `yaw`/`pitch`).
- Updated map toolbar controls with segmented `[ Pan | Select ]` and `[ Orbit | Pan ]` toggles, right-aligned `Clear selection` and `-`/`+` buttons, a two-line right-aligned selection/hover status stack, and slice-panel wheel index scrubbing.

## V61B (2026-12-02 10:23) — Above-ceiling downward ray traversal across all renderers
See [V61B.md](version_history/V61B.md)
- Enabled downward camera rays (`rdy < 0` / `slope < 0`) starting above the world ceiling (`eyeY >= active_world_h`) to descend cleanly into the world without sky clipping or diagonal distortion across all four renderer modes (`firmware/minespclone/renderer.h`).
- **HDDA (`mode 0`):** Updated `renderStripsSpecialized` (`rowHi`) and `traceRaySpecialized` (`yhi`) to preserve downward scanlines and step `vy` down through empty air until entering `[0, WORLD_H_CONST - 1]`.
- **Vertical Sweep (`mode 1`):** Relaxed `sweepColumn` early exit from `(unsigned)ey >= (unsigned)active_world_h` to `ey < 0` and gated falling-ray ceiling retirement (`slope < 0`) so rays above `ceiling36` enter the world before testing occupancy masks.
- **Plane Sweep SoA & AoS (`modes 2–3`):** Raised downward scanline `yhi` bounds in `renderPlaneSweepSoA` and `renderPlaneSweepAoS` to `oy >> FP_SHIFT` when starting above `active_world_h`, allowing active lanes to descend into the world slab without row rejection.

## V61 (2026-12-02 8:14) — Firmware relocation & build pipeline
See [V61.md](version_history/V61.md)
- Relocated ESP firmware and modular headers from `main/` to `firmware/minespclone/` (`minespclone.ino`) and updated `#include` paths across `engine/simulator.cpp` and `tests/cpp/*.cpp`.
- Replaced `build.sh` with `build-wasm.sh`, added Windows `build-wasm.bat`, and configured GitHub Actions workflows (`build-wasm.yaml`, `static.yml`).
- Added `web/index.html` redirect and expanded `README.md` with LLVM/WASM build guides, ESP8266/ESP32 ST7735 wiring pinouts, Arduino IDE setup, and launch steps.
- No functional engine, codec, or renderer changes; outside-world ceiling ray-entry remains deferred.


## Legacy project snapshots V1–V10 and renderer experiments V8–V49 (2026-11-27 – 2026-11-29; ZIP snapshot timestamps)

See [LEGACY_ENGINE_HISTORY_V1_V10.md](version_history/LEGACY_ENGINE_HISTORY_V1_V10.md) for the early project snapshots and cross-archive version mapping, and [LEGACY_RENDERER_EXPERIMENTS_V8_V49.md](version_history/LEGACY_RENDERER_EXPERIMENTS_V8_V49.md) for the renderer experiment timeline.

- Recovered the original V1–V6 engine foundations: sparse subchunk storage, toroidal streaming, procedural terrain, LittleFS dirty persistence, hierarchical DDA, WebGL/server modes, interlaced LCD, 3D subchunk residency, greedy eviction, and Y-slab traversal.
- Reconstructed the later renderer progression from fixed-point Vertical Sweep through packet rejection, multilevel occupancy hierarchy, HDDA, Horizontal Packet experiments, and Plane Sweep.
- Recorded subsequent experiments in direct empty-run skipping, SWAR occupancy extraction, packet/cache layouts, analytical cube advancement, specialized 8-cube traversal, benchmark camera reproducibility, traversal profiling, reciprocal arithmetic, and axis selection.
- Included every snapshot present in the archive, including V13 fix and V39b compatibility snapshots. Missing version numbers are explicitly listed rather than inferred.
- Every snapshot has its own time in the two linked documents, from V1 (2026-11-27 22:56:00) to V49 (2026-11-29 03:01:28). The same times appear in `Minespclone_History_2.zip` (checked 2026-12-08: V8 14:39, V9 14:50, V25 23:06, V49 03:01). The timezone is still unspecified, so no WITA label was added.
- All listed times are raw ZIP entry modification timestamps (timezone unspecified), not confirmed release timestamps. Duplicate V43 archive entries were verified byte-identical.

---

## Post-V60j (2026-12-01) — Dual SoA/AoS renderers & geometric diagnostics (`modes 27–31`)

See [PLANE_SOA.md](version_history/PLANE_SOA.md), [DUAL_RENDERERS.md](version_history/DUAL_RENDERERS.md), [FACE_WIREFRAME.md](version_history/FACE_WIREFRAME.md), [FACE_WIREFRAME_FIX.md](version_history/FACE_WIREFRAME_FIX.md), [NORMAL_MAP_PATCH.md](version_history/NORMAL_MAP_PATCH.md), and [LOCAL_NORMAL_MAP.md](version_history/LOCAL_NORMAL_MAP.md).

- **Dual Plane Sweep Layouts (`modes 0–3`):** Added compile-time and runtime selection between **HDDA (`0`)**, **Y-Sweep (`1`)**, **Plane SoA (`2`, default)**, and **Plane AoS (`3`)** across packet widths `4, 8, 16, 32, 64, 128` using 1/2/4 32-bit lane mask words.
- **Voxel & Face Wireframes (`modes 27–29`):**
  - `27 — Voxel boundaries`: Screen-space neighbor comparison of hit cell and oriented face identities.
  - `28 — Voxel edges`: Screen-space silhouette and oriented edge detection.
  - `29 — Face wireframe`: Procedural world-space `(u,v)` border wireframe (`1/16` voxel thickness) across HDDA and native renderers; restored all 10 native slice and RGB-visit WASM exports.
- **Global & Local Normal Maps (`modes 30–31`):**
  - `30 — Normal map (global)`: Encodes world-space outward axis-aligned face normals (`[-1, +1]` → `[0, 255]` RGB).
  - `31 — Normal map (local)`: Transforms hit face normals into the camera basis (yaw/pitch) so camera-facing surfaces render white with camera-relative RGB tints on angled faces.

---

## V60a–V60j (2026-11-30 – 2026-12-01) — Modular C++ engine & firmware refactoring

Decoupled the single-translation-unit engine and Arduino sketch into modular headers under `firmware/minespclone/` with bit-for-bit WASM or pixel-exact parity verified at each step (outside-world ceiling ray-entry intentionally deferred):

- **[V60a](version_history/V60A.md) (2026-11-30; ZIP 2026-12-01 00:17 WITA) — Shared engine types (`types.h`):** Extracted compile-time constants, platform macros, and core structs (`SubChunk` locked at 344 bytes).
- **[V60b](version_history/V60B.md) (2026-11-30; ZIP 2026-12-01 00:30 WITA) — Noise utilities (`noise.h`):** Isolated deterministic hashing and 2D/3D noise functions (`deriveSeed`, `hash2d`, `noise2`, `noise3`).
- **[V60c](version_history/V60C.md) (2026-12-01; ZIP 2026-12-01 07:21 WITA) — Terrain generator (`generator.h`):** Extracted biome/climate fields, rivers, shores, caves, trees, and subchunk generation for generator versions `0–7`.
- **[V60d](version_history/V60D.md) (2026-12-01; ZIP 2026-12-01 07:25 WITA) — Codec boundary (`codec.h`):** Separated R55 record framing, FNV-1a checksums, and little-endian serialization from `region.h` file I/O.
- **[V60e](version_history/V60E.md) (2026-12-01; ZIP 2026-12-01 07:30 WITA) — World storage (`storage.h`):** Separated `/w0/meta.bin` path handling, dirty-column flushing, full-world saves, and compaction from live RAM pool management.
- **[V60f](version_history/V60F.md) (2026-11-30; ZIP 2026-12-01 08:14 WITA) — World management (`world.h`):** Isolated `subchunk_pool` allocation (`pool_free_mask`), toroidal ring shifting (`shiftWorldRing`), streaming, and voxel read/write helpers.
- **[V60g](version_history/V60G.md) (2026-11-30; ZIP 2026-12-01 08:14 WITA) — Renderer separation (`renderer.h`):** Extracted HDDA, Vertical Sweep, Plane Sweep, diagnostic shaders, and native trace capture.
- **[V60h](version_history/V60H.md) (2026-11-30; ZIP 2026-12-01 08:15 WITA) — Physics separation (`physics.h`):** Moved player movement, AABB collision, jumping, sprinting, and block raycast interaction out of `engine.h`.
- **[V60i](version_history/V60I.md) (2026-11-30; ZIP 2026-12-01 08:15 WITA) — Integration cleanup (`engine_config.h`, `engine_state.h`, `engine.h`):** Reduced `engine.h` to an umbrella include tying together configuration, shared state, and subsystems.
- **[V60j](version_history/V60J.md) (2026-11-30; ZIP 2026-12-01 08:15 WITA) — Firmware entry point (`device_app.h`, `device_platform.h`, `device_session.h`, `device_ui.h`, `minespclone.ino`):** Split the Arduino sketch into platform hardware abstraction, Wi-Fi/WebSocket session handling, on-device HUD/input UI, and the main application loop.

---

## Post-V59 final (2026-11-30 – 2026-12-01) — RGBA8888 diagnostics, Mixed Fast transport & native slice traces

See [UI_POLISH.md](version_history/UI_POLISH.md), [HIERARCHY_RGB.md](version_history/HIERARCHY_RGB.md), [DIAGNOSTIC_RGB888.md](version_history/DIAGNOSTIC_RGB888.md), [MIXED_FAST.md](version_history/MIXED_FAST.md), [NATIVE_Y_SWEEP_TRACE.md](version_history/NATIVE_Y_SWEEP_TRACE.md), [NATIVE_PLANE_TRACE.md](version_history/NATIVE_PLANE_TRACE.md), and [RGB_VISITS.md](version_history/RGB_VISITS.md).

- **UI Polish & Leaf Palette:** Filtered unsupported diagnostic modes per renderer, renamed Texture to Normal, retuned foliage palette entries `15–17` to `(27,88,35)`, `(43,126,46)`, `(63,151,58)`, and added bounded sticky viewport positioning on desktop.
- **Hierarchy RGB (`mode 25`) & RGB Hierarchy Visits (`mode 26`):** Added composite hierarchy occupancy (`mode 25`, HDDA `1³` gray mixed with `2³` R, `4³` G, `8³` B) and 4-channel visit normalization (`mode 26`) across HDDA, Plane Sweep, and Vertical Sweep.
- **Diagnostic RGBA8888 Output:** Upgraded browser diagnostics to a 56 KiB full-precision `0xFFBBGGRR` framebuffer, eliminating RGB565 quantization on fog, shading, and heatmaps while keeping normal rendering RGB565.
- **Mixed Fast Scene Transport (`ME3:` format 3):** Extended scene encoding to test `grouped` and `columnar` mixed layouts where each changed subchunk independently chooses `raw4`, `raw8`, `xor4`, or `sparse` before gzip compression.
- **Native Y-Sweep & Plane Sweep Slice Inspectors:** Added a 16 MiB browser trace buffer recording true fixed-point slopes, XZ packet rejections, `Y` bitmasks, and per-lane Plane cache hits/reuses in the 2D ray plot.

---

## V59 final (2026-11-30 19:31 WITA, ZIP timestamp) — Portable scenes and native diagnostics

See [V59_FINAL.md](version_history/V59_FINAL.md) for full usage, transport specification, diagnostic semantics, and validation.

- **MES2 Scene Transport (`ME2:` & `.mescene`):** Versioned gzip-compressed portable scenes (`raw4`, `raw8`, `xor4`, `sparse`) with FNV-1a per-chunk integrity checksums, localStorage scene library management, and inclusive XZ region archive exports.
- **Native Renderer Diagnostics:** Per-lane step, physical occupancy read, cache hit, and empty-region reuse counters for Plane Sweep and packet-attributed probes for Vertical Sweep.
- **Map Scene Diff & Camera Overlay:** Changed-voxel diff visualization (purple placed, orange removed, cyan replaced), camera marker, and jump-to-camera controls.

---

## Post-V59p (2026-11-30 – 2026-12-01) — Hierarchy profiler, ray plot navigation & sky fog

See [LAB_UPDATE.md](version_history/LAB_UPDATE.md), [HIERARCHY_PROFILER.md](version_history/HIERARCHY_PROFILER.md), [GAMMA_UPDATE.md](version_history/GAMMA_UPDATE.md), [DIAGNOSTIC_UI_POLISH.md](version_history/DIAGNOSTIC_UI_POLISH.md), [RAY_INSPECTOR_UI.md](version_history/RAY_INSPECTOR_UI.md), [RAY_PLOT_ZOOM.md](version_history/RAY_PLOT_ZOOM.md), [RAY_PLOT_PAN.md](version_history/RAY_PLOT_PAN.md), and [FOG_TEXTURE_UPDATE.md](version_history/FOG_TEXTURE_UPDATE.md).

- **Hierarchy-Aware Profiler:** Added `8³ / 4³ / 2³ / 1³` level visit counters, descents, material reads, completed cube exits, empty skip calls, weighted cost estimates, and 32-bin metric histograms.
- **Diagnostic Gamma & Inspector Polish:** Added gamma transfer controls (`0.2–5.0`, cached 256 KiB Float32 LUT), Auto/fixed cap toggles, min/mean/max summary statistics, and persistent browser preferences (`255` steps / `2048` slots / `31` columns default).
- **Ray Plot Pan, Zoom & Responsive Sidebar:** Added fixed-size ray canvas with right-drag panning, pointer-centered wheel zoom (`0.25–32 px/voxel`), Autozoom toggle, Camera reset, and responsive ray-details sidebar with Euclidean hit distance.
- **Flat Texture (`mode 7`) & Quantized Sky Fog:** Switched output `7` to unshaded flat textures and added 8-step quantized RGB565 sky-fog blending (`24` to `80` ray parameter) across HDDA, Vertical Sweep, and Plane Sweep.

---

## V59p (2026-11-29 22:42 WITA, ZIP timestamp) — Browser limits and ray locking

Includes the redesigned simulator HTML and the independent grid/hierarchy controls. Browser-only limits: 1–255 ray steps, 16–3844 requested pool slots, and 4–31 horizontal chunks per side. Defaults retain the reference 44 steps, 40 slots and 5 columns. Actual allocation is capped by the active window; occupied slots exclude air. Applying a different pool/window saves dirty world data first and reloads around the same global camera position; generation is synchronous and large changes may stall briefly. Limits are session settings (not persisted as preferences); the existing world metadata may restore a previously saved window on reload. Browser arenas are now two 1.4 MB static buffers. Firmware limits and config layout are unchanged. The remaining caps are due to packed 8-bit lane coordinates and ray-step counters.

Click the ray plot to lock a screen ray; click again or use Unlock selected ray to release it. Hover cannot override the lock, but explicitly selecting a new slice/pixel or changing axis clears it. The locked pixel's trace continues updating with gameplay. The renderer selector now controls gameplay even with the HDDA reference plot visible; Vertical Sweep has a different projection.

Validation: default renderer and storage tests, 43,008-ray HDDA regression, mock DOM playground/lock tests, map UI tests and maximum-size pool allocation passed. At 255 steps and 31 columns in the default test scene, all Plane widths differ from HDDA at 18 of 14,336 pixels; this extended-range discrepancy is unresolved. Real browser interaction and timing not verified. Run `node limits_test.js` for the extended-range test.

---

## V59o (2026-11-29 22:04 WITA, ZIP timestamp) — Live simulator playground

`simulator.html` has one game canvas, with the ray plot alongside it. Click in Play mode to request pointer lock; WASD, Space, Shift and mouse look use `engineStepPhysics`, and left/right click mine/place while locked. Escape releases input without resetting the world or toggling pause. Pause independently freezes physics; ray selection and display controls remain available. Click to select ray slice enters click/drag inspection mode; selecting Play then clicking the canvas resumes mouse look. A chosen screen pixel stays selected as the camera moves. Hide the ray plot to use the selected renderer without tracing; when visible, the live viewport uses HDDA so its trace is accurate. The benchmark buttons pause the playground and keep their separate renderer comparisons. Screen width changes the CSS display size (128–1200 px target, constrained by viewport); engine resolution remains 128×112. Live updates target up to about 30 fps, actual rate depends on host and trace drawing cost. Browser state is in memory until normal world storage operations occur; no new explicit save button. WASM adapter and JS host changed; ESP firmware is unchanged. `node playground_test.js` tests real WASM movement and matching traces, plus simulated DOM controls (not browser pointer lock itself).

---

## V59n (2026-11-29 20:55 WITA, ZIP timestamp) — HDDA ray slice inspector

In `simulator.html`, the ray inspector has a separate HDDA screen reference. Pick X (screen column) or Y (screen row) then click the screen to choose the slice. Hover a pixel on that slice or a ray segment to highlight the corresponding ray, even when the all-ray overlays are disabled. The plot projects the actual fixed-point ray directions and hierarchy exit/hit distances into the oblique ray plane. Colored polygons outline intersections with visited empty 1/2/4/8-voxel cubes; the dim unit grid is world-aligned (hidden when too dense). Exit dots represent actual hierarchy advances, not all internal voxel-boundary events. A miss terminates at the last recorded traversal distance. The inspector uses HDDA only, independent of the benchmark renderer, and does not trace Plane/Vertical Sweep internals yet. Crosshair is a display overlay. Ray data is cached per selected slice; hover and checkboxes only redraw it.

Map inspector slider restored to 0.25–1.8×; wheel keeps independent zoom up to 100×. The slider saturates at 1.8× until explicitly moved. The C++ trace hooks compile to no-ops on firmware; no device reflash is needed. WASM was rebuilt. Tests: `node ray_test.js`, `node ray_ui_test.js`, `node map_ui_test.js`, `node volume_gl_test.js`, `node test.js`. Canvas UI tests use a mocked DOM, not a real browser.

---

## V59m (2026-11-29 19:44 WITA, ZIP timestamp) — Inspector wheel controls

Wheel over either 3D renderer zooms by 1.2× per event, bounded to 25–10000% of fit scale. Wheel over the 2D slice changes the selected axis index by one, clamped to its bounds. Show slice & highlight is before fullscreen. Zoom remains centered on the volume; no camera pan added. Browser-only change.

---

## V59l (2026-11-29 17:42 WITA, ZIP timestamp) — Fullscreen and GPU volume preview

Browser-only update; `engine.wasm` and firmware are byte-identical to V59k. Open `map.html` through the usual HTTP server. The inspector is no longer sticky. View fullscreen expands the inspector and its controls (Esc exits). WebGL is the default, with Canvas compatibility fallback. Grids are off by default. Show slice & highlight hides both the 2D slice and its 3D plane; cutaway remains independently available. Right click locks a single chunk, right drag selects up to 16×16. GPU geometry contains only exposed faces and is cached across orbit, zoom, grid and highlight changes; selection/cutaway changes may still require CPU meshing. No external libraries are required.

Validation: `node --check map.js` and `volume_gl.js`; `node map_ui_test.js` (real WASM, simulated DOM); `node volume_gl_test.js` (mock GL API, geometry counts and buffer reuse); `node test.js`; `node map_stats_test.js`. Physical browser WebGL and fullscreen rendering not verified: headless Chromium failed EGL initialization and timed out. No measured GPU FPS improvement claimed.

---

## V59k (2026-11-29 17:20 WITA, ZIP timestamp) — Regional zoom and rectangular selection

- Right-button drag always selects; left click selects one chunk, left drag follows the selected mode, middle drag pans. Context menu suppressed over map.
- Rectangular selection clamps to 16×16 chunks from the drag origin; both inspectors cover the entire selection (up to 128×32×128 voxels).
- Main map zoom range 0.125–100 CSS pixels per chunk. Below 12 pixels per chunk, a cached, sampled generator-field raster (up to 256×256 samples) replaces voxel rendering. Terrain becomes climate/water classification, elevation and river views sample their underlying fields, noise samples the selected field; detailed cave/compression modes fall back to climate/water with an explicit notice. Exact histogram unavailable at atlas scale. Hover does not generate chunks at atlas scale; locked selection remains detailed.
- Native firmware and WASM unchanged. Large selections and detailed terrain generation can still be slow; visual browser performance not measured.
- `node map_ui_test.js` verifies right-drag cap, full-size slices, zoom LOD and no new chunk generation when hovering in atlas mode using real WASM and a simulated DOM.

---

## V59j (2026-11-29 17:14 WITA, ZIP timestamp) — Map interaction and raster cache

Browser-only update. Firmware, WASM, generator version 7, storage and codec are unchanged from V59i.

- Preview canvases above all inspector controls; sticky preview area on desktop, normal flow on mobile.
- Scroll mode: left drag pans. Select mode: left drag selects an inclusive rectangle. Middle drag pans in either mode. Left click selects a single chunk (click the same locked chunk to unlock). Clear selection resets the lock.
- The entire selected rectangle is outlined. For bounded CPU work, both preview canvases show at most the first 4×4 horizontal chunks (up to 32×32×32 voxels); inspector text explicitly reports truncation. Compression/material statistics are for the anchor chunk, not aggregate selection. The visible map histogram still covers the viewport.
- Map raster is composed at one pixel per voxel and reused with a single scaled `drawImage` call per ordinary interaction frame. Panning/zooming temporarily reuses the old raster and may expose blank edges; a settled viewport rebuilds the image and histogram. Newly explored areas and changed display fields can still be expensive. Raw chunk cache increased to 32768, surface cache to 8192 (browser RAM only).
- Hover does not rebuild the raster or histogram; heavy inspector work is keyed by selected chunk/area and layer.
- Tests: `node --check map.js`; `node map_ui_test.js` (mock DOM/canvas with real WASM; interaction and redraw accounting, not visual validation); `node test.js` (renderer/storage regression). Real browser layout, mouse interaction, and measured frame rate not verified.

---

## V59i (2026-11-29 16:59 WITA, ZIP timestamp) — Geography and volumetric inspection

Generator version 7. See the retained V59h notes below for earlier behavior.

- Mixed desert boundaries use warped climate coordinates, two scales of detail and a coastal aridity penalty. River-adjacent low ground can become grass instead of sand. Biomes remain categorical; the desert suitability view displays the continuous underlying field.
- Mixed river availability adds up to 32 signed-noise units using a continentalness-based coastal influence proxy, not physical distance or hydrology. Standalone Riverlands is unchanged.
- Map modes: underground air at world Y, cavity projection across inclusive Y range, selected noise field at world Y. The local inspector supports X/Y/Z slices of a subchunk or a full 8×32×8 column. Drag the canvas preview to orbit; use zoom, cutaway and Highlight slice. The 3D canvas uses exposed voxel faces, not WebGL.
- Fields are exported from C++ WASM; 2D fields repeat along Y. Raw suitability/diagnostic fields can be viewed for legacy versions, even when not used by those generators.
- Tests: native and compact pool, WASM `test.js`, `generation_test.js` (9 presets × 1024 subchunks), `map_stats_test.js` (4096 chunks), `cross_version_test.js` (9408 exact previous-version subchunks and saved-world frames), `refinement_test.js` (5417 actual cave voxels and coastal availability checks). Results in `refinement_results.json` and `generation_results.json`. JavaScript syntax checked; Chromium timed out; physical firmware compilation not tested. Large underground maps may be slow.
- The generator, renderer, codec and storage are not decoupled yet; V60 remains the refactoring milestone.

---

## V59h (2026-11-29) — Coastlines and regional rivers

Generator version 6. Fixed height 32 blocks, 8×8×8 subchunks. Historical firmware entry was `main/main.ino` (relocated to `firmware/minespclone/minespclone.ino` in V61). Do not mix JS and WASM across versions.

### Run

`python3 -m http.server 8000` (Windows: `py -m http.server 8000`) in the extracted folder. Open `http://localhost:8000/web/map.html` or `/web/simulator.html`. Select the terrain and decimal uint32 seed; randomization chooses the latest generator. Simulator reset replaces the browser laboratory save. Map inspection is procedural, not a view of player edits. The firmware `/admin` accepts a decimal seed for new slots; continuing restores the saved seed/preset/version. LCD new-world menu seed is hexadecimal; adjustment changes it by one and Select randomizes it. Use the admin page for exact arbitrary decimal entry. The pending seed is not an EEPROM preference; it persists in world metadata after creation/save.

### Generation and compatibility

Stable tagged seed derivation uses an unsigned 32-bit integer avalanche hash. Generator 0 reproduces V59/V59b and ignores the seed (normalized to zero in the laboratory). New world metadata stores generator and seed, and reads legacy 40-byte metadata; region files and 4-bit codec are unchanged. Previous releases cannot necessarily read newer metadata; back up the world and do not downgrade. V58b and earlier world saves remain unsupported. The LCD explicit New World command is destructive to the selected slot. Camera tokens now include seed and generator; old tokens are rejected.

- **V59d:** jittered candidate cells, independent regional density field (64-block lattice), trunks 3–7 blocks, canopy radius 1–3, short connected cardinal branches. Candidate origins within a bounded neighborhood are evaluated in global order, with terrain taking precedence and wood allowed to replace leaves. Terrain height remains at most Y=29; tree tops can reach Y=31. Regional atlas samples fields at coarse resolution; click it to center the detailed map.
- **V59e:** Desert (ID 5, sand surface and near-surface, no trees or water by default), Snowlands (ID 6, snow surface and ice at water surface, no trees). Snow=12 and Ice=13. New textures add 1,024 bytes of static atlas storage; remaining IDs 14–15 are unused. Temperature, moisture, and ruggedness fields use lattice spacing 512, 384, and 256 blocks respectively.
- **V59f:** Ocean (ID 7, default ground 5, water 12) varies seabed and islands using continentalness at a 1,024-block lattice. Ocean spawn begins above water if necessary; no boats, fluid simulation, or swimming changes.
- **V59g:** Mixed (ID 8, default ground 11, sea 8). Continentalness smoothly blends land and ocean floor; ruggedness blends plains, hills and mountains. Existing river contours carve land toward the shared water level. Hot/dry areas become desert; cold areas become snow, with elevation cooling. Water may freeze at its surface. Trees occur only in temperate areas. Climate boundaries are material classifications, not gradual material interpolation. No physical river drainage or fluid flow, and caves do not flood. Forest density is separate from moisture; climate determines tree eligibility. Atlas classification is sampled from the actual terrain height and climate rules, not a saved-world or full-resolution voxel view.
- **V59h:** river availability uses a separate 512-block lattice field (75% independent noise, 25% moisture), smoothstep remapping, and scales channel width and carving depth in Riverlands and Mixed. Zero availability disables river carving, but natural low terrain may still contain water. Temperate coastal sand is limited to near-water terrain with suitable local slope and a 128-block beach suitability field. The wet-neighbor search reaches 2–8 blocks along cardinal axes, with surface elevations limited to water level +2. Steep eligible shores can become rock; cold surfaces retain snow/ice without sandy subsoil. Desert remains sandy. Trees avoid beaches. These rules apply only to generator 6; legacy worlds retain their exact generation. Atlas adds River availability, Beach suitability and Shore material rule (V59h rule preview, including when inspecting legacy versions). No physical drainage, erosion or fluid simulation. The additional height queries may increase generation time on hardware.

### Validation

`sh build-wasm.sh` (formerly `build.sh`), `node generation_test.js`, `node terrain_test.js`, `node river_test.js`, `node test.js`, `node map_stats_test.js`. Native: `g++ -std=c++11 -O2 native_test.cpp -o native_test && ./native_test` (also with `-DENGINE_SMALL_POOL`). The new generation test checks 1,024 subchunks per available preset, repeats samples in reverse order, tests seed changes and uint32 max, material rules, exact HDDA/Plane 4/8/16/32 pixels and saved seed/version restoration. `generation_results.json` records measurements for seed 123456789 over X/Z -64..63. Reported low/high are the highest non-air voxel per column including water/trees. Tests do not establish universal geographical proportions.

Physical ESP8266/ESP32 compilation and deployment not verified. Interactive Chromium was blocked by the environment; browser JavaScript syntax is checked, not GUI behavior. Terrain is still generated synchronously and unmodified generated chunks are not persisted. The pool can run out and leave nonresident geometry absent; fresh vs reloaded frames can differ if camera height changes the working set. Sparse residency, persistent generated chunks, cooperative loading, visibility priority, and the 3D editor remain future milestones.

Earlier changes: [HISTORY_through_v59b.md](version_history/HISTORY_through_v59b.md).

`node preview.js [output-folder]` creates PPM regional atlas and three real terrain patches for seed 123456789. `cross_version_test.js` compares the latest release against extracted sibling V59b–V59g folders; see usage comment.

`node geography_test.js` verifies regional availability extremes, cold shore classification, and actual water voxel reduction in selected Riverlands patches.
```[cite: 4]

<FollowUp label="Ready to generate the ceiling ray-entry fix diff for firmware/minespclone/renderer.h?" query="Yes, generate the complete unified diff patch for firmware/minespclone/renderer.h to fix the deferred ceiling ray-entry bug."/>
## V61p.5 follow-up (2026-12-03 23:44 WITA, ZIP timestamp) — Dedicated Show Log view
- Added `Show Log` to the main menu.
- Added a dedicated full-screen TFT log viewer that hides menu selection and description content, pins STA/AP status directly below the header, and uses the remaining display for scrollable console history.
- Arrow keys browse older/newer log output; Space exits to the main menu.
- Expanded retained console history from 8 to 32 lines while preserving the compact two-row footer and four-row description-free history panel.
- Added variable-height history-window accessors and expanded native console tests.

## WASM W1 — Gameplay Controls (2026-12-05 13:44 WITA, ZIP timestamp)
- Mirrored firmware double-Space (350 ms) free-fly toggle in the browser WASM input adapter.
- Preserved shared physics semantics: Shift sprints on foot and descends in free-fly.
- Exposed player movement flags to the browser adapter; noclip and free-fly remain independent.
- Reset the double-Space detector across scene initialization and updated simulator control hints.
- Added `tests/javascript/freefly_controls_test.js`.

## WASM W1 follow-up (2026-12-05) — Vertical flight and remote console
- Free-fly can now rise above the configured world ceiling, with a 30,000-block camera-safe limit; `/tp` accepts the same elevated Y range.
- Added simulator WebSocket console before Pause game, using the firmware's existing command protocol and command-scoped log streaming.
- Reworked touch controls into a joystick row plus left Copy/Mine/Place and right Jump/Sneak vertical stacks.
- See `version_history/V63h_WASM_Console_And_Altitude.md`.

---

## Release timestamp index (WITA, UTC+08:00)

Source: file timestamps inside `Minespclone_History_2.zip`, added 2026-12-08. They record when each package was saved, not necessarily when the work was finished; they are not hardware-validation dates. Entries above carry the same times.

Releases whose package has no changelog entry above:

| Package | Timestamp |
|---|---|
| V61t LovyanGFX pixel sink | 2026-12-04 02:06 |
| V61u RGB565 OLED pixels | 2026-12-04 02:11 |
| V61v TFT title Nx8 | 2026-12-04 02:48 |
| V61w TFT WDT guard | 2026-12-04 06:11 |
| V61x Safe yield | 2026-12-04 06:18 |
| V61y RTC crash diagnostics | 2026-12-04 06:54 |
| V61z WDT checkpoints | 2026-12-04 09:10 |
| V62a Splash yield / heap diagnostics | 2026-12-04 09:32 |
| V62b Core scheduler diagnostics | 2026-12-04 09:48 |
| V62c Admin service diagnostics | 2026-12-04 11:28 |
| V63g1 Pool count fix | 2026-12-05 13:08 |
| V63l UI text engine | 2026-12-06 13:39 |
| W2 shared console / dock / toolbar / tactile controls | 2026-12-05 14:54 to 15:45 |

Known gaps and conflicts:

- No package in the archive for V63c, V63h or V62v, so those carry no timestamp.
- V60f to V60j are dated 2026-11-30 in their entries, but their packages are stamped 2026-12-01 08:14 to 08:15, later than V60c (07:21). The original dates were left unchanged.
- V61p.3 is recorded as 14:10:20 WITA, but its package is stamped 2026-12-03 22:11, after V61p.2 (21:51) and before V61p.4 (22:17); the recorded time is probably wrong. Left unchanged.
- V61c, V61B and V61 carry times without a timezone and have no matching package in the archive.

# V63dt — Static RAM Quick Wins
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

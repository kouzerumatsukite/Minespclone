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

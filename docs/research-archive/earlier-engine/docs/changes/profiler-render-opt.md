---
title: Profiler-guided renderer and nosdk8266 shim optimizations
summary: Cut per-chunk division, 64-bit inner-loop multiplies, out-of-line flash calls, and HSPI window overhead across the four renderers (+0 B IRAM / +0 B DRAM on nosdk8266; Vertical Sweep 16.6 -> 21.3 FPS in esp8266emu).
---
Targeted optimizations guided by CPU and Flash iCache call-stack profiling of `nosdk8266` (`MAIN_MHZ=160 FLASH_MHZ=40`) in `esp8266emu` with demangled ELF/MAP symbols:

- **`world.h` (`getRingColumn`)**: replaced the two runtime `% active_cols_xz` divisions (`__divsi3` / `__modsi3` calls) with leaf subtraction/addition wrap loops, eliminating both the stack frame and divider calls on every chunk lookup (previously 6.6% CPU in HDDA Ray).
- **`renderer.h` (`hddaSkipCube`)**: added a fast single-voxel `size == 1` branch and computed the `size == 8` cube exit directly on scalars instead of copying 12 parameters into stack arrays (removing a 144-byte stack frame).
- **`renderer.h` (`sweepColumn`, `sweepRange`, `PlaneMask`)**:
  - force-inlined flash-only `sweepRange()` (previously 4.5% CPU in Vertical Sweep) and `PlaneMask<N>` bit methods (previously 3.2% CPU in Plane Sweep SoA/AoS under `-Os`).
  - fast-pathed consecutive pixels (`gap == 1` / `gap == 0`) in `sweepColumn()` before multiplying `int64_t stepA`/`stepB`, cutting 64-bit `__umulsidi3` ROM calls in the innermost loop.
  - reduced redundant mid-column `platformYield()` checks in `sweepColumn()` from every 16 voxel steps to every 256 steps (`renderVerticalSweep()` already yields every 8 columns).
- **`nosdk8266/shim/Arduino.h`**: force-inlined `pgm_read_byte()` (previously 2.6% CPU out-of-line) and added an aligned 32-bit fast path to `pgm_read_dword()` (accelerating `reciprocalSeed` lookups in `sweepDelta`).
- **`nosdk8266/shim/LovyanGFX.hpp`**: batched `CASET` (`0x2A`) and `RASET` (`0x2B`) arguments into single 32-bit HSPI FIFO bursts (`hspiWrite4`), cutting window-setup SPI transactions from 11 to 5 per row/column push.
- **`.github/workflows/static.yml`**: packaged `<stem>.elf` + `<stem>.map` into `<stem>.zip` alongside every firmware `.bin` (`nosdk8266`, `nonos8266`, `arduino-esp8266`, `arduino-esp32`, `arduino-esp32-core2`, `nosdk32`), generating a demangled GNU-ld-style `.map` via `*-nm -C -n` for PlatformIO builds, and indexed `"symbols"`, `"symbols_size"`, and `"symbols_sha256"` in `web/prebuilt/manifest.json`.

## Measurements (`esp8266emu`, `nosdk8266` 160 MHz, Riverlands ST7735 128×128)
- Footprint (`nosdk8266`): IRAM `5,276 B` (`+0 B`), DRAM `10,760 B` (`+0 B`), IROM `386,428 -> 387,524 B` (`+1,096 B`).
- Riverlands spawn (HDDA Ray): `6.4 fps (155.10 ms)` -> `7.2 fps (139.82 ms)` (`+12.5%`).
- Vertical Sweep (`$R:1`): `16.6 fps (60.29 ms)` -> `21.3 fps (46.96 ms)` (`+28.3%`).
- Plane Sweep SoA (`$R:2`) / AoS (`$R:3`): `7.4 fps (135.28 ms, 99.995% iCache hit)` and `8.1 fps (123.76 ms, 99.993% iCache hit)`.

## Validation
- **Source & docs written:** `firmware/minespclone/world.h`, `firmware/minespclone/renderer.h`, `nosdk8266/shim/Arduino.h`, `nosdk8266/shim/LovyanGFX.hpp`, `.github/workflows/static.yml`, `docs/ESP8266_TARGETS_AND_TOOLING.md` (Section 7), `docs/DEVELOPMENT.md`.
- **Host tests:** `bash tests/ui/run.sh` passed (0 failures across UI goldens, residency, shade, and `texel_cache_test`).
- **Firmware compile:** `MAIN_MHZ=160 FLASH_MHZ=40 ./nosdk8266/build-nosdk.sh` succeeded (`IRAM 5,276 B`, `DRAM 10,760 B`, `IROM 387,524 B`). Arduino ESP8266 and `nonos8266` compiles not run in this VM (no Arduino core installed); no `IRAM_ATTR` functions were expanded.
- **Emulator run:** booted and benchmarked all 4 renderers in `esp8266emu` with ST7735 128×128 visual verification (2026-12-19 19:50 WITA (UTC+08:00)).
- **Hardware:** not run or validated on physical ESP8266 hardware yet.

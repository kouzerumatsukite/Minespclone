---
title: Profiler round 2, IRAM tiers for nosdk8266 and nonos8266
summary: IRAM tiers (tier 2 nonos8266 + nosdk8266, tier 3 nosdk8266 only; template instances through linker lists), buffered UART logs and a 40 MHz TFT clock on the bare-metal builds, nonos8266 image header follows FLASH_MHZ, fewer display calls per frame on all builds, a fixed nonos8266 cache thrash, /tp on nonos8266/Arduino and the Demo mode start fixed. espemu against main V64am, Vertical Sweep TFT: nosdk8266 17.4 → 19.9, nonos8266 17.5 → 19.3, Arduino 17.1 → 17.9 fps; not flashed.
---
Second profiler-guided pass, this time on all three ESP8266 builds (Arduino ESP8266 core 3.1.2, `nonos8266`, `nosdk8266`), with espemu's CPU profiler and a per-address flash iCache miss histogram (`tools/espemu-missprof.patch`), symbols from each build's ELF (the same files the Pages CI now zips beside the firmware).

## What changed

- **IRAM tiers** (`firmware/minespclone/iram_tiers.h`, `iram_tier2.ld`, `iram_tier3.ld`). Tier 1 is `IRAM_ATTR` / `ENGINE_IRAM` (every build; the Arduino build has about 50 B of IRAM left). `IRAM_TIER2` puts a function in IRAM on `nonos8266` and `nosdk8266`, `IRAM_TIER3` on `nosdk8266` only; on other builds they expand to nothing. `IRAM_TIER=1|2|3` on `build-nosdk.sh` / `build-nonos.sh` (and the `.bat` files) overrides the level for A/B runs (defaults: nosdk8266 3, nonos8266 2).
  - GCC drops section attributes on function templates: `traceRaySpecialized<>` and `renderStripsSpecialized<>` were marked `ENGINE_IRAM` but sat in flash on **every** build. Template instances are therefore listed by section name in `iram_tier2.ld` / `iram_tier3.ld`; the build scripts copy the files up to the build's tier into `$OUT_DIR/iram_tiers_local.ld`, which `minespclone_nosdk.ld` INCLUDEs (and `build-nonos.sh` inserts into the SDK's IRAM `.text` section).
  - Tier 2: `hddaSkipCube`, `cubeExit8`, `cubeCount8`, `hddaEmptySize`, `getRingColumn`, `sweepShade` / `sweepShadePal`, `sweepDelta`, `blendSkyFog`, `texelCacheSlow`, `resTouchSlot`, `resColumnUnknown`, the Plane Sweep voxel lambda.
  - Tier 3: `renderVerticalSweep` (with `sweepColumn` inlined), `traceRaySpecialized<fog>`, `renderStripsSpecialized<fog>` (now `noinline`, so each instance has its own section instead of sitting in `engineRenderViewport`), `renderPlaneSweepSoA<true,1>`, `renderPlaneSweepAoS<true,1>` (default plane width).
- **nonos8266 cache thrash:** `subchunkGetVoxel()` (outlined by `-Os`), `sweepShade()` and the Vertical Sweep loop landed on the same iCache set (three lines, two ways): 1.3 M misses in 9.5 s. `subchunkGetVoxel()` is now always inlined and `sweepShade()` is tier 2.
- **nonos8266 flash clock:** the NONOS SDK's flash routines rewrite SPI_CTRL from the image header after about 300 ms, so the CI's `--flash_freq 40` header ran `FLASH_MHZ=80` builds at 40 MHz. The header now follows `FLASH_MHZ` (`.github/workflows/static.yml`, `tools/builder_server.py`, AGENTS.md). `ESP.getFlashChipSpeed()` on both bare-metal shims reports `FLASH_MHZ` instead of a fixed 40 MHz (the boot line).
- **UART TX ring** (`nosdk8266/nosdk_boot.c`, `nonos8266/nonos_boot.c`): logging busy-waited on the 128 B TX FIFO (~600 B/s of `[FPS]`/`[RESIDENCY]`/`[POOL]` lines, 4–9 % of frame time). Bytes now go through a 1 KB RAM ring drained by `nosdk_uart_pump()` from `putc`, `yield()`/`esp_yield()` (`platformYield`) and the main loop; `Serial.flush()`, restarts and `abort()` drain it. A full ring still waits, so nothing is dropped.
- **TFT clock on the bare-metal shim** (`nosdk8266/shim/LovyanGFX.hpp`): the HSPI clock comes from the panel bus's `freq_write` (`LCD_SPI_FREQ`, 40 MHz, as LovyanGFX uses on the Arduino build) instead of about 20 MHz. `hspiWait()` was 10–22 % of the frame.
- **Display calls per frame** (all builds): game pixels go through `platformLcdPixels()` (`setWindow` + `writePixels`) instead of `pushImage()`, and the renderers hold one display transaction for up to 8 lines / columns (`renderPixels()` / `renderPixelsClose()`, closed before every `platformYield()`). On the Arduino build every `startWrite()` re-ran `SPIClass::setFrequency()`, and `pushImage` → `writeImage` → `Panel_LCD` was among the top flash-miss paths.
- **Fixes found while scripting the benchmark:** `/tp` parses its numbers by hand (the nonos8266 and Arduino libc have no float `scanf`, so `/tp` always answered "ERR usage" there); Demo mode Auto compares `now - last_input_ms` signed (a `/tp` in the same frame wrapped it and started the demo at once) and counts its 12 s from the world start (a world started more than 12 s after the last gameplay input opened in the demo).
- **Tools:** `tools/espemu_renderer_bench.py` (menus by `[UI]` page lines, `/set player freefly true` + `/tp` + `$L` for a fixed camera, `$R:0..3`, CPU profile and miss histograms per renderer) and `tools/espemu_missrep.py`; `tools/espemu-missprof.patch` adds the `missprof on|off|reset|dump` stdin command to espemu.

## Measurements on V64ag (espemu `14660d4` + missprof patch, 160 MHz, flash 80 MHz unless noted, Riverlands new world, camera `/tp 26.5,21,14.5`, `$L:3142,-300`, 12 s per renderer, average of `[FPS]` after 2.5 s; emulator only, not hardware)

Same picture before and after in every pair (checked on the screen captures; only clouds and HUD differ). "Before" = main V64ag with only the `/tp` and Demo mode fixes, so the camera holds; nonos8266 "before" uses the CI's 40m header.

| ST7735 128×128, fps | HDDA | V-Sweep | Plane SoA | Plane AoS |
|---|---:|---:|---:|---:|
| nosdk8266 before → after | 9.5 → 10.1 | 18.2 → 20.7 | 7.4 → 7.8 | 8.0 → 8.4 |
| nonos8266 before (40m header) → after | 9.7 → 10.3 | 16.3 → 20.5 | 7.0 → 7.5 | 8.0 → 8.4 |
| Arduino ESP8266 before → after | 9.3 → 9.4 | 16.3 → 19.1 | 6.8 → 7.0 | 6.8 → 8.3 |

| SSD1306 only (I2C 13/12), fps | HDDA | V-Sweep | Plane SoA | Plane AoS |
|---|---:|---:|---:|---:|
| nosdk8266 | 12.6 → 12.8 | 19.1 → 19.5 | 10.4 → 10.5 | 11.1 → 11.1 |
| nonos8266 (40m header before) | 12.8 → 12.9 | 17.5 → 19.3 | 9.9 → 10.1 | 11.0 → 11.1 |
| Arduino ESP8266 | 13.8 → 13.5 | 21.4 → 21.5 | 10.5 → 10.4 | 10.4 → 11.9 |

Flash iCache code misses per 9.5 s window (TFT, before → after): nosdk8266 HDDA 89 k → 30 k, V-Sweep 163 k → 62 k; nonos8266 V-Sweep 282 k → 141 k (1.3 M with the first spawn view); Arduino V-Sweep 519 k → 267 k, Plane AoS 374 k → 97 k.

What the frame is now (CPU profiler, after): HDDA is `traceRaySpecialized` 39 % + `hddaSkipCube` 35 % on every build; V-Sweep is `renderVerticalSweep` 70 % (bare-metal `hspiWait` 12 %); Plane Sweeps are the sweep body 68–72 % + `cubeExit8` 9–10 %. The renderers are now CPU-bound, so more IRAM would not buy more on these views.

### Rebased on main V64am

The work was measured on V64ag and then rebased on V64am (renderer changes there: palette shading, `WORLD_H_CONST` gone). The same bench against V64am with only the `/tp` and Demo mode fixes (both builds with an 80m nonos8266 header):

| ST7735 128×128, fps | HDDA | V-Sweep | Plane SoA | Plane AoS |
|---|---:|---:|---:|---:|
| nosdk8266 V64am → this | 9.2 → 10.0 | 17.4 → 19.9 | 7.2 → 7.5 | 7.7 → 8.2 |
| nonos8266 V64am → this | 9.8 → 10.3 | 17.5 → 19.3 | 7.0 → 6.8 | 7.7 → 8.1 |
| Arduino ESP8266 V64am → this | 9.5 → 9.6 | 17.1 → 17.9 | 6.8 → 6.9 | 7.8 → 8.0 |

nonos8266 Plane SoA is the one loss: after the rebase a hot loop line of `renderPlaneSweepSoA<true,1>` (flash, about 4.3 KB, too big for the 1 KB of nonos IRAM left) and the literal-pool line its `l32r` loads land in the same iCache set, so they evict each other (233 k data misses in 9.5 s instead of 16 k). This depends on where the linker puts things and moves with any code change, like the V-Sweep thrash fixed above.

Sizes on V64am (160 MHz), main → this: nosdk8266 IRAM 5,292 → 28,624 B, DRAM 12,072 → 13,120 B, IROM 383,684 → 362,716 B; nonos8266 IRAM 29,064 → 31,732 B (1,036 B left), static DRAM 44,640 → 45,640 B, IROM 673,732 → 673,172 B; Arduino ESP8266 IRAM 32,739 → 32,731 B, IROM 828,716 → 830,844 B.

Sizes on V64ag (160 MHz): nosdk8266 IRAM 5,276 → 27,616 B, DRAM 10,760 → 11,808 B (UART ring), IROM 387,764 → 368,268 B. nonos8266 IRAM 29,044 → 31,936 B (832 B left), static DRAM 43,280 → 44,328 B. Arduino ESP8266 IRAM 32,719 → 32,715 B, static RAM 45,692 → 45,700 B, IROM 834,300 → 836,620 B.

## Validation
- host tests (on the V64am rebase): `bash tests/ui/run.sh` passes (rc 0; the UI mock gains `setWindow` / `writePixels`); `nosdk8266/test_flash_fs.cpp` passes.
- firmware compile (V64ag and the V64am rebase): nosdk8266 (Debian xtensa 13.2, picolibc), nonos8266 (core 3.1.2 toolchain, NONOSDK22x_190703), Arduino ESP8266 core 3.1.2 (`d1_mini:xtal=160,eesz=4M2M,vt=flash`, LovyanGFX 1.3.1, ESPAsyncTCP 2.0.0, ESPAsyncWebServer 3.12.1); the `.bat` scripts were edited but not run (no Windows here).
- emulator: espemu `14660d4` (+ missprof patch), ST7735 and OLED-only, all 4 renderers on each build, camera position checked with `/set chunks status` before and after every renderer.
- hardware: not flashed. Worth checking on the board: the 40 MHz TFT clock on bare metal (the Arduino build already uses it), the nonos8266 80m header, and that logs still arrive whole.

## Left for later
- Arduino picture is rotated 180° against the bare-metal shims in espemu (shim MADCTL table `{C8,A8,08,68}` vs LovyanGFX rotation 2); one of them is wrong on the real panel; not changed here.
- Arduino ESP8266 builds with a 40 MHz flash clock (`board_build.f_flash = 40000000L`); 80 MHz would roughly halve its remaining miss stalls but needs a hardware check.
- Bare-metal `hspiWait` is still 12 % of V-Sweep: the column is pushed after it is drawn; overlapping the push with the next column would hide most of it.
- Parked LEST ideas (ray hit hints, partial OLED flush) not started; HDDA is now CPU-bound in `traceRaySpecialized` / `hddaSkipCube`, which is where ray hit hints would help.
- nonos8266 Plane SoA cache-set clash after the rebase (above); a fix would be to keep that loop's literals beside it or to move the function once IRAM allows.
- `MMU_4816=1` (48 KB IRAM, 16 KB cache) on nonos8266 not measured.

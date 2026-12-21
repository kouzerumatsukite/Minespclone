# Surface binary and sparse exceptions

Host experiment for [the design](ENGINE_EXPERIMENTS_DRAFT.md#surface-binary-and-sparse-exceptions). Baseline revision `cae15fa5a4e6e4eda68d153176a5ca1dc53af416`. Firmware, settings and save formats remain unchanged.

## Format and checks

The host prototype uses two 120 B layouts in `tests/cpp/surface_binary_survey.h`. Both retain the 22 B occupancy summaries and two 8-bit material IDs. Ordinary binary stores per-voxel selectors and up to 14 solid overrides. Surface binary stores true column occupancy, a top-material flag per column and up to 11 solid overrides. Overrides are sorted 17-bit entries. Byte 119 holds the mode and count. Zero overrides skips the search.

A tree can bury grass beneath wood. The surface record keeps both the buried grass and the new wood as overrides, then restores the grass surface flag when wood is removed. Caves and gaps remain exact. Candidates are chosen by minimizing mismatches, preferring ordinary on ties. Known air, direct 5+3 inline slabs and exact binary take precedence.

Checks cover all 512 voxels and engine hierarchy summaries, synthetic IDs through 255, 11/12 and 14/15 boundaries, first and last indices, invalid counts, duplicate indices, unsupported IDs, air overrides, removal of a last block, sibling preservation, failed allocation and save, and raw region save/reload. Replacement records are staged before ownership changes in the transaction check.

## Fixed trace

R0, nine presets, seeds 1 and 42. The same source frames feed all modes. Two-bit tags and four reserved pairs are held constant. The metadata costs 81 B at 9×9 and 144 B at 12×12, leaving 75 and 211 whole 240 B pairs within the original budgets. Occupied bytes include metadata and exclude unused pool capacity.

| Mode | 9×9 average occupied B | 12×12 average occupied B |
| --- | ---: | ---: |
| Direct 5+3 and exact binary | 13,809 | 37,839 |
| Surface without overrides | 13,369 | 36,598 |
| Ordinary with overrides | 13,206 | 36,121 |
| Both with overrides | 12,834 | 35,003 |

Both modes save approximately 974 B and 2,837 B per frame against baseline. At 12×12, Mountains leads the sparse increment over surface-only, followed by Desert. The respective 2.82 MB and 2.38 MB are sums of repeated frame samples, not resident RAM. The survey prints exclusive tiers per preset, packed/extended conversions, override histograms, fallback reasons, missing samples, promotion counts and allocation peaks.

At 12×12, ideal savings summed over the R0 frames and both seeds were as follows. The second column compares both codecs with baseline. The third compares both codecs with surface-only.

| Preset | Versus baseline | Sparse increment |
| --- | ---: | ---: |
| Mountains | 5,488,800 B | 2,824,200 B |
| Desert | 2,870,520 B | 2,375,880 B |
| Hills | 3,222,840 B | 2,154,840 B |
| Riverlands | 2,867,280 B | 1,549,320 B |
| Snowlands | 2,602,320 B | 998,280 B |
| Mixed | 2,362,920 B | 926,880 B |
| Plains | 2,328,720 B | 1,396,680 B |
| Ocean | 7,680 B | 6,480 B |
| Superflat | 480 B | 240 B |

## Live host model

The shadow streamer generates exact source data for the moving window and feeds successful allocations back into subsequent frames. It uses the R0 camera route, four load attempts per frame after warmup, a four-pair reserve, approximate view ranking and 45 sampled rays. The model uses the protection bounds and previous-ray demand. It evicts only lower-ranked residents and retains old ownership until a replacement fits. It treats occupied voxels as ray hits and known air as available. The route stays fixed across modes. This is a host model of streaming, with simplified cone, visibility and eviction behavior.

| Window | Baseline exact/frame | Both exact/frame | Gain | Bubble misses, both | Mean ray distance before/after turn, baseline → both |
| --- | ---: | ---: | ---: | ---: | --- |
| 9×9 | 86.50 | 91.65 | 5.15 | 0 | 14.96/17.43 → 14.96/17.46 |
| 12×12 | 220.38 | 235.93 | 15.54 | 0 | 16.99/21.58 → 16.99/21.59 |

The extra residents produced little change in sampled visible distance. These results do not measure real frame time or physical hardware.

## Decoding cost

Standalone Xtensa GCC 10.3.0 and espemu at `ee14754b810831c3d0653feea3fe44dc14907279`. Three runs per placement agreed. Synthetic lookup includes loop and call overhead. Warm flash results were similar.

| Codec | 0 overrides | 3 overrides | Maximum |
| --- | ---: | ---: | ---: |
| Ordinary, IRAM cycles/op | 34.0 | 95.7 | 305.9 (14) |
| Surface, IRAM cycles/op | 39.9 | 101.6 | 255.8 (11) |

The standalone IRAM image uses 1,460 B IRAM, 264 B initialized DRAM and 724 B BSS. The flash image uses 592 B IRAM and 896 B mapped flash, with the same DRAM. Stack watermark was 148 B. These are benchmark sizes, including its boot code and test data.

Host p95 lookup times in ns for 0/3/max overrides were 4.3/12.1/68.8 ordinary and 5.1/12.9/33.6 surface. Host edit and rebuild p95 in ns were 7,600/11,800/29,000 and 7,900/19,900/22,400 respectively. These timings include host classification and staging and depend on the host compiler and machine.

Keep the zero-override fast path and ordinary-on-tie rule. The full override lists can be expensive for repeated ray reads. A device prototype should measure actual ray distributions and frame time before selecting a cap. Physical board, full-game link, and device allocator integration remain untested.

The codec checks, full fixed trace, live model and standalone emulator checks passed. The repository UI and C++ scripts stopped on filesystem tests under native Windows executables using POSIX shell commands. The same log-limit and flash-full failures reproduced on the unchanged baseline. Full Linux CI validation remains pending.

## Reproduce

Build `tests/cpp/subchunk_kinds_survey.cpp` with `g++ -std=gnu++17 -O2 ... -lm`. Run `surface-check`, `surface`, `surface-live` and `surface-bench` from a fresh scratch directory. The survey clears its local `saves` directory.

Build the standalone emulator images with `python tests/esp8266_cutoff/build.py --surface --prefix xtensa-lx106-elf- --out surface-build`. Run `python tests/esp8266_cutoff/run_surface.py --emu /path/to/esp8266emu --build surface-build`.

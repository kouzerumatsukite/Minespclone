# R55 vs sorted R64 vs bank-local R64 on emulated LittleFS (#156)

Production defaults unchanged. All numbers are **espemu evidence** (ESP8266 NoSDK, actual LittleFS v2.9.3 on a disposable 4 MiB emulated flash image). The emulator models flash program/erase as instant, so no board timing, wear or power-cut claim is made.

Layouts: **R55** (a3af8cbc, 4 banks per 128 blocks), **R64S** sorted whole-region R64 (21879330), **R6B1** (dbaa7cae) and **R6B2/8, R6B2/16** (111e5868) bank-local R64 in one region file. One firmware, one trace, one durability policy: edits append, flush and close (file sync) and are read back decoded; every layout ends with a separate reboot that verifies all 128 latest records. Hills preset 2 seed 2, height 128, 128 distinct keys from the seed-42 permutation (compile-time checked), k%17==0 records are explicit air.

## Reproducibility of earlier results (Linux, GCC 10.3.0 newlib toolchain)

- #152 corrected harness (1573bca): `docs/benchmarks/luna_156_rerun_of_152.csv` equals the published CSV in all 136 rows and all columns, timing included.
- #151 pilot (a3c54e6): `luna_156_rerun_of_151.csv` equals the published CSV in every counter column (file calls, block reads/programs/erases/syncs, bytes, heap, stack, resident). Cycle counts differ by about 1-3% because the toolchain libc differs (Windows toolchain vs the Linux Arduino-core 3.1.0 toolchain).

## 512-edit pilot, all five layouts (ms at 160 MHz, p50 / p95 / worst)

| phase | R55 | R6B2_8 | R6B2_16 | R6B1 | R64S |
|---|---:|---:|---:|---:|---:|
| hills_build | 10.40 / 35.28 / 44.41 | 29.30 / 65.39 / 70.31 | 29.41 / 67.06 / 72.71 | 37.70 / 84.50 / 107.96 | 19.57 / 25.77 / 29.67 |
| hills_cold_one | 11.55 / 12.20 / 12.20 | 4.13 / 4.51 / 4.51 | 7.20 / 8.15 / 8.15 | 4.53 / 4.82 / 4.82 | 12.44 / 12.57 / 12.57 |
| hills_cold_four | 45.22 / 45.44 / 45.44 | 15.92 / 16.02 / 16.02 | 29.01 / 29.11 / 29.11 | 17.53 / 17.63 / 17.63 | 19.36 / 19.45 / 19.45 |
| hills_warm | 10.52 / 12.20 / 12.21 | 3.91 / 4.30 / 4.30 | 6.98 / 7.94 / 7.94 | 4.27 / 4.49 / 4.56 | 2.28 / 2.38 / 2.40 |
| interleaved_512 | 18.72 / 44.86 / 51.37 | 99.25 / 154.13 / 189.98 | 90.56 / 140.85 / 177.48 | 229.16 / 379.49 / 430.03 | 19.69 / 26.34 / 30.44 |
| long_cold_one | 13.17 / 16.13 / 16.13 | 4.28 / 5.67 / 5.67 | 7.53 / 9.20 / 9.20 | 4.78 / 4.88 / 4.88 | 37.44 / 37.53 / 37.53 |
| long_cold_four | 55.36 / 55.50 / 55.50 | 18.05 / 18.19 / 18.19 | 30.71 / 30.89 / 30.89 | 18.01 / 18.18 / 18.18 | 44.36 / 44.47 / 44.47 |
| compact_first | 3752.10 / 3752.10 / 3752.10 | 652.57 / 652.57 / 652.57 | 998.30 / 998.30 / 998.30 | 763.18 / 763.18 / 763.18 | 2303.71 / 2303.71 / 2303.71 |
| compact_cold_one | 18.91 / 20.32 / 20.32 | 5.79 / 5.93 / 5.93 | 7.41 / 7.51 / 7.51 | 6.24 / 6.46 / 6.46 | 7.53 / 7.58 / 7.58 |
| restart_cold_one | 19.19 / 19.31 / 19.31 | 8.73 / 8.87 / 8.87 | 8.72 / 8.82 / 8.82 | 7.39 / 7.62 / 7.62 | 8.64 / 8.69 / 8.69 |

## Full 4,096-edit interleaved trace (ms, p50 / p95 / worst)

| phase | R55 | R64S | R6B1 | R6B2_8 | R6B2_16 |
|---|---:|---:|---:|---:|---:|
| hills_build | 10.29 / 34.57 / 43.58 | 18.94 / 25.26 / 29.26 | 35.24 / 61.14 / 68.88 | 28.98 / 39.05 / 43.06 | 28.74 / 37.75 / 40.82 |
| hills_cold_one | 11.38 / 11.99 / 11.99 | 12.12 / 12.25 / 12.25 | 4.69 / 4.98 / 4.98 | 4.98 / 5.38 / 5.38 | 5.45 / 6.41 / 6.41 |
| hills_cold_four | 44.50 / 44.72 / 44.72 | 18.69 / 18.78 / 18.78 | 18.18 / 18.28 / 18.28 | 19.37 / 19.46 / 19.46 | 22.01 / 22.11 / 22.11 |
| hills_warm | 10.36 / 11.99 / 11.99 | 2.16 / 2.27 / 2.29 | 4.43 / 4.65 / 4.73 | 4.77 / 5.16 / 5.16 | 5.23 / 6.20 / 6.20 |
| interleaved_4096 | 33.93 / 62.77 / 84.82 | 19.35 / 25.81 / 30.52 | 1465.39 / 2964.97 / 3140.94 | 604.27 / 1308.17 / 1411.59 | 540.57 / 1193.67 / 1274.99 |
| long_cold_one | 53.37 / 64.17 / 64.17 | 296.93 / 297.11 / 297.11 | 5.69 / 5.78 / 5.78 | 6.21 / 7.26 / 7.26 | 6.54 / 8.64 / 8.64 |
| long_cold_four | 209.66 / 209.75 / 209.75 | 303.70 / 303.90 / 303.90 | 21.52 / 21.71 / 21.71 | 24.74 / 24.98 / 24.98 | 27.32 / 27.51 / 27.51 |
| compact_first | 3888.35 / 3888.35 / 3888.35 | 2213.56 / 2213.56 / 2213.56 | 921.26 / 921.26 / 921.26 | 888.95 / 888.95 / 888.95 | 883.54 / 883.54 / 883.54 |
| compact_cold_one | 18.62 / 20.14 / 20.14 | 7.37 / 7.54 / 7.54 | 7.14 / 7.31 / 7.31 | 7.01 / 7.18 / 7.18 | 7.06 / 7.35 / 7.35 |
| restart_cold_one | 20.38 / 21.96 / 21.96 | 8.51 / 8.68 / 8.68 | 7.88 / 8.05 / 8.05 | 7.75 / 7.92 / 7.92 | 7.81 / 8.09 / 8.09 |

All five layouts completed 4,096 edits and passed the separate reboot verification.

Raw counters, heap and stack are in the CSVs. Key 4,096-edit counters (interleaved phase): R55 40,200 block programs / 4,424 erases; R64S 40,178 / 4,425; R6B1 7,960,984 / 501,385; R6B2/8 3,349,318 / 213,173; R6B2/16 3,010,096 / 191,927.

## Findings

- Bank-local lookups win cold reads: one-key cold read 5.0 ms (R6B2/8), 4.5 ms (R6B1) vs 11.4 ms (R55) and 12.1 ms (R64S) on the sparse Hills set. After the 4,096-edit log it is 5.7 ms (R6B1), 6.2 ms (R6B2/8) vs 53 ms (R55) and **297 ms (R64S)**. R64S scans the whole 128-block log for each cold lookup (67,584 records scanned over 16 lookups), so it needs a checkpoint or locator to scale.
- Bank-local durable edits cost far more: p50 1,465 ms (R6B1), 604 ms (R6B2/8) and 541 ms (R6B2/16) vs 34 ms (R55) and 19 ms (R64S), with p95 above 1.2 s. Block programs are about 198x (R6B1), 83x and 75x R55, erases about 113x, 48x and 43x. Two file syncs per edit vs one. The emulator charges no program/erase time, so real flash would be worse.
- R64S has the flattest edit latency (19.4 ms p50, 25.8 ms p95) and best warm lookup (2.2 ms), and the fastest restart among non-banked formats after compaction, but the worst cold read once a long log exists.
- Compaction: R55 3.89 s, R64S 2.21 s, R6B1/R6B2 0.88-0.92 s (one sample each).
- Budget: R55 cache is 664 B (2 entries). R64S allocates 1,144 B of index at two entries (824 B live after churn) and R6B2/R6B1 store plus scratch is 1,252 / 1,240 B with a modeled working peak of 2,212 / 2,112 B. **All R64 variants exceed the 664 B reference budget** (the 1,536 B ceiling from #152 is respected). Total-RAM equal-peak runs remain open.
- Heap low-water mark falls from about 67.4 KB at 512 edits to about 53.1 KB at 4,096 edits for every layout including R55, so it is a harness or allocator trend not a layout cost.

Decision: bank-local lookup gains do **not** justify the measured write and compaction costs on this evidence. Keep R55 as the default. A cheaper locator publication (fewer block programs per edit) or a checkpointed R64S would be the next experiments. Physical flash timing and power-cut recovery remain unmeasured.

## Emulator and allocator changes

- espemu ee14754 plus `tools/luna_espemu_stop.patch` (stop-path fix and flash export on exit), built natively with `gcc -O3` on Linux.
- Same instrumented first-fit allocator bridge (`tools/luna_newlib_bridge.cpp`). Toolchain: earlephilhower esp-quick-toolchain 3.1.0-gcc10.3 (GCC 10.3.0, newlib), with empty overrides of the toolchain `sys/pgmspace.h`, `sys/string.h` and `sys/stdio.h` (they clash with the NoSDK shim; PGM_P typedef kept).
- New: `tools/luna_lfs_three.cpp` (adds R64S as mode 4 to the banked harness), `tools/luna_run_three.py`, `LUNA_ONLY_MODE` build option for one layout per emulator process, `tools/luna_156_summarize.py`.

## Reproduce

```sh
export LUNA_C_LIB=<toolchain>/xtensa-lx106-elf/lib LUNA_LONG_EDITS=512   # or 4096
python3 tools/luna_build_lfs.py <toolchain>/bin <dir with include/sys stubs> build/l156 tools/luna_lfs_three.cpp
python3 tools/luna_run_three.py espemu/build/esp8266emu <toolchain>/bin/xtensa-lx106-elf-nm build/l156
# one layout per process: LUNA_ONLY_MODE=0..4 (0 R55, 1 R6B2/8, 2 R6B2/16, 3 R6B1, 4 R64S) for both build and run
```

## Rerun with measured flash latency (esp-emu-gui a5c78a2)

The tables above use espemu ee14754 **without flash write/erase delays**. esp-emu-gui main a5c78a2 (PR 75) models measured flash timing (`--flash-latency on`, default on). Same firmware images, same trace and counters (every non-timing column is identical, old emulator vs new, one layout per process); only cycles change. 512-edit pilot, p50 ms, old -> new: durable edit R55 18.8 -> 86.7, R64S 18.9 -> 88.7, R6B1 224.8 -> 1,539.9, R6B2/8 95.2 -> 659.6, R6B2/16 85.9 -> 592.7. One-key cold read after the log: R55 13.2 -> 21.8, R64S 37.0 -> 48.8, R6B1 4.9 -> 8.2, R6B2/8 5.1 -> 8.3. Compaction: R55 3.76 -> 6.43 s, R64S 2.14 -> 3.62 s, R6B1 0.78 -> 1.94 s, R6B2/8 0.74 -> 1.59 s. Raw: `docs/benchmarks/luna_156_flashlat_512.csv`. The edit-cost gap between bank-local R64 and R55 widens from 5-12x to 7-18x. The 4,096-edit rerun is recorded in the issue thread.

Full 4,096-edit rerun with flash latency (esp-emu-gui a5c78a2, all five layouts passed reboot verification, `docs/benchmarks/luna_156_flashlat_4096.csv`), durable edit p50 / p95 ms: R55 123 / 219, R64S 98 / 167, R6B1 9,882 / 19,795, R6B2/8 4,069 / 8,772, R6B2/16 3,640 / 7,980. Cold read after the log: R55 90, R64S 420, R6B1 9.6, R6B2/8 10.5, R6B2/16 10.8. Compaction (s): R55 6.77, R64S 3.89, R6B1 2.44, R6B2 2.1.

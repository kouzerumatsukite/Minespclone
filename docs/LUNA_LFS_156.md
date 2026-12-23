# Equal-memory LittleFS and interruption tests

Experimental follow-up to [#156](https://github.com/kouzerumatsukite/Minespclone/issues/156). Production formats and defaults are unchanged. R55 remains the recommended default. Bank-local reads improve substantially, but interleaved durable edits incur much greater block traffic and latency.

## ESPemu measurements

All times below are emulated milliseconds at 160 MHz, p50 / p95 / worst. Raw values are cycles. Hills uses seed 2, height 128, and 128 distinct keys from the pinned permutation. Cold-four reads one key per bank. The edit phase rotates among four banks for 512 acknowledged overwrites. Each compaction has one sample. R55 compacts its 16 constituent files, whereas each R64 layout compacts one region file. The second R55 compaction has no dirty data to rewrite.

| Phase | R55 | Sorted R64 | R6B2/8 |
|---|---:|---:|---:|
| build128 | 10.67 / 36.15 / 45.47 | 16.28 / 22.98 / 27.76 | 22.65 / 41.67 / 48.93 |
| cold1 | 11.74 / 12.44 / 12.44 | 10.09 / 10.22 / 10.22 | 3.56 / 3.96 / 3.96 |
| cold4 | 46.02 / 46.25 / 46.25 | 16.79 / 16.89 / 16.89 | 13.67 / 13.78 / 13.78 |
| edit512 | 19.18 / 45.94 / 52.70 | 16.43 / 23.20 / 28.44 | 92.26 / 149.27 / 170.52 |
| compact1 | 3854.14 / 3854.14 / 3854.14 | 2181.73 / 2181.73 / 2181.73 | 593.17 / 593.17 / 593.17 |
| compact2 | 48.80 / 48.80 / 48.80 | 3660.28 / 3660.28 / 3660.28 | 800.20 / 800.20 / 800.20 |

| Layout | Edit block reads | Programs | Erases | File syncs |
|---|---:|---:|---:|---:|
| R55 | 76187 | 4867 | 549 | 1024 |
| Sorted R64 | 56270 | 4867 | 549 | 1024 |
| R6B2/8 | 165532 | 57222 | 4051 | 2048 |

The raw flash is instant in this emulator. These numbers include filesystem and CPU work and do not predict physical flash latency. [HWTEST18](https://github.com/kouzerumatsukite/espemu/pull/65) measured one board and chip. The [optional latency model](https://github.com/kouzerumatsukite/espemu/pull/66) covers only specified ROM call shapes. Mixed LittleFS writes must be counted before applying those timings.

## Memory

The same firmware image and static allocation were used for all layouts. The instrumented allocator tracks reserved heap arena, including LittleFS and compaction allocations. Stack is sampled at allocator and block callbacks and phase samples relative to setup entry. We added a held allocation to each layout and calibrated the maximum observed arena plus sampled stack to **6,480 B** for all three. The held allocations were 2,112 B for R55, 496 B for sorted R64, and 1,016 B for R6B2/8. Unpadded observed peaks were 4,352 / 5,968 / 5,448 B respectively.

This is an equal *observed* peak comparison. Unsampled stack depth and ROM stack use remain unmeasured, so exact total peak equality is unverified. The common image has 640 B data and 6,024 B BSS. The custom allocator and instrumentation differ from the production allocator. The 664 B R55 reference is a cache-only budget. The sorted two-entry cache previously peaked at 1,184 B in [#152](https://github.com/kouzerumatsukite/Minespclone/blob/1573bcaed9175568eafc9d72326fc9638bd42865/docs/LUNA_LFS_152.md), above 664 B. Bank-local scratch and store together were 1,252 B in [#151](https://github.com/kouzerumatsukite/Minespclone/blob/a3c54e6f8ab76279d39f9d7a199f51c234146b32/docs/LUNA_BANKED_LFS_151.md). This run did not establish a 664 B total workspace cap.

## Sparse workload

One key, 64 overwrites, one compaction, and a fresh-boot readback per layout. These runs have no padding and are not an equal-peak comparison. Times are p50 / p95 / worst milliseconds.

| Layout | 64 overwrites | Compact |
|---|---:|---:|
| R55 | 10.00 / 15.27 / 20.42 | 953.62 |
| Sorted R64 | 15.72 / 22.31 / 27.48 | 2418.12 |
| R6B2/8 | 20.95 / 39.01 / 50.15 | 36.67 |

## Interruption and recovery

42 sampled cut-and-reboot cases passed across the three layouts. Each starts from a disposable image with 32 acknowledged keys. The guest stops before or after the first and last LittleFS block program or erase in an append or compaction. Stock espemu periodically persists the stopped flash image and the runner terminates that emulator. A fresh process checks every acknowledged key. An interrupted append may retain either the old or new value. These tests cover block callback boundaries. Partial physical page programs, torn erases and actual power removal remain untested. The R55 interruption compaction covers its selected region files. The full 4,096-edit cross-layout run remains incomplete as documented in #151.

All three 512-edit layouts also passed independent fresh-process verification of all 128 keys after compaction. Sparse verification passed for all three layouts.

## Frozen R6B1 follow-up

The original #151 R6B1 port was also tested separately. Its 128-key build and cold reads use the same trace. The interleaved phase was bounded to 64 edits after a 512-edit attempt ran for over five minutes without completing. Its edit and compaction timings therefore do not compare directly with the 512-edit table. The padded observed peak was 6,480 B with 1,064 B held aside. Fresh-process verification passed.

| Phase | R6B1 p50 / p95 / worst ms |
|---|---:|
| build128 | 30.01 / 58.97 / 77.38 |
| cold1 | 3.33 / 3.64 / 3.64 |
| cold4 | 12.68 / 12.80 / 12.80 |
| edit64 | 81.77 / 104.51 / 121.59 |
| compact1 | 608.56 / 608.56 / 608.56 |
| compact2 | 812.59 / 812.59 / 812.59 |

A further 16 R6B1 sampled interruption and reboot cases passed, for 58 total. Raw data is in [R6B1 results](benchmarks/luna_156_bank1.csv), [calibration](benchmarks/luna_156_bank1_calibration.csv), and [cuts](benchmarks/luna_156_bank1_cuts.csv).

~~~powershell
$env:LUNA_BANK_V1 = "1"
python tools/luna_build_lfs.py C:/tools/xtensa/bin C:/tools/picolibc build/bank1 tools/luna_lfs_recovery.cpp
Remove-Item Env:LUNA_BANK_V1
python tools/luna_run_bank1.py C:/tools/espemu/esp8266emu-stop.exe C:/tools/xtensa/bin/xtensa-lx106-elf-nm.exe build/bank1
python tools/luna_run_bank1_cuts.py C:/tools/espemu/esp8266emu-stop.exe build/bank1 C:/tools/xtensa/bin/xtensa-lx106-elf-nm.exe --cut-emu C:/tools/espemu/esp8266emu.exe --quick
~~~

## Reproduction

Use espemu `ee14754b810831c3d0653feea3fe44dc14907279`, the stop patch `tools/luna_espemu_stop.patch` for the clean-run executable, and an unpatched executable for cut persistence. The source ports and toolchain setup are described in [#151](LUNA_BANKED_LFS_151.md). R55 is pinned at `a3af8cbc` through `21879330`, sorted R64 at the corrected #152 revision `1573bcae`, and R6B2 at `111e5868`. The harness uses the existing device ports and does not change firmware defaults.

From PowerShell, with the tool paths set for your installation, use fresh build directories.

~~~powershell
$env:LUNA_C_LIB = "C:/tools/xtensa/xtensa-lx106-elf/lib"
python tools/luna_build_lfs.py C:/tools/xtensa/bin C:/tools/picolibc build/equal tools/luna_lfs_recovery.cpp
python tools/luna_run_equal.py C:/tools/espemu/esp8266emu-stop.exe C:/tools/xtensa/bin/xtensa-lx106-elf-nm.exe build/equal
python tools/luna_run_recovery.py C:/tools/espemu/esp8266emu-stop.exe build/equal C:/tools/xtensa/bin/xtensa-lx106-elf-nm.exe --cut-emu C:/tools/espemu/esp8266emu.exe --quick
python tools/luna_build_lfs.py C:/tools/xtensa/bin C:/tools/picolibc build/sparse tools/luna_lfs_sparse.cpp
python tools/luna_run_sparse.py C:/tools/espemu/esp8266emu-stop.exe C:/tools/xtensa/bin/xtensa-lx106-elf-nm.exe build/sparse
~~~

Omit `--quick` to sample additional interruption ordinals. The runners use disposable images and require new result directories. Raw data lives in [calibration](benchmarks/luna_156_calibration.csv), [equal peak](benchmarks/luna_156_equal.csv), [sparse](benchmarks/luna_156_sparse.csv), and [cuts](benchmarks/luna_156_cuts.csv).

## Validation limits

Host source and Python runners were checked locally. ESPemu ran the test images. No physical-board test, production firmware build, integration, or merge was performed. The recommendation remains provisional pending physical timing, partial-write fault injection, and a full-length comparison.

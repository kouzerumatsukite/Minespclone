# Bank-local R64 on emulated LittleFS

Round-two comparison for [#151](https://github.com/kouzerumatsukite/Minespclone/issues/151). Production defaults remain unchanged. The verified run is a **512-edit pilot**. The 4,096-edit attempt was stopped after R55 completed and R6B2/8 passed 1,536 edits. The longer comparison and independent reboot remain unverified. [Partial rows](benchmarks/luna_banked_lfs_151_partial4096.csv) contain only completed phases.

## Results

Emulated milliseconds at 160 MHz, p50 / p95 / worst. Each cold-four sample reads one key in each bank. Compaction has one sample. Readback comparison is timed; expected voxels are generated before the timer starts.

| Phase | R55 | R6B1 | R6B2/8 | R6B2/16 |
|---|---:|---:|---:|---:|
| hills_build | 10.54 / 36.01 / 45.29 | 38.11 / 85.93 / 109.59 | 29.67 / 66.52 / 71.47 | 29.79 / 68.27 / 74.00 |
| hills_cold_one | 11.73 / 12.40 / 12.40 | 4.60 / 4.90 / 4.90 | 4.19 / 4.59 / 4.59 | 7.34 / 8.33 / 8.33 |
| hills_cold_four | 45.91 / 46.13 / 46.13 | 17.78 / 17.89 / 17.89 | 16.16 / 16.26 / 16.26 | 29.57 / 29.67 / 29.67 |
| hills_warm | 10.67 / 12.41 / 12.41 | 4.33 / 4.56 / 4.64 | 3.97 / 4.37 / 4.38 | 7.12 / 8.11 / 8.11 |
| interleaved_512 | 18.98 / 45.76 / 52.34 | 231.20 / 382.95 / 434.47 | 100.31 / 156.00 / 192.23 | 91.44 / 142.22 / 179.72 |
| long_cold_one | 13.36 / 16.38 / 16.38 | 4.85 / 4.96 / 4.96 | 4.34 / 5.79 / 5.79 | 7.68 / 9.42 / 9.42 |
| long_cold_four | 56.18 / 56.32 / 56.32 | 18.27 / 18.44 / 18.44 | 18.37 / 18.52 / 18.52 | 31.35 / 31.54 / 31.54 |
| compact_first | 3805.99 / 3805.99 / 3805.99 | 773.72 / 773.72 / 773.72 | 661.00 / 661.00 / 661.00 | 1013.39 / 1013.39 / 1013.39 |
| compact_cold_one | 19.23 / 20.68 / 20.68 | 6.33 / 6.57 / 6.57 | 5.87 / 6.02 / 6.02 | 7.51 / 7.62 / 7.62 |
| restart_cold_one | 18.46 / 18.59 / 18.59 | 7.09 / 7.33 / 7.33 | 8.45 / 8.60 / 8.60 | 8.45 / 8.55 / 8.55 |

## Write and memory costs

| Layout | Edit file bytes, 512 | Block reads | Programs | Erases | Syncs | Min free heap | Min largest block | Max sampled stack |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| R55 | 21117 | 76027 | 4867 | 549 | 1024 | 66000 | 66000 | 5392 |
| R6B1 | 123341 | 425391 | 145266 | 9556 | 2048 | 65944 | 65552 | 5456 |
| R6B2_8 | 53709 | 209715 | 57222 | 4051 | 2048 | 65928 | 65552 | 5488 |
| R6B2_16 | 48589 | 204825 | 50788 | 3634 | 2048 | 65928 | 65552 | 5488 |

The reported heap low-water mark includes LittleFS and allocator allocations in this harness. Stack depth is sampled at allocation and block callbacks relative to setup entry, so it can miss deeper frames. It is not a measured simultaneous total peak. All modes share the same firmware image, static buffers and initially mounted filesystem; later cases inherit earlier filesystem state. A strict equal-total-peak-RAM run remains open.

The R55 cache is 664 B at two entries. R6B1 scratch plus store is 1,240 B and its modeled working peak is 2,112 B. R6B2 scratch plus store is 1,252 B and its modeled working peak is 2,212 B. The R55 modeled workspace column is unavailable (0), not a zero-byte workspace. R55 has 536 B shared read scratch and 984 B compaction workspace in addition to its cache. The 2,992 B host budget from #142 uses its own workspace model. These figures exclude some filesystem, stack and allocator overhead.

## Interpretation

Bank-local locators substantially reduce cold reads in this pilot. R6B2/8 trades more replay for smaller writes than R6B1; R6B2/16 reduces writes further and has slower cold reads than /8. Both banked formats incur two file syncs per edit versus one for R55. LittleFS block traffic amplifies locator updates heavily. Retain R55 as default while investigating publication cost and validating power-cut recovery and real flash latency. The emulator models flash program/erase time as instant.

## Method and limits

- R55 is pinned at a3af8cbc through [21879330](https://github.com/kouzerumatsukite/Minespclone/commit/218793308d846a9bbc949d608cd052d2e1851787); R6B1 is frozen at [dbaa7cae](https://github.com/kouzerumatsukite/Minespclone/commit/dbaa7cae670330abacedd2a7297da4bab2f4cf33), R6B2 at [111e5868](https://github.com/kouzerumatsukite/Minespclone/commit/111e5868e07b238ff491b9a1211560143beb5704). The device ports replace C++ library calls with equivalent C operations.
- Actual NoSDK LittleFS v2.9.3 uses a disposable 4 MiB emulated flash image. File operations and LittleFS block callbacks are counted separately. Block sync is a no-op; file flush/close invokes LittleFS sync. The local emulator stop patch is included.
- Hills preset 2 seed 2, height 128, 128 distinct keys from the seed-42 permutation. The permutation is compile-time checked. Interleaved edits rotate banks with decoded readback. Each layout verifies all 128 latest records after compaction and a separate reboot. Cold restart timings exclude boot and mount.
- The pilot uses 512 edits. The host #151/#157 reports cover 4,096 edits. A full emulated run can be built with LUNA_LONG_EDITS=4096. The attempt completed the R55 4,096-edit phase, then was stopped during R6B2/8 after 1,536 edits because of the growing runtime. No 4,096-edit cross-layout result or separate reboot verification is claimed. The partial CSV preserves the completed phases.
- Xtensa GCC 10.3.0 with picolibc headers, newlib archives and the included instrumented first-fit allocator bridge. Instrumentation adds overhead. No physical board or power-cut test was run. R55 and R64 current-format production files are unchanged.

## Reproduce

Use espemu ee14754b810831c3d0653feea3fe44dc14907279 and apply tools/luna_espemu_stop.patch from its checkout. Build the headless emulator with MSYS2 UCRT64 GCC, as described in the #152 report. Then from this checkout run in PowerShell.

```powershell
$env:LUNA_C_LIB = "C:/tools/xtensa/xtensa-lx106-elf/lib"
$env:LUNA_LONG_EDITS = "512"
python tools/luna_build_lfs.py C:/tools/xtensa/bin C:/tools/picolibc build/luna151 tools/luna_lfs_banked.cpp
python tools/luna_run_banked.py C:/tools/espemu/build/esp8266emu.exe C:/tools/xtensa/bin/xtensa-lx106-elf-nm.exe build/luna151
```

Use a fresh output directory and set LUNA_LONG_EDITS to 4096 for the full trace. The runner checks completion and independent reboot markers and exports results.csv. The partial 4,096-edit CSV was extracted from UART before stopping the emulator. Preserve UART logs for diagnosis.

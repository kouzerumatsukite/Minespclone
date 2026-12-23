# R55 and sorted R64 on LittleFS — corrected trace

Experiment for [#152](https://github.com/kouzerumatsukite/Minespclone/issues/152). **This supersedes the results in 5778de6.** Its uninitialized key array repeated one key, invalidating the N=128 comparison. The corrected harness embeds all 256 seed-42 keys from the pinned trace CSV and checks that they form a permutation.

## Results

At two entries and Hills N=128, sorted R64 improved cold/restart lookup and compaction in this workload, with larger cache allocations. These are emulated milliseconds, p50 / p95 / worst, at 160 MHz. Compaction has one sample.

| Phase | R55 | Sorted R64 |
|---|---:|---:|
| cold_lookup | 22.21 / 30.21 / 30.21 | 11.71 / 19.26 / 19.26 |
| first_edit | 33.19 / 122.99 / 122.99 | 24.17 / 116.46 / 116.46 |
| overwrites | 32.23 / 107.45 / 125.57 | 18.88 / 106.26 / 109.32 |
| warm_lookup | 14.90 / 30.67 / 31.09 | 3.92 / 11.28 / 11.49 |
| three_region_switch | 23.40 / 31.26 / 31.35 | 14.06 / 25.68 / 25.82 |
| bank_switch | 22.73 / 31.08 / 31.08 | 4.50 / 12.06 / 18.15 |
| compact | 11404.05 / 11404.05 / 11404.05 | 4197.76 / 4197.76 / 4197.76 |
| restart_cold | 60.17 / 67.72 / 67.72 | 15.18 / 22.53 / 22.53 |

The 64 overwrites used 19,043 / 546 / 70 / 128 block reads / programs / erases / syncs for R55 and 12,206 / 703 / 68 / 128 for R64. Compaction used 88,919 / 45 / 5 / 20 versus 34,813 / 29 / 3 / 5. Counts include readback validation.

## Equal cache ceiling

Both layouts were tested with 1–4 entries under a common enforced 1,536 B cache ceiling. R64 accounting includes overlapping index growth allocations. R55 reports allocated cache bytes. Filesystem buffers and compaction scratch are outside this ceiling.

| Entries | R55 peak cache | R64 peak cache |
|---:|---:|---:|
| 1 | 332 B | 1056 B |
| 2 | 664 B | 1184 B |
| 3 | 996 B | 1240 B |
| 4 | 1328 B | 1328 B |

At four entries and N=128, p50 overwrite was 25.83 ms for R55 and 20.43 ms for R64. See [raw CSV](benchmarks/luna_lfs_152.csv) for full timings and counters. The cache ceiling is not a total-RAM cap.

- R55, two entries: minimum free heap 66,992 B, minimum largest block 66,456 B, maximum sampled stack depth 2,768 B.
- R64sorted, two entries: minimum free heap 66,688 B, minimum largest block 65,112 B, maximum sampled stack depth 3,600 B.

## Method and limitations

- Baseline [a3af8cbc](https://github.com/kouzerumatsukite/Minespclone/commit/a3af8cbc8453c42f171c9679d867a8b5ab9ce20f), sorted prototype [21879330](https://github.com/kouzerumatsukite/Minespclone/commit/218793308d846a9bbc949d608cd052d2e1851787). Hills preset 2, seed 2, height 128. N counts distinct keys. Both layouts receive the same records and edits. The seed-42 permutation is compile-time checked.
- Actual LittleFS v2.9.3 through NoSDK FS and SPI flash on a disposable 4 MiB emulated image. File API and block callback counters are separate. Block sync is a no-op for this backend. Saves flush, close and decode for comparison. A separate boot verified every saved voxel. Restart timings measure 16 cold-index reads after mounting, not boot or mount latency.
- Each case includes 16 cold lookups, 16 cold first edits, 64 overwrites, 256 hot edits for N=1, 64 warm lookups, three-region and bank switching, and compaction. Counts are phase totals. Cycles divided by 160,000 give milliseconds. p50 is the lower median, p95 nearest rank.
- Windows Xtensa GCC 10.3.0, picolibc headers and newlib archives with an experimental first-fit allocator bridge. Allocator scans add timing overhead. Stack sampling can miss deeper calls. These are emulator results, with no physical board or power-cut validation.
- The local [espemu patch](../tools/luna_espemu_stop.patch) fixes a Windows stop-path crash and exports flash on exit. R55 remains the production default. A total-memory-capped run and physical flash timing remain open.

## Reproduce

Use espemu at `ee14754b810831c3d0653feea3fe44dc14907279`. Apply the patch from its checkout with `git apply <Minespclone>/tools/luna_espemu_stop.patch`. Build on Windows with MSYS2 UCRT64 GCC as follows.

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$src = Get-ChildItem src -Filter *.c | Where-Object Name -ne 'gui_sdl.c' | ForEach-Object FullName
$src += Get-ChildItem src/components -Filter *.c | ForEach-Object FullName
gcc -O3 -std=gnu11 -Isrc -o build/esp8266emu.exe @src -lm
```

From the Minespclone checkout, use a clean output directory and matching Xtensa tools and libraries.

```powershell
$env:LUNA_C_LIB = "C:/tools/xtensa/xtensa-lx106-elf/lib"
python tools/luna_build_lfs.py C:/tools/xtensa/bin C:/tools/picolibc build/luna152 tools/luna_lfs_bench.cpp
python tools/luna_run_lfs.py C:/tools/espemu/build/esp8266emu.exe C:/tools/xtensa/bin/xtensa-lx106-elf-nm.exe build/luna152
```

The runner checks completion and independent reboot markers and emits results.csv. The tested Windows linker needed the newlib bridge. Preserve UART logs for diagnosis. No production files changed.

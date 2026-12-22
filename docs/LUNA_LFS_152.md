# R55 and sorted R64 on LittleFS

Experimental results for [#152](https://github.com/kouzerumatsukite/Minespclone/issues/152). The production store and defaults remain unchanged. Keep R55 pending further review.

## Findings

At two entries, Hills N=128, sorted R64 uses less resident index memory, but durable overwrites and compaction cost more in this run. R64 restart reconstruction was faster on this route. The result supports further testing of R64 for workloads that value restart or resident memory, with compaction latency and write amplification as the main concerns.

Times below are emulated milliseconds at 160 MHz, p50 / p95 / worst. One compaction per case provides a single observation. See [raw CSV](benchmarks/luna_lfs_152.csv) for every case, phase and counter.

| Phase | R55 | Sorted R64 |
|---|---:|---:|
| Cold lookup | 23.90 / 23.90 / 23.90 | 24.40 / 24.41 / 24.41 |
| First durable edit | 29.00 / 77.41 / 77.41 | 41.10 / 90.34 / 90.34 |
| Durable overwrites | 14.79 / 60.57 / 64.52 | 24.94 / 71.90 / 76.08 |
| Warm lookup | 10.68 / 10.68 / 10.68 | 10.91 / 10.91 / 10.91 |
| Three-region switch | 22.68 / 25.50 / 25.50 | 23.13 / 27.70 / 27.70 |
| Two-bank switch | 11.34 / 11.34 / 25.41 | 11.44 / 11.44 / 27.58 |
| Compaction | 2291.87 | 5867.02 |
| Restart cold lookup | 27.22 / 27.22 / 27.22 | 22.15 / 22.15 / 22.15 |

For the 64 overwrites, R55 issued 8,870 block reads, 596 programs, 72 erases and 128 sync callbacks. Sorted R64 issued 14,805, 596, 72 and 128 respectively. Compaction issued 18,410 / 12 / 2 / 5 for R55 and 47,729 / 9 / 1 / 5 for R64. These are totals for the phase, including validation reads.

## Memory and equal-budget interpretation

Two R55 entries report 664 B of cache allocation, one reports 332 B. Sorted R64 reached 200 B live across two entries and 104 B with one entry, including its allocated cache metadata. The measured R64 allocation tracker peaked at 1,240 B and 1,144 B respectively during temporary work. These peaks include buffers and are not resident cache costs. R55's separate transient allocations are visible in heap watermarks, outside its cache byte counter.

Using the two-entry R55 resident cache as a 664 B ceiling, both tested R64 entry counts fit the observed resident index usage. The harness enforces the same **664 B cache ceiling** for both layouts, including overlapping R64 index growth allocations. The maximum observed R64 cache allocation was 200 B at two entries. Compaction scratch and filesystem allocations have separate accounting, so this ceiling does not cap total heap. Across all phases, the two-entry R55 run reached 66,992 B minimum free heap and 66,456 B largest-free-block minimum. Sorted R64 reached 67,368 B and 66,456 B. Sampled stack depths relative to setup entry reached 2,768 B and 3,600 B respectively. These are instrumented harness observations, including filesystem and allocator costs. A hard shared total-memory limit and exhaustive stack high-water measurement remain untested.

## Method and limitations

- R55 baseline [a3af8cbc](https://github.com/kouzerumatsukite/Minespclone/commit/a3af8cbc8453c42f171c9679d867a8b5ab9ce20f), sorted R64 prototype [21879330](https://github.com/kouzerumatsukite/Minespclone/commit/218793308d846a9bbc949d608cd052d2e1851787). The R55 engine and NoSDK backend are unchanged between these revisions. The experimental R64 store is ported from the #142 host harness.
- Actual upstream LittleFS v2.9.3 runs through the NoSDK FS shim and SPI flash operations on a disposable 4 MiB emulated image. The filesystem occupies 504 4 KiB sectors from sector 512. A separate mount/write/read probe passed. The build script instruments a generated copy of FS.h, counting read/program/erase/sync callbacks and byte totals. File API calls are counted separately. Block sync is a no-op in this backend, with flash operations performed synchronously.
- Hills preset 2, seed 2, 128-block height, shuffled key order from #142. N=1 and N=128, one and two entries, direct snapshots, 16 cold lookups, 16 cold first edits, 64 overwrites, 256 hot edits for N=1, 64 warm lookups, 96 three-region reads, 64 bank-switch reads, and compaction. Saves flush and close, then decode and compare all 512 voxels. A separate boot verifies every saved record and times 16 cold-index lookups. Restart samples share one boot and mount, so they exclude boot and mount latency.
- Cycles use the guest cycle counter. Convert cycles to milliseconds by dividing by 160,000. The p50 uses the lower median and p95 uses nearest rank. Counts are phase totals. Lookup and save include verification work where the harness performs it. Results are deterministic emulator observations and do not establish physical flash timing or endurance.
- The Windows build used Xtensa GCC 10.3.0, picolibc headers and matching newlib archives with the included experimental first-fit allocator bridge. Allocation and block callbacks sample stack and heap. The allocator scans its list during instrumentation, so timings and heap fragmentation differ from production. Stack samples can miss deeper calls. The bridge reports the largest free span including the unallocated heap tail.
- The upstream Windows emulator stop path crashed during this workload. The included [local patch](../tools/luna_espemu_stop.patch) stops directly and exports flash only at exit. No physical board, power-loss test, production firmware integration or partitioned R64 comparison was run.

## Reproduce

Use the experiment branch containing this report. Obtain espemu at `ee14754b810831c3d0653feea3fe44dc14907279`, apply the patch from the espemu checkout with `git apply <Minespclone>/tools/luna_espemu_stop.patch`. The tested Windows build used MSYS2 UCRT64 GCC and the following headless command in the espemu checkout. Use a clean output directory for each run.

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$src = Get-ChildItem src -Filter *.c | Where-Object Name -ne 'gui_sdl.c' | ForEach-Object FullName
$src += Get-ChildItem src/components -Filter *.c | ForEach-Object FullName
gcc -O3 -std=gnu11 -Isrc -o build/esp8266emu.exe @src -lm
```

In PowerShell from the Minespclone checkout, set the paths to your installed tools and the matching newlib library directory, then run

```powershell
$env:LUNA_C_LIB = "C:/tools/xtensa/xtensa-lx106-elf/lib"
python tools/luna_build_lfs.py C:/tools/xtensa/bin C:/tools/picolibc build/luna152 tools/luna_lfs_bench.cpp
python tools/luna_run_lfs.py C:/tools/espemu/build/esp8266emu.exe C:/tools/xtensa/bin/xtensa-lx106-elf-nm.exe build/luna152
```

The picolibc root must contain `include`; use headers compatible with the selected Xtensa toolchain. The tested Windows linker could not link the picolibc archive, hence `LUNA_C_LIB` and the bridge. The runner creates fresh flash, exports the measured image, boots it again and writes `results.csv` after checking both completion markers. The probe can be built by omitting the final source argument and run with the same emulator flags. Preserve the UART logs for diagnosis. The harness is reusable for a later partitioned-store comparison by adding a layout adapter.

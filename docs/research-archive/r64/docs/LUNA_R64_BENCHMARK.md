# R64 versus R55 host benchmark

Baseline [a3af8cbc8453c42f171c9679d867a8b5ab9ce20f](https://github.com/kouzerumatsukite/Minespclone/commit/a3af8cbc8453c42f171c9679d867a8b5ab9ce20f). Experiment for [#142](https://github.com/kouzerumatsukite/Minespclone/issues/142). All formats are disposable prototypes. No production changes or migration.

## Decision

Keep R55 as the production default. R64 can reduce cache churn and direct snapshot lookup is the lowest-byte option. Its cold log reconstruction and compaction costs, and the unmeasured device heap and LittleFS behavior, leave the equal-RAM decision open. Dense full indexing has constant-time lookup; sorted and bitmap trade allocation and insertion costs for smaller sparse indexes. In these traces, checkpoints increased first-process lookup time and write traffic. The 16- and 64-edit intervals reduced checkpoint frequency at the cost of longer replay tails. At N=128, the 2-entry full index needed 3 extra 240 B pairs for its modeled compaction peak. The bitmap fit the steady two-bank churn budget at N=128, but exceeded the same budget when compaction was included. These observations leave the production decision open.

## Method

Native Windows host, MinGW g++ C++17 -O2, binary file mode. The harness includes the pinned engine and calls the real R55 record codec, generator and region store. Bâ€“D share the same experimental R64 log, codec, snapshot and checkpoint implementation. File operations use the native backend with fflush plus _commit (fsync on POSIX) at each durable finish. Edits include a subsequent decoded readback. The native backend normally only flushes, so the harness deliberately strengthens both layouts equally. Directory durability and real power loss are not simulated.

Hills preset 2 seed 2 and preset 0 seed 42. One horizontal 4Ã—4 subchunk region, 128 blocks tall, 256 keys per R64 bank, four R55 banks of 64 keys each. The R55 files correspond to the existing 32-block banks. N counts distinct keys. Shuffled insertion order uses mt19937 seed 42; checkpoint seed 73; snapshot 17; churn 55; recovery 91; corruption 99. Exact permutations are in [trace](benchmarks/luna_r64_trace.csv). The generator starts selected keys as explicit all-air saves. Each version applies one deterministic nibble edit to the prior version; some edits may be no-ops. Both layouts receive identical raw records. Tests check all 512 voxels on reload against an independent latest-record reference.

One-entry and two-entry caches are tested. Cold lookup and first edit invalidate the index before each sample while the host filesystem remains mounted. Separate subprocesses test fresh-process first lookup and first edit. Host OS caches are not flushed. Warm reads, overwrite traces, a 4,096-edit hot key, three-region churn and 32/64/128 height controls are included. Percentiles use nearest rank; timings are microseconds. Counts in CSV are totals across samples. One compaction sample is reported per case. Checkpoint stalls are timed separately and included in edit_with_checkpoint.

## Two-entry, N=128, Hills

Timings are p50/p95/worst in Âµs. Reads and scanned records are per operation. Cold samples invalidate the index; warm samples follow the fixed shuffled route.

| Layout | Cold lookup | Reads/op | Scanned/op | First edit | Warm reads | Compact | Peak B |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A_R55 | 442.1/744.4/744.4 | 67.2 | 32.6 | 3089.5/4976.5/4976.5 | 430.9/660.9/698.3 | 272371.0/272371.0/272371.0 | 2992 |
| B_full | 418.5/804.9/804.9 | 258 | 128 | 3266.3/28082.7/28082.7 | 173.4/237.7/300.6 | 194824.9/194824.9/194824.9 | 3592 |
| C_sorted | 357.1/511.2/511.2 | 258 | 128 | 3067.1/3652.5/3652.5 | 108.5/188.9/253.8 | 132756.6/132756.6/132756.6 | 3208 |
| D_bitmap | 892.2/2660.8/2660.8 | 258 | 128 | 3566.4/4462.4/4462.4 | 240.2/335.7/442.4 | 206068.6/206068.6/206068.6 | 3120 |

## Two-entry, N=128, Preset 0

Timings are p50/p95/worst in Âµs. Reads and scanned records are per operation. Cold samples invalidate the index; warm samples follow the fixed shuffled route.

| Layout | Cold lookup | Reads/op | Scanned/op | First edit | Warm reads | Compact | Peak B |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A_R55 | 266.4/592.9/592.9 | 67.2 | 32.6 | 2667.8/4654.5/4654.5 | 224.1/507.2/657.8 | 171362.2/171362.2/171362.2 | 2992 |
| B_full | 397.5/599.1/599.1 | 258 | 128 | 3075.2/5207.0/5207.0 | 118.8/139.6/225.3 | 145643.5/145643.5/145643.5 | 3592 |
| C_sorted | 526.2/1267.2/1267.2 | 258 | 128 | 3639.8/5382.5/5382.5 | 152.2/262.2/670.4 | 179035.5/179035.5/179035.5 | 3208 |
| D_bitmap | 343.8/574.1/574.1 | 258 | 128 | 2925.1/3696.6/3696.6 | 96.1/194.0/299.5 | 135690.5/135690.5/135690.5 | 3120 |

## Snapshot access, Hills

These isolated snapshot reads omit dirty-index lookup; normal reads still check the overlay first. Known and absent keys include magic validation when the file exists.

| Access | Workload | p50/p95/worst Âµs | Reads/op | Bytes/op | Opens/op |
| --- | --- | --- | --- | --- | --- |
| R55 | snapshot_known | 290.3/469.3/717.3 | 4 | 37.9 | 1 |
| R55 | snapshot_absent | 288.3/448.6/1162.5 | 2 | 8 | 1 |
| R55 | snapshot_absent_bank | 119.7/254.0/502.9 | 0 | 0 | 0 |
| direct | snapshot_known | 261.3/333.4/483.9 | 4 | 37.9 | 1 |
| direct | snapshot_absent | 260.9/400.8/523.8 | 2 | 8 | 1 |
| direct | snapshot_absent_bank | 105.2/133.2/239.9 | 0 | 0 | 0 |
| page | snapshot_known | 290.6/359.8/580.9 | 4 | 289.9 | 1 |
| page | snapshot_absent | 301.1/453.6/546.7 | 2 | 260 | 1 |
| page | snapshot_absent_bank | 126.1/164.0/271.2 | 0 | 0 | 0 |
| table | snapshot_known | 276.3/344.7/691.1 | 4 | 1057.9 | 1 |
| table | snapshot_absent | 273.3/541.5/762.7 | 2 | 1028 | 1 |
| table | snapshot_absent_bank | 110.6/305.4/436.2 | 0 | 0 | 0 |

## Index allocation and insertion

Nominal C = 5N, D = 40 + 4N and B = 1,024 bytes per bank. The prototype grows C/D geometrically and aligns offsets. Actual host malloc usable sizes and growth peaks below include buffer capacity, excluding cache metadata. Each row inserts in seed-42 order and then replaces keys 4,096 times. The index CSV contains timing, shifts, prefix updates and allocation growths.

| N | Layout | Nominal B | Allocated B | Growth peak B | Offsets shifted | Prefix updates |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | B_full | 1024 | 1024 | 1024 | 0 | 0 |
| 1 | C_sorted | 5 | 8 | 8 | 0 | 0 |
| 1 | D_bitmap | 44 | 44 | 44 | 0 | 5 |
| 32 | B_full | 1024 | 1024 | 1024 | 0 | 0 |
| 32 | C_sorted | 160 | 160 | 240 | 239 | 0 |
| 32 | D_bitmap | 168 | 168 | 272 | 239 | 126 |
| 40 | B_full | 1024 | 1024 | 1024 | 0 | 0 |
| 40 | C_sorted | 200 | 320 | 480 | 329 | 0 |
| 40 | D_bitmap | 200 | 296 | 464 | 329 | 148 |
| 64 | B_full | 1024 | 1024 | 1024 | 0 | 0 |
| 64 | C_sorted | 320 | 320 | 480 | 926 | 0 |
| 64 | D_bitmap | 296 | 296 | 464 | 926 | 234 |
| 128 | B_full | 1024 | 1024 | 1024 | 0 | 0 |
| 128 | C_sorted | 640 | 640 | 960 | 3911 | 0 |
| 128 | D_bitmap | 552 | 552 | 848 | 3911 | 440 |
| 246 | B_full | 1024 | 1024 | 1024 | 0 | 0 |
| 246 | C_sorted | 1230 | 1280 | 1920 | 14835 | 0 |
| 246 | D_bitmap | 1024 | 1064 | 1616 | 14835 | 855 |
| 256 | B_full | 1024 | 1024 | 1024 | 0 | 0 |
| 256 | C_sorted | 1280 | 1280 | 1920 | 16253 | 0 |
| 256 | D_bitmap | 1064 | 1064 | 1616 | 16253 | 896 |

At N=40 C and D tie nominally. At N=246 D and B tie nominally. Capacity rounding changes the actual crossings. These counts exclude fixed cache keys, which are included in the sweep memory model.

## Equal budget and residency

The baseline modeled budget is 2,992 B for cache plus common scratch and compaction workspace. The common scratch estimate is 1,344 B, including RegionReadScratch, two records and one raw chunk. R55 cache allocations and R64 cache structs/buffers use host malloc usable sizes. R55 compaction adds sizeof(CompactWorkspace). R64 tracks concurrent allocated buffers and growth peaks. Stack usage, allocator headers, filesystem buffers, code and other game allocations are excluded. These are model estimates, not measured ESP heap usage. A pair is 240 B in the separate terrain pool.

The table gives the maximum modeled peak across the N sweep phases with two entries, and hypothetical extra pool pairs needed to cover a peak over budget. Temporary peak pressure does not imply permanent loss of residency. Four protected edit pairs survive only if the actual free pool can supply the extra pairs while retaining four; this harness cannot establish that on a board.

| N | A_R55 | B_full | C_sorted | D_bitmap |
| --- | --- | --- | --- | --- |
| 0 | 2008 / 0 | 2560 / 0 | 1544 / 0 | 1580 / 0 |
| 1 | 2992 / 0 | 3592 / 3 | 2576 / 0 | 2612 / 0 |
| 8 | 2992 / 0 | 3592 / 3 | 2608 / 0 | 2640 / 0 |
| 32 | 2992 / 0 | 3592 / 3 | 2728 / 0 | 2736 / 0 |
| 40 | 2992 / 0 | 3592 / 3 | 2888 / 0 | 2864 / 0 |
| 64 | 2992 / 0 | 3592 / 3 | 2888 / 0 | 2864 / 0 |
| 128 | 2992 / 0 | 3592 / 3 | 3208 / 1 | 3120 / 1 |
| 246 | 2992 / 0 | 3592 / 3 | 3848 / 4 | 3632 / 3 |
| 256 | 2992 / 0 | 3592 / 3 | 3848 / 4 | 3632 / 3 |

The one-entry sweeps in the raw files allow a separate equal-budget choice. A peak_fits value of 1 means the modeled phase fits 2,992 B. This is a phase-specific model; a configuration must fit every required phase to qualify. No measured device free-heap or largest-contiguous-block minimum is available.

## Fixed budget at N=128

For each layout, compare one and two entries against the same 2,992 B modeled ceiling, including the compaction phase. No candidate receives extra RAM in the fits column.

| Layout | Entries | Peak B | Fits | Extra pairs | Warm p50/p95/worst µs |
| --- | --- | --- | --- | --- | --- |
| A_R55 | 1 | 2660 | yes | 0 | 428.9/709.1/954.7 |
| A_R55 | 2 | 2992 | yes | 0 | 430.9/660.9/698.3 |
| B_full | 1 | 3496 | no | 3 | 105.3/130.0/157.0 |
| B_full | 2 | 3592 | no | 3 | 173.4/237.7/300.6 |
| C_sorted | 1 | 3112 | no | 1 | 113.5/159.6/191.8 |
| C_sorted | 2 | 3208 | no | 1 | 108.5/188.9/253.8 |
| D_bitmap | 1 | 3024 | no | 1 | 105.4/165.4/285.7 |
| D_bitmap | 2 | 3120 | no | 1 | 240.2/335.7/442.4 |

## Checkpoints

Full-index R64, 32 keys, 64 committed overwrites. A checkpoint is published after acknowledgement. The maintenance path validates both slots and writes a complete 1,036-byte checkpoint. Cold recovery includes locating and validating checkpoints and replaying the tail. Times are p50/p95/worst Âµs.

| Interval | Durable edit | Checkpoint stall | End-to-end edit | Cold recovery | Extra syncs | Total edit write B | Peak B |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | 2985.7/3999.7/4805.5 | â€” | 2985.9/4000.2/4805.9 | 325.1/612.5/612.5 | 0 | 2334 | 2560 |
| 1 | 2968.6/3703.1/4059.1 | 5112.9/6670.0/7092.4 | 8106.1/10149.6/10361.7 | 726.3/1060.7/1060.7 | 64 | 68638 | 6692 |
| 16 | 3044.9/15682.5/26490.5 | 6337.2/18621.0/18621.0 | 3049.3/15683.3/34404.5 | 1052.2/1285.5/1285.5 | 4 | 6478 | 6692 |
| 64 | 3777.7/23689.9/114351.0 | 7228.3/7228.3/7228.3 | 3882.8/23690.3/114351.8 | 1202.4/1751.8/1751.8 | 1 | 3370 | 6692 |

## Dense three-region churn

Three regions cycle through a cache of one or two entries. Each region starts with N distinct edits. The table shows two entries, including both populated R64 cache entries. These phase peaks exclude compaction. All one-entry results are in the dense CSV.

| N/region | Layout | p50/p95/worst us | Reads/op | Scanned/op | Peak B | Fits |
| --- | --- | --- | --- | --- | --- | --- |
| 32 | A_R55 | 462.5/864.4/1066.7 | 18.6 | 8.3 | 2008 | 1 |
| 32 | B_full | 536.9/952.5/1219.2 | 66 | 32 | 3584 | 0 |
| 32 | C_sorted | 300.2/524.9/686.7 | 66 | 32 | 1936 | 1 |
| 32 | D_bitmap | 454.6/784.8/1248.3 | 66 | 32 | 1976 | 1 |
| 128 | A_R55 | 343.6/464.4/574.2 | 65.1 | 31.5 | 2008 | 1 |
| 128 | B_full | 368.9/615.9/835.9 | 258 | 128 | 3584 | 0 |
| 128 | C_sorted | 377.2/500.8/568.9 | 258 | 128 | 3136 | 0 |
| 128 | D_bitmap | 450.6/600.9/636.5 | 258 | 128 | 2936 | 1 |
| 256 | A_R55 | 371.7/586.7/759.5 | 130 | 64 | 2008 | 1 |
| 256 | B_full | 448.8/949.6/1766.6 | 514 | 256 | 3584 | 0 |
| 256 | C_sorted | 669.8/1162.6/1475.0 | 514 | 256 | 4736 | 0 |
| 256 | D_bitmap | 526.0/603.5/679.4 | 514 | 256 | 4216 | 0 |

## Hot overwrite

One key, 4,096 durable verified edits, two cache entries.

| Layout | p50/p95/worst us | Syncs/op | Written B/op | Peak B |
| --- | --- | --- | --- | --- |
| A_R55 | 2760.8/14818.7/180063.7 | 1 | 264.5 | 2008 |
| B_full | 3114.7/4965.2/71060.1 | 1 | 264.5 | 2560 |
| C_sorted | 2881.3/4085.4/29970.5 | 1 | 264.5 | 1544 |
| D_bitmap | 2871.5/3731.1/31210.5 | 1 | 264.5 | 1580 |

## Fresh process

Eight independent process restarts per configuration, each from the same seeded files. Read and edit use separate copies. OS cache remains warm. Each sample includes index reconstruction and the first correct read or verified edit. The restart CSV adds a repetition column to the standard sweep columns.

| Layout | Interval | First lookup p50/p95/worst Âµs | First edit p50/p95/worst Âµs |
| --- | --- | --- | --- |
| A_R55 | 0 | 376.3/574.2/574.2 | 3246.5/6206.3/6206.3 |
| B_full | 0 | 420.4/523.1/523.1 | 3488.9/4464.8/4464.8 |
| B_full | 1 | 1352.4/1977.1/1977.1 | 11004.8/22556.2/22556.2 |
| B_full | 16 | 943.6/1109.0/1109.0 | 4247.3/5230.4/5230.4 |
| B_full | 64 | 1003.6/1319.0/1319.0 | 4139.7/4842.4/4842.4 |

## Repository test suites

The Windows MSYS/MinGW run of tests/ui/run.sh stopped at log-limit checks after Windows cmd rejected POSIX system commands. tests/cpp/run.sh stopped at flash-full checks. The isolated flash-full test passed when rebuilt with Windows binary mode enabled. These suites assume POSIX shell commands and binary file behavior. Production files are unchanged; the isolated benchmark explicitly sets binary mode. Full suite validation remains pending on a POSIX host.

## Recovery and limits

The harness checks all voxels after cold reload and compaction, negative coordinates, repeated keys across two banks including 0xFF, explicit air and absent records, stale backups, torn/failed writes, sync failures, rename/remove failures, checkpoint publication failures and corrupt checkpoints. It verifies acknowledged edits and accepts either old or complete new data for an unacknowledged write. A corrupt dirty record fails closed. Fault injection covers selected operation positions, including some beyond the number of operations in a case. It is not a power-cut proof.

Native file calls are not LittleFS block reads, programs or erases. No espemu or physical board run, actual free heap/largest block, stack watermark, device residency, device latency or wear measurements were available. The prototype has no production allocator integration. Validate those before choosing a format or checkpoint interval. Preserve the player protection reserve and four edit pairs in a device trial.

## Reproduction

From the experiment commit, with a C++17 compiler and Python 3. Use fresh output directories. On Windows PowerShell the environment commands below apply directly. On POSIX set the same variables with export.

    g++ -std=c++17 -O2 -DNDEBUG tools/luna_r64_bench.cpp -o luna-r64.exe
    $env:LUNA_R64_PRESET="2"; $env:LUNA_R64_SEED="2"
    ./luna-r64.exe run-hills > hills.csv 2> hills.log
    $env:LUNA_R64_PRESET="0"; $env:LUNA_R64_SEED="42"
    ./luna-r64.exe run-plains > plains.csv 2> plains.log
    $env:LUNA_R64_PRESET="2"; $env:LUNA_R64_SEED="2"
    $env:LUNA_R64_EXTRA="extended"
    ./luna-r64.exe run-extended > extended.csv 2> extended.log
    $env:LUNA_R64_EXTRA="index"
    ./luna-r64.exe run-index > index.csv
    $env:LUNA_R64_EXTRA="trace"
    ./luna-r64.exe run-trace > trace.csv
    $env:LUNA_R64_EXTRA="dense"
    ./luna-r64.exe run-dense > dense.csv 2> dense.log
    Remove-Item Env:LUNA_R64_EXTRA
    python tools/luna_r64_restart.py ./luna-r64.exe run-restart

The CSV reports aggregate opens, seeks, reads, writes, syncs, existence and size calls, bytes, scanned records, misses and checkpoints. The index microbenchmark reports insertion shifts and prefix updates separately. All timings depend on host storage and scheduling. No legacy save files are touched.

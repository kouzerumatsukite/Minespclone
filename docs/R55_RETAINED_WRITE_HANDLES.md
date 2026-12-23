# R55 retained write handles (NoSDK experiment)
2026-12-23 15:08 WITA (UTC+08:00) — CutieDot. Base V64ds, independent of the versioned segmented-overlay candidate #177.

## What changes

The ordinary R55 append path opens a dirty-region file, writes the existing MR header and compressed subchunk, flushes/syncs, and closes. Kouzy proposed keeping an active handle open until eviction, rather than reopening for every edit.

`MINESPCLONE_R55_RETAIN_WRITES=1` is an **opt-in NoSDK experiment**, not a default setting. It uses a maximum of two independent write-handle LRU slots, with internal capacity selection 0/1/2 (default 1 when compiled on). All three experimental modes use exactly the same status-returning LittleFS sync; mode 0 opens/closes every append. It does not change the R55 file format, read cache, codec, checkpoints, or the time at which the caller can acknowledge success.

- Reuse a handle for the same dirty file while it has a valid cached index. Every successful append must have returned success from `lfs_file_sync` before its offset is published or the caller is told the save succeeded. A failed write/sync closes the handle and invalidates the index; retry re-inspects the actual log.
- Evict on handle LRU/index LRU eviction, region leaving the active horizontal window, cache reconfiguration/invalidation, low heap (<8 KiB), compaction, world exit/switch, and before filesystem mutation/reset. No retained handle when the index cache is disabled. Read handles close immediately as before; unrelated subchunk evictions inside a still-active region do not close an entire region's handle.
- The NoSDK File wrapper now has a checked sync method; the ordinary void flush interface remains unchanged. Other targets have not proved a status-returning sync API, and the experiment is deliberately not enabled there.
- A successful sync is the durability boundary, not a deferred close. This does **not** batch asynchronous unacknowledged edits. Holding a handle open does not imply a reduction in LittleFS copy-on-write/program/erase operations. Compaction remains standard R55.

## Host
ASan + UBSan: 128 edits per mode, one region and two alternating regions, exact saved file bytes and cold-loaded voxels match. One active region opens 128→1, two alternating regions opens 128→2 with capacity two (capacity one thrashes). Tested cache LRU, outside-window release, low heap, cache disabled, injected write/sync failure, explicit close, compaction and world release. Existing native and batch-read regressions pass.

## Actual NoSDK ESPemu
ESP8266 160 MHz, 80 MHz flash, ESPemu 51dc3e4, measured flash delays on. Same binary and **identical saved flash image** restored before each of six cases. Serial selects mode; the same file path and edit stream are used so the allocator starts from the same flash state. 96 terrain-like compressed edits, including explicit air, exact cold-load voxel parity. Program/erase counts are measured at the real NoSDK LittleFS block-device callbacks (not inferred from file bytes). Each program callback was 256 B in this workload. Time includes sync and append work but excludes final cold parity validation. End-of-edit heap is sampled, not a transient allocation peak.

| Regions | Retained handles | Total append ms | File bytes | Opens | Syncs | 256 B programs | Sector erases | Retained heap B |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 0 | 6102.857 | 6578 | 96 | 96 | 807 | 99 | 0 |
| 1 | 1 | 5603.986 | 6578 | 1 | 96 | 807 | 99 | 440 |
| 1 | 2 | 5603.993 | 6578 | 1 | 96 | 807 | 99 | 440 |
| 2 alternate | 0 | 5875.090 | 6578 | 96 | 96 | 765 | 95 | 0 |
| 2 alternate | 1 | 5880.053 | 6578 | 96 | 96 | 765 | 95 | 440 |
| 2 alternate | 2 | 5366.701 | 6578 | 2 | 96 | 765 | 95 | 880 |

One active region saves 8.17% elapsed append time. Two alternating regions save 8.65% with capacity two; one slot gives effectively no benefit for that route. **No program/erase savings** for these per-edit synchronous streams. No extra file bytes, identical voxels. Each open handle retains 440 B heap (428 B File::Impl plus allocation overhead); all recovered on close. The opt-in static cache/control storage is 172 B (144 B entries plus 28 B controls/counters), excluding the test-only 12 B device callback counters. Raw data: [paired benchmark](benchmarks/r55-retained-write-nosdk.csv).

NoSDK test image compiles at IRAM 29,024/32,768 B, DRAM data+BSS 12,984 B, IROM 399,564 B; includes harness and counters. Real hardware has not been tested. Do not flash the disposable probe on personal data.

## Recovery test
The image creates 16 verified prior edits; cold boot verifies them, syncs edit 16 and emits ACK1, then syncs edit 17 through the same open handle and emits ACK2, finally cold-reloads both. The runner interrupts actual program/erase operations at byte prefixes, cold-boots the cut flash and requires prior edits byte-for-byte, any UART-observed acknowledgement to be present, and in-flight edits either absent or exact (then retry). This is a two-edit controlled transaction, not a repeated random route, metadata recovery, or arbitrary acknowledged-tail truncation oracle. **42/42 reached physical mutation cuts passed**, 14 operations × three cut offsets (36 programs, 6 erases). 21 cuts had observed ACK1 and recovered edit 16. 19 recovered neither in-flight edit, 21 recovered only edit 16, and 2 recovered both. Four requests beyond the final mutation were not reached and are excluded. See the [raw cut results](benchmarks/r55-retained-write-cuts.csv).

## Recommendation
Keep experimental; choose one retained handle first if workloads show edits cluster in a region and memory permits. Do not retain a second handle merely for unused capacity. The main remaining flash-amplification optimization is reducing the number of durable syncs through an explicitly defined pending-edit policy, or reducing bytes per edit with a bounded delta record. Combining with the separate #177 candidate requires an integration test and new fault matrix.

## Reproduction
```sh
g++ -std=gnu++17 -O1 -g -I. -fsanitize=address,undefined tests/cpp/r55_retained_write_test.cpp -o /tmp/r55-retained -lm
ASAN_OPTIONS=detect_leaks=0 /tmp/r55-retained
OUT_DIR=/tmp/r55-retained-probe MAIN_MHZ=160 FLASH_MHZ=80 bash tools/r55_write_handle_probe_build.sh
python3 tools/r55_write_handle_probe_run.py /path/to/esp8266emu /tmp/r55-retained-probe/app.bin /tmp/r55-retained-runs 1:0 1:64 1:after
```

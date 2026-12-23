# R55 same-bank four-subchunk read batching (research)
2026-12-23 13:20 WITA (UTC+08:00)

Kouzy requested an R55 optimization based on the append-only R64 research. R55 already appends gameplay records; this isolates its **read** overhead without changing the save format, write path, streaming order, pool or production firmware. It is not yet wired into the live loader.

## Experiment

`tools/r55_batch_read.h` reads up to four distinct keys from one 64-key physical R55 bank, with the current dirty LRU index and one file handle at a time. It groups overlay reads by file offset, reads requested snapshot index offsets with forward seeks, then reads/decodes records by offset. It uses existing shared region scratch, a reusable 256-byte raw buffer and small local descriptors; no new persistent allocation. A callback receives provisional results, in source/offset order. It must not re-enter storage or mutate the region; publish only after the entire batch succeeds. Integration must account for the consumer's staging memory and preserve scheduling, allocation, edit and lock semantics. A read/seek/open failure or malformed file returns failure without mutating disk. A genuinely torn overlay suffix is readable. The prototype intentionally refuses corrupt primary snapshots rather than automatically falling back to a potentially stale backup; if the primary is absent, a verified backup is eligible.

## Actual NoSDK LittleFS / espemu

Firmware based on `b5ee80b` (V64do), GCC 12.2.0, picolibc 1.8.10; espemu `a5c78a2` with the same implementation and a compile-only standard-library include (GCC 14 rejects missing declarations in spi0_flash.c). CPU 160 MHz; flash 80 MHz. Two disposable identical starting images, explicit flash latency off/on; each creates a 48-key base snapshot and appends 0/32/128/512 edits, with explicit-air records. Query four keys in the same physical bank (12–15); cold invalidates current cache, warm prepares its index. Same cache capacity (2 entries), seven alternated A/B repetitions. All 112 pairs match status, source, stored byte count and decoded content hash. Heap before/after each pair is 60,892 B; not a measured peak stack/heap. No physical board and no end-to-end frame or streaming timing claimed.

| Dirty records | Cold off, single → batch (ms) | Warm off | Cold on | Warm on |
|---:|---:|---:|---:|---:|
| 0 | 43.130 → 8.264 (80.8% less time) | 41.126 → 6.258 (84.8% less time) | 68.084 → 12.488 (81.7% less time) | 64.907 → 9.309 (85.7% less time) |
| 32 | 48.356 → 16.959 (64.9% less time) | 41.242 → 9.853 (76.1% less time) | 80.741 → 26.659 (67.0% less time) | 69.717 → 15.642 (77.6% less time) |
| 128 | 24.463 → 17.254 (29.5% less time) | 11.278 → 4.070 (63.9% less time) | 36.353 → 25.154 (30.8% less time) | 17.145 → 5.948 (65.3% less time) |
| 512 | 48.880 → 41.666 (14.8% less time) | 11.223 → 4.014 (64.2% less time) | 69.532 → 58.328 (16.1% less time) | 17.090 → 5.891 (65.5% less time) |


- Warm snapshot-contained queries save ~86% of read time with flash delay enabled: 64.907 → 9.309 ms. Mixed snapshot/overlay queries also win; four overlay hits are 17.090 → 5.891 ms after 512 edits.
- Cold long-log scans still dominate: at 512 edits, 69.532 → 58.328 ms (~16%). Batching does not solve index reconstruction; an index checkpoint or bounded compaction is a separate experiment.
- Host in-memory counters show snapshot warm opens 4→1, existence checks 12→1, and read calls 14→11. Warm overlay-only opens 4→1. Cold 4,096-edit index scans remain 8,200 read calls in both (no fake avoided work).
- Host fixture compares all keys (including shuffled order), legacy and banked paths, backup, explicit air, absent data and torn suffix. Injects open/read/seek faults (transient/persistent, including short read), verifies saved bytes unchanged, and retries; rejects malformed complete overlay and corrupted primary snapshot. This is read-only experimentation, not a durability-format change.

[Raw 112 paired samples](benchmarks/r55-batch-read-espemu.csv).

## Reproduction
```sh
g++ -std=gnu++17 -O1 -g -fsanitize=address,undefined -I. tests/cpp/r55_batch_read_test.cpp -o /tmp/r55-batch
ASAN_OPTIONS=detect_leaks=0 /tmp/r55-batch
OUT_DIR=/tmp/r55-batch-firmware bash tools/r55_batch_probe_build.sh
python3 tools/r55_batch_probe_run.py /path/to/esp8266emu /tmp/r55-batch-firmware/app.bin /tmp/r55-batch-runs
```
Use the same Xtensa and Picolibc environment as the NoSDK build script. The runner only accepts the isolated test firmware; never use personal flash images.

## Recommendation

Prototype a scoped batch-aware production loader next, ideally in existing column preload/stream scheduling. It should be opt-in while checking frame tails, peak extra consumer scratch/stack, allocation failure, edits/eviction, and per-frame streaming budget. Do not batch writes: preserve one checked durable sync per acknowledged edit. Keep R55 default as the R6E1 research proceeds.

# V63o - Streaming failure classification and heap-low policy

## Problem
- `update3DChunkStreaming` treated every failed subchunk load as pool exhaustion. One unreadable or
  undecodable record next to the player was retried every tick and each retry evicted a farther
  healthy chunk ("load-fallback"). Repro (5x5 columns, 104 slots): 48 evictions in 300 ticks, 49
  subchunks stuck unloaded, 384 retries of the one bad chunk.
- `heap-low` eviction cannot recover heap: the voxel pool is a single allocation, so evicting a slot
  only frees it logically. Repro with free heap below the floor: 99 resident -> 47 in 300 ticks.
- A victim whose column flush failed was chosen again on every eviction call.

## Behaviour changes
- `regionstore` scan status gains `SCAN_DECODE_ERROR` (-2) for a checksum-valid record that
  `voxelcodec::decode` rejects. 1 / 0 / -1 are unchanged. No caller compared against exactly -1.
- `loadSubChunkResult()` returns `LoadResult` (OK, BUSY, POOL_FULL, STORAGE_ERROR, DECODE_ERROR,
  GEN_FAILED). `loadSingleSubChunk()` is now a bool wrapper (spawn preload unchanged).
- Only `LOAD_POOL_FULL` can trigger "load-fallback" eviction. Pool-reserve eviction is unchanged.
- Failure table (4 entries, keyed by global chunk coordinates): exponential backoff 1 s, 2 s, 4 s
  ... capped at 30 s. The streamer skips chunks that are backing off, so one bad chunk cannot
  monopolise the scheduler. A successful storage read clears the entry.
- Storage error: backoff only, never regenerated. Decode error: first failure backs off, the second
  regenerates the slab from the generator. The regenerated slab is NOT dirty and nothing is
  written, so the stored record stays on flash until the player edits that chunk and a save
  replaces it. A later reload still tries storage first, so a repaired record is picked up.
- `heap-low` eviction removed. While free heap is below the emergency floor, streaming pauses (no
  loads, no evictions) and logs `[pool] heap-low ...` at most every 5 s.
- Victim cooldown (2 entries, keyed by column): a column whose eviction flush failed is skipped
  with the same backoff, so the next-farthest victim is used instead.
- Static RAM: +96 B (6 x 16 B) plus two small statics for the heap-low log rate limit.

## Test seams
`MINESPCLONE_TEST_HOOKS` (never defined by firmware builds) enables: scan-status override, column
save failure, clock and free-heap overrides. `worldNowMs()` / `worldFreeHeap()` compile to
`millis()` / `platformFreeHeap()` otherwise.

## Validation (native g++ -std=c++17)
- `tests/cpp/streaming_failure_test.cpp`: 9 scenarios, all PASS, also clean under ASan + UBSan.
  Against the same tree without the fix: 8 of 9 scenarios fail (pool exhaustion passes on both and
  guards the edit reserve and genuine eviction).
- `desktop/native_smoke.cpp` PASS (persistence round trip), also under ASan + UBSan.
- Existing tests/cpp results identical before and after: `oled_menu_test` and `menu_console_test`
  fail, `font_adapter_test` and `native_test` do not build, on both trees.

## Not verified
- ESP8266 / ESP32 builds and on-device behaviour (no Arduino toolchain here).
- Physics-sourced loads: tests stream with `"stream"`, so the 2 s physics-recency protection is not
  exercised.
- With heap pinned below the floor the world still cannot grow, so a player could walk into
  unloaded terrain (same as before, minus the eviction). Whether to keep loading under low heap
  (loading does not allocate pool memory) is a design decision left open.
- A decode error inside the spawn preload area still fails the first preload; retrying from the
  menu regenerates it.

# V64cb — Swap Guard and Prefetch Pause tables on the heap

**Timestamp:** 2026-12-21 22:46 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The owner asked for the swap guard's memory on the heap, so that turning it off gives the RAM back.

- `residency.h`: `res_fresh` (2 × 32 B, static until now) and `res_evicted` (3 × window bitmap, part of the window block
  until now) live in one block, `res_guard_memory`, sized by `resGuardBytesFor()`: the fresh bits while Swap Guard is
  on, the evicted bitmaps while Swap Guard or Prefetch Pause is on. With both off nothing is allocated. The pointers
  are null while a table is not allocated, and every use treats null as "nothing loaded or dropped lately".
- `resGuardSync()` runs at the start of each streaming tick, after a window install or release and when a Chunk Loading
  switch is flipped in the menu, so the render lab buttons and the menu both take effect at once. A new world
  allocates the block for the new window before the pool (`resetPoolAndGrid`), as the window block held the bitmaps
  before, so the pool is sized after it. If the heap is short the guards act as off and `[POOL] no heap ... load guards`
  is logged once.
- `worldWindowBytes()` no longer counts the three evicted bitmaps; the view distance plan adds the load guard bytes for
  the switches that are on.
- Memory view > Render: a Load guards row next to Window metadata.

## Validation
- host tests: `bash tests/ui/run.sh` passes. The menu snapshots now estimate 38 slots at Short instead of 39: the plan
  counts Swap Guard's 64 B, which the host's fake heap never had as a static.
- `node tests/javascript/chunk_inspector_test.js`, `scripts/build-wasm.sh`: pass.
- Arduino ESP8266 compile (core 3.1.2, 160 MHz): builds, `.bss` 35,160 → 35,120 B, IRAM 32,731 B as before.
- espemu (Arduino build, 9×9 window, Play > New World, 180° turn, fly, turn back): with both switches on the pool
  gets 76 slots as before this change; a test copy with both off ends with 256 B more free memory (heap plus pool).
  Slot counts move by one between runs either way. Not flashed.

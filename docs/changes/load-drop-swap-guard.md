---
title: No load / drop swap when the view needs more than the pool
summary: With Prefetch Pause on, a full pool no longer drops a subchunk it loaded a moment ago (except for the bubble around the player), ray demand does not reload what the same streaming tick dropped, and "dropped lately" is a bitmap over the window instead of 8 entries. Host big-window play (15 columns, 100 slots) reloads within 1 s 108 → 31 (231 → 132 with long rays), holes unchanged. Host tests and render lab engine.wasm; not compiled for the ESP8266, not flashed.
---
The owner's millisecond log (render lab, 100-slot pool, a big window, playing) showed the pool full and the same
subchunks swapped in and out: 79 of 83 reloads came back within 1 s, half in the same millisecond. One streaming
tick loaded 18,1,22 for a ray, evicted it for a nearer ray load, then loaded it again. In the busiest 6 s, 185
subchunks were evicted; V64h's prefetch pause remembered the last 8 evictions (about 0.2 s there) and never
applied to ray demand.

With Load Order View and the Prefetch Pause switch (V64i) on:

- **Fresh loads stay** (`residency.h res_fresh`, turned with `res_seen`): a slot loaded in the last 8..16 frames
  (1..2 s without frames) is not a victim for any load but the protection bubble.
- **Dropped lately is a window bitmap** (`res_evicted`): every eviction marks its window cell; two halves of
  `RES_EVICTED_HALF_MS` (1 s) give the view cone and the rest a 1..2 s pause before loading it back (was 6 s on an
  8-entry ring), and a third bitmap, cleared each streaming tick, keeps ray demand from loading back what the same
  tick dropped. Cleared on a ring shift. The 8-entry ring stays for the `recent_reload` diagnostic only.
- The bubble never waits.

Prefetch Pause's menu text and the render lab button's tooltip say so.

| host, Load Order View | before | after |
|---|---|---|
| big window play, 15 cols, 100 slots, rays 44: reloads within 1 s / 6 s, holes per frame | 108 / 207, 25.4 | 31 / 164, 25.6 |
| same, rays 120: reloads within 1 s / 6 s, holes per frame | 231 / 348, 182.3 | 132 / 283, 188.9 |
| `residency_path_test` pool 20 (28 slots): walk / turn / back holes, turn filled | 102.7 / 248.3 / 34.6, 880 ms | 103.1 / 285.8 / 31.0, 960 ms |
| `residency_path_test` pool 28 (40 slots): walk / turn / back holes, turn filled | 106.8 / 72.2 / 29.4, 720 ms | 106.8 / 40.2 / 29.4, 800 ms |

The scripted turn is one run and moves a few tens of holes per frame between variants; the 20-slot turn is a little
slower to fill (a fresh ray load is no longer traded for a nearer one at once). Cost: 3 × 72 B + 2 × 32 B DRAM on
the ESP8266 (12 × 12 × 4 cells, 252 slots), about 280 B.

## Validation
- host tests: `bash tests/ui/run.sh` (`residency_path_test` gains `bigWindowPlay()`: 15 columns, 100 slots, rays 120,
  Prefetch Pause off then on, fewer evictions with it on; menu goldens: Prefetch Pause text), `streaming_failure_test`,
  `deferred_verify_test`, `flash_full_test`, `chunk_inspector_test.js`
- host benchmark for the reload times above: a play path like `bigWindowPlay()` with each load and eviction timed
- render lab `web/engine.wasm` rebuilt
- firmware: not compiled for the ESP8266 here, not flashed

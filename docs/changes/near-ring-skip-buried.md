---
title: Near Ring and Skip Buried chunk loading switches
summary: Settings > Engine > Chunk Loading gets Near Ring (the surface chunks all around you load before the far view cone and are dropped last; radius from the pool) and Skip Buried (ground under its column and the 8 around it takes no slot until a ray meets it, and goes first); the same as render lab Chunk inspector buttons. Host benchmark at 220 slots, 21 columns: surface chunks missing within 3 columns after a 180° turn 42 → 0, holes per frame 428 → 322. Host tests, Arduino ESP8266 compile; not flashed.
---
The owner saw in the render lab (126 × 4 × 126 window, 564 slots full) that a full pool keeps a narrow cone ahead of
the player and drops what is behind, so turning around shows blank chunks close by. They asked for the ground all
around to stay ("having full visible ring") and for buried ground not to take slots unless it has to be shown.

- `RES_F_NEAR` (64), class `RES_CLASS_NEAR` between ray demand and the view cone: the surface subchunks (between the
  column summary's lowest and highest ground) within `near_r` columns of the player, all around. They load before the
  view cone, and a view cone load can no longer evict them. `resNearRadius()`: the largest r with
  (2r + 1)² × 4 ≤ pool slots, so the ring takes at most about half the pool (2 surface subchunks a column); at least
  1 (the 3 × 3 columns the cone already counted), at most the window. 564 slots: r = 5; 220: 3; 120: 2; below 100: 1.
- `RES_F_BURIED` (128), class `RES_CLASS_BURIED` below the rest: a subchunk wholly below the lowest ground of its column
  and the 8 around it (from the column summaries; a neighbour outside the window or without a summary keeps it) is
  never prefetched and is the first a full pool drops. Physics (the protection bubble) and ray demand still load it,
  so it shows when a ray reaches it, e.g. down a shaft the player dug.
- Settings: byte +35 keeps Swap Guard in bit 0; bit 1 is Near Ring off and bit 2 Skip Buried off, so a byte saved by an
  earlier build reads both as on. Erased = all on.
- Menu: Chunk Loading has 11 rows now (the V63ia 8-row window scrolls). Render lab: Near ring (bit 8) and Skip buried
  (bit 9) buttons; `labResFeatures` passes all of `RES_F_ALL` (255).
- `[RESIDENCY]` load-order line: `near=` loads.

## Validation
- Host benchmark `residency_path_test`, new look-around line (Riverlands, 21 × 21 columns, rays 120 steps: look ahead,
  walk 120 frames, turn 180°):

  | pool | variant | missing within 3 columns at the turn | rays meeting unloaded within 3 columns, 10 frames | holes per frame | turn fill |
  |---|---|---|---|---|---|
  | 220 | neither | 42 | 38 | 428 | 3.6 s |
  | 220 | Near Ring | 0 | 8 | 322 | 3.2 s |
  | 120 | neither | 42 | 93 | 621 | not filled |
  | 120 | Near Ring | 30 | 82 | 544 | not filled |

  Skip Buried changes none of these numbers: in this 32-block-tall world only 2 to 10 % of the loaded subchunks are
  under the ground of all 9 columns around them. The standard 104 / 28 / 20-slot path is unchanged (ring r = 1).
- `bash tests/ui/run.sh`: pass (menu snapshots: 11 Chunk Loading rows; `gen_jobs_test` keeps Skip Buried off because it
  checks that the whole window streams in). `scripts/build-wasm.sh` and every `tests/javascript/*.js`: same as main.
- Arduino ESP8266 compile (core 3.1.2, 160 MHz): IRAM 32,735 / 32,768 B (+4 B). Not flashed.

---
title: Refactor v2 Phase 4, world.h split into parts
summary: Pure move of firmware/minespclone/src/world/world.h (2,701 lines) into pool.h, world_console.h, voxels.h, gen_jobs.h, streaming.h and pool_lifecycle.h; world.h keeps its first lines and includes them in order. No code changed.
---
Refactor v2 Phase 4 (see docs/REFACTOR_V2.md), `world.h` part. Each new header holds a contiguous block of the old file, in the same order, and `world.h` includes them at the same place the block used to be, so the preprocessed code is the same. Each part starts with `#pragma once` and a one-line comment.

| Part | Content |
| --- | --- |
| `pool.h` | pool, eviction diagnostics, chunk and voxel record access (includes `surface_pool.h`, `residency.h`) |
| `world_console.h` | chunk-fail state, stream stats, console commands |
| `voxels.h` | get/set voxel, residency queries, region log, unload (includes `storage.h`) |
| `gen_jobs.h` | `LoadResult`, `worldCommitGenerated`, generation jobs |
| `streaming.h` | single-chunk load, eviction, stream order, streaming tick |
| `pool_lifecycle.h` | window allocation, view distance, reset, regrow, spawn preload, ring shift |

`tools/gen_code_map.py` lists the six parts.

## Validation
- source: moved, no content change.
- see the PR description for host tests and the firmware comparison.

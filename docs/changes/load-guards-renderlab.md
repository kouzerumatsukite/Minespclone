---
title: Load guards get their own render lab arena
summary: Follow-up to V64cb: the render lab engine gave the load guard block one of its two big arenas, so a 255-column window left the pool 17 slots (renderlab_world63_test) and the Chunk inspector RAM line still counted three bitmaps in the window. The block now has its own arena, the window arena drops the bitmaps, and the RAM line counts the block under Other allocations. Render lab only; firmware unchanged.
---
V64cb (PR 107) merged before this fix reached it. In `engine/simulator.cpp`, `malloc` hands out two 1.4 MB arenas
(pool and lane workspace) and four 4 KB ones. The load guard block for a 255-column window is about 98 KB, so it took a
big arena and the pool fell back to 17 slots.

- `browserGuardAllocate` / `browserGuardFree`: one static arena sized for the largest window, used by `resGuardSyncFor`
  under `ENGINE_BROWSER_LIMITS`.
- The window arena holds one residency bitmap, not four.
- `labChunkInspect` RAM: the block is counted in Other allocations; `renderlab_ram_test.js` expects one window bitmap.

## Validation
- `scripts/build-wasm.sh`, `renderlab_world63_test.js`, `renderlab_ram_test.js`: pass; every `tests/javascript/*.js`
  gives the same results as before V64cb.
- `bash tests/ui/run.sh`: pass.

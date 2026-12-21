# V64cf — Load guards get their own render lab arena

**Timestamp:** 2026-12-21 23:14 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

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

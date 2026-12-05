# V63a — Packed Sub-Chunk Residency State Machine

- Replace the separate per-column `col_loaded_mask` with an explicit four-state residency model stored directly in `ChunkColumn`.
- Define `UNLOADED`, `LOADING`, `RESIDENT_EMPTY`, and `RESIDENT_DATA`. The loading path now transitions through `LOADING` and commits either a known-empty or data-resident state only after the stored read/generation succeeds.
- Failed loads return to `UNLOADED`, allowing the existing scheduler to retry. A re-entrant attempt that encounters `LOADING` is rejected.
- Eviction transitions the selected subchunk back to `UNLOADED` only after the column's dirty data has been saved.
- Keep `DIRTY` independent from residency. Dirty bits remain set until the existing append path succeeds.
- Add `worldSubChunkResidency()` and `worldSubChunkIsKnown()` so future cooperative loading, rendering, and persistence work can distinguish unknown/unloaded from known-empty.
- Preserve current renderer behavior: `worldGetVoxel()` and existing renderers still treat unloaded geometry as air. No renderer traversal or visible output policy is changed in this stage.
- Pack four two-bit residency values into one byte. Pack `nonempty_mask` and `dirty` into separate four-bit fields. `ChunkColumn` retains its prior byte size on ESP8266 and 16-bit-`PoolSlot` targets; the old standalone loaded-mask array is removed.
- No `EngineConfig`, EEPROM, saved metadata, R55 region record, or world-file format changes.

## Validation

- Host C++11 tests cover all four states, independent per-subchunk updates, bounds handling, and DIRTY independence.
- Compile-time assertions verify `ChunkColumn` remains `2 + MAX_SUB_Y * sizeof(PoolSlot)` bytes for both 8-bit and 16-bit pool slots.
- Source checks confirm all `col_loaded_mask` / `getRingLoadedMask` references are removed and all reset/load/evict paths update the state.
- No Arduino ESP8266 cross-build or physical hardware test is claimed; no Arduino CLI / PlatformIO / Xtensa toolchain was available in this environment.

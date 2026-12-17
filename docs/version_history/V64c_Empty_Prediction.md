# V64c — V64 R2: column summaries and empty prediction
**Timestamp:** 2026-12-13 14:40 WITA (UTC+08:00)
Third milestone of V64 (ROADMAP §8, R2). Sky subchunks that the generator would leave empty are marked
`RESIDENT_EMPTY` without running it. Nothing changes on screen.

## How it works (`firmware/minespclone/residency.h`)
- **Column summary** (2 B per window column, 72 B for the 6×6 ESP8266 window, same physical ring index as
  `world_cols`): the lowest terrain height of the column's 64 block columns and `top`, the highest block the
  generator can place in it. `top` takes the highest terrain, the water level (all presets but Superflat), and for
  generator v2+ every tree candidate origin within 4 blocks of the column (the generator's own reach): terrain under
  it + trunk + 2 crown, using the generator's own hashes, without the density and climate tests (so it errs high).
  v0 / v1 trees count as 6 above the highest terrain. Superflat has no water or trees.
- **When:** every window column at the spawn preload (world start, continue: 25..36 columns while loading), then
  one column per streaming tick, nearest the player first. A ring shift drops only the incoming edge's summaries.
  A key (window offset, ring origin, seed, preset, generator version, water, ground, height) guards against any
  other way the window moves: on a mismatch all summaries are recomputed.
- **Prediction:** in `loadSubChunkResultImpl`, after the storage read found no record (so edited subchunks still
  come from flash), a subchunk whose bottom (`sy * 8`) is above `top` is set `RESIDENT_EMPTY`; log line
  `[chunk] predicted-empty`. The low height is kept for R3 (surface subchunks before generation).
- Shown as `predicted-empty=N summaries=k` on the second `[RESIDENCY]` line and Memory view > World pool >
  Predicted empty.

## Validation
- `tests/cpp/residency_predict_test.cpp` (in `tests/ui/run.sh`): every preset, every generator version the preset
  exists in (171 worlds over 3 seeds), 12×12 columns each, negative coordinates included: **0 wrong** of 98,496
  subchunks; 75 % of the truly empty ones are predicted (Superflat and Ocean 100 %, Plains 69–90 %, Mountains
  5–12 %). A one-off run over 40×40 columns per world: 0 wrong of 1,094,400 subchunks, 75 %. The test fails if the
  tree margin is cut by 2 blocks.
- `residency_path_test.cpp` `predictedEmpty()`: all 25 summaries ready after streaming; an unedited sky subchunk
  reloads empty from its summary; a block placed in a predicted sky subchunk, saved and unloaded, loads back from
  storage; a ring shift recomputes only the 5 incoming columns and keeps the edit. The walk / turn / dig benchmark
  is unchanged (loads and holes as V64a).
- `streaming_failure_test` passes (602 predicted-empty loads in its scenarios).

## Cost
- Probe build (V64b against V64c): DRAM **+78 B** (plan: 72 B; 72 B summaries, 4 B key, 2 B counter), IRAM **0**,
  flash code about +1.7 KB.
- Host time per call: summary 4.5 µs per column, a sky subchunk through the generator 5.5 µs, a surface subchunk
  11 µs. So a column costs a bit less than generating one sky subchunk, and saves the generator for each of its
  predicted ones (about 1.3 per column in Plains). The storage read is still done for every subchunk.

## Hardware
Not yet flashed. Check on the board: `[STALL]` stream-tick times and `[RESIDENCY] predicted-empty=` while walking,
against the V64a capture.

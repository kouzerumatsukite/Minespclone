---
title: Packed subchunks, more subchunks in the same pool RAM
summary: Pool slots hold subchunks at 2 bits per block with a 4-kind palette (240 B, was 344 B); subchunks with more kinds take a slot and a half (360 B). The RAM of 20 old slots now holds 28; host 20-slot-RAM turn holes 514 → 248 per frame and the turned view fills in 0.9 s (never before). Host tests and render lab engine.wasm; not compiled for the ESP8266, not flashed.
---
A full turn with the owner's 20-slot pool never filled (V64h): the turned view needs about 30 data subchunks and
16 fit. Counting block kinds (air included) in generated subchunks, 9 presets × 3 seeds: 0.9 % have 1 kind,
22.6 % 2, 59.2 % 3–4, 17.3 % 5–8, none more. So 83 % fit a 4-entry palette at 2 bits per block.

**Layout** (`types.h`). A pool slot (`SubChunk`, 240 B) keeps the pyramid as before (vertical masks, 4×4 and 2×2
summaries, `l3`, `y_summary`) and stores the blocks in `plane[128]`, 2 bits per voxel. With at most 4 kinds the
bits index `pal[4]` and `hi` is 0. With more, the 2 bits are the id's low bits and the high bits are a second plane:
layers y 0..6 (112 B) in a half slot (`POOL_HALF_BYTES` 120 B, pool unit `hi - 1`), layer 7 in the slot's `hi7`.
Staging (generation, generation jobs, storage records, edits) uses `RawSubChunk`, the old 4-bit layout; only pool
slots are packed.

**Reads** (`world.h subchunkGetVoxel`). The packed case is inlined (plane byte, shift, palette); a subchunk with
more kinds reads its high bits in `subchunkGetVoxelFull()`, not inlined. Renderers read a voxel only where a ray
hits a block (the pyramid answers empty space): about 9,600 reads per HDDA or Vertical Sweep frame, 1,100 for the
Plane renderers. Host frame times unchanged within noise (HDDA 1.55–1.63 ms, V-Sweep 0.40–0.41, Plane SoA
1.73–1.75, Plane AoS 1.58–1.61, same scene, before and after). Xtensa estimate from the compiled read: about 12
more cycles per read, about 0.7 ms per frame at 160 MHz (about 1.5 % at 20 fps); not measured on the board.

**Pool** (`world.h`). Slots keep their free bitmap. A half slot comes from a slot that is already split, else a
free slot is split (`poolHalfTake`); a split slot goes back to the free list when both halves are free
(`poolHalfRelease`). `poolTakeFor()` takes a slot (and a half when needed) above the edit reserve, so a load or a
generation that needs a slot and a half is deferred as pool-full, and eviction makes room as before.
`subchunkStore()` packs raw voxels into a slot and moves it between the forms; `poolReleaseSub()` gives back both.
Edits (`worldSetVoxel`) unpack, set and pack again; a 5th kind on a full pool with no half slot is refused (logged,
the slot keeps its blocks). Saves and deferred verifies unpack (`subchunkUnpack`, `subchunkMatchesRaw`), so the
stored format is unchanged. The window limit on the pool is now 1.5 slots per subchunk plus the edit reserve
(`worldPoolWindowLimit`, also used by the Slab Pool hint).

**What changes for the owner.** Slab Pool Auto sizes by heap, so it gets about 43 % more slots from the same RAM
(the 19 KB UI test heap: 29 → 42 slots). A manual Slab Pool cap still counts slots, which are now 240 B: the same
number of slots now uses 30 % less RAM; raise the cap by about 1.4× to keep the old RAM. Memory view shows
Slot size 240 B. The render lab Chunk inspector's info line says how many slots are split for half slots.

| `residency_path_test`, pool by RAM of N old 344 B slots | before (N slots) | after (N × 344 / 240 slots) |
|---|---|---|
| 20: walk / turn / back holes per frame | 117.9 / 514.4 / 63.1 | 102.7 / 248.3 / 34.6 |
| 20: turned view filled | never | 880 ms |
| 28: walk / turn / back holes per frame | 103.5 / 126.0 / 29.8 | 106.8 / 72.2 / 29.4 |
| 28: turned view filled | 800 ms | 720 ms |

`tests/cpp/packed_subchunk_test.cpp` (in `tests/ui/run.sh`): 1..16 kinds read back exactly with the pyramid, 12 full
subchunks share 6 split slots, edits move a subchunk to full and back with the half returned, a full pool refuses a
5th kind and keeps the slot, and generated subchunks round-trip (79 % packed in its 9-preset sample, 264 B average
per subchunk against 344 B).

## Validation
- host tests: `bash tests/ui/run.sh` (new `packed_subchunk_test`, `residency_path_test` with pools by RAM, `gen_jobs_test`
  pool check counts split slots and compares free space in half slots, menu goldens: Slab Pool hint numbers),
  `streaming_failure_test`, `deferred_verify_test`, `flash_full_test`, `heap_probe_test`, `save_map_test`,
  `codec_test`, `residency_experiments`; `chunk_inspector_test.js`; the other JavaScript tests fail the same way
  on main in this environment; `native_test.cpp` does not compile on main either (`millis`)
- render lab `web/engine.wasm` rebuilt
- firmware: not compiled for the ESP8266 here (IRAM: the inlined read is a few instructions longer at 4 renderer
  sites, and the Arduino core build had about 37 B of IRAM left at V64ap), not flashed

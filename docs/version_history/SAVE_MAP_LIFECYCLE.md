# V61j — Four-stage save-map lifecycle

**Recorded ZIP timestamp:** 2026-12-03 07:49:04 (timezone unspecified; `SAVE_MAP_LIFECYCLE.md` entry in the V61j full archive).


Date: 2026-12-03

## Goal

Make the save map distinguish data still resident in RAM, data already appended to the dirty overlay, the region currently being compacted, and compaction that has successfully committed. Previously, the map used yellow for both pending overlays and the compaction activity, while green also represented historical snapshots.

## Color semantics

| Color | Meaning | Source / transition |
|---|---|---|
| Red | Unsaved edits still resident in RAM | `ChunkColumn::dirty` bits; cleared from the map after the RAM flush phase |
| Orange | Persisted in the pending `_dirty.r55` overlay | Existing or newly appended overlay records |
| Yellow | The region currently undergoing compaction | The active region's overlay records while `regionstore::compact()` is running |
| Green | Compaction committed successfully during this save | Painted only after `compact()` returns successfully and the overlay has been removed |
| Black | Historical compacted snapshots, empty space, or no active work | Existing base `.r55` snapshots are deliberately not green |

## Lifecycle

1. During preparation, scan existing region files. Pending overlay records appear orange; resident dirty columns appear red. Historical base snapshots remain black. Red has highest display priority when multiple chunk columns aggregate into one map pixel, so unsaved RAM data cannot be hidden by an overlay or a completed cell.
2. Flush all resident dirty columns. After the flush phase, rebuild the map once from storage and remaining RAM state. Successfully appended data now appears orange, and the completed RAM stage disappears.
3. When a region enters compaction, paint its overlay records yellow as the compaction callback reports work. Other pending regions remain orange.
4. After the compaction transaction returns successfully, paint that region's committed snapshot records green. A failed or interrupted transaction never receives green.
5. Write world metadata; report 100% only after its write and close succeed.

The compaction callback now carries `(regionX, regionZ)` so the UI can update the correct region without rescanning the entire directory during each work callback. The callback marks yellow during the transaction and green only in the post-commit notification.

## Map packing

Five values are required: black plus four live lifecycle colors. The 96×96 map therefore uses 3 bits per pixel (3,456 bytes), up from 2 bits per pixel (2,304 bytes). The map's previous-frame buffer uses the same packing, so the two static buffers together grow from 4,608 to 6,912 bytes (+2,304 bytes). The incremental LCD renderer continues to transmit only changed horizontal runs.

The R55 snapshot/overlay encoding, record headers, `meta.bin`, and on-disk compatibility are unchanged.

## Verification

- `save_map_test.cpp`: 3-bit packing, byte-boundary crossings, 8×8 chunk-column geometry, negative coordinates, coarse aggregation, lifecycle priority, and changed-span rendering data — PASS.
- `native_test.cpp` (GNU C++11): region append/reload, nearest-first compaction and low-heap fallback, fault injection, cache behavior, save/reload, renderer checks, and explicit observation of red/orange/yellow/green during a full save — PASS.
- `build-wasm.sh`: PASS.
- Arduino CLI and PlatformIO are unavailable in the environment; ESP8266/ESP32 firmware compilation and physical LCD validation remain pending.

> **Current save ordering:** V61k supersedes the historical ordering described here. RAM is flushed to `_dirty.r55`, metadata is committed, and only then does interruptible compaction run. See [SAVE_CHECKPOINT.md](SAVE_CHECKPOINT.md).

# V61f — LCD world-save progress & spatial compaction map
**Recorded ZIP timestamp:** 2026-12-03 06:12:46 (timezone unspecified; `SAVE_PROGRESS_LCD.md` entry in the V61f full archive).


## Goal

Make quitting/saving visible on the 128×128 ST7735 LCD instead of leaving the display apparently frozen while the firmware flushes resident edits and compacts LittleFS region overlays.

## Screen composition

The map is the central anchor. Its pixel area is square and at most 96×96; a one-pixel white border surrounds it. The map is centered on the midpoint of the pending dirty-region bounds (resident dirty columns plus dirty overlay files), not on the player or the full historical world extent. Empty space on the shorter axis remains black. In the original V61f design, previously compacted snapshots were painted green. V61j supersedes that behavior: historical snapshots remain black, and green is reserved for regions compacted successfully during the current save.

- Top: full-width black strip, 8 pixels high, with centered `Saving world... xxx%` text.
- Center: black map with a white outline. Each map pixel represents a square area of world voxels.
- Bottom: 100×12 white-outlined progress bar, black interior and green fill.
- Four-pixel gaps separate the title strip/map and map/progress bar. The entire composition is vertically centered.

The 96×96 map uses a packed two-bit status buffer (2,304 bytes), avoiding a 9,216-byte byte-per-pixel allocation.

## Adaptive map scale

The map begins at 1 voxel per pixel. If the longer bounding-box dimension would exceed 96 pixels, the scale advances through powers of two: 2, 4, 8, 16, 32, 64, 128, and so on. There is no hard-coded maximum aggregation level. The displayed map remains square; regions on the shorter axis are centered within it.

A region covers 4×4 horizontal chunks, or 32×32 voxels. At scales up to 32, each region paints a square of map pixels. Above 32, multiple adjacent regions can contribute to the same map pixel.

## Status semantics

The original V61f map's two-bit status priority was:

1. Yellow — dirty overlay waiting for compaction.
2. Red — dirty resident data not yet appended to the overlay.
3. Green — compacted indexed snapshot.
4. Black — no stored/dirty region at that position.

The packed map applied the maximum status when multiple regions collapsed into the same pixel. V61j replaces this with the four-stage lifecycle and red-priority aggregation documented in [SAVE_MAP_LIFECYCLE.md](SAVE_MAP_LIFECYCLE.md). The player is not drawn.

## Save ordering and progress

The save path remains `stopWorldFromMenu()` → `saveFullWorldStateToFlash()`.

1. Determine affected-region bounds from existing primary/dirty region files and resident dirty columns.
2. Flush dirty resident columns in increasing distance from the player's current chunk. Their map status changes from red to yellow as the dirty data is appended.
3. Compact dirty regions in increasing squared distance from the player's region coordinate. Completed regions become green.
4. Write `meta.bin` and report 100% only after the metadata write succeeds.

The title percentage represents the overall save phases: resident flush (0–50%), region compaction (50–99%), and metadata completion (100%). The lower progress bar specifically measures compacted dirty regions divided by the dirty-region count captured after flushing.

The text and bar are updated after each work unit. During a region compaction, the title percentage also advances through its bounded 64-entry scan, write, verification, and (when required) backup-validation passes; the region-count bar advances only when a whole region is complete. The more expensive full map is refreshed every three flush/compaction work units and at the end of each phase, reducing redundant TFT transfers while retaining spatial feedback.

## Watchdog servicing

Added `platformYield()` at natural boundaries in dirty-record append, dirty-file indexing, both 64-entry compaction passes, snapshot verification, backup validation, region visitation, and map-row rendering. This services ESP8266 background tasks between bounded operations; it does not make an individual filesystem/flash operation asynchronous.

## Compatibility

- Existing R55 snapshot and `_dirty.r55` overlay formats are unchanged.
- No scene codec, region header, record framing, or metadata layout migration is introduced.
- Browser/WASM storage adapter gained region-file enumeration so the shared storage implementation still builds and saves/reloads in the simulator; its LCD drawing callbacks are no-ops.

## Verification

- `save_map_test.cpp`: adaptive scale, square bounds, negative coordinates, aggregation above 32×, and status priority.
- `native_test.cpp`: existing storage fault-injection and renderer regressions, nearest-first compaction, and full-world save progress callbacks.
- `build-wasm.sh`: successful rebuild.
- Node smoke test: WASM new-world save and reload.
- Arduino CLI is not installed in the build environment, so ESP8266/ESP32 firmware compilation and physical LCD/watchdog validation remain pending.

## V61h refinement — chunk-column map detail

V61f initially represented each 32x32-voxel region as one map tile. V61h refines this to individual horizontal 8x8-voxel chunk columns by inspecting the region's 64 R55 record keys. Four vertical subchunk records are folded into each XZ cell using `Yellow > Red > Green > Black`. The adaptive square layout, 96x96 map limit, 2-bit buffer, incremental LCD renderer, and on-disk R55 format remain unchanged. See [SAVE_MAP_CHUNK_COLUMNS.md](SAVE_MAP_CHUNK_COLUMNS.md).

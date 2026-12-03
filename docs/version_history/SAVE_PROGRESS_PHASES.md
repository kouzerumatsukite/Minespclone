> **Current save ordering:** V61k supersedes the historical ordering described here. RAM is flushed to `_dirty.r55`, metadata is committed, and only then does interruptible compaction run. See [SAVE_CHECKPOINT.md](SAVE_CHECKPOINT.md).

# V61i — Progressive save preparation and phase-colored progress
**Recorded ZIP timestamp:** 2026-12-03 07:26:18 (timezone unspecified; `SAVE_PROGRESS_PHASES.md` entry in the V61i full archive).


## Goal

Remove the apparent pause immediately after pressing `M`. Show a visible preparation phase while saved region files are inspected, then show saving/compaction progress with a distinct color.

## Screen phases

- **Preparing save:** title `Preparing save... xx%`; progress fill is red. The map begins black and progressively gains stored/dirty chunk-column statuses as each region file is inspected.
- **Saving world:** title `Saving world... xx%`; progress fill is green. The green bar follows the same overall percentage shown in the title.
- **Completion:** metadata is written successfully, then the saving percentage reaches 100%.

The existing full-width title strip, centered adaptive square map, incremental changed-pixel renderer, and 100×12 outlined bar remain in place. `Preparing save...100%` is kept within the 128-pixel title strip.

## Discovery passes

1. Immediately draw `Preparing save...0%` with an empty/initial square map before touching the filesystem.
2. Perform a lightweight filename-only directory pass. Count candidate `.r55` and `_dirty.r55` files and determine the dirty-region bounds; include dirty RAM columns in the bounds.
3. Compute the final square map layout and paint resident dirty columns red.
4. Perform one detailed pass over the counted region files. After each file is inspected, advance the red percentage and send the changed map pixels. Black therefore means not yet discovered during this phase; after discovery it means no stored/dirty record at that location.

The detailed pass reads all 64 record-presence states per file in a batch. Dirty overlay indexing is reused; indexed snapshots are validated sequentially through one open file handle. This replaces up to 64 separate map lookups/file opens per region file.

## Saving percentage

The overall saving percentage is monotonic:

- 0–50%: resident dirty-column flush, nearest player first.
- 50–99%: dirty-region compaction, nearest player first.
- 100%: `meta.bin` write and close/flush succeeded.

The green bar now mirrors the title percentage instead of showing a separate compacted-region fraction. During an individual compaction transaction, the title/bar advance through the bounded scan/write/verify work. After each region commits, the map is refreshed immediately so yellow-to-green changes are not held back in groups of three.

## Directory-scan and memory behavior

Nearest-first compaction previously selected one region by rescanning the whole directory for every region. V61i counts dirty regions, then attempts to collect their `(x,z)` coordinates into a temporary list capped at the smaller of 8 KiB or one quarter of reported free heap. A heapsort orders the list by squared distance with deterministic coordinate tie-breaking. If allocation fails or the directory changes during collection, the list is discarded and the constant-memory nearest-first scan fallback is used.

## Compatibility

- R55 snapshots, `_dirty.r55` overlays, record headers, and `meta.bin` layout are unchanged.
- Browser/WASM UI callbacks remain no-ops but use the same updated callback signatures.
- No additional persistent storage is required. The temporary sorted region list is freed after compaction.

## Verification

- `native_test.cpp`: storage fault injection, batch map-state reads, progressive red preparation/green saving callbacks, nearest-first sorted path, low-heap fallback, save/reload, and renderer regressions.
- `save_map_test.cpp`: adaptive square geometry, chunk-column granularity, negative coordinates, aggregation and status priority.
- `codec_test.cpp`: 20,000 codec round trips and truncated-stream checks.
- `noise_test.cpp`, `oled_menu_test.cpp`, and `oled_transport_test.cpp`: PASS.
- `build-wasm.sh`: successful rebuild.
- `tests/javascript/test.js` could not run because its relative `./lab.js` helper is absent from `tests/javascript/` in the supplied archive.
- Arduino CLI/PlatformIO are unavailable in the environment; firmware compilation and physical ESP8266/ESP32 LCD/watchdog validation remain pending.

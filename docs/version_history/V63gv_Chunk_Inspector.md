# V63gv — Render lab: Chunk inspector (3D residency view); ray plot renamed Ray inspector
**Timestamp:** 2026-12-13 00:28 WITA (UTC+08:00)
Owner's request: rename "Show ray slice plot" to "Ray inspector" and add a second panel, "Chunk inspector", that shows the player in third person inside a 3D grid of the streaming window's subchunks, each coloured by whether it is unloaded, loaded and so on; mouse wheel zoom, drag to rotate, pan.

## What changed
- `web/renderlab.html`: the bar button is now **Ray inspector** (panel title "Ray inspector · …"); a new **Chunk inspector** button beside it shows or hides the new panel, a full-width panel under the viewport and ray inspector. Its visibility and camera are kept in `localStorage` (`minespclone:chunk-inspector:visible`, `minespclone:chunk-inspector:v1`), not in scene files, so scene codes are unchanged.
- `web/chunk_inspector.js` (new): Canvas 2D perspective view, no libraries. One box per window subchunk (8×8×8, slightly inset so the grid reads), visible faces only, filled and outlined per state; the player's real 0.6×1.8×0.6 body with a ring, the look direction, a horizontal view wedge and a dashed outline of the player's chunk; the window footprint on the ground. Refreshes at most every 90 ms while the game runs.
- `engine/simulator.cpp`: new WASM exports `labChunkInspect()` (16-word header: layout version, window size, pool slots used / total, stream offset, failed count, freeze, player x/y/z/yaw/pitch, freefly) and `labChunkInspectCells()` (one uint16 per window subchunk, index `(cz*cols+cx)*subY+sy`, window-local chunk coordinates). Read only; the firmware is not touched. Added to `build-wasm.sh` / `build-wasm.bat`.
- `web/lab.js`: `lab.chunkInspect()` returns that snapshot, or `null` with an older `engine.wasm` (the panel then says to rebuild).
- `web/engine.wasm` rebuilt with `sh build-wasm.sh` (Ubuntu clang 18.1.3).

## States and colours (from the engine's real state)
| State | Source | Drawn |
|---|---|---|
| Load failed, retrying | `world_fail` bit for that subchunk (slow retry lane) | red, filled |
| Loading | `SUBCHUNK_LOADING` | amber, filled |
| Loaded, has blocks | `SUBCHUNK_RESIDENT_DATA` | green, filled |
| Loaded, known air | `SUBCHUNK_RESIDENT_EMPTY` | blue, faint |
| Unloaded (unknown) | `SUBCHUNK_UNLOADED` | grey outline |
| Unsaved edit (mark) | `ChunkColumn.dirty` bit | orange outline on top |
| Column save failed (mark) | `FAILBIT_VICTIM` | purple outline on top |

A cell takes the first matching state row. Clicking a legend row hides or shows that state; each row shows its count. Hovering a box shows its world chunk coordinates, window cell and state. Loading only lasts inside one streaming call in the browser build (no generation worker), so it is rarely seen there.

## Controls
- Mouse wheel: zoom (distance to the player).
- Left drag: orbit horizontally; dragging up or down also tilts (3°..86°).
- Right drag, middle drag or Shift + left drag: pan along the ground. The pan is an offset from the player, so the view still follows the player.
- Double click or **Reset view**: back behind the player. **Turn with player**: the orbit turns with the player's yaw.

## Adding V64 states
Cell bits 6..15 are free; bits 8..15 are reserved for V64 residency flags (for example requested by a ray, predicted empty). Set them in `chunkInspectCell()` in `engine/simulator.cpp`, then add one row to `STATES` (a fill) or `MARKS` (an outline) in `web/chunk_inspector.js`, in priority order. The header's layout version (word 0) is 1.

## Validation
- Source; WASM build (`sh build-wasm.sh`) passes; `tests/javascript/chunk_inspector_test.js` (new) passes against the rebuilt `engine.wasm`: snapshot size and pool-slot count agree, walking streams chunks, every cell gets exactly one state, orbit / pan / zoom / hover / persistence, and the message for an old `engine.wasm`.
- The other `tests/javascript` results are unchanged from V63gu (the same 15 files fail before and after, all pre-existing). `bash tests/ui/run.sh` passes.
- Not opened in a real browser here (no browser in the build environment). Firmware not compiled; nothing in the firmware changed.

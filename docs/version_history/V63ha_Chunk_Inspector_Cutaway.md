# V63ha — Chunk inspector: Fills / Outlines buttons and cutaway

**Timestamp:** 2026-12-14 08:29 WITA (UTC+08:00)

## Why

The owner tried V63gx (WebGL, on a phone): with a 31×4×31 window (2,410 loaded boxes with blocks) the view is one green wall. They asked for buttons to toggle faces on or off and a slider to clip the window, like the chunk view in `map.html`.

## Change

- **Fills** and **Outlines** toggle buttons (`aria-pressed`). Fills off leaves the outlines; Outlines off leaves the fills. With both off, unloaded cells (which have no fill) still show half-strength outlines so the window's shape stays visible.
- **Cutaway**, the same model as `map.html`: Cut (Off, Keep lower side, Keep upper side, Slice only), Axis (X, Y, Z) and an Index slider. Its label shows the chunk coordinate in the world (X and Z add the streaming offset). Changing the axis moves the index to the player's chunk on that axis. Moving the slider while Cut is off switches to Keep lower side.
- Cells outside the cut are not drawn, not picked on hover and have no marks; the legend still counts the whole window. The details line names the cut.
- Both renderers (WebGL and Canvas 2D). Settings are saved with the view (`minespclone:chunk-inspector:v1`).
- Version V63ha: V63gy and V63gz are used by open PRs 13 and 14.

## Validation

- `node tests/javascript/chunk_inspector_test.js`: passes; new checks with the mock WebGL context for Fills off, Outlines on/off, Slice only at Y 0, Keep lower / upper side along Z, slider max per axis, the slider turning the cut on, and the saved cut.
- `bash tests/ui/run.sh`: see the PR.
- Not run in a real browser here.
- `engine.wasm` and firmware: unchanged.

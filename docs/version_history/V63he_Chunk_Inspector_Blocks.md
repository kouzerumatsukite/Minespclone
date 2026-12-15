# V63he — Chunk inspector: Blocks view

**Timestamp:** 2026-12-15 17:49 WITA (UTC+08:00)

## Why

The owner wanted the Chunk inspector to show the blocks inside the chunks, the way map.html's volumetric view draws the selected chunks, behind a toggle. They plan face optimization (fewer faces) later.

## Change

- Engine: `labChunkVoxels(cx, sy, cz)` returns the 512 block ids of one window subchunk (index `(y*8+z)*8+x`), or null when the subchunk is not resident with data (the same rule as `worldGetVoxel`). Exported in `build-wasm.sh` / `build-wasm.bat`; `lab.chunkVoxels()` copies them.
- Chunk inspector: a **Blocks** button (saved with the view, off by default). When on, the inspector reads every data subchunk's blocks at most every 500 ms, hashes them, and rebuilds the face list only when the window, the blocks or the cut change.
- Faces: a block face is kept where the next voxel is air, outside the window, in a subchunk that isn't loaded with data, or past the cut, so a cut shows the inside. Colours and per-face shading come from map.html's volumetric view (`web/map.js`, `web/volume_gl.js`), with the same darkened block edges. No greedy meshing: one face per block side. The list stops at 1,500,000 faces and says so.
- WebGL: a second program draws one instanced quad per face (six template quads, one draw per direction), opaque with depth test, before the boxes; boxes and outlines then test against the depth without writing it. The WebGL context now asks for a depth buffer.
- While Blocks is on, the "Loaded, has blocks" boxes keep only their outlines. Canvas 2D does not draw blocks; the details line says "blocks need WebGL". With an old `engine.wasm` the button is disabled.
- Version V63he: V63hc and V63hd are used by open PRs 13 and 14.

## Validation

- `sh build-wasm.sh`: rebuilt `web/engine.wasm`; main's source rebuilds to main's `engine.wasm` byte for byte, so the only change is the new export.
- `node tests/javascript/chunk_inspector_test.js`: passes. New checks with the mock WebGL context: Blocks off by default; face count equals a count made straight from `lab.chunkVoxels`; one instanced quad per face; data boxes without fills while on; mesh reused when nothing changed; Slice only at Y 0 matches its reference count; saved with the view; button disabled without the export.
- Size check in Node: 31×4×31 window with 1,914 data subchunks gives 174,898 faces; reading and building took 75 ms, a refresh with no change 7 ms.
- `bash tests/ui/run.sh`: see the PR.
- Not run in a real browser or on a phone here.
- Firmware: unchanged.

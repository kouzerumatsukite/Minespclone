# V63hh — Chunk inspector: blocks in Canvas 2D

**Timestamp:** 2026-12-15 19:47 WITA (UTC+08:00)

## Why

The owner switched the Chunk inspector to Canvas 2D with Blocks on and the view went blank. Blocks were WebGL only: the 2D path drew the chunk boxes and left the blocks out, with only a short "blocks need WebGL" note on the info line. With Blocks on, the 2D path now also leaves out the fills of the data boxes, as WebGL does, since the blocks show those chunks.

## Change

- Canvas 2D draws the blocks from the same block volume the WebGL mesh is built from.
- Single faces, not the merged rectangles: a painter's algorithm can't sort merged rectangles reliably (a large floor rectangle and a small wall standing on it each lie partly nearer the camera). map.html draws single faces too, sorted by depth.
- Order: voxel by voxel, and on every axis the voxels farther from the camera come first. A voxel can only hide another that lies, on each axis, on its far side, so this order is exact for a voxel grid with no depth sort per frame. Faces of one voxel never overlap.
- Per voxel, a mask of exposed faces (next voxel is air, outside the window, unloaded or cut away) is built once per mesh; per frame only the faces that face the camera and lie on the canvas are drawn. Faces that cross the near plane are clipped at it.
- Grid on: each face is filled, outlined in its own colour (no seams) and then gets the grid line, before the next face is painted, as in map.html. Grid off: runs of faces of one colour share one path and one fill.
- Info line in 2D: `blocks: N faces · C culled · O off screen · K faces drawn · F fills`.
- Full 31×4×31 test window in Node (960×600 canvas): 174,898 faces, 63,154 drawn; Grid on 63,154 fills, Grid off 17,823 fills. Script time without the canvas raster: about 60–75 ms per frame with Grid, about 40–50 ms without. On a phone the raster adds to that, so Canvas 2D blocks are slower than WebGL; Cut makes it lighter.
- `renderlab.html` loads `chunk_inspector.js?v=V63hh`.

## Validation

- `node tests/javascript/chunk_inspector_test.js`: passes. New checks: Canvas 2D draws block faces; the facing faces equal those of the WebGL rectangles on facing slices; one fill per face with Grid on, fewer with Grid off; the 2D picture, rasterised at 192×120, matches a ray cast through the same blocks pixel for pixel (it fails if the order is reversed).
- Scratch check at 240×150 from four camera angles: 0 colour mismatches against the ray cast.
- `bash tests/ui/run.sh`: passes.
- JS suite: 28 pass; the same 15 tests fail as on main (cross_version, diagnostic_rgb888, dual_ui, map_ui, native_plane_ui, native_sweep_trace, native_sweep_ui, playground, rgb_controls_ui, test_crosshair, test_fog, v60d_parity, v60e_parity, visit_rgb, wire).
- Not run in a real browser here.
- Engine and firmware: unchanged.

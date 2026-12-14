# V63gx — Chunk inspector WebGL finished and default; render lab panels side by side

**Timestamp:** 2026-12-14 07:54 WITA (UTC+08:00)

## Why

V63gw added a WebGL option, but it still projected every face on the CPU and sent 2D shapes to the GPU, and Canvas 2D stayed the default. The owner asked to finish it, make WebGL the default unless it has to fall back, and put the viewport, Ray inspector and Chunk inspector side by side unless they have to wrap.

## Chunk inspector WebGL (`web/chunk_inspector.js`)

- One shared unit cube (36 fill vertices and 48 face-outline vertices, each with its face normal) plus an 8-vertex footprint square sit in a static buffer.
- Each frame only the box positions go to the GPU (three floats per visible subchunk). Each state is drawn instanced: fill triangles, then outlines, from unloaded up to load failed, the same layering as the 2D path. Marks (unsaved edit, save failed) are two nested outlines, since WebGL lines are one pixel wide.
- The vertex shader uses a matrix built from the same camera as `camera().project` (`glViewProj`), so boxes, the 2D overlay (player, view wedge, chunk outline, hover) and picking line up. It drops the faces that look away from the eye, so each box shows the same faces as in 2D. No depth test, as in 2D.
- Needs WebGL 2, or WebGL 1 with `ANGLE_instanced_arrays`.
- **Default and fallback:** the renderer setting (`view.renderer`, saved with the view) defaults to WebGL. Canvas 2D is used when the user picks it, when no WebGL context or instancing is available, when shader setup or a draw throws, or after `webglcontextlost`; `webglcontextrestored` rebuilds the renderer and returns to WebGL if it is still the choice. The WebGL menu entry reads "WebGL (unavailable)" and is disabled while it can't be used; the details line names the renderer in use.

## Layout (`web/renderlab.html`)

- `#chunkLab` moved into `#playLayout`. Without the console, `#playLayout` is a wrapping flex row: viewport at its screen size, Ray inspector (basis 440 px) and Chunk inspector (basis 480 px) grow into the rest, minimum 340 px each, and move to the next row only when they don't fit.
- `solo` (viewport centred) now means both inspectors hidden.
- The sticky viewport is turned off (`inspector-wrapped`) when any shown inspector has wrapped below it, so it can't slide over that panel.
- Inside the chunk panel the legend moves under the view when the panel is narrow.
- With the console open the grid layouts stay; the Chunk inspector goes in the row under the viewport / Ray inspector (full width when wrapped or on narrow screens).

## Validation

- `node tests/javascript/chunk_inspector_test.js`: passes. A mock WebGL 2 context checks that WebGL is the default, one instanced filled box per visible cell, that the shader matrix puts a cell centre on the same pixel as the 2D camera, saving the Canvas 2D choice, context loss and restore, and Canvas 2D with no WebGL.
- `bash tests/ui/run.sh`: see the PR.
- Not run in a real browser here (none available): the GPU drawing and the wrapping layout have not been seen on screen.
- `engine.wasm` and firmware: unchanged (the version string bump only).

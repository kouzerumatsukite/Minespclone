# V63gw — Chunk inspector WebGL backend

## Change

- Added a renderer selector to the Chunk inspector: Canvas 2D or WebGL.
- WebGL draws the projected residency faces and outlines as batched triangle / line buffers, reducing the many per-state Canvas path fill/stroke operations to a small number of GPU draws.
- Existing Canvas 2D layer remains for the footprint, player marker, view direction, hover highlight and interaction hit testing.
- If WebGL context creation fails, the selector is disabled and Canvas 2D remains available.
- The WASM chunk snapshot interface, engine code and firmware are unchanged.

## Implementation note

This is a first WebGL backend, not yet an instanced 3D cube renderer: cell faces are still projected and assembled on the CPU, then submitted in batches for GPU rasterization. It targets the current Canvas path overhead while preserving the existing camera and picking behavior. A later optimization can move projection to the vertex shader and use shared cube geometry / instancing if profiling shows CPU projection remains dominant.

## Validation

- `node tests/javascript/chunk_inspector_test.js`: passed, including a mocked WebGL context that checks buffer upload and draw calls.
- `sh tests/ui/run.sh`: did not finish within the available execution window; no pass is claimed.
- Real-browser visual and performance comparison: pending.
- Firmware build / hardware: not applicable; firmware is unchanged.

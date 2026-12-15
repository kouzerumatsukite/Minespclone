# V63hf — Chunk inspector: merged block faces, back-face culling, Grid toggle

**Timestamp:** 2026-12-15 18:09 WITA (UTC+08:00)

## Why

After trying V63he on a phone (293,130 faces in a full window), the owner asked to try face merging and back-face culling, and was unsure whether to keep the lines between blocks.

## Change

- Greedy meshing: for each of the 6 directions and each slice, a mask of exposed faces (block id) is merged into rectangles of the same block, widest first, then as tall as the whole row still matches. Exposed has the same meaning as in V63he (air, outside the window, a subchunk not loaded with data, or past the cut). The mask is walked along the volume's smallest stride, and layers above and below all blocks are skipped.
- Instances now carry a size: x, y, z, size x/y/z, colour (9 floats). The template quads carry which two axes lie in the face, so the shader stretches the quad and repeats the edge darkening once per block.
- Back-face culling: faces stay grouped by direction and sorted by slice. A +n face on plane s+1 can only be seen from eye > s+1, a −n face on plane s only from eye < s, so each direction draws one contiguous range of instances. Faces turned away are simply not sent to draw.
- **Grid** button (on by default, saved with the view, disabled while Blocks is off): shows or hides the lines between blocks.
- Details line: "blocks: N faces merged to M, K facing you".
- Version V63hf: V63hc and V63hd are used by open PRs 13 and 14.

## Validation

- `node tests/javascript/chunk_inspector_test.js`: passes. New checks: merged rectangles cover every exposed face exactly once and each holds one block colour; merging at least halves the count; the slice range matches a per-face facing test for several eye positions; drawn count equals the instanced draws and is below the merged count; Grid on by default, toggles the shader uniform and is saved.
- Size check in Node, 31×4×31 window with 1,914 data subchunks: 174,898 exposed faces → 22,691 merged rectangles, 13,343 drawn from the test camera. A rebuild takes about 100–170 ms in Node (V63he: about 75 ms) and only happens when the blocks, the window or the cut change.
- `bash tests/ui/run.sh`: passes.
- Not run in a real browser or on a phone here.
- Engine and firmware: unchanged.

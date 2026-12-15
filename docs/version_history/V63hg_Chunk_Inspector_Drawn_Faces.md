# V63hg — Chunk inspector: block pipeline counters

**Timestamp:** 2026-12-15 18:21 WITA (UTC+08:00)

## Why

After V63hf the owner saw no drop in the face count on the info line and asked for the number of faces actually drawn. The V63hf line ("N faces merged to M, K facing you") did not say "drawn", and the page had most likely kept V63he's `chunk_inspector.js` in the browser cache, which still showed one number.

## Change

- Info line with Blocks on, updated every frame (so orbiting shows culling change the numbers): `blocks: N faces · M rects merged · C culled · K rects drawn · D draw calls`. N is every exposed block face, M the rectangles after greedy meshing, C the rectangles skipped by back-face culling, K the rectangles sent to the GPU (M = C + K), D the frame's draw calls (blocks, boxes and outlines). After merging they are rectangles, not single block faces, hence "rects". The counter list follows a suggestion the owner forwarded.
- Full 31×4×31 test window in Node: 174,898 faces · 22,691 rects merged · 9,348 culled · 13,343 rects drawn · 9 draw calls.
- `renderlab.html` loads `chunk_inspector.js?v=V63hg`, so a browser that cached the previous script fetches this one. Change the query with each release of the inspector.

## Validation

- `node tests/javascript/chunk_inspector_test.js`: passes; new checks that the details line holds the counters and that the draw-call count equals one frame's draws.
- `bash tests/ui/run.sh`: passes.
- Not run in a real browser here.
- Engine and firmware: unchanged.

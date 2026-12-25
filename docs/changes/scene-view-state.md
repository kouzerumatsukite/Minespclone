---
title: Copy scene keeps the whole Render Lab view
summary: Scene codes now also store the chunk inspector view, ray plot pan/zoom, sky time and clouds, output metric (palette, range, gamma), trace source, view zoom, UI scale and panel visibility. Older codes still load and leave those untouched. Host tests and a headless-browser save/load round trip pass; not tried on hardware.
---
Scene settings gain an optional `lab` object (validated in `web/scene.js`). A code without it decodes as before and the page keeps its current view. With it, loading a scene (and the page preferences) restores:

- chunk inspector: orbit, pitch, zoom distance, pan, follow, renderer, fills/edges/blocks/grid, cut mode, axis and index, hidden state classes (new `setView` in `web/chunk_inspector.js`)
- ray inspector plot: pixels-per-voxel scale, auto-fit, pan (new `plotView` / `restorePlotView`)
- sky: day/night and cloud mode (loading no longer just inherits the previous lab's values)
- render output: grey/heat palette, range, auto range, gamma, trace source, view zoom, UI scale, ray and chunk panel visibility

Tests: `scene_test.js` (round trip, old codes, bad values rejected) and `chunk_inspector_test.js` (setView). Validation levels 1 and 2, plus a headless Chromium save/load check of Render Lab.

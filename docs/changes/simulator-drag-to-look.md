---
title: Add a drag-to-look mode to the browser simulator
summary: The Device Simulator can hold and drag to look without pointer lock, while keeping desktop Mouse lock available.
---
The segmented **Look** control follows the Render Lab toolbar style and switches between **Mouse lock** and **Drag to look**. The latter works for ordinary mouse input too, so viewers that report phone drags as mouse events do not have to expose an Esc key. Dragging never mines on press. Let go to stop looking; existing keyboard and on-screen Touch actions remain available. Touch devices default to drag and the choice is saved locally. Native touch can still drag in either mode.

## Validation
- `node tests/javascript/sim_look_controls_test.js`: real simulator WASM with a simulated DOM; checks look deltas, startup defaults, mouse lock, rejected/late lock requests, release/cancellation, mode persistence and native touch.
- Emscripten standalone HTML packaging succeeded. No firmware changes. Real cloud viewer and physical touch testing pending.

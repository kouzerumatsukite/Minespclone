# V64ar — Add a drag-to-look mode to the browser simulator

**Timestamp:** 2026-12-21 00:27 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The segmented **Look** control follows the Render Lab toolbar style and switches between **Mouse lock** and **Drag to look**. The latter works for ordinary mouse input too, so viewers that report phone drags as mouse events do not have to expose an Esc key. Dragging never mines on press. Let go to stop looking; existing keyboard and on-screen Touch actions remain available. Touch devices default to drag and the choice is saved locally. Native touch can still drag in either mode.

## Validation
- `node tests/javascript/sim_look_controls_test.js`: real simulator WASM with a simulated DOM; checks look deltas, startup defaults, mouse lock, rejected/late lock requests, release/cancellation, mode persistence and native touch.
- Emscripten standalone HTML packaging succeeded. No firmware changes. Real cloud viewer and physical touch testing pending.

# V63hb — Chunk inspector: pinch to zoom and two-finger pan

**Timestamp:** 2026-12-14 08:37 WITA (UTC+08:00)

## Why

The owner uses the render lab on a phone, where the Chunk inspector's wheel zoom and right-drag pan can't be reached. They asked for pinch to zoom.

## Change

- The canvas tracks every active pointer. One pointer behaves as before (left drag orbits and tilts; right, middle or Shift drag pans).
- Two pointers: the distance between them scales the camera distance (spreading to twice the gap halves the distance), and moving their midpoint pans along the ground with the same speed rule as the mouse pan. The zoom is clamped to the same range as the wheel.
- Lifting one finger after a pinch rebases the drag on the finger that stays, so orbiting continues without a jump. The view is saved when the gesture ends.
- Pan and zoom share `panBy()` / `zoomTo()` with the mouse and wheel paths. The details line and the panel description mention the touch controls.
- Version V63hb: V63gy and V63gz are used by open PRs 13 and 14.

## Validation

- `node tests/javascript/chunk_inspector_test.js`: passes; new checks with synthetic pointer events: pinch to twice the spread halves the distance and leaves yaw alone, the remaining finger orbits, a two-finger drag with the same spread pans without zooming, and the zoom is saved.
- `bash tests/ui/run.sh`: see the PR.
- Not run on a real touch screen here.
- `engine.wasm` and firmware: unchanged.

# V63i CHANGELOG — Level Free-Fly Movement

- Decouple free-fly translation from camera pitch. W/S now move horizontally along the camera yaw direction even while looking up or down.
- Keep vertical movement exclusively on the explicit controls: Space ascends and Shift descends.
- Preserve yaw-relative strafing, movement normalization, collision behavior, and the existing free-fly altitude limits.

## Validation

- `freefly_controls_test.js` covers forward movement while looking sharply down, unchanged altitude during horizontal flight, and explicit Shift descent.
- `bash build-wasm.sh` — passed.
- `node tests/javascript/freefly_controls_test.js` — passed (double-Space toggle, level forward flight while looking down, explicit Space ascent and Shift descent, independent noclip flag, and scene reset).
- Simulator inline JavaScript `node --check` — passed.
- ESP8266 target compilation and physical hardware validation remain pending.

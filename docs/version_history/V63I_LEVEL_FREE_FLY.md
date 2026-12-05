# V63i — Level free-fly movement

## Behavior

Free-fly translation no longer follows the camera pitch. Forward/back and strafe movement use the camera yaw basis on the X/Z plane, so looking down to inspect terrain does not turn forward flight into a dive. Vertical translation is controlled only by the existing ascend/descend inputs (Space and Shift).

## Implementation

- Remove pitch cosine from horizontal forward movement.
- Remove pitch sine from vertical movement.
- Retain yaw-relative strafing, normalized combined movement, collision checks, and the existing vertical bounds.

## Validation

- Regression coverage verifies horizontal displacement and stable Y while looking sharply down and moving forward.
- Regression coverage verifies Space ascent and Shift descent remain independent of look pitch.
- `bash build-wasm.sh`, `node tests/javascript/freefly_controls_test.js`, and simulator inline JavaScript `node --check` pass.
- ESP8266 target compilation and physical hardware validation remain pending.

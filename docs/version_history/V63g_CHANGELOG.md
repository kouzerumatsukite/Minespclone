# V63g CHANGELOG

- Added runtime player flags `noclip` and `freefly`; both reset on new/continued world and are not persisted.
- Added double-Space free-fly toggle (350 ms window).
- Added camera-relative 3D free-fly movement: W/S forward/back, A/D strafe, Space up, Shift down.
- Added independent noclip collision bypass; noclip alone retains gravity.
- Added `/set player noclip true|false`, `/set player freefly true|false`, `/tp x,z`, and `/tp x,y,z`.
- Added slash-prefixed command entry in the browser remote controller and a bounded WebSocket command queue processed in the engine loop.
- Added slash-prefixed serial command entry while preserving existing `set ...` serial commands.
- Existing chunk commands now also accept the slash prefix.
- Teleport uses local active-window coordinates, preserves Y for the two-coordinate form, validates bounds, clears velocity, and disables auto-demo.

## Validation

- Host command parser tests passed.
- Host free-fly/physics tests passed.
- Browser controller JavaScript syntax check passed.
- Full ESP8266 cross-compilation and physical hardware testing remain pending.

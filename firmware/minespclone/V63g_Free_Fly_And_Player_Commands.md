# V63g — Free-Fly & Player Commands

## Controls

- Double-tap Space within 350 ms to toggle free-fly.
- While free-fly is enabled:
  - W/S move forward/back relative to camera yaw and pitch.
  - A/D strafe relative to camera yaw.
  - Space ascends.
  - Shift descends.
  - Movement is normalized to avoid faster diagonal/vertical combinations.
- Shift remains sprint while free-fly is disabled.
- Space remains jump while free-fly is disabled, except the second tap that toggles flight.
- Browser focus loss still clears the remote key mask.

## Player modes

- `noclip` bypasses voxel collision while retaining ordinary gravity and movement.
- `freefly` disables gravity and enables camera-relative 3D movement. Collision remains enabled unless `noclip` is also true.
- The two flags are runtime-only and reset to false when creating or continuing a saved world; they are not added to the save metadata format.

## Commands

Commands begin with `/` so they are distinct from movement input.

- `/set player noclip true`
- `/set player noclip false`
- `/set player freefly true`
- `/set player freefly false`
- `/tp x,z` — move horizontally and preserve the current Y coordinate.
- `/tp x,y,z` — set all three coordinates.
- Existing chunk commands remain available with the same prefix, e.g. `/set chunks status` and `/set chunks freeze true`.

Teleport coordinates are **local coordinates in the currently loaded world window**, matching the player coordinates shown by the remote status display. Coordinates are accepted as finite floating-point values. X/Z must be within the active window; Y must be from 1 through `active_world_h - 2`. Teleport clears velocity and disables auto-demo.

## Input paths

- In the browser remote controller, pressing `/` opens a command prompt. Enter a slash-prefixed command; it is queued through WebSocket and executed from the engine loop, not in the asynchronous network callback.
- Serial input also accepts slash-prefixed line commands. Existing unprefixed `set ...` serial commands remain compatible.

## Validation

- Host command-parser tests: passed (player toggles, 2D/3D teleport, Y preservation, bounds rejection).
- Host physics tests: passed (free-fly ascent/descent, collision blocking, noclip movement).
- Browser controller JavaScript syntax check: passed.
- Full ESP8266 cross-compilation and physical hardware validation: not performed in this environment.

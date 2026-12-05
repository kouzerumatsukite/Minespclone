# V63e — Runtime Chunk Freeze Commands

## Serial commands

Commands are entered as complete lines while gameplay is active:

```text
set chunks freeze true
set chunks freeze false
set chunks status
```

- `freeze true` pauses automatic player-centered subchunk loads and the streamer's emergency pool evictions.
- `freeze false` resumes normal streaming on the next physics update.
- `status` reports residency counts (`RESIDENT_DATA`, `RESIDENT_EMPTY`, `LOADING`, `UNLOADED`), dirty columns, pool occupancy, free heap, and player position.
- Commands are case-insensitive and accept CR, LF, or CRLF line endings.
- Unknown commands return an error and show the currently supported command forms.

## Freeze semantics

The freeze switch is runtime-only and resets when a new or saved world is initialized. While frozen:

- Player movement, physics, voxel edits, and explicit save operations remain enabled.
- Automatic background chunk loads are paused.
- Automatic emergency pool evictions from the player-centered streamer are paused.
- Toroidal ring-window shifts remain enabled. Outgoing columns are saved if dirty and released as the player crosses the active window boundary; newly exposed columns remain unloaded. This deliberately lets the player encounter unknown terrain while testing residency-aware collision.

The command parser is integrated with the existing serial gameplay controls. It recognizes the `set ` prefix without requiring a separate command mode; ordinary single-key movement remains available.

## Validation

- C++11 host harness compiles and exercises the command dispatcher and serial prefix parser.
- Structural checks confirm the freeze guard runs before both heap-pressure eviction and ordinary loading.
- ZIP integrity verified.
- No ESP8266 Arduino cross-compile or hardware test is claimed.

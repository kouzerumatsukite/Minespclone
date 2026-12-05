# V63e — Debug Chunk Command Interface

- Added a line-oriented serial command interface while gameplay is active:
  - `set chunks freeze true`
  - `set chunks freeze false`
  - `set chunks status`
- Added runtime-only `world_chunks_frozen` control.
- Frozen mode pauses automatic player-centered chunk loading and the streamer's emergency pool evictions.
- Ring-window shifts remain active and continue to save dirty outgoing columns before releasing them. Newly exposed columns remain unloaded, making the freeze switch useful for testing unloaded-chunk pass-through collision.
- Added status output for residency-state counts, dirty columns, pool occupancy, free heap, active window dimensions, and player position.
- Added case-insensitive command parsing with CR/LF/CRLF support and bounded fixed-size input storage; no dynamic allocation is used for command parsing.
- Existing single-key serial gameplay controls are retained. The parser holds a possible `set ` prefix for up to 80 ms before treating it as ordinary movement input.
- Freeze state resets when a new world or saved world is initialized; it is not persisted.

## Validation

- Host C++11 command/parser tests and source structural checks passed.
- ZIP integrity passed.
- ESP8266 cross-compilation and hardware execution have not yet been performed.

---
title: The world window follows the player at every window size
summary: The streaming window now shifts once the player is about a chunk and a half off its centre, not only 8 blocks from its edge, so big windows (Horiz Size above 6) stay centred; up to 6 columns nothing changes. Host benchmark, 12 columns: walk holes per frame 70.4 → 6.5. Host tests and render lab engine.wasm; not flashed.
---
Since V64al, Horiz Size allows windows up to 12 columns on the ESP8266 (more on the host and in the render lab), but
the ring shift still fired only when the player came within 8 blocks of the window's edge (`physics.h`). In a big
window the player could walk most of the window off centre before it moved: the loaded part sat at one side, the
columns behind the player held nothing useful, and the window edge came into view ahead (seen in the render lab
Chunk inspector with a 28×4×28 window, the player in column 27).

`worldShiftLineLo()` / `worldShiftLineHi()` (`world.h`) now give the shift lines: the window shifts −X / −Z once the
player is below the low line and +X / +Z once at or past the high line. The middle column pair (one column for an
odd size) plus one column on each side stay put, so the player is kept within about a chunk and a half of the
centre; each shift is still one column, so a player far off centre comes back one shift per physics tick. Up to
6 columns both lines are exactly the old ones (8 blocks from either edge), so the default 5×5 window behaves as
before. A refused shift (FLASH FULL, save back-off) still stops the player 2 blocks from the real window edge.
Edge pre-save (V64f, `saveQueueEdgeColumn()`) measures its distance to the same lines.

| 12-column window, host `residency_path_test` style walk (300 frames out, turn, 300 frames back) | before | after |
|---|---|---|
| walk out: holes per frame (pool 104 / 192) | 70.4 / 70.4 | 6.5 / 6.5 |
| walk back: holes per frame (pool 104 / 192) | 56.3 / 56.3 | 19.9 / 9.1 |
| player column at the end of each walk | 10, then 1 | 7, then 4 |

Cost: no RAM; two small inline functions.

## Validation
- host tests: `tests/cpp/residency_path_test.cpp` `windowFollow()` (shift lines equal the old ones for 2..6 columns;
  a 12-column window brings a player from column 1 or 10 back to columns 4..7 on both axes and keeps the world
  position), 5×5 benchmark lines unchanged, `streaming_failure_test`, `bash tests/ui/run.sh`, `chunk_inspector_test.js`
- render lab `web/engine.wasm` rebuilt
- firmware: not compiled for the ESP8266 here, not flashed

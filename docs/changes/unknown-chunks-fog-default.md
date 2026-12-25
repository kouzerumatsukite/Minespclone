---
title: Unknown chunks default to Fog
summary: Rays now stop at the first unloaded subchunk and draw sky by default (Settings > Engine > Chunk Loading > Unknown chunks). Boards that saved the old Air default switch to Fog once; a choice saved after this build sticks. Settled frame time is unchanged in 32-block worlds; 64-block worlds are about 5 % slower in espemu.
---
`unknown_fog` starts at 1 (Fog) instead of 0 (Air), in the firmware and in the Render Lab / simulators (they use the same engine variable).

## What existing boards will see
The setting is stored in EEPROM byte +21. Old builds wrote `0x90 | value` (Air = `0x90`, Fog = `0x91`), so a board that ever saved its config holds `0x90`, which cannot be told apart from "never chosen". This build writes `0x92 | value` (bit 1 = "chosen on the new layout") and reads any byte without bit 1 as the new default:

- erased, unknown, `0x90` or `0x91` (any build before this one): **Fog**, once;
- `0x92` (Air) / `0x93` (Fog), written by this build when the setting is changed or the config is saved: kept as saved.

So a board that had deliberately picked Air goes back to Fog once after flashing and can pick Air again; nothing else in the config changes.

## Speed (espemu, nosdk8266, same scene and camera, Plane AoS)
- Settled 32-block world: 183.1 ms (Air) vs 183.0 ms (Fog). Same picture, rays through loaded space are unchanged.
- While loading: first `[FPS]` sample 6.0 (Air) vs 6.7 (Fog); later samples are the same in espemu because it loads faster than the board. Fog only saves work while unloaded chunks are in view.
- 64-block world, settled: 194.7 ms (Air) vs 204.6 ms (Fog), about 5 % slower. `rebuildRenderYBounds()` (world/voxels.h) returns early for worlds taller than 32 when Fog is on, so rays are not clipped to the loaded Y range (clipping could hide the unloaded chunks above the loaded ones that Fog needs to find). 32-block worlds still compute the bounds. 64/128-block worlds are experimental.

## Tests
`tests/ui` golden menus show `Fog`/`unk=1`; `chunk_inspector_test.js` expects the Fog default; six renderer-parity tests (`diagnostic_rgb888`, `hsweep_carryover`, `hsweep_stale`, `native_plane_trace`, `renderlab_night`, `v60d/v60e_parity`) set Air on their labs because they compare frames against Air-era references.

## Validation
- host tests: `tests/ui/run.sh` and `tests/cpp/run.sh` pass; `tests/javascript/run.sh` passes except `sim_look_controls_test.js`, which needs the Emscripten `web/sim.js` and fails the same way on main.
- firmware compile: nosdk8266 only (IRAM 28,648 B, unchanged). Arduino (core 3.1.2) also compiles, IRAM 32,627 B unchanged; nonos8266 not compiled.
- espemu only, not run on hardware.

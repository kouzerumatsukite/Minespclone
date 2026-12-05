# V63d — Spawn Safety Preload & Residency-Aware Collision

## Changes

- Added a synchronous 3×3 horizontal spawn-safety preload before entering gameplay for both new worlds and continued worlds.
- The preload resolves every terrain-surface subchunk sampled across each of the nine horizontal chunks, plus the player's body band and one subchunk below it. Water-level slabs are included where sampled terrain is below the configured water level; the center spawn column also includes up to six blocks above terrain for tree/feature-aware spawn placement.
- Empty subchunks are resolved as `RESIDENT_EMPTY` without consuming a voxel-pool slot; occupied subchunks must load/generate successfully while preserving the configured edit-slot reserve.
- A failed or incomplete preload blocks gameplay and logs the exact chunk coordinates, residency state, and pool availability. The menu reports the failure and the user can retry Start/Create.
- Removed the old eager whole-window startup stream. The normal player-centered streamer fills the wider view after gameplay begins.
- `worldGetVoxel()` now returns `BLOCK_AIR` unless the subchunk is specifically `RESIDENT_DATA`. `UNLOADED`, `LOADING`, and `RESIDENT_EMPTY` data cannot participate in physics collision, even if an allocation bit is stale.

## Validation

- Source checks verify the residency gate precedes voxel access, the 3×3 preload and full 8×8 terrain sampling are present, and both new-world and continue paths require preload success.
- Host C++11 tests cover the four residency states and ensure only `RESIDENT_DATA` passes the collision-read gate.
- ZIP integrity and source archive checks passed for the distributed package.
- No ESP8266 cross-compile or physical hardware test is claimed unless separately performed.

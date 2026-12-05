# V63d — Spawn Safety Preload & Residency-Aware Collision

## Goal

Prevent the player from entering gameplay before the nearby ground and player-height data are known, while ensuring unloaded terrain never behaves like an invisible solid wall.

## Spawn initialization

Both new-world creation and saved-world continuation now run `worldPreloadSpawnArea()` before returning success. The routine resolves a 3×3 horizontal area centered on the player's current 8×8 XZ chunk.

For each of the nine horizontal chunks, it builds a vertical-subchunk requirement mask from:

1. The terrain surface height at all 64 XZ voxel columns. This catches surface elevations that cross vertical 8-block subchunk boundaries inside one horizontal chunk.
2. The configured water-level subchunk when sampled terrain is below that level and the preset supports water.
3. The player's complete body-height band, from `floor(player.y)` through `floor(player.y + 1.65)`.
4. One subchunk below the player's body band for nearby support surfaces and cave/ledge transitions.
5. In the center spawn column, up to six blocks above the terrain surface so new-world spawn placement can detect nearby trees/features instead of mistaking an unloaded upper slab for air.

The center column is resolved first, followed by the eight surrounding columns.

Each required subchunk must finish in `RESIDENT_EMPTY` or `RESIDENT_DATA`. Empty chunks require no slab allocation. Occupied chunks must load from storage or generate successfully while keeping the edit reserve. The routine yields periodically while working.

If any required chunk cannot be resolved, it logs the global chunk coordinates and current residency/pool state, returns failure, and gameplay is not entered. The menu reports the failure and remains available so the user can retry Start/Create.

## Collision and voxel reads

`worldGetVoxel()` now exposes voxel contents only when the owning subchunk is `RESIDENT_DATA`. The other three states return `BLOCK_AIR`:

- `UNLOADED`: pass-through; contents are unknown.
- `LOADING`: pass-through; contents are not committed yet.
- `RESIDENT_EMPTY`: pass-through; the chunk is known to contain no solid voxels.
- `RESIDENT_DATA`: normal voxel reads and collision.

This also protects physics queries against stale `nonempty_mask` bits: residency must be `RESIDENT_DATA` before the allocation bit or voxel slab can be read.

## Streaming after spawn

The old synchronous whole-active-window stream is removed from startup. The existing player-centered streaming scheduler continues to load nearby chunks after gameplay begins. This keeps startup bounded around the player instead of spending the entire pool on the initial world window.

## Diagnostics

Look for:

```text
[WORLD] Spawn preload begin center=... area=3x3 body_sy=...
[WORLD] Spawn preload READY area=3x3 resolved=... data=... empty=... pool_free=.../...
```

Failure examples include `Spawn preload FAILED` with exact global chunk coordinates and a reason reflected by the residency state and pool count. Gameplay remains blocked on failure.

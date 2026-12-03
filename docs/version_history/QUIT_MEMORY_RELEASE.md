# Quit-time memory release

## V61m follow-up — 2026-12-03 19:20:27 WITA (UTC+08:00)

A normal save (`saveFullWorldStateToFlash()`) keeps the world resident. A quit save (`saveFullWorldStateToFlash(true)`, called by `stopWorldFromMenu()`) now releases the large voxel/render working set immediately after phase 1 has flushed every resident dirty chunk column into the LittleFS `_dirty.r55` overlays.

The release frees the sub-chunk pool and renderer plane lanes, clears pool-slot references and loaded masks, and resets render bounds. The player position, world configuration, seed, generator version, and stream offsets remain available as scalar state for the next phase.

The release point is before the `Saving metadata...` UI update and before metadata write/overlay compaction. This gives the filesystem transaction and compaction the available heap without changing ordinary in-game save behavior.

If metadata commit or compaction fails after the pool has been released, `stopWorldFromMenu()` attempts to rebuild the world from the durable overlay and the last committed metadata. If that reload cannot produce a usable resident world, the application returns to the menu rather than remaining in `STATE_PLAYING` with no pool.

The on-disk R55 region format and `SavedWorldMeta` layout are unchanged.

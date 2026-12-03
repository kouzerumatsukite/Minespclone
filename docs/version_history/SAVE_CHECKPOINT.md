# Save checkpoint and interruptible compaction

**Recorded:** 2026-12-03 16:49:31 WITA (UTC+08:00)

V61k separates persistence-critical work from optional region compaction.

## Save phases

1. **RAM → `_dirty.r55` overlay** — every resident dirty subchunk is appended to the flash overlay. This phase cannot be cancelled.
2. **Commit `meta.bin`** — save the latest world configuration, streaming offsets, player position, yaw and pitch. This phase cannot be cancelled.
3. **Compact overlay → `.r55` snapshot** — compact dirty regions nearest the player first. This phase can be interrupted by pressing `M` again.

A second `M` press during phase 3 is consumed by the save-progress callback. The region currently being compacted is allowed to finish its existing temp/backup/rename transaction. Cancellation is observed only between regions, so the active region is either fully committed or remains pending; the remaining `_dirty.r55` overlays are preserved for a future save.

When compaction is interrupted, the save still reports success because the RAM flush and metadata checkpoint have completed. The player can leave the world immediately after the active region finishes. A later save resumes compaction from the remaining overlays.

## Metadata commit safety

Metadata is written to `meta.tmp`, flushed, read back and byte-verified before replacing the committed metadata. The previous `meta.bin` is temporarily kept as `meta.bak` while the new file is renamed into place. Startup recovery promotes a valid completed temp when the primary is absent, or restores a valid backup if the primary is malformed. Temporary and backup files are cleaned after a valid primary is established.

This makes the latest player position durable before optional compaction begins, and avoids truncating the previous metadata file while the replacement is being written.

## Power-loss behavior

- During phase 1: already-appended overlay records remain durable; remaining RAM-only changes may be lost. Metadata remains at the previous checkpoint.
- During phase 2: the previous metadata remains intact until the verified temporary metadata is committed. Startup recovery handles an interrupted rename sequence.
- During phase 3: the new player position is already committed. The active region's compaction transaction recovers through its existing `.tmp` / `.bak` mechanism; unprocessed overlays remain available for later compaction.

The save map continues to show red for resident RAM changes, orange for pending overlays, yellow for the active compaction region, and green for regions whose compaction transaction committed.

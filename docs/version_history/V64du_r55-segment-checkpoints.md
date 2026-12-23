# V64du — Default aligned R55 checkpoints for new tall-world dirty logs

**Timestamp:** 2026-12-23 17:06 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Versioned 4 KiB dirty overlays are now the default for fresh tall-world
logs. Existing MR files and 32-block worlds retain the old format; the
creation opt-out still recognizes existing segmented tall logs. Uses CRC-
protected framing, bounded replay and fail-closed recovery. See
[R55 aligned checkpoint log](../R55_SEGMENT_CHECKPOINTS.md) for host and
NoSDK ESPemu evidence and downgrade precautions.

---
title: Default aligned R55 checkpoints for new tall-world dirty logs
summary: Adaptive 4 KiB checkpoint indexes cut measured cold lookup time from 33.56 to 12.18 ms; append time increased 13.9%.
---
Versioned 4 KiB dirty overlays are now the default for fresh tall-world
logs. Existing MR files and 32-block worlds retain the old format; the
creation opt-out still recognizes existing segmented tall logs. Uses CRC-
protected framing, bounded replay and fail-closed recovery. See
[R55 aligned checkpoint log](../R55_SEGMENT_CHECKPOINTS.md) for host and
NoSDK ESPemu evidence and downgrade precautions.

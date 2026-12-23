---
title: Research opt-in aligned R55 dirty-log checkpoints
summary: Experimental tall-world R55 overlay framing with adaptive indexes, bounded cold scans, and boundary recovery tests; defaults unchanged.
---
Adds a compile-gated, versioned 4 KiB R55 dirty-overlay format for newly created tall-world logs. Existing MR logs and ordinary builds remain unchanged. Uses adaptive sparse/dense offset tables, CRC-protected framing, bounded replay, fail-closed recovery, and actual host and NoSDK ESPemu tests. See [R55 aligned checkpoint log](../R55_SEGMENT_CHECKPOINTS.md).

---
title: Test 120-byte pool promotion under pressure
summary: Add a host-only paired-pool prototype and test saved-tunnel promotion with a full or fragmented pool, dirty saves and an edit reserve.
---

The host prototype uses independent binary halves with the existing packed and extended pool allocator. It verifies replacement before releasing the old owner and supports staged growth when the sibling is free.

The full-pool case preserves nearby records when two far siblings can be saved and evicted. Scattered free halves cannot satisfy a packed request with an occupied sibling. The results and remaining integration costs are recorded in the engine experiments draft.

## Validation

- Host allocator test and optional codec/allocation benchmark passed.
- Firmware, save format and hardware behavior remain unchanged.

---
title: Describe the proposed voxel pool memory budget
summary: Document how binary, packed and extended subchunks could share a preallocated pool in 120-byte units.
---
The engine experiments draft covers mixed residency, edit reserves, fragmentation and migration from slot counts to a byte budget.

## Validation
- Checked the worked examples against the current 240-byte slot, 120-byte overflow half and four-slot edit reserve.
- Documentation only. Allocation behavior and performance remain proposals for evaluation.

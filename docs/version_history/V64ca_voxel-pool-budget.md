# V64ca — Describe the proposed voxel pool memory budget

**Timestamp:** 2026-12-21 22:35 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The engine experiments draft covers mixed residency, edit reserves, fragmentation and migration from slot counts to a byte budget.

## Validation
- Checked the worked examples against the current 240-byte slot, 120-byte overflow half and four-slot edit reserve.
- Documentation only. Allocation behavior and performance remain proposals for evaluation.

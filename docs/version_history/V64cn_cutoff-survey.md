# V64cn — Document lossless cutoff storage candidates

**Timestamp:** 2026-12-22 01:06 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The experiment compares inline slabs and paired 60-byte records with exact binary storage. It accounts for slot index collisions, window metadata and promotion during edits. Runtime behaviour and saves are unchanged.

## Validation
- Checked height masks, reference ranges and byte counts against the documented layout and types.h.
- Host survey, builds and hardware measurements remain pending.

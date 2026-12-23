# V64eg — Explore 30-byte cuboid records

**Timestamp:** 2026-12-24 01:28 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The research note in docs/CUBOID_30.md outlines how to compare exact cuboid records against existing storage at equal RAM.

## Validation
- Checked that 5 B of masks, 1 B of metadata and six 4 B boxes total 30 B. With the alternative three-byte header, the three layouts fit 6, 8 and 9 boxes respectively.
- Enumerated the wall example and confirmed 42 stone voxels remain.
- Documentation only. No firmware builds or performance measurements.

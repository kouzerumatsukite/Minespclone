---
title: Explore 30-byte cuboid records
summary: Documented a six-cuboid layout with 4×4 skipping, alternative encodings and flipped-coordinate extrusion. Checked the byte budgets and doorway example.
---
The research note in docs/CUBOID_30.md outlines how to compare exact cuboid records against existing storage at equal RAM.

## Validation
- Checked that 5 B of masks, 1 B of metadata and six 4 B boxes total 30 B. With the alternative three-byte header, the three layouts fit 6, 8 and 9 boxes respectively.
- Enumerated the wall example and confirmed 42 stone voxels remain.
- Documentation only. No firmware builds or performance measurements.

# V64cp — Plan the first 120-byte pool implementation steps

**Timestamp:** 2026-12-22 01:50 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Start with the binary-to-air release regression and paired pool accounting. Compare relocation against the same workload and reserve before changing firmware.

## Validation
- Checked the plan against the host prototype and existing half allocator. Verified the unit arithmetic and internal documentation links.
- Documentation only. No new host tests, builds or board measurements.

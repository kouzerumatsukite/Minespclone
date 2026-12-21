# V64cs — Check pool ownership and bounded relocation

**Timestamp:** 2026-12-22 04:11 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The host allocator retains dirty removals, checks reserve boundaries and verifies ownership after operations. A bounded binary move can recover a pair for packed or extended allocation. The synthetic route and reference-layout costs are documented in the engine experiments draft.

## Validation

- Host allocator regression, stress and relocation checks passed.
- Firmware, save formats and device settings remain unchanged.

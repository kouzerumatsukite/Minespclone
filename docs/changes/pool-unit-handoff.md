---
title: Plan the first 120-byte pool implementation steps
summary: Documented host ownership tests, a bounded relocation experiment and the reference layout checks needed before device integration.
---
Start with the binary-to-air release regression and paired pool accounting. Compare relocation against the same workload and reserve before changing firmware.

## Validation
- Checked the plan against the host prototype and existing half allocator. Verified the unit arithmetic and internal documentation links.
- Documentation only. No new host tests, builds or board measurements.

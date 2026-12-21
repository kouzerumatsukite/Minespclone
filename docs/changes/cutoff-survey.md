---
title: Document lossless cutoff storage candidates
summary: Added a survey plan for uniform and per-column heights and checked the proposed byte budgets against the current residency layout.
---
The experiment compares inline slabs and paired 60-byte records with exact binary storage. It accounts for slot index collisions, window metadata and promotion during edits. Runtime behaviour and saves are unchanged.

## Validation
- Checked height masks, reference ranges and byte counts against the documented layout and types.h.
- Host survey, builds and hardware measurements remain pending.

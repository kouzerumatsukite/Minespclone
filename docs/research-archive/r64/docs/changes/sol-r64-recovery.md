---
title: Prototype bank-local R64 recovery
summary: Compare an isolated bank-local R64 recovery format with Luna’s R55 host baseline.
---
The standalone harness exercises sparse on-disk indexes, locator recovery and file replacement in disposable saves. It reports cold bank reads, edit cost, peak storage memory and compaction against the pinned R55 adapter.

## Validation

- Native Windows host benchmark and injected restart cases passed.
- espemu and physical hardware remain untested.

# V64dx — Prototype bank-local R64 recovery

**Timestamp:** 2026-12-24 01:27 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The standalone harness exercises sparse on-disk indexes, locator recovery and file replacement in disposable saves. It reports cold bank reads, edit cost, peak storage memory and compaction against the pinned R55 adapter.

## Validation

- Native Windows host benchmark and injected restart cases passed.
- espemu and physical hardware remain untested.

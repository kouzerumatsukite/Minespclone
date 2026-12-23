# V64dy — Measure smaller R64 bank checkpoints

**Timestamp:** 2026-12-24 01:27 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The experimental follow-up writes bank-local deltas between checked indexes and keeps the existing durable data and locator publication order.

## Validation

- Native Windows host benchmarks and 63 injected failure cases passed.
- espemu, LittleFS block traffic and physical power loss remain untested.

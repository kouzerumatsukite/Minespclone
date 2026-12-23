# V64dw — Survey R64 region storage

**Timestamp:** 2026-12-24 01:27 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Add a reproducible host survey of direct, paged and table snapshot reads,
fixed RAM indexes and checkpoint intervals. Include fault injection, process
restarts and raw results. R55 remains the production format pending device
measurements.

## Validation
- Host benchmark and restart checks cover the pinned R55 store and experimental R64 layouts.
- Firmware and physical hardware were not changed or tested.

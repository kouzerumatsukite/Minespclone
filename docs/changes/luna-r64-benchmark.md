---
title: Survey R64 region storage
summary: Add an isolated host benchmark for R64 and R55 indexing, durability and recovery. Keep production storage unchanged.
---
Add a reproducible host survey of direct, paged and table snapshot reads,
fixed RAM indexes and checkpoint intervals. Include fault injection, process
restarts and raw results. R55 remains the production format pending device
measurements.

## Validation
- Host benchmark and restart checks cover the pinned R55 store and experimental R64 layouts.
- Firmware and physical hardware were not changed or tested.

---
title: Measure smaller R64 bank checkpoints
summary: Test periodic sparse indexes against the frozen R64 recovery prototype and R55 on the same host workloads.
---
The experimental follow-up writes bank-local deltas between checked indexes and keeps the existing durable data and locator publication order.

## Validation

- Native Windows host benchmarks and 63 injected failure cases passed.
- espemu, LittleFS block traffic and physical power loss remain untested.

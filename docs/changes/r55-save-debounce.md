---
title: Research optional R55 idle-timeout save batching
summary: Opt-in 2 s idle and 10 s maximum drain-start scheduler; real NoSDK ESPemu continuous-building flash traffic fell from 7936 to 512 B, but four-slab bursts regressed.
---
Preserve instant RAM edits, existing R55 files and verified synchronous
eviction and Save & Exit. Drain fairly across frames; never mark unsaved
edits durable. Default unchanged pending representative build/movement and
hardware validation. See [R55 save debounce](../R55_SAVE_DEBOUNCE.md) for raw
benchmark, explicit durability tradeoffs, and cut/reboot evidence.

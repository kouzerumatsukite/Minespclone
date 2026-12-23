---
title: Default R55 idle-timeout save batching
summary: Default 2 s idle and 10 s maximum drain-start scheduler; controlled NoSDK ESPemu continuous four-slab writes fell 68.6%, but paused four-slab writes rose 16.9%.
---
Preserve instant RAM edits, existing R55 files and verified synchronous
eviction and Save & Exit. Drain fairly across frames; never mark unsaved
edits durable. Periodic queue remains available with
`MINESPCLONE_SAVE_DEBOUNCE=0`. Movement and physical-board validation remain
pending. See [R55 save debounce](../R55_SAVE_DEBOUNCE.md) for raw benchmark,
explicit durability tradeoffs, and cut/reboot evidence.

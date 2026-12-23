---
title: Research retained R55 dirty-file write handles
summary: NoSDK-only opt-in LRU write handles with checked per-edit sync, measured hardware-model costs and recovery tests; default unchanged.
---
Retain at most two write handles while their dirty regions remain active and close on LRU, region exit, compaction, low heap or world exit. Keep each edit synchronously committed and preserve the original R55 format. Host and ESPemu A/B tests measure the open/close reduction and RAM versus time, not a claimed reduction in flash erases. See [retained R55 write handles](../R55_RETAINED_WRITE_HANDLES.md).

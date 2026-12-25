---
title: Refactor Phase 5, world save, pool-diagnostics and retry globals in structs
summary: World save state is now `SaveState g_save`, pool load counters `PoolDiag g_pool_diag` and the failed-chunk retry state `WorldRetryState g_world_retry`; no behaviour change. Host tests pass, Arduino IRAM unchanged.
---
Refactor v2 Phase 5, world module (part 1). In `world/storage.h`, ten variables (save backoff and fail count, flash-full mode
and probe time, quit-save flag, save-screen text buffer, progress layout and overall count, and the web-set
`volatile` compaction-cancel flag) moved into `struct SaveState` / `g_save`. In `world/pool.h`, the five `pool_diag_*`
counters moved into `struct PoolDiag` / `g_pool_diag`. In `world/world_console.h`, six failed-chunk retry variables
moved into `struct WorldRetryState` / `g_world_retry`. Readers updated in ui, app, net, render and host tests. The pool
tables, residency state, region cache, gen-job queue and the flash-tier `g_fm`/`g_ft` are unchanged; why is in
`docs/REFACTOR_V2.md`.

## Validation
- source written: yes
- host tests: `bash tests/ui/run.sh` and `bash tests/cpp/run.sh` pass; `tools/hsweep_bench.cpp` and `live_surface_bench.cpp` compile
- firmware compile: Arduino ESP8266 vs main: IRAM 32,627 B unchanged, `.data` +16 B, `.bss` -16 B, flash -160 B. nosdk8266: `.text` identical, `.data` +16 B, `.bss` -16 B. The `MINESPCLONE_FLASH_CACHE` build was not compiled.
- emulator: nosdk image reaches gameplay; frame time 157.43 ms on both this branch and current main
- WASM: CI only
- hardware: not run.

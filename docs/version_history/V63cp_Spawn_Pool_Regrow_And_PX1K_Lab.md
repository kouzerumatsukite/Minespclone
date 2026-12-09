# V63cp — World entry with Log to Flash on; PX1-K aligned codec lab

- **Timestamp:** 2026-12-10 06:23 WITA (UTC+08:00)
- **Firmware:** `world.h` (`spawn_preload_pool_short`, `world_pool_release_hook`, `worldRegrowPoolForSpawn`, `worldPreloadSpawnWithRetry`; pool sizing via `worldFreeHeap()`), `device_ui.h` (`log_px1_suppressed`, `menuLogReleasePx1ForWorld`).
- **Tests:** new `tests/cpp/spawn_pool_retry_test.cpp` (in `tests/ui/run.sh`), `tests/ui/log_limit_test.cpp` case 10.
- **Lab:** `tools/px_lab/px1_k_gen.py`, `px1k.h` (generated), `px1_k_bench.cpp`; `docs/PX1_SPEC.md` §11 rewritten (PX1-K).
- **Result:** PX1-K aligned: logs 14.65% (1 KB window) / 17.79% (512 B window) vs 20.01% today; round trips exact.
- **Validation:** source ✅ · host tests ✅ · firmware compile ⬜ · hardware ⬜ (owner last flashed V63co).

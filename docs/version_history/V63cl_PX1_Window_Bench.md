# V63cl — PX1 encoder window benchmark

**Timestamp:** 2026-12-10 01:13 WITA (UTC+08:00)

See the changelog table. Build: `g++ -std=c++17 -O2 -DPX1_ENC_WINDOW=512 tools/px1_window_bench.cpp -o /tmp/pxw512 && /tmp/pxw512 logs...` (add `-DPX1_HASH_SETS=64` for the smaller hash; `PXW_FLUSH=2048` env for periodic flushes).

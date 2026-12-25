---
title: Refactor Phase 5, benchmark and Wi-Fi session globals in structs
summary: Benchmark state is now `BenchState g_bench` (core) and the shared Wi-Fi candidate state is `WifiSession g_wifi_session` (app); no behaviour change. Host tests pass, Arduino IRAM unchanged.
---
Refactor v2 Phase 5, core and app (part 1). In `core/engine_state.h`, 13 `bench_*` variables (request, requested/cancel flags
which stay `volatile`, active, hold, render_failed, hold_since, begin, frames, render_us, id, duration, warmup) moved into
`struct BenchState` / `g_bench`. In `app/device_session.h`, `wifi_ui_page`, `wifi_candidate_ssid`, `wifi_password_input`,
`wifi_candidate_pending` and `wifi_manager_connect_state` moved into `struct WifiSession` / `g_wifi_session`. Readers updated in
render, ui, net, app, the WASM engine adapter, host tests and `tools/` benches. The `tools/` capture and preview programs
also get the earlier Phase 5 renames (`g_menu`, `g_display`, `g_output`, `g_log`, `g_wifi_ui`) that they had missed.
`docs/REFACTOR_V2.md` lists the core and app state that stays ungrouped and why. World is not grouped yet.

## Validation
- source written: yes
- host tests: `bash tests/ui/run.sh` and `bash tests/cpp/run.sh` pass; `tools/hsweep_bench.cpp`, `live_surface_bench.cpp`, `ui_capture.cpp`, `oled_gameplay_check.cpp`, `oled_screens_preview.cpp` compile (`_splash_tmp.cpp` was already broken before this change)
- firmware compile: Arduino ESP8266 IRAM 32,627 B unchanged, `.data` -4 B, `.bss` 0 B against the oled PR. nosdk8266 `.text` identical, `.data` -4 B, `.bss` +24 B.
- emulator: nosdk image reaches gameplay, 147.0 ms frame vs 147.8 ms on main
- WASM: not built locally (CI builds `engine/simulator.cpp`)
- hardware: not run.

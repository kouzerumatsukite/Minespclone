---
title: Refactor Phase 5, log globals in one struct
summary: The session-log recorder's loose globals are now one `LogState g_log`; no behaviour change. Host UI and cpp tests pass; nosdk8266 and Arduino ESP8266 compile with IRAM unchanged.
---
Refactor v2 Phase 5, third module (`src/log/device_log.h`). Fifteen file-scope variables (`menu_log_record_enabled`,
`menu_log_ws_enabled`, `menu_log_record_file`, the PX1 window/table indexes and `log_px1_suppressed`,
`log_flush_index`, `log_limit_index`/`log_limit_pending`, the usage/other/session byte counters, the flash-reserve
pause and probe time, and `menu_log_last_flush_ms`) moved into `struct LogState` / `static LogState g_log`, declared
at the top of the file so no function moves. The index defaults that depended on later constants are literals
checked by a `static_assert`. `log_timing` (already a struct) stays. Readers updated in `device_px1_bench.h`,
`device_mem_view.h`, `menu_settings.h` and the UI host tests.

## Validation
- source written: yes
- host tests: `bash tests/ui/run.sh` and `bash tests/cpp/run.sh` pass
- firmware compile: nosdk8266 160 MHz vs the usb-only build: `.text` 28,648 B both, `.data` +116 B, `.bss` -112 B. Arduino ESP8266 vs net-only: IRAM 32,627 B both, `.data` -8 B, `.bss` +8 B.
- hardware: not run.

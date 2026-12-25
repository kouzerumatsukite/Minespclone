# V64fc — Refactor Phase 5, net globals in structs

**Timestamp:** 2026-12-25 10:53 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Refactor v2 Phase 5, second module (`src/net/server.h`). `net_portal_enabled`, `net_dns`, `net_dns_running`,
`net_mdns_running` and `ws_console_capture` moved into `struct NetState` / `static NetState g_net`.
`adminPending`, `adminBusy`, `adminStatus` and `adminResult` moved into `struct AdminState` / `static AdminState g_admin`.
`ws_ctrl` (already a struct with the `volatile` request fields), `ws_server`, `msc_router`, `msc_routes`, the
`files_*` state and `adminMux` stay where they are. Readers updated in `menu_model.h`, `menu_settings.h`,
`device_player.h`, `device_session.h` and the two UI host tests.

## Validation
- source written: yes
- host tests: `bash tests/ui/run.sh` passes
- firmware compile: Arduino ESP8266 3.1.2 (d1_mini, 160 MHz) builds; vs main IRAM 32,627 B both, `.data` 2,700 -> 2,780 B, `.bss` 35,960 -> 35,880 B, flash code 869,512 -> 869,480 B. nosdk8266 does not contain the web server.
- hardware: not run.

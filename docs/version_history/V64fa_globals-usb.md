# V64fa — Refactor Phase 5, usb globals in one struct

**Timestamp:** 2026-12-25 10:17 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Refactor v2 Phase 5, first module (`src/usb/usb_host.h`). `mem`, `active`, `job`, `cap_status`, `cap_runs`,
`bus_reset`, `job_ack_data`, `per_q8`, `cyc_ms`, `last_event`, `fail_logged`, `held_keys`, `isr_next`,
`keepalive` and the two host-test mocks moved into `struct State` with one `static State g_usb`. The request
flags set for the interrupt stay `volatile`, `keepalive` stays in DRAM, and the interrupt functions keep their
`IRAM_ATTR`. `device_mem_view.h` and `tests/ui/usb_menu_test.cpp` read `usbhost::g_usb.*`.

## Validation
- source written: yes
- host tests: `bash tests/ui/run.sh` passes
- firmware compile: nosdk8266 160 MHz / flash 80 builds; vs main `.text` 28,708 -> 28,648 B, `.data` 1,044 -> 1,064 B, `.bss` 11,784 -> 11,760 B. Arduino, nonos and ESP32 not compiled here.
- hardware: not run. The plan asks for a board flash every two PRs.

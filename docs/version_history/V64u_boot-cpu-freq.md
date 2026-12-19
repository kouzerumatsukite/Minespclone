# V64u — Print CPU frequency in boot log

**Timestamp:** 2026-12-19 00:39 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

`beginBoot()` in `device_diagnostics.h` prints the running CPU frequency (`ESP.getCpuFreqMHz()`) and flash
clock (`ESP.getFlashChipSpeed()`) right after the reset-info line, so the 80/160 MHz setting is visible in
every boot capture.

## Validation
- level 1 (source exists) only; host tests, firmware compile and hardware not run.

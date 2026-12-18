---
title: Print CPU frequency in boot log
summary: Serial boot log now prints a "[BOOT] CPU <n> MHz, flash <n> MHz" line. Not compiled or flashed.
---
`beginBoot()` in `device_diagnostics.h` prints the running CPU frequency (`ESP.getCpuFreqMHz()`) and flash
clock (`ESP.getFlashChipSpeed()`) right after the reset-info line, so the 80/160 MHz setting is visible in
every boot capture.

## Validation
- level 1 (source exists) only; host tests, firmware compile and hardware not run.

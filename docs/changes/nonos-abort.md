---
title: nonos8266 links again (abort for _printf_float)
summary: nonos8266 defines abort(), which newlib's __assert_func needs once -u _printf_float is linked; the Pages build failed with "undefined reference to abort". Built here at 80 and 160 MHz.
---
`-u _printf_float` (added for the empty `[OLED2]` rate logs) pulls newlib's float printf, which references
`__assert_func` → `abort()`. The Arduino core defines `abort()` (postmortem panic); the NONOS SDK does not, so the
Pages build stopped at the link. `nonos8266/nonos_boot.c` now has an `abort()` that logs `[ABORT]` over `os_printf`
and calls `system_restart()`.

## Validation
- firmware compile: `nonos8266/build-nonos.sh` with the esp8266 core 3.1.2 SDK and its xtensa-lx106 gcc 10.3 toolchain
  (same versions as the Pages workflow), MAIN_MHZ=80 and 160: links. IRAM 28,368 / 32,768 B, DRAM static 43,128 B,
  IROM 671,360 B.
- hardware: not flashed.

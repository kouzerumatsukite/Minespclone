---
title: nosdk8266 boot crash fix (LoadStoreError emulation)
summary: nosdk8266 now emulates byte/halfword loads and stores to flash/IRAM, fixing "Fatal exception (3)" at boot on hardware. Compiled only; not flashed.
---
First hardware flash of nosdk8266 failed to boot: `Fatal exception (3): epc1=0x40214075 excvaddr=0x4026aaa2`, repeated.
EXCCAUSE 3 is LoadStoreError: `memcpy` (epc1) did an 8/16-bit load from a string literal in the flash cache window
(0x4026aaa2 is inside the "ring-shift" literal). The ESP8266 only allows 32-bit accesses there. The emulator does not
enforce this, so it was never seen before.

`nosdk_boot.c` now registers an exception-3 handler through the Boot ROM xtos table (`_xtos_set_exception_handler`),
installed first thing in `nosdk_entry` (IRAM, before the flash cache is enabled). It decodes l8ui / l16ui / l16si /
s8i / s16i at EPC, does the aligned 32-bit access, writes the result into the saved frame and skips the instruction
(same method as the Arduino core's `core_esp8266_non32xfer.cpp`). Any other faulting instruction falls through to the
ROM's unhandled path, as before. Costs ~300 B IRAM. Byte reads of flash stay slow (~hundreds of cycles each).

Caveat: the ROM wrapper re-enables interrupts before calling the handler; EXCVADDR is read as its first instruction.
Same caveat as the Arduino core with the stock ROM wrapper.

## Validation
- source: level 1
- firmware compile (nosdk8266, 160 MHz): level 5, built locally with gcc-xtensa-lx106 13.2
- hardware: NOT validated; needs a flash to confirm boot

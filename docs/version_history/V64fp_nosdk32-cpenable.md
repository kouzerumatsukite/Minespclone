# V64fp — nosdk32 turns on the FPU at boot

**Timestamp:** 2026-12-28 20:58 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Neither the ESP32 ROM nor the ESP-IDF 2nd-stage bootloader sets CPENABLE (ESP-IDF apps turn coprocessor 0 on
lazily per FreeRTOS task), and `nosdk32` never did either, so the first FPU instruction (in practice the TFT menu
font, `menuFontDrawTft`) raised Coprocessor0Disabled and the ROM vector had no handler. `call_start_cpu0()` now
writes CPENABLE = 1 and `rsync`s as its first step, before the watchdog set-up, `.bss`, the clock switch and the
C++ constructors. `nosdk32` installs no interrupt handlers, so the FPU registers need no save or restore.

## Validation
- firmware compile: `MAIN_MHZ=240 ./platforms/nosdk32/build-nosdk32.sh` (esp-14.2.0 toolchain) ok, +8 B of code.
- esp32emu (espemu PR 93, classic ESP32 core), without `--cpenable`: main stops with Coprocessor0Disabled at
  675 ms; with this change the boot reaches `[UI] TFT menu | page Minespclone` and runs to the 3 s limit.
  Emulator only; no board run yet.

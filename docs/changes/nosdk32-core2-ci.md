---
title: nosdk32 bare-metal ESP32 target, Arduino-ESP32 core 2.x builds, emulator merged images
summary: New nosdk32/ bare-metal classic ESP32 target (240/160/80 MHz app images @ 0x10000) and esp32_core2_* PlatformIO envs (espressif32 6.9 / core 2.0.17); Pages CI builds both plus 4 MB merged nosdk32 images, and the web flasher lists them. nosdk32 now switches the PLL to its build MHz (bootloader leaves 80). nosdk32 cross-compiles; core 2.x and hardware untested.
---
Owner patch made against ced7b94, applied on top of main (V64k) with a 3-way merge: main already had
`huge_app.csv` for the 3.x ESP32 envs, so that hunk was already in place. Patch file had LF endings.

What it adds:

- `nosdk32/`: bare-metal classic ESP32 (`esp32dev`) target with no FreeRTOS, ESP-IDF or Wi-Fi.
  `nosdk32_boot.c` is entered as `call_start_cpu0` by the normal 2nd-stage bootloader, disables the
  RTC/TIMG0/TIMG1 watchdogs, zeroes `.bss`, runs constructors, and runs `setup()`/`loop()`. It has
  polled UART0, GPIO, a polled VSPI (SPI3) master, ROM `SPIRead`/`SPIWrite`/`SPIEraseSector` for
  LittleFS (shared `nosdk8266/littlefs`), a free-list heap over the rest of DRAM and newlib stubs.
  `nosdk32/shim/` holds the Arduino/LittleFS/LovyanGFX/Wi-Fi shims the firmware headers need.
- `nosdk32/build-nosdk32.sh` (`MAIN_MHZ`=240/160/80) and `nosdk32/make-merged-bin.py`, which wraps the
  0x10000 app image with the bootloader and partition table taken from a core 2.x factory image into
  a 4 MB image for esp-emu / esp32sim / QEMU.
- `platformio.ini`: `[esp32_core2_base]` (`espressif32@^6.9.0`, Arduino-ESP32 2.0.17, `huge_app.csv`)
  with `esp32_core2_240mhz`, `_160mhz`, `_80mhz`.
- `static.yml`: `build-arduino-esp32-core2` and `build-nosdk32` jobs, merged-image step in `deploy`,
  manifest entries `arduino_esp32_core2`, `nosdk32` (offset 0x10000) and `nosdk32_emu`.
- `web/flasher.html`: labels for the three new targets (the flasher already honours `offset`).
- CPU clock fix (added in review): the patch never set the PLL, and the IDF 2nd-stage bootloader hands
  over at 80 MHz, so the 160/240 MHz builds would have run at 80 MHz with timing 2x/3x slow.
  `nosdk32_clock_init()` now runs IDF v4.4's `rtc_clk_cpu_freq_set_config()` sequence from IRAM using
  only mask-ROM calls (`rom_i2c_writeReg` @ 0x400041a4, `ets_update_cpu_frequency_rom` @ 0x40008550,
  `ets_delay_us`): XTAL, BBPLL reset, 320 MHz (80/160) or 480 MHz (240) PLL with the efuse HP core
  voltage for 240, then `CPUPERIOD_SEL`. 40/26/24 MHz crystals are handled; anything else stays at the
  bootloader clock. `nosdk_cpu_mhz` (used by `millis()`/`micros()`/`delay()`) is read back from the
  clock registers, so timing stays right even if the switch is skipped. Boot prints
  `[nosdk32] CPU <n> MHz (MAIN_MHZ <m>, XTAL <x> MHz)`. `MAIN_MHZ` other than 80/160/240 is a compile error.
- `tools/gen_code_map.py`: nosdk32 files and a lookup row. `.gitignore`: `.pio/`, `nosdk32/build/`.

## Validation
- Level 1 (source): yes.
- Level 5, nosdk32: `./nosdk32/build-nosdk32.sh` with xtensa-esp32-elf-gcc 12.2.0_20230208 and esptool
  5.7.0 builds at 240, 160 and 80 MHz on this tree (before the clock fix: app image 459680 bytes; IROM 328540, DROM 66232,
  IRAM 472, DRAM data 1244 + bss 16448 bytes). `esptool image-info` shows a valid ESP32 image,
  entry `call_start_cpu0` at 0x400d0540. With the clock fix: 459952 / 459952 / 459936 bytes
  (240/160/80); disassembly shows `nosdk32_set_cpu_pll` and its literal pool in IRAM, calling only
  the three ROM functions. ROM addresses and register values checked against ESP-IDF v4.4.7 sources.
- Level 5, core 2.x envs: not run (PlatformIO registry not reachable from the review container). First
  real compile happens in the Pages workflow after merge.
- Levels 6-7: not flashed. The clock switch is the first thing to check on hardware: the boot line
  should say `CPU 240 MHz` for the 240 build, and `millis()` should match a stopwatch. nosdk32 and core 2.x builds have never run on hardware or in an emulator.

## Open issues (review, unverified on hardware)
- `nosdk_flash_*` call the ROM SPI flash routines from code that lives in flash (IROM) with the cache
  enabled. On ESP32 this normally needs the cache disabled and the caller in IRAM, so LittleFS
  access may crash.
- GPIO helpers route through the GPIO matrix but do not set the IO_MUX function to GPIO or enable
  inputs; pins whose reset function is not GPIO may not drive or read.
- No stack switch: the app keeps the bootloader's stack; `_stack_top` is defined but unused.
- `deploy` needs every build job, so a failure in the new core 2.x or nosdk32 jobs blocks the whole
  Pages deploy.

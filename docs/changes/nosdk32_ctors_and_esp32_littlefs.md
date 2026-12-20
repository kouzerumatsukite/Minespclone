---
title: nosdk32 C++ constructors and Arduino-ESP32 LittleFS auto-format
summary: Include .ctors in nosdk32's linker init array so the TFT panel initializes, set MADCTL BGR in its LovyanGFX shim, and pass formatOnFail=true to LittleFS.begin on Arduino-ESP32.
---
Testing `nosdk32` and `arduino_esp32` (core 2.x and 3.x) in Espressif `esp-emu` v1.6.0 uncovered two boot issues:

1. **`nosdk32` emitted zero SPI transactions** because `xtensa-esp32-elf-g++` placed global C++ constructors (`LGFX_ESP8266_ST7735 lcd`) in `.ctors`, which `nosdk32/ld/esp32_nosdk.ld` omitted from `__init_array_start..__init_array_end`. Adding `KEEP(*(SORT(.ctors.*)))` and `KEEP(*(.ctors))` (matching `nosdk8266/ld/minespclone_nosdk.ld`) enables TFT initialization and menu rendering in `esp-emu`. `nosdk32/shim/LovyanGFX.hpp` also sets the `BGR` bit (`0x08`) in `MADCTL` to match `Panel_ST7735S` and `nosdk8266`.
2. **`arduino_esp32` failed to mount LittleFS on blank flash** (`Corrupted dir pair at {0x0, 0x1}`), blocking `Start New World`, because ESP32's `LittleFS.begin(bool formatOnFail)` defaults to `false` (unlike ESP8266 and `nosdk32`). `device_app.h` now calls `LittleFS.begin(true)` on Arduino-ESP32.

Note on `esp-emu` v1.6.0 co-simulation: `arduino_esp32`'s LovyanGFX DMA/chunked transfers are truncated to 64-byte SPI FIFO chunks by `esp-emu`, and `nosdk32`'s ROM `SPIWrite` (`0x40062d50`) has word 0 overwritten with `0x00000002` by `esp-emu`'s `SPI1` `RDSR` during `SPI_page_program`, causing `lfs_format` to fail with `LFS_ERR_NOSPC` (`-28`) in the emulator.

## Validation
- host tests: `bash tests/ui/run.sh` (pass, `release_bump.py --check` pass)
- firmware compile: `MAIN_MHZ=240 ./nosdk32/build-nosdk32.sh`
- emulator (`esp-emu` v1.6.0 native + WASM): `nosdk32` boots, initializes ST7735 over VSPI (`484,205` pixels, crisp `NEW WORLD` menu); `arduino_esp32` (core 2.x/3.x) boots to menu
- hardware: not run

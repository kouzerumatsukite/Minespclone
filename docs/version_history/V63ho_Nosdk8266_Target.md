# V63ho — Experimental bare-metal ESP8266 target (`nosdk8266`)

**Timestamp:** 2026-12-16 04:15 WITA (UTC+08:00)

## Summary
Added an experimental bare-metal ESP8266 target under `nosdk8266/` that compiles and links the real Minespclone firmware headers without the Espressif NonOS SDK, Wi-Fi, or LwIP stack, reclaiming nearly the full 80 KiB DRAM for the voxel engine while keeping real hardware drivers for the handheld display, USB keyboard/mouse host, and persistent flash world storage.

## Architecture & What's Included
- **Boot, PLL overclock & ROM plumbing (`nosdk8266/nosdk_boot.c`, `nosdk8266/ld/minespclone_nosdk.ld`, `nosdk8266/ld/rom_addresses.ld`, `nosdk8266/rom_trampolines.S`):**
  - Bare-metal entry (`nosdk_entry`) zeroing `.bss`, configuring PLL clocks (`MAIN_MHZ` = `52`/`80`/`115`/`160`/`173`/`231`/`320`), enabling flash cache (`Cache_Read_Enable`), and running C++ `.init_array` constructors before `setup()`/`loop()`.
  - IRQ-masked IRAM flash helpers (`nosdk_flash_read`, `nosdk_flash_write_sector`) wrapping ROM `SPIRead`/`SPIEraseSector`/`SPIWrite`.
  - 2-instruction `movi a8, ROM_ADDR; jx a8` trampolines in `.irom0.text` so `picolibc` (`call0`, ±512 KiB range) can call ESP8266 mask ROM soft-float/integer routines.
- **Real ESP8266 hardware drivers:**
  - **USB low-speed host:** `firmware/minespclone/usb_host.h` (`MINESPCLONE_USB_HW = 1`, D+ `GPIO15`, D- `GPIO0`, Xtensa `CCOMPARE0` Timer0 ISR) linked directly into IRAM (`0x4010xxxx`).
  - **ST7735 128×128 TFT:** direct HSPI register driver (`nosdk8266/shim/LovyanGFX.hpp`, `SCK=14`, `MOSI=13`, `CS=4`, `DC=5`, `RST=16`).
  - **UART0 Serial, RTC user memory (`0x60001200`), and 4 KiB flash-sector EEPROM (`0x3FB000`).**
- **Persistent world storage (`nosdk8266/shim/FS.h`, `nosdk8266/littlefs/`):**
  - Upstream LittleFS v2.9.3 on raw SPI flash at `0x200000..0x3F7FFF` (504 × 4 KiB blocks, 2,016 KiB on 4 MiB flash), 256 B read / program / cache, 16 B lookahead, wear leveling. (Corrected in V63hq: this note first described a custom `NosdkFlashFS` that was replaced by LittleFS before commit; its code is not in the repository.)
- **Network shims:** `ESP8266WiFi`, `ESPAsyncWebServer`, `ESPAsyncTCP`, `DNSServer`, and `ESP8266mDNS` are no-op shims adapted from `tests/mock/` so Wi-Fi/LwIP consume 0 B of RAM.
- **Build & test tooling:** `nosdk8266/build-nosdk.sh` (prints IRAM/DRAM/IROM/free-heap summary and invokes `esptool.py elf2image` if installed) and `nosdk8266/test_flash_fs.cpp`.

## Linked Memory Footprint (`MAIN_MHZ=160`)

Corrected in V63hq: the figures below were measured on an earlier build, most likely the `NosdkFlashFS` draft (its `.bss` is about 9.5 KB larger). The committed LittleFS build (with the V63hq link fix) measures IRAM 3,388 B, DRAM 9,552 B (`.data` 976, `.bss` 8,576), free heap 66,224 B, IROM 352,000 B.

- **IRAM (`.text`):** 3,260 / 32,768 B (9.9%)
- **DRAM (`.data + .bss`):** 19,064 / 81,920 B (`.data` = 1,012 B, `.bss` = 18,048 B)
- **DRAM free heap:** 56,712 B (55.38 KiB) contiguous at boot (6 KiB stack reserved)
- **Flash (`.irom0.text`):** 334,664 / 983,040 B (326.8 KiB)

## Verification Status
- **Source written:** `nosdk8266/` target, LittleFS wrapper (`shim/FS.h`), build script, docs.
- **Host tests:** `nosdk8266/test_flash_fs.cpp` passes with LittleFS over a 4 MiB simulated SPI flash (auto-format, 4-byte alignment checks, multi-sector R/W, append, `r+` + `truncate`, `rename`, `openDir`, 80 files, remount persistence).
- **Xtensa cross-compile & link:** as committed, the link failed on `__umulsidi3` (fixed in V63hq); the draft `minespclone_nosdk.elf` compiled and linked cleanly with `xtensa-lx106-elf-g++` (`MAIN_MHZ=160`); IRAM placement of `usbhost::tick` and `usbhost::sendLevels` and ELF `PT_LOAD` segments verified via `nm` and `readelf -l`.
- **Hardware:** Not yet flashed or tested on real ESP8266 hardware.

## Credits
- **Charles Lohr (`cnlohr`) — [`cnlohr/nosdk8266`](https://github.com/cnlohr/nosdk8266)** (MIT License, Copyright (c) 2016 CNLohr): bare-metal ESP8266 boot concept, ROM symbol address table (`nosdk8266/ld/rom_addresses.ld`), and PLL clock/overclock register sequences (`nosdk8266/nosdk_boot.c`).

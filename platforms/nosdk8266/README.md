# Minespclone `nosdk8266` (Bare-Metal ESP8266 Experimental Target)

Bare-metal ESP8266 target for Minespclone built on the bare-metal boot and PLL overclocking techniques from Charles Lohr's [`cnlohr/nosdk8266`](https://github.com/cnlohr/nosdk8266): no Espressif NonOS SDK, no Wi-Fi/LwIP stack, full 80 KiB DRAM available to the engine (**~64.7 KiB free heap at boot** in the V63hq 160 MHz build), real hardware drivers for the ST7735 TFT + bit-banged USB low-speed host, and upstream LittleFS v2.9.3 on raw SPI flash for persistent worlds.

## Supported Frequencies (`MAIN_MHZ`)

Set `MAIN_MHZ` before building (default: `160`). All 7 valid frequencies defined in `platforms/nosdk8266/nosdk_boot.c`:

| `MAIN_MHZ` | CPU Clock | Peripheral / UART Base Clock | Notes |
|---:|---:|---:|---|
| `52` | 52 MHz | 52 MHz | Underclock (no PLL boost) |
| `80` | 80 MHz | 80 MHz | Stock ESP8266 default |
| `115` | 115 MHz | 115 MHz | Overclocked peripheral bus (1× CPU) |
| **`160`** | **160 MHz** | **80 MHz** | **Default / recommended** (stock 2× CPU turbo) |
| `173` | 173 MHz | 173 MHz | Overclocked peripheral bus (1× CPU) |
| `231` | 231 MHz | 115 MHz | Overclock (2× CPU over 115 MHz bus) |
| `320` | 320 MHz | 160 MHz | Extreme overclock (chip & flash silicon dependent) |

`usb_host.h` (`per_q8` bit timing) and the HSPI TFT divider (about 20 MHz or less, V64m) scale automatically with `MAIN_MHZ`, while UART0 stays at **115200 baud**. Frequencies above `160` MHz are overclocked and depend on individual ESP8266 silicon and flash SPI clock limits.

## Build & Upload on Windows

### Option A: Native Windows (`nosdk8266\build-nosdk.bat`)
Requires the **ESP8266 board package installed in Arduino IDE** (the script auto-detects `xtensa-lx106-elf-gcc.exe` and `esptool.py` inside `%LOCALAPPDATA%\Arduino15\packages\esp8266\`, or uses `xtensa-lx106-elf-gcc` / `python -m esptool` on `PATH`).

```bat
:: 1. Build ELF + flashable .bin images at 160 MHz
nosdk8266\build-nosdk.bat

:: 2. Build and upload directly to your board (check Device Manager -> Ports for COMx)
nosdk8266\build-nosdk.bat COM3

:: 3. Override frequency or flash mode (dio / dout)
set MAIN_MHZ=231
set FLASH_MODE=dout
nosdk8266\build-nosdk.bat COM3
```

### Option B: Build in WSL2, Upload from Windows
1. In **WSL2 (Ubuntu/Debian)**:
   ```bash
   sudo apt-get update
   sudo apt-get install gcc-xtensa-lx106 binutils-xtensa-lx106 picolibc-xtensa-lx106-elf
   MAIN_MHZ=160 ./platforms/nosdk8266/build-nosdk.sh
   ```
2. In **Windows PowerShell / CMD** (`pip install esptool`):
   ```powershell
   python -m esptool --chip esp8266 elf2image --flash_mode dio --flash_size 4MB `
     -o nosdk8266\build\minespclone_nosdk- nosdk8266\build\minespclone_nosdk.elf

   python -m esptool --chip esp8266 --port COM3 --baud 460800 write_flash `
     --flash_mode dio --flash_size 4MB `
     0x00000 nosdk8266\build\minespclone_nosdk-0x00000.bin `
     0x10000 nosdk8266\build\minespclone_nosdk-0x10000.bin
   ```

After flashing, open a serial monitor at **115200 baud** (Arduino Serial Monitor, PuTTY, or `python -m serial.tools.miniterm COM3 115200`). If the board fails to boot with `--flash_mode dio`, retry with `--flash_mode dout`.

## Build, Host Test & Upload on Linux

```bash
sudo apt-get install gcc-xtensa-lx106 binutils-xtensa-lx106 picolibc-xtensa-lx106-elf

# Run host unit test for LittleFS over the simulated 4 MiB SPI flash
gcc -O2 -Iplatforms/nosdk8266/littlefs -c platforms/nosdk8266/littlefs/lfs.c -o /tmp/lfs.o
gcc -O2 -Iplatforms/nosdk8266/littlefs -c platforms/nosdk8266/littlefs/lfs_util.c -o /tmp/lfs_util.o
g++ -std=gnu++17 -O2 -Wall -Iplatforms/nosdk8266/shim -Iplatforms/nosdk8266/littlefs platforms/nosdk8266/test_flash_fs.cpp \
  /tmp/lfs.o /tmp/lfs_util.o -o /tmp/test_flash_fs && /tmp/test_flash_fs

# Cross-compile & link bare-metal ESP8266 ELF (replace 160 with any valid MAIN_MHZ)
MAIN_MHZ=160 ./platforms/nosdk8266/build-nosdk.sh

# Convert & flash (if esptool.py is installed)
esptool.py --chip esp8266 elf2image --flash_mode dio --flash_size 4MB \
  -o platforms/nosdk8266/build/minespclone_nosdk- platforms/nosdk8266/build/minespclone_nosdk.elf
esptool.py --chip esp8266 --port /dev/ttyUSB0 --baud 460800 write_flash \
  --flash_mode dio --flash_size 4MB \
  0x00000 platforms/nosdk8266/build/minespclone_nosdk-0x00000.bin \
  0x10000 platforms/nosdk8266/build/minespclone_nosdk-0x10000.bin
```

## What Is Real Hardware vs. Stubbed

**Real ESP8266 hardware:**
- **Boot & PLL (`nosdk_boot.c`)**: `Cache_Read_Enable(0,0,1)`, `.bss` zeroing, C++ `.init_array` ctors, configurable `MAIN_MHZ`, IRQ-masked IRAM flash ops (`nosdk_flash_read` / `nosdk_flash_write_sector`).
- **USB Low-Speed Host (`firmware/minespclone/src/usb/usb_host.h`, `MINESPCLONE_USB_HW = 1`)**: Bit-banged D+ (`GPIO15`) / D- (`GPIO0`), Xtensa `CCOMPARE0` Timer0 ISR (`ets_isr_attach` / `unmask` / `mask`), `usbhost::tick()` and `usbhost::sendLevels()` linked into IRAM (`0x4010xxxx`).
- **ST7735 128×128 TFT (`shim/LovyanGFX.hpp`)**: Direct HSPI register driver (`SCK=14`, `MOSI=13`, `CS=4`, `DC=5`, `RST=16`).
- **HSPI for the grey OLED's SPI transports (`shim/SPI.h`, V64m)**: `SPI.begin()` switches GPIO12/13/14 to HSPI and sets `SPI1U` / `SPI1U1` / `SPI1C` like the Arduino core's `SPIClass`; `setFrequency()` writes an exact APB / n divider to `SPI1CLK` (`0x60000118`). `SPI.end()` gives the pins back to GPIO.
- **FRC1 Timer1 (`nosdk_boot.c`, `shim/Arduino.h`, V64m)**: `timer1_*` on the FRC1 registers and IRQ 9 (`ets_isr_attach`), as `core_esp8266_timer.cpp`; ticks are given for an 80 MHz timer clock and rescaled when `MAIN_MHZ` runs the APB at another rate. Used by the SPI async transport.
- **UART0 Serial (`nosdk_boot.c`, `shim/Arduino.h`)**: Direct UART0 FIFO TX/RX at 115200 baud.
- **RTC User Memory (`shim/Arduino.h`)**: Direct `0x60001200` word read/write.
- **EEPROM (`shim/EEPROM.h`)**: 4 KiB flash sector backed by ROM `SPIRead` / `SPIEraseSector` / `SPIWrite` (at `0x3FB000`).
- **Persistent World Storage (`shim/FS.h`, `littlefs/`)**: upstream LittleFS v2.9.3 (BSD-3-Clause) on raw SPI flash at `0x200000..0x3F7FFF` (504 × 4 KiB blocks = 2,016 KiB on 4 MiB flash; EEPROM at `0x3FB000` and RF calibration untouched):
  - Read / program / cache size 256 B, lookahead 16 B, `block_cycles` 500 (wear leveling across the whole area).
  - Copy-on-write metadata, so power loss mid-write keeps the last committed state.
  - No fixed file count, real directories; `.r55` region files, `seek`, `"a"` append, `"r+"` + `truncate`, `rename`, `remove`, `mkdir`, `openDir`, `format`.
  - RAM: the `LittleFS` object is 744 B of `.bss`; each open file allocates a 428 B `File::Impl` (256 B cache) on the heap. LittleFS code is about 16 KB of flash.
  - An earlier draft used a custom `NosdkFlashFS` (ping-pong superblocks, 64-entry FAT, 8 KiB `.bss`); it was replaced by LittleFS before V63ho was committed and its code is not in the repository.

**Stubbed (adapted from `tests/mock/`):**
- `ESP8266WiFi`, `ESPAsyncWebServer`, `ESPAsyncTCP`, `DNSServer`, `ESP8266mDNS` (no-op stubs; zero Wi-Fi RAM overhead).

## Notes & Verification Status
- **Host tests:** `platforms/nosdk8266/test_flash_fs.cpp` passes against a 4 MiB simulated SPI NOR flash (4-byte alignment enforced): auto-format on blank flash, multi-sector write/read, append + `r+` overwrite + `truncate`, `rename` + `openDir`, 80 files in one directory, remount persistence.
- **Xtensa cross-compile & link:** `minespclone_nosdk.elf` compiled and linked cleanly on Linux (`MAIN_MHZ=160`); `build-nosdk.bat` has not been executed on a Windows host yet.
- **Emulator (V64m):** in the owner's `esp8266-emulator-gui` fork, with a ROM `_UserExceptionVector` entry added (this target keeps the ROM's VECBASE, which the fork did not emulate, so no interrupt reached a handler): OLED-only grey demos run on I2C, SPI (181 planes/s at 2 bit) and SPI async (100 planes/s, the 10 ms plane-time cap) at 2 and 4 bit; TFT gameplay and the dual wiring unchanged.
- **Hardware:** **Not yet flashed or tested on real ESP8266 hardware.**
- `rom_trampolines.S` places 2-instruction `movi a8, ROM_ADDR; jx a8` tail-call trampolines in `irom0_0_seg` so Debian's `picolibc` (compiled without `-mlongcalls`) can reach ESP8266 mask ROM math routines via short `call0`.

## Credits & License
- **Charles Lohr (`cnlohr`) — [`cnlohr/nosdk8266`](https://github.com/cnlohr/nosdk8266)** (MIT License, Copyright (c) 2016 CNLohr): bare-metal ESP8266 boot architecture, ROM symbol address table (`platforms/nosdk8266/ld/rom_addresses.ld`), and PLL clock/overclock register sequences (`platforms/nosdk8266/nosdk_boot.c`).

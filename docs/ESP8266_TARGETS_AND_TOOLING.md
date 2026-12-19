# ESP8266 Firmware Targets, Emulation & Standalone Web Flasher

*Recorded: 2026-12-16 23:13 WITA (UTC+08:00), baseline `origin/main` `0cdf082` (V63hr).*

This document summarizes the ESP8266 toolchain bring-up, footprint and compile-time comparison across all three ESP8266 build targets, headless LX106 emulation testing, and the standalone browser flasher (`web/flasher.html`).

---

## 1. Three ESP8266 Targets Compared (`0cdf082`, 160 MHz, `4M2M`, `vt=flash`)

| Metric | `nosdk8266` (no Wi-Fi) | `nonos8266` (Wi-Fi + lwIP2) | `arduino_esp8266` (3.1.2) |
| :--- | :--- | :--- | :--- |
| **SDK / Core** | Bare-metal (`cnlohr/nosdk8266`) + upstream LittleFS v2.9.3 | `NONOSDK22x_190703` + `liblwip2-536.a` + upstream LittleFS v2.9.3 | `esp8266:esp8266@3.1.2` + `LovyanGFX` + `ESP Async WebServer` |
| **Clean build time (VM)** | 11.16 s | 11.80 s | 68.72 s (warm sketch-only: 3.86 s) |
| **Flash `.bin` size** | 404.9 KiB merged (414,616 B) | 653.4 KiB `eboot`+app (669,072 B)* | 821.8 KiB `eboot`+app (841,472 B) |
| **IROM (`.irom0.text`)** | 340.9 KiB (349,080 B) | 614.3 KiB (629,092 B) | 776.0 KiB (794,632 B, 75%) |
| **IRAM (`.text`)** | 3,936 / 32,768 B (12.0%) | 27,896 / 32,768 B (85.1%) | 32,055 / 32,768 B (97.8%) |
| **IRAM headroom** | 28,832 B | 4,872 B | **713 B** |
| **Static DRAM** | 9,024 / 81,920 B (11.0%) | 41,328 / 81,920 B (50.4%) | 44,972 / 80,192 B (56.1%) |
| **Static free DRAM at boot** | 65.19 KiB (66,752 B) | 39.64 KiB (40,592 B) | 34.39 KiB (35,220 B) |

*\*`nonos8266` `.bin` measured prior to the +144 B IROM / +56 B IRAM `phy_init_data` spoof addition.*

### Post-GC Arduino ESP8266 Linker Map Breakdown (`minespclone.ino.elf`)
- **ESP8266 NONOS SDK (Wi-Fi/PHY/PP):** 22,498 B IRAM, 24,350 B static DRAM (1,126 DATA+RO, 23,224 BSS), 150,934 B IROM
- **Minespclone sketch:** 3,536 B IRAM, 12,275 B static DRAM (4,268 DATA+RO, 8,007 BSS), 396,324 B IROM
- **Arduino `core.a`:** 4,900 B IRAM, 1,545 B static DRAM, 25,560 B IROM
- **`ESP_Async_WebServer`:** 57 B IRAM, 1,905 B static DRAM, 33,944 B IROM
- **`libc` / `libstdc++` / `libgcc`:** 438 B IRAM, 1,969 B static DRAM, 44,189 B IROM
- **`lwIP2` (SDK):** 0 B IRAM, 1,458 B static DRAM, 44,341 B IROM
- **`LittleFS` (Arduino):** 0 B IRAM, 500 B static DRAM, 25,826 B IROM
- **`LovyanGFX`:** 0 B IRAM, 385 B static DRAM, 37,718 B IROM
- **Largest firmware IRAM symbols:** `oled2::PlaneStream::next(...)` (1,957 B), `usbhost::tick()` (418 B), `cloudSkyRow(...)` (336 B).

Key takeaway: Arduino ESP8266 sits only **713 B** below the 32 KiB IRAM ceiling. `nonos8266` keeps full Wi-Fi + lwIP2 HTTP/WebSocket while reclaiming **~4.2 KiB IRAM**, **~5.3 KiB static DRAM**, and **~168 KiB flash**.

---

## 2. `nonos8266` Implementation Notes & Solved Pitfalls

Files added under `nonos8266/` (`nonos_boot.c`, `main.cpp`, `build-nonos.sh`, `build-nonos.bat`, `README.md`, and shims `Arduino.h`, `ESP8266WiFi.h`, `ESPAsyncWebServer.h`, `user_config.h`, `user_interface.h`):

1. **Object naming for `.irom0.text`:** `eagle.app.v6.common.ld.h` places `*.c.o` and `*.cpp.o` (not plain `*.o`) into `.irom0.text`. Naming compiled objects `*.c.o` / `*.cpp.o` keeps flash-attributed code out of `.text1` IRAM.
2. **DRAM ceiling (`NONOS_HEAP_END`):** `dram0_0_seg` is `0x3FFE8000..0x3FFFC000` (80 KiB); `0x3FFFC000..0x40000000` (16 KiB) is reserved for ETS/ROM RAM and stack. The unified coalescing heap allocator in `nonos_boot.c` caps at `0x3FFFC000`.
3. **Lazy HTTP connection slots:** `AsyncWebServer::conns_[4]` allocates `Conn*` lazily rather than statically embedding `Conn[4]`, cutting HTTP server `.bss` from ~5,028 B down to ~40 B.
4. **Blank-flash `phy_init_data` boot spoof (caught by emulator):** Without `esp_init_data_default.bin` pre-flashed at `0x3FC000`, `NONOSDK22x_190703` aborts in a bootloop printing `rf_cal[0] !=0x05,is 0xFF`. Wrapping `spi_flash_read` (`-Wl,--wrap=spi_flash_read`) between `user_rf_cal_sector_set()` (returning `chip_sectors - 4`, keeping clear of `0x3FB000` EEPROM) and `user_rf_pre_init()` supplies the default 128-byte `g_phy_init_data` table from flash (matching Arduino's `core_esp8266_phy.cpp`).
5. **Known warning (all 3 targets):** `device_ui.h:646` `static void applyWifiConfig();` emits `-Wattributes` against the earlier definition at `server.h:481`.

---

## 3. Headless LX106 Emulation (`digitake/esp8266-emulator`, owner's fork `kouzerumatsukite/esp8266-emulator-gui`)

All three targets were test-booted as 4 MiB flash images in [`digitake/esp8266-emulator`](https://github.com/digitake/esp8266-emulator) (C-based Xtensa LX106 interpreter built around Arduino 3.1.2 / NONOS SDK):

| Emulated Boot Metric | `nosdk8266` | `nonos8266` | `arduino_esp8266` |
| :--- | :--- | :--- | :--- |
| **Time to `setup()`** | **76 µs** | 127.1 ms | 126.9 ms |
| **Live heap at serial ready** | **66,752 B** | **38,832 B** | 35,096 B |
| **Live heap before TFT init** | **66,752 B** | **37,384 B** | 33,320 B |
| **LittleFS mount/format** | OK (`2,056,192 B` free) | OK | OK (`2,056,192 B` free) |
| **Stop point in emulator** | HSPI busy-wait (no WDT) | HSPI busy-wait (WDT) | HSPI busy-wait (WDT) |

- On Arduino ESP8266, `xtensa-lx106-elf-addr2line` decoded the Soft WDT `epc1=0x4024f157` to `lgfx::v1::Bus_SPI::wait_spi()` — expected because `esp8266emu` does not emulate the HSPI peripheral busy bit clearing.
- On `nosdk8266`, the emulator logged two harmless calls to unimplemented ROM `0x400072d8` (`rom_i2c_writeReg_Mask` for BBPLL/160 MHz setup) and proceeded cleanly through `setup()` and LittleFS.
- **HSPI + virtual ST7735 patch (`tools/esp8266emu-hspi-st7735.patch`):** Adding SPI1 (`0x60000100`) completion and a virtual `128x128` RGB565 ST7735 decoder (`--st7735-dc 5 --st7735-cs 4 --st7735-out screen.ppm`) unblocks TFT init so both `nosdk8266` (`253,345 B` HSPI TX, `86,124` pixels) and `nonos8266` (`254,502 B` HSPI TX, `86,122` pixels) boot all the way through splash draw and full main menu rendering. It also caught and fixed a `nosdk8266` linker bug (`nosdk8266/ld/minespclone_nosdk.ld` missing `.ctors`, which left `LGFX` `pin_dc_=0` instead of GPIO `5`).
- **Gameplay in the emulator (V63ht, 2026-12-17):** the patch still applies cleanly to `digitake/esp8266-emulator` `c4c840d`. With the `--script` key sequence in `AGENTS.md` (serial Enter / `s` presses through Play Game → New World → Start New World), both `arduino_esp8266` and `nosdk8266` builds of V63ht left the menus and rendered gameplay with clouds on the virtual ST7735. After 30 emulated seconds the Arduino build reported about 9.5 FPS in its UART log (`7,461,556 B` HSPI TX, `3,232,328` pixels) and `nosdk8266` 13–15 FPS (`8,662,117 B`, `3,518,801` pixels). These FPS figures are emulated time only, not hardware speed. The horizontal combing on hills in a still capture is the default interlaced LCD mode.

  Virtual ST7735 captures (128x128, shown at 3x):

  | `arduino_esp8266` main menu | New World page | `arduino_esp8266` gameplay | `nosdk8266` gameplay |
  | :---: | :---: | :---: | :---: |
  | ![Main menu](emulator/V63ht_arduino_main_menu.png) | ![New World page](emulator/V63ht_arduino_new_world_page.png) | ![Arduino gameplay](emulator/V63ht_arduino_gameplay.png) | ![nosdk8266 gameplay](emulator/V63ht_nosdk_gameplay.png) |

  The `nosdk8266` capture shows a Desert world because one scripted press changed the Preset row before Start (see `AGENTS.md`). The main menu capture also shows the title bar's `1/7` counter covering the end of `Minespclone V63ht`.
- **Owner's fork (V63ht, 2026-12-17):** [`kouzerumatsukite/esp8266-emulator-gui`](https://github.com/kouzerumatsukite/esp8266-emulator-gui) (`946c5d2`, three commits on `c4c840d`) has the HSPI and ST7735 support built in, so no patch is needed; `make` builds the headless `build/esp8266emu` with no warnings and no SDL2 (the SDL2 window from `make gui` was not tried). With the same flags and key script, its ST7735 captures and counters are bit-identical to patched upstream for the V63ht menu, Arduino gameplay and `nosdk8266` gameplay. It also decodes an I2C SSD1306 (`--ssd1306-sda 13 --ssd1306-scl 12 --ssd1306-out oled.ppm`): the firmware's probe reports `SSD1306 on the SPI header (SDA 13, SCL 12, 0x3C), 2-bit capable`, the menus and gameplay run on the OLED (15–23 FPS emulated), and Experimental > OLED Special Mode > Demo shows four grey levels over I2C (about 83 planes/s) and over the dual-SPI FIFO transport (about 173 planes/s, `5,731,621 B` HSPI TX). On the dual wiring (SDA 2 / SCL 12 plus TFT) the OLED got one frame (`2,048` data bytes) and then stayed black while the TFT kept running: the TFT's `SPI.begin()` switches GPIO12 to HSPI MISO, so the bit-banged SCL stops. That was a firmware issue (real hardware does the same), fixed in V63hx: the OLED pins go back to GPIO after the TFT init, and the OLED then follows the menu while the TFT runs gameplay.

  Virtual SSD1306 captures (128x64, shown at 4x):

  | OLED menu (`yb` colours) | OLED gameplay | Grey demo over SPI (`--ssd1306-color white`) |
  | :---: | :---: | :---: |
  | ![OLED menu](emulator/V63ht_fork_oled_menu.png) | ![OLED gameplay](emulator/V63ht_fork_oled_gameplay.png) | ![Grey OLED shade bands](emulator/V63ht_fork_oled_grey_spi.png) |
- **Verification boundary:** Emulator boot verifies LX106 startup, `eboot`/v1 headers, RF-cal init, LittleFS flash ops, EEPROM, boot heap, virtual HSPI ST7735 rendering and (in the fork) virtual SSD1306 rendering, but does **not** validate physical RF radio, real ST7735/SSD1306 hardware timing, or bit-banged USB low-speed host on real ESP8266 hardware.

---

## 4. Standalone Browser Flasher (`web/flasher.html`)

`web/flasher.html` is a single-file, zero-dependency browser flasher matching Minespclone's web theme:
- **Web Serial ESP8266 ROM SLIP flasher** (`115200` baud, desktop Chrome/Edge/Opera/Brave over HTTPS or `localhost`): DTR/RTS auto-reset into bootloader, chip magic + OTP MAC readout, exact `ESP8266ROM.get_erase_size()` workaround from `esptool.py`, `FLASH_BEGIN`/`FLASH_DATA`/`FLASH_END`, progress bar with KiB/s, and RTS hard-reset.
- **In-browser `nosdk8266` `.elf` → `.bin` converter:** Dropping `minespclone_nosdk.elf` parses the 32-bit Xtensa ELF section table, generates the ESP8266 v1 `0xE9` boot header + RAM segments at `0x00000` and `.irom0.text` at `0x10000`, and supports both direct flashing and `.bin` download. Verified via Node.js + booting the JS-converted `414,616 B` image in `esp8266emu`.
- **Header patcher & 115200 serial monitor:** Optionally patches flash mode (`DIO`/`DOUT`/`QIO`/`QOUT`) and flash size (`4MB`/`2MB`/`1MB`) at `0x00000`, and opens an inline 115200 UART0 monitor after reset.
- **Verification status:** JS syntax, `getEsp8266EraseSize()`, and ELF→BIN conversion were verified in Node + `esp8266emu`; Web Serial flashing has not yet been tested against a physical ESP8266 board.

---

## 5. Cross-Platform Local Web Builder (`tools/builder_server.py`, `run-builder.bat`, `run-builder.sh`)

- Pure Python 3 standard library local bridge (`http://127.0.0.1:8266/web/flasher.html`) for **Windows, Linux, and macOS**.
- Auto-detects installed toolchains (`nosdk8266`, `nonos8266`, `arduino_esp8266`) and `esp8266emu`, streams live build logs, converts outputs to ready-to-flash `.bin` images, and automatically loads the built `.bin` into `web/flasher.html` for one-click flashing or emulator testing.
- **Automatic toolchain bootstrap:** If the selected target's toolchain is missing (`Auto-download toolchain` checked by default, or via `Install Toolchain` / `POST /api/install`), `builder_server.py` automatically downloads `arduino-cli` into `.builder_cache/tools/bin/` (with HTTP `Range` resume), installs `esp8266:esp8266@3.1.2` (providing both `xtensa-lx106-elf-gcc` and `NONOSDK22x_190703`), and installs `LovyanGFX`, `ESPAsyncTCP`, and `"ESP Async WebServer"` for `arduino_esp8266`. On Linux `nosdk8266`, it attempts non-interactive `sudo -n apt-get install` for `gcc-xtensa-lx106`, `binutils-xtensa-lx106`, and `picolibc-xtensa-lx106-elf`, or prints the one-line terminal command if `sudo` requires a password.
- **GitHub Pages, progress UI & zero-git HSPI emulator:** `.github/workflows/static.yml` prebuilds all three `160 MHz` targets into `web/prebuilt/` + `manifest.json` and refreshes `web/docs_index.json` (`tools/gen_docs_index.py`). `builder_server.py` exposes live stage/percentage progress (`GET /api/status`), CORS + Private Network Access headers for `127.0.0.1:8266` access from GitHub Pages, upfront HSPI emulator detection (`--help`), a zero-git HSPI `esp8266emu` installer (`main.zip` + built-in Python unified-diff applier), and returns captured `128x128` ST7735 frames to `web/flasher.html`.
- Verified end-to-end on Linux (`nosdk8266` 11.68 s, `nonos8266` 13.38 s, live progress tracking, HTTP artifact download, live `arduino-cli` auto-download + extraction, zero-git HSPI `esp8266emu` build in 5.17 s, and virtual ST7735 screen capture); fresh-machine Windows auto-download, Windows/MinGW emulator build, GitHub Actions runner execution, and physical ESP8266 Web Serial flashing still require live testing.

## 6. Local Arduino compile without downloads.arduino.cc (V64ab)

`arduino-cli` normally downloads its tools from `downloads.arduino.cc`, which some cloud sandboxes block. The build still works from GitHub only: clone `esp8266/Arduino` at tag `3.1.2` into `~/Arduino/hardware/esp8266com/esp8266`, run `git submodule update --init --depth 1` and `python3 tools/get.py` there; clone the libraries from tags into `~/Arduino/libraries`; get the `arduino-cli` binary from its GitHub release; create empty executable shell scripts for the tools it insists on (`~/.arduino15/packages/builtin/tools/ctags/5.8-arduino11/ctags`, `serial-discovery/1.0.0/serial-discovery`, `mdns-discovery/1.0.0/mdns-discovery`) and `~/.arduino15/library_index.json` containing `{"libraries":[]}`. Then compile with FQBN `esp8266com:esp8266:d1_mini:xtal=160,eesz=4M2M,vt=flash`. IRAM overflow shows up as the linker error `section .text1 will not fit in region iram1_0_seg`; after the I2S transport only 81 B of IRAM are free (32,687 of 32,768 B).

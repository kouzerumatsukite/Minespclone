# V63hs — `nonos8266` target, HSPI+ST7735 emulator patch, Web Flasher/Builder, Home & Doc Navigator

**Timestamp:** 2026-12-17 00:27 WITA (UTC+08:00)

## Summary
Added a third ESP8266 firmware target (`nonos8266`), fixed `nosdk8266` C++ global constructor linking (`.ctors`), patched `digitake/esp8266-emulator` with HSPI + a virtual `128x128` ST7735 framebuffer, built a standalone Web Serial flasher & cross-platform local firmware builder with automatic toolchain downloads and GitHub Pages cloud prebuilts, and added a unified web hub (`web/home.html`) plus a searchable Doc Navigator (`web/doc.html`).

## Changes

### 1. ESP8266 Firmware Targets (`nonos8266/` & `nosdk8266/`)
- **New `nonos8266` target (`nonos8266/`):** Compiles the real firmware against `ESP8266_NONOS_SDK` (`NONOSDK22x_190703`) + `lwIP2` (`liblwip2-536.a`) + upstream LittleFS v2.9.3 + HSPI ST7735 without Arduino core bloat. Includes `-Wl,--wrap=spi_flash_read` + `g_phy_init_data[128]` blank-flash spoof in `nonos8266/nonos_boot.c` (prevents `rf_cal[0] !=0x05,is 0xFF` bootloop on blank flash) and lazy HTTP connection allocation in `nonos8266/shim/ESPAsyncWebServer.h`.
  - Verified Linux clean build (`160 MHz`, `4M2M`): `13.38 s`, `.bin` `669,280 B`, IRAM `27,896 / 32,768 B` (`85.1%`), static DRAM `41,328 / 81,920 B`, emulator boot heap `38,832 B` (`36,008 B` after Wi-Fi/HTTP init).
- **`nosdk8266` `.ctors` linker fix (`nosdk8266/ld/minespclone_nosdk.ld`):** Added `KEEP(*(SORT(.ctors.*)))` and `KEEP(*(.ctors))` inside `__init_array_start..__init_array_end` so `xtensa-lx106-elf-g++` global constructors (including `LGFX` setting `LCD_DC=5` and `LCD_CS=4`) run at boot instead of leaving `pin_dc_=0` / `pin_cs_=0`.

### 2. Headless LX106 Emulation (`tools/esp8266emu-hspi-st7735.patch`)
- Added a unified patch for [`digitake/esp8266-emulator`](https://github.com/digitake/esp8266-emulator) implementing SPI1/HSPI (`0x60000100`) completion and a virtual `128x128` RGB565 ST7735 display (`--st7735-out`, `--st7735-dc`, `--st7735-cs`, `--st7735-size`), plus `hspi_tx_bytes` and `st7735_pixels` metrics in `report.json`.
- Both `nosdk8266` (`253,345 B` HSPI TX, `86,124` pixels) and `nonos8266` (`254,502 B` HSPI TX, `86,122` pixels) boot past TFT init, draw the splash screen, and render the full main menu onto the virtual display.

### 3. Standalone Web Flasher, Local Builder & GitHub Pages CI
- **`web/flasher.html`:** Zero-dependency browser Web Serial ESP8266 ROM SLIP flasher (`115200` baud, exact `ESP8266ROM.get_erase_size()` workaround), in-browser `nosdk8266` `.elf` → `.bin` converter, header patcher, live compilation & flashing progress bars, live terminal & 115200 UART0 monitor, virtual ST7735 `<canvas>` preview, and GitHub Actions prebuilt `.bin` loader (`web/prebuilt/manifest.json`).
- **`tools/builder_server.py`, `run-builder.bat`, `run-builder.sh`:** Pure Python 3 stdlib local build bridge (Windows, Linux, macOS) with live stage/percentage progress (`GET /api/status`), automatic toolchain downloading (`arduino-cli` with HTTP `Range` resume, `esp8266:esp8266@3.1.2`, `LovyanGFX`, `ESPAsyncTCP`, `"ESP Async WebServer"`, and Linux `nosdk8266` `sudo -n apt-get` fallback), upfront HSPI emulator detection, zero-git HSPI `esp8266emu` installer (`main.zip` + built-in Python unified-diff applier), and CORS + Private Network Access headers for `http://127.0.0.1:8266` access from GitHub Pages.
- **`.github/workflows/static.yml`:** Added `build-firmware` job compiling all three `160 MHz` ESP8266 targets into `web/prebuilt/` + `manifest.json` and refreshing `web/docs_index.json` before deploying GitHub Pages.

### 4. Web Hub, Unified Navigation & Doc Navigator
- **`web/home.html` + `index.html` / `web/index.html`:** Added a Minespclone main landing page matching `web/theme.css` (overview, tool cards, ESP8266 target benchmarks, ST7735 wiring table) and pointed root `index.html` and `web/index.html` to `web/home.html`.
- **Unified navigation:** Added consistent top `<nav>` (`Home` · `Simulator` · `Render Lab` · `Map` · `Flasher` · `Docs`) across all six web pages.
- **Doc Navigator (`web/doc.html`, `web/doc.css`, `tools/gen_docs_index.py`, `web/docs_index.json`):** Added a searchable, folder-grouped sidebar indexing every `.md` file in the repository with `history.pushState` navigation.
- **Documentation:** Added `docs/ESP8266_TARGETS_AND_TOOLING.md` and updated `AGENTS.md`.

## Validation Status
- **Verified on Linux VM:** `nosdk8266` / `nonos8266` / `arduino_esp8266` compile & link; `esp8266emu` HSPI+ST7735 boot and `128x128` main menu render (`nosdk8266` and `nonos8266`); `tools/builder_server.py` live progress, `arduino-cli` auto-download + extraction, CORS `OPTIONS`, and zero-git HSPI emulator build (`5.17 s`); JS syntax checks across `web/flasher.html` and `web/doc.html`; clean `git apply --check` on `origin/main` (`0cdf082`).
- **Not yet validated:** Physical ESP8266 hardware flashing / Web Serial on real hardware, fresh-machine Windows auto-download & MinGW `esp8266emu` build, and live GitHub Actions runner execution.

### Review Hardening & Virtual I2C SSD1306 OLED (`V63hs` refresh)
- **Local builder security (`tools/builder_server.py`, `web/flasher.html`):** Replaced wildcard `Access-Control-Allow-Origin: *` with a strict origin allowlist (`http://127.0.0.1:<port>`, `http://localhost:<port>`, `https://kouzerumatsukite.github.io`, plus repeatable `--allow-origin`), rejecting disallowed origins with `403`. Added a per-session random `X-Builder-Token` required on mutating `POST` routes (`/api/build`, `/api/install`, `/api/emu`), auto-populated via `#token=...` (and immediately stripped from the URL bar) when launched locally.
- **Pinned emulator commit (`tools/builder_server.py`):** Pinned `digitake/esp8266-emulator` auto-download to verified upstream commit `c4c840d59b6081c01cab56c6079fc089243c294d` instead of moving `refs/heads/main.zip`.
- **SHA-256 firmware integrity (`.github/workflows/static.yml`, `tools/builder_server.py`, `web/flasher.html`):** Emits `sha256` per binary in `web/prebuilt/manifest.json` and `X-Firmware-SHA256` on `/api/artifact`; `web/flasher.html` verifies digests with Web Crypto (`crypto.subtle.digest('SHA-256', ...)`) on load and again before flashing.
- **Parallel CI target jobs (`.github/workflows/static.yml`):** Split `nosdk8266`, `nonos8266`, and `arduino_esp8266` into three parallel build jobs feeding a final `deploy` job that validates all three binaries before publishing Pages.
- **Virtual bit-banged I2C + SSD1306 128×64 OLED in `esp8266emu` (`tools/esp8266emu-hspi-st7735.patch`, `tools/builder_server.py`, `web/flasher.html`):** Added open-drain GPIO support and a virtual I2C bus snooper + SSD1306 controller (`--ssd1306-out`, `--ssd1306-sda`, `--ssd1306-scl`, `--ssd1306-addr`, `--ssd1306-size`) plus `i2c_tx_bytes` / `ssd1306_data_bytes` report fields and a `ST7735 / SSD1306 / Dual` display selector in `web/flasher.html`. Verified live with `arduino_esp8266` (160 MHz): `displayDetect()` detects SSD1306 at `0x3C` (`47,544 B` I2C TX, `47,104 B` GDDRAM) and renders the full `Minespclone V63hs 1/7` OLED menu cleanly.

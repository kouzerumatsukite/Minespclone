# Working in Minespclone

Voxel engine for ESP8266/ESP32, with native desktop and browser/WASM builds. Owner: Kouzerumatsukite. Timestamps use WITA (Asia/Makassar, UTC+08:00).

## Read this first

1. Read `docs/MAP.md` before opening any source file. It lists every file, what it is for, and `name:line` for every top-level function in the large files. `(T812)` after a name points to line 812 of `docs/MAP-TREE.md`, which lists what that function calls, the globals it reads and writes, and its callers.
2. Find the function you need in the map, then open only that function or a line range around it. Do not open a whole file larger than 20 KB unless the map cannot locate what you need.
3. Current status, open issues and next steps are in `docs/DEVELOPMENT.md`; long-term plans are in `docs/ROADMAP.md`. Update `DEVELOPMENT.md` when you change what is done, pending or blocked.
4. If `docs/MAP.md` looks out of date (line numbers do not match), run `python3 tools/gen_code_map.py` from the repo root. It rewrites `docs/MAP.md`. To refresh `docs/MAP-TREE.md` first, run `python3 tools/symbol_deps.py tree` (needs `pip install libclang` and an installed clang). `python3 tools/symbol_deps.py query` answers "what does X use" and "what uses X" for one symbol.
5. Restructuring work (moving, splitting or renaming firmware files, build scripts or committed outputs) follows `docs/REFACTOR_V2.md`: read its Ground rules and only the phase you were given.

## Layout

- `firmware/minespclone/`: `minespclone.ino`, `platformio.ini` and the linker tier scripts. Code is in `src/<area>/` with areas `core`, `world`, `render`, `oled`, `ui`, `log`, `net`, `usb`, `app`. Single translation unit, include order set in `src/minespclone_app.h` and `src/core/engine.h`. Includes inside `src/` are relative to the including file.
- `desktop/`: native adapter and SDL2 frontend.
- `engine/simulator.cpp`: WASM adapter used by `web/`.
- `platforms/nosdk8266/`: bare-metal ESP8266 target (no Wi-Fi, upstream LittleFS v2.9.3, configurable `MAIN_MHZ`).
- `platforms/nonos8266/`: minimal `ESP8266_NONOS_SDK` + `lwIP2` Wi-Fi target (no Arduino core, `LovyanGFX`, or `ESPAsyncWebServer`).
- `web/`: device simulator (`simulator.html` + `sim_main.cpp`, Emscripten, the firmware UI via `desktop/device_host.h`), render lab (`renderlab.html`), map inspector, and standalone Web Serial flasher (`flasher.html`).
- `tests/cpp`, `tests/javascript`: regression tests.
- `docs/CHANGELOG.md` and `docs/version_history/`: release notes.
- `docs/DEVELOPMENT.md`: live status board (also shown at `web/status.html`). `docs/ROADMAP.md`: vision and plans. `docs/MAP.md`: code index.

## Rules

- Report these levels separately: source written, host tests, native build, WASM build, firmware compile, runs on hardware, validated on hardware. A passing host test is not a hardware result.
- ESP8266 memory is tight: watch heap fragmentation, stack depth, LittleFS transient allocations and log copies. Do not assume desktop allocation behavior carries over.
- Keep storage format changes explicit and documented; existing saves must still load.
- Write times in WITA (`YYYY-MM-DD HH:MM WITA (UTC+08:00)`). If a time is unknown, write "unknown" instead of guessing. The changelog entry's own merge time is written by the version workflow.
- When changing code or docs, add a changelog fragment `docs/changes/<name>.md`; do not edit `docs/CHANGELOG.md` or `docs/version_history/` yourself (see **Version numbers** below).
- Comments explain why, not when. Do not start a comment with a version tag (`// V63dt: ...`) or say what a version changed ("was 384 B", "moved here in V63cs"); the changelog fragment, `git blame` and `docs/version_history/` hold the when. The one exception is a hardware fault (Exception 3/9, boot loop, IRAM overflow): write `Hardware fault V63xx: ...` and add a line to `docs/HARDWARE_LESSONS.md`. The `VNEXT` placeholder stays for `?v=` queries and the version string. `python3 tools/list_version_comments.py [dir ...]` lists tagged comments.
- Edit copies and send patches or changed files, not silent overwrites of the last known-good archive.

## Refactor checks

Run `bash tests/ui/run.sh` and `bash tests/cpp/run.sh` for the host programs. The second script covers the programs outside the UI suite. For JavaScript, build with `sh scripts/build-wasm.sh` then use `bash tests/javascript/run.sh origin/main` (replace `origin/main` with the PR base revision). The runner uses the base revision’s committed engine for parity and save compatibility. See the baseline in `docs/REFACTOR_V2.md` for the nosdk8266 size check.

## Menu changes
Before and after any change to `device_ui.h` or the parts split from it in Refactor v2 Phase 4 (`menu_model.h`, `log_viewer.h`, `menu_settings.h`, `wifi_manager.h`, `menu_input.h`, and the heap tracker at the top of `device_mem_view.h`), or to `device_ui_tft.h`, `device_ui_oled.h`, `device_log.h`, `device_player.h`, split from it in V63cs, and `device_px1_bench.h` (V63dk), `menu_database.h` or `menu_tft_descriptions.h`, run `bash tests/ui/run.sh`. It compiles the real firmware headers against mocks and compares every menu page and action with `tests/ui/golden/menu_snapshot.txt` (TFT) and the OLED view with `menu_snapshot_oled.txt`. Update the golden file only for an intended behaviour change, and review the diff first.

## OLED and output-mode changes
After changing `device_oled_screens.h`, `render_output.h` or `device_ui_oled.h`: run `bash tests/ui/run.sh`, `sh tools/oled_screens_preview.sh` and `sh tools/oled_gameplay_check.sh`, and look at the pictures. New output modes are appended to the end of their list so saved indices stay valid. `examples/oled_2bit_test/` has its own host tests (`tests/cpp/oled_phase_test.cpp`, `oled_hexcmd_test.cpp`, `oled_async_stream_test.cpp`).

## Table-driven menu
Page item lists are in `menu_pages.h`; names, descriptions, actions and parameters are in `menu_tft_descriptions.h` (one `MenuDescriptor` per item id). Migrate pages one at a time (see `docs/version_history/V63ak_Table_Driven_Menu_Step1.md`) and keep `tests/ui` goldens unchanged.


## Flash tables on ESP8266 (V63aq)
Read PROGMEM tables only with `memcpy_P` or `pgm_read_byte` (16-bit values as two byte reads, as in `fonts.h` and `menuDatabaseReadU16`). `pgm_read_word` on a menu table raised Exception 3 on hardware (V63ak..V63ap) while every host test passed, because the host build defines `PROGMEM` as nothing. Any new flash table needs a hardware boot test before it is called working.

Arduino core macros: the ESP8266 core defines `bit()`, `_BV()`, `lowByte()`, `highByte()`, `bitRead()`/`bitSet()`/`bitClear()`/`bitWrite()` (and `min`/`max`/`abs`/`round`/`constrain`/`sq`/`radians`/`degrees` exist in some cores). Never use these as names of functions, methods or variables in firmware headers (V63bu: `px1::Decoder::bit()` broke the build).

Wi-Fi keyboard: the layout lives only in `firmware/minespclone/src/ui/keyboard_layout.h` (`kb::KEYS`, line tables per display). Do not add key positions to the renderers or row/column checks to the handler; run `tests/cpp/keyboard_layout_test.cpp` after any layout change.

PROGMEM on the ESP8266: read 16-bit values as two `pgm_read_byte` calls (`kb::readU16`, `menuDatabaseReadU16`). `pgm_read_word` faulted three times (V63aq menu tables, V63bx keyboard icons, V63bq OLED splash); `tests/ui/run.sh` fails if it appears.

## Version numbers (automatic since 2026-12-17)

A PR does **not** choose a version ID. Add one changelog fragment, `docs/changes/<name>.md` (format in `docs/changes/README.md`), and leave `MINESPCLONE_VERSION`, the top of `docs/CHANGELOG.md` and the `Last updated` / `Version` lines of `docs/DEVELOPMENT.md` alone. Write `VNEXT` wherever the new ID must appear (code comments, `?v=` queries). On merge, `.github/workflows/version-bump.yml` runs `tools/release_bump.py`, which assigns the next ID, writes the changelog entry and the `docs/version_history/` note, bumps the version, replaces `VNEXT`, regenerates `docs/MAP-TREE.md` and `docs/MAP.md` and pushes to `main`. Never renumber an open PR after another one merges. `docs/MAP.md` and `docs/MAP-TREE.md` are regenerated on merge too, so a PR does not need to commit them (they conflict between PRs). Preview with `python3 tools/release_bump.py --dry-run`.

Still update the rest of `docs/DEVELOPMENT.md` (tables, open issues, hardware state) in the PR. `tests/ui/run.sh` checks that the header names `MINESPCLONE_VERSION` and that the fragments parse.

## ESP8266 firmware toolchains, targets & emulator

See `docs/ESP8266_TARGETS_AND_TOOLING.md` for full benchmarks and architecture notes. Quick reference for building and verifying firmware efficiently:

1. **Arduino ESP8266 (`firmware/minespclone/minespclone.ino`)**
   - Board package: `esp8266:esp8266@3.1.2` (`http://arduino.esp8266.com/stable/package_esp8266com_index.json`).
   - Required libraries: `LovyanGFX`, `ESPAsyncTCP`, and **`"ESP Async WebServer"` (with spaces, `ESP32Async`)**. Do **not** install `"ESPAsyncWebServer"` (no spaces) — that pulls `lacamera@3.1.0` with non-`const` `AsyncWebHandler::canHandle` / `isRequestHandlerTrivial`, breaking `server.h`.
   - Compile command:
     `arduino-cli compile --fqbn esp8266:esp8266:d1_mini:xtal=160,eesz=4M2M,vt=flash firmware/minespclone`
   - Clean build takes ~69 s; warm sketch-only rebuild takes ~4 s (reuse `--build-path` when iterating).
   - If `arduino.esp8266.com` is unreachable (some cloud sandboxes), clone `github.com/esp8266/Arduino` at tag `3.1.2` into `~/Arduino/hardware/esp8266com/esp8266`, run `git submodule update --init` and `python3 tools/get.py` there, and use the FQBN `esp8266com:esp8266:d1_mini:xtal=160,eesz=4M2M,vt=flash`. Libraries can be cloned from GitHub tags (tested 2026-12-17: LovyanGFX `1.3.1`, ESP32Async ESPAsyncTCP `v2.0.0`, ESP32Async ESPAsyncWebServer `v3.12.1`).
   - **IRAM is nearly full** (V64ay PlatformIO 160 MHz: `32,733 / 32,768 B`, 35 B headroom). Check IRAM after any `IRAM_ATTR` edit.
   - **IRAM tiers (VNEXT):** mark hot code `IRAM_TIER2` (IRAM on `nonos8266` and `nosdk8266`, flash on Arduino) or `IRAM_TIER3` (`nosdk8266` only) instead of `IRAM_ATTR`, see `firmware/minespclone/src/core/iram_tiers.h`. GCC ignores section attributes on function templates, so list template instances in `firmware/minespclone/iram_tier2.ld` / `iram_tier3.ld`. `IRAM_TIER=1` on the bare-metal build scripts turns the tiers off for an A/B run. Renderer benchmarks in espemu: `tools/espemu_renderer_bench.py` (same world and camera on every build).

2. **`nonos8266` (`ESP8266_NONOS_SDK` + `lwIP2` Wi-Fi, ~12 s clean build)**
   - Build: `./platforms/nonos8266/build-nonos.sh` (reuses `NONOSDK22x_190703`, `liblwip2-536.a`, and `xtensa-lx106-elf-gcc` from Arduino's `esp8266:esp8266@3.1.2` package).
   - Keep compiled objects named `*.c.o` / `*.cpp.o` so `eagle.app.v6.common.ld.h` routes flash code to `.irom0.text` instead of overflowing IRAM.
   - `nonos_boot.c` caps heap at `0x3FFFC000` (`dram0_0_seg` end) and wraps `spi_flash_read` (`-Wl,--wrap=spi_flash_read`) to supply default `phy_init_data` on blank flash.
   - The script writes the flashable `build/minespclone_nonos.bin` (flash at `0x0`) with Arduino's `elf2bin.py` + `eboot.elf` (`--flash_mode dio --flash_freq <FLASH_MHZ> --flash_size 4M`; set `ESP8266_CORE_DIR` if the core is not two folders above the SDK. Do not use `esptool elf2image` here: `.irom0.text` starts at flash `0x1010`, so its two files overlap; the NONOS SDK sets the flash clock from this header field after boot, so a `40` header runs a `FLASH_MHZ=80` build at 40 MHz).

3. **`nosdk8266` (bare-metal, no Wi-Fi, ~11 s clean build)**
   - Build: `MAIN_MHZ=160 ./platforms/nosdk8266/build-nosdk.sh` (uses Debian `gcc-xtensa-lx106` + `binutils-xtensa-lx106` + `picolibc-xtensa-lx106-elf`).
   - **Toolchain trap:** do **not** prepend Arduino's `xtensa-lx106-elf-gcc` to `PATH` when building `nosdk8266` — it clashes with Debian `picolibc` objects (`ld: final link failed: bad value`).
   - **Linker rule:** keep both `.init_array` and `.ctors` inside `__init_array_start..__init_array_end` in `platforms/nosdk8266/ld/minespclone_nosdk.ld` so C++ global constructors (e.g., `LGFX` setting `LCD_DC=5`, `LCD_CS=4`) actually run.
   - Create flashable `.bin` via `esptool.py --chip esp8266 elf2image` + `merge-bin` (esptool 5 spelling; `merge_bin` still works but warns), or drop `minespclone_nosdk.elf` directly into `web/flasher.html`.

4. **Headless LX106 emulation (`kouzerumatsukite/esp8266-emulator-gui`)**
   - Use the owner's fork [`kouzerumatsukite/esp8266-emulator-gui`](https://github.com/kouzerumatsukite/esp8266-emulator-gui): it already has the HSPI (`0x60000100`) and ST7735 support, plus a bit-banged and dual-SPI-FIFO I2C SSD1306 decoder. `git clone` it and run `make` for the headless `build/esp8266emu` (C11, libc/libm only, no SDL2). `make gui` builds the optional SDL2 window and needs `libsdl2-dev`. Test-boot any 4 MiB `.bin` and capture the virtual `128x128` ST7735 screen:
     `esp8266emu --flash app.bin --chip esp12e --flash-size 4194304 --speed 0 --max-seconds 4 --no-stdin --quiet --uart-log uart.log --report report.json --st7735-dc 5 --st7735-cs 4 --st7735-size 128x128 --tft-offset 2,31 --st7735-rot 2 --st7735-out screen.ppm`
   - `--tft-offset 2,31 --st7735-rot 2` match the real module (glass at frame memory 2,31, mounted upside down; the firmware sends MADCTL `MY|MX`). Without them espemu shows every build upside down and a few pixels off, while the board shows it upright.
   - Firmware boots past TFT init, renders the splash and full main menu, and logs `hspi_tx_bytes` / `st7735_pixels` (stock `digitake/esp8266-emulator` stops at `Bus_SPI::wait_spi` / `hspiWait`). Report emulator results separately from real hardware validation.
   - **OLED-only wiring (SSD1306 on the SPI header, SDA 13 / SCL 12):** replace the ST7735 flags with `--ssd1306-sda 13 --ssd1306-scl 12 --ssd1306-out oled.ppm` (add `--ssd1306-color white` for a grey panel; the default `yb` draws the yellow/blue two-colour panel). The firmware's display probe finds it on its own, the menus and gameplay run on the OLED, and Experimental > OLED Special Mode > Demo shows the grey (2-bit) planes over both I2C and the dual-SPI FIFO transport. Fork-only flags such as `--ssd1306-bus`, `--ssd1306-color`, `--ssd1306-dc`, `--ssd1306-cs` and `--st7735-rot` are read by `src/main.c` but not yet listed in `--help`.
   - **Dual wiring (SDA 2 / SCL 12 + TFT):** add `--ssd1306-sda 2 --ssd1306-scl 12 --ssd1306-out oled.ppm` to the ST7735 flags. The TFT's `SPI.begin()` switches GPIO12 to HSPI MISO, so up to V63hw the OLED got one menu frame and then stayed blank; since V63hx the firmware hands the OLED pins back after the TFT init, and both screens run.
   - `digitake/esp8266-emulator` plus `tools/esp8266emu-hspi-st7735.patch` gives bit-identical ST7735 captures and counters (checked on V63ht menu and gameplay, both targets). Keep the patch: `tools/builder_server.py` still downloads that upstream zip and applies it.
   - Make the 4 MiB image from an Arduino build with `esptool --chip esp8266 merge-bin -o app.bin --flash-size 4MB --pad-to-size 4MB 0x0 minespclone.ino.bin` (for `nosdk8266`: `0x0 minespclone_nosdk-0x00000.bin 0x10000 minespclone_nosdk-0x10000.bin`).
   - `setup_calls` / `loop_calls` in `report.json` stay `0` unless you pass the ELF addresses: `--sym-setup 0x$(xtensa-lx106-elf-nm app.elf | awk '$3=="setup"{print $1}') --sym-loop 0x$(xtensa-lx106-elf-nm app.elf | awk '$3=="loop"{print $1}')`.
   - **Driving the menus into gameplay:** `--script FILE` feeds timed stdin commands (`<emulated ms> <command>`). `rx 0 <hex>` injects serial bytes, and the menus read the serial keys `w`/`s` (up/down), `a`/`d` (left/right) and Enter/space (select). With main's defaults (checked on V64ex, all three builds) this script opens Play Game → New World → Start New World (six down presses: the page has eight rows since World Height was added), and a 30 s run (about 21 s on the host) ends in gameplay with the HUD FPS on `screen.ppm` (the same script reaches gameplay on the OLED-only wiring):
     ```
     3000 rx 0 0d
     4000 rx 0 0d
     5000 rx 0 0d
     5600 rx 0 73
     5900 rx 0 73
     6200 rx 0 73
     6500 rx 0 73
     6800 rx 0 73
     7100 rx 0 73
     7700 rx 0 0d
     ```
     Timing is target-dependent: on `nosdk8266` one of these presses changed the Preset row (Riverlands → Desert) before Start. The `[TRACE] Stage:` and `[UI] TFT menu` lines in the UART log show which page each press reached. `python3 tools/ppm2png.py DIR` turns every `.ppm` in a folder into a PNG. Example captures are in `docs/emulator/` and shown in `docs/ESP8266_TARGETS_AND_TOOLING.md`.

5. **Standalone browser flasher, local builder & GitHub Pages prebuilts (`web/flasher.html`, `tools/builder_server.py`)**
   - Self-contained Web Serial ROM SLIP flasher (115200 baud) + `nosdk8266` `.elf` → `.bin` converter + live progress bars + 115200 serial monitor. Keep it zero-dependency so it works offline and on GitHub Pages.
   - `.github/workflows/static.yml` compiles all three ESP8266 targets (`160 MHz`) into `web/prebuilt/*.bin` + `manifest.json` on GitHub Pages so visitors can flash without local tools.
   - Launch `scripts/run-builder.bat` (Windows) or `./scripts/run-builder.sh` (Linux/macOS) to enable the **Local Firmware Builder** (auto-downloading `arduino-cli`, `esp8266:esp8266@3.1.2`, Arduino libraries, and zero-git HSPI `esp8266emu` via `main.zip` + pure-Python patcher, plus CORS/Private-Network headers so GitHub Pages can talk to `http://127.0.0.1:8266`).

6. **Web hub & Doc Navigator (`web/home.html`, `web/doc.html`, `tools/gen_docs_index.py`)**
   - Root `index.html` and `web/index.html` redirect to `web/home.html`. All six web pages (`Home`, `Simulator`, `Render Lab`, `Map`, `Flasher`, `Docs`) share the same top `<nav>`.
   - After adding or removing `.md` files, run `python3 tools/gen_docs_index.py` to refresh `web/docs_index.json` (also automated in `.github/workflows/static.yml`).

# Working in Minespclone

Voxel engine for ESP8266/ESP32, with native desktop and browser/WASM builds. Owner: Kouzerumatsukite. Timestamps use WITA (Asia/Makassar, UTC+08:00).

## Read this first

1. Read `docs/MAP.md` before opening any source file. It lists every file, what it is for, and `name:line` for every top-level function in the large files.
2. Find the function you need in the map, then open only that function or a line range around it. Do not open a whole file larger than 20 KB unless the map cannot locate what you need.
3. Current status, open issues and next steps are in `docs/DEVELOPMENT.md`; long-term plans are in `docs/ROADMAP.md`. Update `DEVELOPMENT.md` when you change what is done, pending or blocked.
4. If `docs/MAP.md` looks out of date (line numbers do not match), run `python3 tools/gen_code_map.py` from the repo root. It rewrites `docs/MAP.md`.

## Layout

- `firmware/minespclone/`: engine and ESP firmware. Single translation unit, include order set in `minespclone.ino` and `engine.h`.
- `desktop/`: native adapter and SDL2 frontend.
- `engine/simulator.cpp`: WASM adapter used by `web/`.
- `web/`: device simulator (`simulator.html` + `sim_main.cpp`, Emscripten, the firmware UI via `desktop/device_host.h`), render lab (`renderlab.html`) and map inspector.
- `tests/cpp`, `tests/javascript`: regression tests.
- `docs/CHANGELOG.md` and `docs/version_history/`: release notes.
- `docs/DEVELOPMENT.md`: live status board (also shown at `web/status.html`). `docs/ROADMAP.md`: vision and plans. `docs/MAP.md`: code index.

## Rules

- Report these levels separately: source written, host tests, native build, WASM build, firmware compile, runs on hardware, validated on hardware. A passing host test is not a hardware result.
- ESP8266 memory is tight: watch heap fragmentation, stack depth, LittleFS transient allocations and log copies. Do not assume desktop allocation behavior carries over.
- Keep storage format changes explicit and documented; existing saves must still load.
- Write changelog entries with a WITA timestamp (`YYYY-MM-DD HH:MM WITA (UTC+08:00)`). If a time is unknown, write "unknown" instead of guessing.
- When changing code, update `docs/CHANGELOG.md` and add a note under `docs/version_history/`.
- Edit copies and send patches or changed files, not silent overwrites of the last known-good archive.

## Menu changes
Before and after any change to `device_ui.h` (or `device_ui_tft.h`, `device_ui_oled.h`, `device_log.h`, `device_player.h`, split from it in V63cs, and `device_px1_bench.h`, V63dk), `menu_database.h` or `menu_tft_descriptions.h`, run `sh tests/ui/run.sh`. It compiles the real firmware headers against mocks and compares every menu page and action with `tests/ui/golden/menu_snapshot.txt` (TFT) and the OLED view with `menu_snapshot_oled.txt`. Update the golden file only for an intended behaviour change, and review the diff first.

## OLED and output-mode changes
After changing `device_oled_screens.h`, `render_output.h` or `device_ui_oled.h`: run `sh tests/ui/run.sh`, `sh tools/oled_screens_preview.sh` and `sh tools/oled_gameplay_check.sh`, and look at the pictures. New output modes are appended to the end of their list so saved indices stay valid. `examples/oled_2bit_test/` has its own host tests (`tests/cpp/oled_phase_test.cpp`, `oled_hexcmd_test.cpp`, `oled_async_stream_test.cpp`).

## Table-driven menu
Page item lists are in `menu_pages.h`; names, descriptions, actions and parameters are in `menu_tft_descriptions.h` (one `MenuDescriptor` per item id). Migrate pages one at a time (see `docs/version_history/V63ak_Table_Driven_Menu_Step1.md`) and keep `tests/ui` goldens unchanged.


## Flash tables on ESP8266 (V63aq)
Read PROGMEM tables only with `memcpy_P` or `pgm_read_byte` (16-bit values as two byte reads, as in `fonts.h` and `menuDatabaseReadU16`). `pgm_read_word` on a menu table raised Exception 3 on hardware (V63ak..V63ap) while every host test passed, because the host build defines `PROGMEM` as nothing. Any new flash table needs a hardware boot test before it is called working.

Arduino core macros: the ESP8266 core defines `bit()`, `_BV()`, `lowByte()`, `highByte()`, `bitRead()`/`bitSet()`/`bitClear()`/`bitWrite()` (and `min`/`max`/`abs`/`round`/`constrain`/`sq`/`radians`/`degrees` exist in some cores). Never use these as names of functions, methods or variables in firmware headers (V63bu: `px1::Decoder::bit()` broke the build).

Wi-Fi keyboard: the layout lives only in `firmware/minespclone/keyboard_layout.h` (`kb::KEYS`, line tables per display). Do not add key positions to the renderers or row/column checks to the handler; run `tests/cpp/keyboard_layout_test.cpp` after any layout change.

PROGMEM on the ESP8266: read 16-bit values as two `pgm_read_byte` calls (`kb::readU16`, `menuDatabaseReadU16`). `pgm_read_word` faulted three times (V63aq menu tables, V63bx keyboard icons, V63bq OLED splash); `tests/ui/run.sh` fails if it appears.

Every delivered version: update the header of `docs/DEVELOPMENT.md` (version, last updated, hardware state), not only its tables. `tests/ui/run.sh` checks that the header names `MINESPCLONE_VERSION`.

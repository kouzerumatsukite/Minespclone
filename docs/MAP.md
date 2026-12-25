# Code map

Generated 2026-12-25 09:13:36 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `c0e1b75bdcc6` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

Purpose: give an AI (or yourself) enough structure to ask for one function or one file instead of pasting the whole project. Paste this file first, then send only the file or line range you need.

## Architecture in one paragraph

Single translation unit. `minespclone.ino` includes `minespclone_app.h`, which loads `device_platform.h` (the platform adapter), then `engine.h` (types, noise, codec, engine_state, world, renderer, engine_config, physics), then the device layer (session, UI, app). The same engine builds natively (`desktop/native_platform.h`) and for the browser (`engine/simulator.cpp`, WASM). Storage is R55 region files under `/wN/` (`region.h`, `storage.h`).

## Where to look

| Topic | Where |
|---|---|
| Chunk streaming, loading, eviction | world.h: update3DChunkStreaming, loadSingleSubChunk, evictFarthestSubChunk, shiftWorldRing, worldPreloadSpawnArea |
| Pool / memory slots | world.h: poolTake, poolRelease, tryAllocatePoolBuffer, resetPoolAndGrid |
| Saving and loading a world | storage.h: saveOneDirtySubChunk, serviceDirtySaveQueue, saveFullWorldStateToFlash, readSavedWorldMeta, readStoredSubchunk |
| Region files, compaction, dirty overlays | region.h: regionstore::scanDetailed, append, compact, compactWorld |
| Terrain generation | generator.h: terrainHeight, generateSubchunk, applyWorldPreset |
| Ray rendering | renderer.h: traceRaySpecialized, renderVerticalSweep, renderPlaneSweepSoA/AoS, engineRenderViewport |
| Player movement and collision | physics.h: engineStepPhysics |
| Menus (TFT/OLED) | menu_settings.h: menuBuildItems; menu_input.h: handleMenuAction; device_ui_tft.h: renderMenuScreenTft; device_ui_oled.h: renderOledMenuScreen; menu_database.h for IDs |
| Menu log / console on device | device_log.h: menuLog* recorder, LogReader, platformLogImpl; log_viewer.h: saved-log viewer; device_ui_tft.h: menuRenderConsole; menu_console.h |
| Wi-Fi setup | wifi_manager.h: wifiManager* logic; device_ui_tft.h / device_ui_oled.h: its screens; server.h: applyWifiConfig, initWifiAndWebSocket |
| Web server, WebSocket, admin | server.h: adminRoutes, onAsyncWsEvent, serviceAdmin, broadcastTelemetry |
| Crash / heap / stack diagnostics | device_diagnostics.h |
| File access on ESP | device_platform.h: platformOpen ... platformVisitRegionFiles |
| WASM exports and lab diagnostics | engine/simulator.cpp: lab* functions |
| Browser scene import/export | web/scene.js: SceneCodec (fromLegacy, encode, decode, namedKeys) |
| Map inspector | web/map.js, web/map.html |
| menu behaviour (pages, items, Select/adjust) | menu_settings.h: menuBuildItems; menu_model.h: menuTftItemIdForIndex; menu_input.h: handleMenuAction; pinned by tests/ui/golden/menu_snapshot.txt (TFT) and menu_snapshot_oled.txt (OLED) |
| /files browser | device_files.h: filesApiList, filesApiRead, filesApiDownload, fileRoutes; tests in tests/files/ |
| Streaming failures and retries | world.h: chunkFail* helpers, streamRetryOneFailed, loadSubChunkResult; tests/cpp/streaming_failure_test.cpp |
| Version numbers, changelog on merge | docs/changes/README.md, tools/release_bump.py, .github/workflows/version-bump.yml |
| Bare-metal ESP32 (nosdk32) | platforms/nosdk32/nosdk32_boot.c: call_start_cpu0, nosdk32_clock_init, nosdk32_partitions_init, nosdk32_vspi_*, nosdk_flash_*; platforms/nosdk32/build-nosdk32.sh; shims in platforms/nosdk32/shim/ |
| Project status / roadmap | docs/DEVELOPMENT.md (live board, web/status.html), docs/ROADMAP.md |

## Files

| File | Bytes | Lines | Purpose |
|---:|---:|---:|---|
| `firmware/minespclone/minespclone.ino` | 532 | 10 | Arduino entry: streaming diagnostics option, setup() and loop(). |
| `firmware/minespclone/src/minespclone_app.h` | 395 | 13 | Application include order for the sketch, bare-metal ports and host adapters. |
| `firmware/minespclone/src/core/types.h` | 13554 | 305 | Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta. |
| `firmware/minespclone/src/core/noise.h` | 1606 | 33 | Deterministic hashing and 2D/3D noise. |
| `firmware/minespclone/src/core/codec.h` | 4401 | 53 | R55 record framing and FNV-style checksum. |
| `firmware/minespclone/src/core/engine_state.h` | 3432 | 100 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/src/core/engine_config.h` | 1545 | 50 | Compile-time limits and defaults. |
| `firmware/minespclone/src/core/engine.h` | 589 | 24 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/src/world/generator.h` | 17032 | 327 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/src/world/world.h` | 587 | 20 | World core entry (Refactor v2 Phase 4): includes the six parts below in order. |
| `firmware/minespclone/src/world/pool.h` | 36520 | 780 | World part: subchunk pool, eviction diagnostics, chunk/voxel record access. |
| `firmware/minespclone/src/world/world_console.h` | 16276 | 299 | World part: chunk-fail state, stream stats, console commands. |
| `firmware/minespclone/src/world/voxels.h` | 9989 | 216 | World part: worldGetVoxel/worldSetVoxel, residency queries, region log, unloadSubChunk. |
| `firmware/minespclone/src/world/gen_jobs.h` | 9923 | 177 | World part: LoadResult, worldCommitGenerated, terrain generation jobs. |
| `firmware/minespclone/src/world/streaming.h` | 41469 | 746 | World part: loadSingleSubChunk, evictFarthestSubChunk, stream order, update3DChunkStreaming. |
| `firmware/minespclone/src/world/pool_lifecycle.h` | 22411 | 488 | World part: pool window allocation, view distance, resetPoolAndGrid, initNewWorld, shiftWorldRing. |
| `firmware/minespclone/src/world/region.h` | 29696 | 516 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/src/world/storage.h` | 44672 | 853 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/src/world/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/src/world/physics.h` | 7241 | 155 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/src/render/renderer.h` | 4464 | 98 | Rendering entry: includes the render pieces below in order, then engineRenderViewport. |
| `firmware/minespclone/src/render/atlas.h` | 11682 | 208 | Texture atlas tables, palette LUT, texel cache (split from renderer.h). |
| `firmware/minespclone/src/render/sky.h` | 14219 | 197 | Sky colour and clouds (split from renderer.h). |
| `firmware/minespclone/src/render/palette.h` | 3774 | 68 | Strip buffer, RGB565 palette, initTexturesAndPalette (split from renderer.h). |
| `firmware/minespclone/src/render/hdda.h` | 22989 | 525 | HDDA tracer (traceRaySpecialized) and strip renderer (split from renderer.h). |
| `firmware/minespclone/src/render/vertical_sweep.h` | 27054 | 510 | Vertical sweep renderer (split from renderer.h). |
| `firmware/minespclone/src/render/plane_sweep.h` | 50875 | 1019 | Plane sweep renderer, SoA and AoS (split from renderer.h). |
| `firmware/minespclone/src/app/device_platform.h` | 33943 | 751 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/src/app/device_session.h` | 22551 | 408 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/src/app/device_app.h` | 23210 | 491 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/src/ui/device_ui.h` | 13445 | 261 | UI entry (Refactor v2 Phase 4): includes the menu parts in order and keeps the pinned-status helpers, splash, caret blink, renderMenuScreen and renderFrame. |
| `firmware/minespclone/src/ui/menu_model.h` | 21811 | 402 | UI part: menu item record, menu/status state, TFT status footer, page/state maps, descriptions, pool/view hints. |
| `firmware/minespclone/src/ui/log_viewer.h` | 8761 | 260 | UI part: saved-log viewer (visual rows, scroll, file window) and the About screen. |
| `firmware/minespclone/src/ui/menu_settings.h` | 39354 | 759 | UI part: MenuInput/MenuSetting, per-row value and action functions, menu_settings[] table, menuBuildItems. |
| `firmware/minespclone/src/ui/wifi_manager.h` | 11217 | 248 | UI part: Wi-Fi manager state, scan polling, connect, password keyboard actions, page input. |
| `firmware/minespclone/src/ui/menu_input.h` | 21710 | 458 | UI part: page enter/leave, descriptor actions, handleMenuAction, serial remote, updateMenuInput. |
| `firmware/minespclone/src/ui/device_ui_tft.h` | 36652 | 742 | ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD. |
| `firmware/minespclone/src/ui/device_ui_oled.h` | 26659 | 512 | SSD1306 drawing (V63cs): menu canvas/panel/preview, special screens, menu screen, OLED-only gameplay. |
| `firmware/minespclone/src/log/device_log.h` | 35258 | 719 | Session-log recorder (V63cs): Log to Flash state, PX1 writer, sessions, trimming, options, LogReader, platformLogImpl. |
| `firmware/minespclone/src/ui/device_player.h` | 9512 | 233 | Gameplay input to engineStepPhysics (V63cs). |
| `firmware/minespclone/src/log/device_px1_bench.h` | 17257 | 350 | Experimental > Benchmark PX1-K: every log option timed on the device, results in /logs/px1bench.txt (V63dk). |
| `firmware/minespclone/src/oled/device_oled_2bit.h` | 3649 | 68 | Experimental > OLED Special Mode: grey-mode settings (saved/live) and declarations used by the menu (V63dz/V63ea). |
| `firmware/minespclone/src/oled/device_oled_2bit_impl.h` | 2890 | 53 | Includes grey_spi.h, grey_i2s.h, grey_session.h, grey_demo.h. OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) / I2S / I2S Async (SLC DMA) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea). |
| `firmware/minespclone/src/oled/grey_spi.h` | 15327 | 306 | OLED grey piece of device_oled_2bit_impl.h (Refactor v2 Phase 4): wiring, session globals, SPI FIFO + Timer1 and ESP32 DMA transports. |
| `firmware/minespclone/src/oled/grey_i2s.h` | 12099 | 235 | OLED grey piece of device_oled_2bit_impl.h: I2S + SLC DMA transport (ESP8266). |
| `firmware/minespclone/src/oled/grey_session.h` | 30732 | 499 | OLED grey piece of device_oled_2bit_impl.h: transport dispatch, panel commands, streams, session start/stop, present, /oled2.cfg. |
| `firmware/minespclone/src/oled/grey_demo.h` | 19303 | 358 | OLED grey piece of device_oled_2bit_impl.h: SPI probe, gameplay body, tuning demo and lab. |
| `firmware/minespclone/src/oled/oled_2bit_core.h` | 2245 | 46 | OLED grey core (V63ea, host-tested): shared preamble; includes the four pieces below in order. |
| `firmware/minespclone/src/oled/phase_encoder.h` | 13609 | 211 | OLED grey core piece: FlashText helpers and the I2C phase encoder for the SPI FIFO. |
| `firmware/minespclone/src/oled/plane_stream.h` | 18233 | 273 | OLED grey core piece: PlaneStream, ChunkPrefetch, levels, demo drawing, HUD, SPI probe. |
| `firmware/minespclone/src/oled/grey_settings.h` | 32677 | 472 | OLED grey core piece: Transport, Settings, mux, plane time, clamp, session commands. |
| `firmware/minespclone/src/oled/grey_rows.h` | 19405 | 258 | OLED grey core piece: settings Row/PageItem, rowText, rowAdjust. |
| `firmware/minespclone/src/oled/esp8266_slc_i2s_regs.h` | 2954 | 81 | SLC DMA + I2S register macros, SLC IRQ and audio-clock enable for the bare-metal nosdk8266 / nonos8266 I2S OLED transports (VNEXT). |
| `firmware/minespclone/src/oled/oled_2bit_i2s.h` | 11194 | 187 | OLED grey over the ESP8266 I2S transmitter: phase stream -> one 32-bit word per SCL cycle (WS = SCL, DOUT = SDA), slot map + calibration, I2S dividers (VNEXT, host-tested). |
| `firmware/minespclone/src/app/device_diagnostics.h` | 50167 | 1062 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/src/app/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/src/ui/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/src/oled/device_oled_menu.h` | 19970 | 465 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/src/oled/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/src/ui/device_ui_keyboard_renderer.h` | 5987 | 130 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/src/ui/menu_console.h` | 10548 | 269 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/src/ui/menu_database.h` | 8963 | 269 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/src/ui/menu_tft_descriptions.h` | 40808 | 374 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/src/ui/fonts.h` | 10289 | 305 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/src/net/device_files.h` | 64492 | 988 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/src/net/server.h` | 64864 | 927 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `platforms/nosdk32/nosdk32_boot.c` | 25689 | 729 | nosdk32 (bare-metal classic ESP32) runtime: call_start_cpu0 entry, watchdog disable, CCOUNT timing, polled UART0/GPIO/VSPI, ROM SPI flash calls, free-list heap, newlib stubs. |
| `platforms/nosdk32/main.cpp` | 1359 | 37 | nosdk32 entry translation unit: includes the firmware headers against platforms/nosdk32/shim and calls appSetup/appLoop. |
| `platforms/nosdk32/build-nosdk32.sh` | 3110 | 69 | Builds nosdk32 with xtensa-esp32-elf-gcc (MAIN_MHZ=240/160/80) into an app image for 0x10000. |
| `platforms/nosdk32/make-merged-bin.py` | 4103 | 88 | Wraps a nosdk32 0x10000 app image with bootloader + partitions into a 4 MB merged image for emulators. |
| `platforms/nosdk32/shim/Arduino.h` | 15938 | 380 | nosdk32 Arduino shim (String, Serial, millis, pins) over nosdk32_boot.c. |
| `desktop/native_platform.h` | 6836 | 169 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6492 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 3371 | 88 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 62649 | 813 | WASM adapter and lab/diagnostic exports used by the browser. |
| `web/simulator.html` | 24123 | 526 | Browser simulator UI: viewport, controls, touch, console, scenes, settings. |
| `web/map.html` | 17368 | 402 | Map / volumetric inspector page markup and styles. |
| `web/map.js` | 68261 | 1645 | Map / volumetric inspector logic (inside one IIFE). |
| `web/scene.js` | 22657 | 121 | SceneCodec: portable scene encode/decode, legacy import/export, archives. |
| `web/lab.js` | 10451 | 37 | createLab: wrapper around the WASM exports. |
| `web/ray_inspector.js` | 6214 | 27 | createRayInspector: ray plot panel. |
| `web/preview.js` | 2779 | 12 | Preview helper. |
| `web/status.html` | 590 | 15 | Opens the status board: redirects to doc.html?f=docs/DEVELOPMENT.md with a 60 s reload. |
| `web/doc.html` | 13912 | 261 | GitHub-style Markdown viewer for Pages (marked + GitHub CSS from CDN, built-in fallback renderer); ?f=path.md, ?refresh=seconds. |
| `web/index.html` | 250 | 12 | Web entry page. |
| `tests/cpp/streaming_failure_test.cpp` | 34473 | 631 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 17031 | 147 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 22097 | 326 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
| `tests/ui/run.sh` | 13047 | 157 | Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it). |
| `tools/paths.py` | 367 | 11 | Repository-relative firmware directory and version header for tools and workflows. |
| `tools/release_bump.py` | 10030 | 256 | Assigns version IDs to merged changelog fragments (docs/changes/*.md): CHANGELOG entry, version_history note, MINESPCLONE_VERSION, DEVELOPMENT.md header, VNEXT placeholder; --check / --dry-run. Run by .github/workflows/version-bump.yml. |
| `tests/cpp/release_bump_test.sh` | 4841 | 73 | Host test for tools/release_bump.py on a scratch copy (ID sequence, two fragments, version override, bad fragments). |
| `docs/changes/README.md` | 2692 | 54 | Changelog fragment format: PRs add docs/changes/<name>.md instead of bumping the version. |
| `tests/ui/web_routes_test.cpp` | 3458 | 48 | Host test: real initWifiAndWebSocket() registers all routes behind one handler; methods, 404s, trailing slash. |
| `tests/cpp/route_table_test.cpp` | 1627 | 33 | Native test for the compact route table (route_table.h). |
| `tests/ui/golden/menu_snapshot_oled.txt` | 20525 | 210 | Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor. |
| `tests/cpp/oled_marquee_state_test.cpp` | 3343 | 62 | Native test for the OLED description split and marquee state machine (device_oled_menu.h). |
| `tests/ui/golden/menu_snapshot.txt` | 99829 | 848 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 9027 | 172 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 5583 | 109 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2388 | 46 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 5993 | 88 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 6107 | 91 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 11314 | 86 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 28644 | 400 | Main native engine regression suite. |
| `scripts/build-wasm.sh` | 2743 | 91 | Build the WASM simulator. |
| `scripts/run-webserver.bat` | 102 | 4 | Serve the web/ folder locally. |

Other files present (not described above): `firmware/minespclone/iram_tier2.ld`, `firmware/minespclone/iram_tier3.ld`, `firmware/minespclone/platformio.ini`, `firmware/minespclone/src/core/firmware_version.h`, `firmware/minespclone/src/core/flash_guard.h`, `firmware/minespclone/src/core/iram_tiers.h`, `firmware/minespclone/src/core/log_filter.h`, `firmware/minespclone/src/core/platform_flash.h`, `firmware/minespclone/src/core/text_copy.h`, `firmware/minespclone/src/core/view_distance.h`, `firmware/minespclone/src/log/device_log_convert.h`, `firmware/minespclone/src/log/px1.h`, `firmware/minespclone/src/net/net_names.h`, `firmware/minespclone/src/net/route_table.h`, `firmware/minespclone/src/oled/device_oled_screens.h`, `firmware/minespclone/src/oled/ssd1306_clean.h`, `firmware/minespclone/src/render/display_mode.h`, `firmware/minespclone/src/render/render_output.h`, `firmware/minespclone/src/render/renderer_hsweep.h`, `firmware/minespclone/src/render/renderer_ysweep_region.h`, `firmware/minespclone/src/ui/about_sprites.h`, `firmware/minespclone/src/ui/device_mem_view.h`, `firmware/minespclone/src/ui/keyboard_layout.h`, `firmware/minespclone/src/ui/menu_pages.h`, `firmware/minespclone/src/usb/usb_host.h`, `firmware/minespclone/src/usb/usb_ls.h`, `firmware/minespclone/src/world/r55_live_batch.h`, `firmware/minespclone/src/world/region_batch.h`, `firmware/minespclone/src/world/region_segment.h`, `firmware/minespclone/src/world/residency.h`, `firmware/minespclone/src/world/surface_pool.h`, `desktop/README.md`, `desktop/build-device-sdl.bat`, `desktop/build-device-sdl.sh`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/device_host.h`, `desktop/device_sdl.cpp`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/STUB_LICENSE.md`, `web/chunk_inspector.js`, `web/doc.css`, `web/docs_index.json`, `web/emulator.css`, `web/emulator.html`, `web/flasher.html`, `web/home.html`, `web/map.css`, `web/remote.html`, `web/renderlab.css`, `web/renderlab.html`, `web/sim-nosdk.js`, `web/sim_main.cpp`, `web/simulator.css`, `web/theme.css`, `web/volume_gl.js`, `tests/cpp/bayer42_test.cpp` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces. `(T812)` after a name means line 812 of [MAP-TREE.md](MAP-TREE.md), which lists what that function calls, which globals it reads and writes, and what calls it.

### `firmware/minespclone/src/core/types.h` (305 lines)

EngineConfig:17, DeviceConfigV1:38, decodeDeviceConfig:47 (T532), encodeDeviceConfig:56 (T533), BenchRequest:71, SweepStats:73, BlockID:153, __attribute__:179, SubChunkResidency:201, ChunkColumn:212, chunkSetNonempty:227 (T542), chunkSetDirty:235 (T544), chunkBinaryTag:239 (T545), chunkSetBinaryTag:243 (T547), chunkSubChunkResidency:247 (T548), chunkSetSubChunkResidency:251 (T549), chunkSubChunkIsResident:259 (T550), RayHit:266, PlayerState:273, SavedWorldMeta:289

### `firmware/minespclone/src/world/generator.h` (327 lines)

fieldSeed:17 (T2132), riverDistance:25 (T2133), coastInfluence:35 (T2138), desertSuitability:40 (T2139), climateAt:48 (T2140), riverAvailability:59 (T2141), carveRegionalRiver:68 (T2142), terrainHeight:80 (T2144), shoreType:131 (T2145), terrainCave:153 (T2146), generateTrees:164 (T2150), cactusAllowed:202 (T2151), cactusHeightAt:208 (T2152), generateCacti:216 (T2153), LavaChamber:244, terrainLavaChamber:245 (T2154), terrainLavaMaterial:268 (T2155), generateSubchunk:277 (T2156), applyWorldPreset:320 (T2157)

### `firmware/minespclone/src/world/pool.h` (780 lines)

WorldPoolPlacement:44, worldPsramFreeBytes:48 (T2181), worldPsramLargestBlock:55 (T2182), worldNowMs:74 (T2185), DirtySaveBatch:91, dirtyBatchEdited:97 (T2188), worldFreeHeap:107 (T2189), StreamStats:119, PoolRecentEviction:154, worldPoolRecordPhysicsRequest:175 (T2205), worldPoolSlotRecentlyRequestedByPhysics:183 (T2207), worldPlayerProtectionBounds:195 (T2209), worldSubChunkProtectsPlayer:214 (T2210), worldPoolDiagResetWindow:229 (T2211), worldPoolDiagReset:233 (T2212), worldPoolDiagRecordLoad:240 (T2213), worldPoolDiagRecordEviction:257 (T2214), WorldStallKind:267, worldStallNote:272 (T2218), worldStallReport:280 (T2219), worldPoolDiagReport:291 (T2220), poolTake:315 (T2223), poolRelease:330 (T2224), poolSplitSlots:336 (T2226), poolHalfFree:343 (T2228), poolHalfTake:349 (T2229), poolHalfRelease:366 (T2230), poolResetFree:377 (T2231), poolHalfBytes:410 (T2243), __attribute__:413, subchunkGetVoxel:426 (T2245), subchunkSetVoxelRaw:431 (T2247), subchunkRebuildPyramid:437 (T2248), rawVoxelAt:441 (T2249), subchunkRebuildPyramidRaw:447 (T2250), subchunkUnpack:464 (T2251), subchunkMatchesRaw:472 (T2252), rawKinds:477 (T2253), subchunkStore:491 (T2254), poolReleaseSub:524 (T2255), poolTakeFor:531 (T2257), worldHalfCodecEnabled:549 (T2261), inlineSlabEncode:553 (T2262), inlineSlabVoxel:556 (T2263), inlineSlabMask:559 (T2264), inlineSlabFind:562 (T2265), chunkWriteInline:576 (T2266), alignas:579, binaryStoreFrom:588 (T2267), binaryStore:597 (T2268), binaryVoxel:601 (T2269), binaryVertical:606 (T2270), chunkHalf:611 (T2271), binaryHalf:614 (T2272), chunkBinary:617 (T2273), chunkFull:620 (T2274), chunkVoxel:623 (T2275), chunkYMask:628 (T2276), chunkVertical:632 (T2277), chunkCoarse:636 (T2278), chunkExtended:645 (T2279), chunkUnpack:648 (T2280), chunkMatchesRaw:661 (T2281), chunkBumpRevision:669 (T2282), chunkWriteBinary:677 (T2284), chunkChooseHalf:684 (T2285), chunkTakeRecord:689 (T2286), chunkReleaseRecord:705 (T2287), chunkReplaceRecord:713 (T2288), chunkColumnDirty:773 (T2291), chunkColumnNonempty:776 (T2292)

### `firmware/minespclone/src/world/world_console.h` (299 lines)

chunkFailByte:25 (T2586), chunkFailSet:33 (T2588), chunkFailClear:43 (T2589), chunkFailDropColumn:50 (T2590), chunkVictimBlock:54 (T2592), chunkVictimExpire:59 (T2593), chunkFailResetAll:64 (T2594), worldLoadProbe:71, worldStreamStatsReport:81 (T2595), worldPrintChunksStatus:109 (T2596), worldCommandTokenEq:150 (T2597), worldPrintCommandHelp:165 (T2598), worldHandleConsoleCommand:188 (T2599)

### `firmware/minespclone/src/world/voxels.h` (216 lines)

rebuildRenderYBounds:6 (T2561), worldGetVoxel:30 (T2562), worldSubChunkResidency:51 (T2563), worldSubChunkIsKnown:58 (T2564), worldSetVoxel:65 (T2565), worldShiftLineLo:125 (T2566), worldShiftLineHi:129 (T2567), WorldRegionLogEntry:137, worldRegionFileBytes:140 (T2570), worldLogRegionAccess:145 (T2571), worldLogSlotEvent:165 (T2572), releaseWorldMemoryAfterSave:175 (T2574), subchunkDistSq3D:192 (T2575), unloadSubChunk:200 (T2576)

### `firmware/minespclone/src/world/gen_jobs.h` (177 lines)

LoadResult:7, worldCommitGenerated:24 (T2121), GenJobState:62, GenJob:63, GenStats:73, genJobFind:76, genQueueFull:83, genJobSubmit:89, genJobRunOne:105, worldGenJobsReset:125, worldGenStatsReport:137, worldGenCommit:144

### `firmware/minespclone/src/world/streaming.h` (746 lines)

loadSubChunkResult:15 (T2530), loadSubChunkResultImpl:25 (T2531), loadSingleSubChunk:143 (T2532), worldPreloadSpawnArea:162 (T2537), evictFarthestSubChunk:283 (T2538), worldHeapLowWarn:344 (T2539), streamRetryOneFailed:360 (T2540), StreamOrder:402, resNearRadius:410 (T2541), streamOrderPrepare:416 (T2542), streamOrderClass:459 (T2543), evictForLoad:499 (T2544), update3DChunkStreamingImpl:565 (T2545), update3DChunkStreaming:727 (T2546), update3DChunkStreamingTick:735 (T2547)

### `firmware/minespclone/src/world/pool_lifecycle.h` (488 lines)

worldPoolWindowLimit:7 (T2296), worldInternalAllocate:12 (T2297), tryAllocatePoolBuffer:19 (T2298), worldWindowBytes:42 (T2299), worldAllocateWindow:53 (T2300), worldFreeWindow:60 (T2301), worldInstallWindow:67 (T2302), worldReleaseWindow:80 (T2303), WorldViewDistance:93, worldApplyViewDistance:100 (T2304), WorldViewPlan:125, worldPlanViewDistance:131 (T2305), worldAllocationFailed:156 (T2306), resetPoolAndGrid:164 (T2307), worldRegrowPoolForSpawn:303 (T2308), worldPreloadSpawnWithRetry:315 (T2309), initNewWorld:325 (T2310), continueSavedWorld:379 (T2311), shiftWorldRingImpl:437 (T2312), shiftWorldRing:481 (T2313)

### `firmware/minespclone/src/world/region.h` (516 lines)

regionstore:7, path:13 (T2320), parseRegionPath:18 (T2322), CacheEntry:44, CacheStats:47, resizeCache:59 (T2331), RegionReadScratch:83, RegionScratchLock:87 (T2342), CompactWorkspace:100, CompactWorkspaceLease:111 (T2345), indexDirty:126 (T2348), dirtyLookup:166 (T2349), ScanSource:176, ScanStatus:179, ScanInfo:180, scanDetailedImpl:181 (T2353), scanDetailed:204 (T2355), snapshotMapStatuses:211 (T2357), mapFileStatuses:227 (T2358), mapRecordStatus:240 (T2359), compact:248 (T2367), appendFailName:253 (T2363), append:258 (T2364), compactColumnMaskFromTable:289 (T2366), DirtyCountContext:377, countDirtyVisitor:378 (T2368), NearestDirtyContext:382, nearestDirtyVisitor:383 (T2370), nextDirtyNearest:391 (T2371), DirtyRegionRef:398, regionDistanceSquared:399 (T2372), dirtyRegionLess:405 (T2373), dirtyRegionSiftDown:411 (T2374), sortDirtyRegionRefs:419 (T2375), DirtyRegionCollectContext:426, collectDirtyRegionVisitor:427 (T2376), compactOneRegion:433 (T2377), compactWorld:447 (T2378)

### `firmware/minespclone/src/world/storage.h` (853 lines)

getMetaFilePath:17 (T2483), refreshSavedWorldFlag:21 (T2484), PendingVerify:35, saveBytesChecksum:40 (T2486), saveEnterFlashFull:64 (T2495), saveFlashGate:75 (T2496), saveLogFsUsage:92 (T2497), saveClearDirty:101 (T2498), saveOneDirtySubChunk:112 (T2499), saveColumnIfDirty:218 (T2500), verifyPendingSave:238 (T2503), saveQueueEdgeColumn:280 (T2504), serviceDirtySaveQueue:302 (T2505), SaveDiscoveryContext:391, saveDiscoveryVisitor:396 (T2509), saveProgressDraw:406 (T2510), saveProgressPaintChunkColumn:414 (T2511), SaveMapBuildContext:419, saveMapBuildVisitor:420 (T2512), saveProgressRefresh:451 (T2513), saveMapPaintRegionRecords:471 (T2514), saveCompactionProgress:481 (T2515), saveShouldStopCompaction:522 (T2516), writeSavedWorldMetaAtomic:527 (T2517), saveFullWorldStateToFlash:564 (T2518), saveFullWorldStateToFlashImpl:572 (T2519), deleteSavedWorldSlot:757 (T2520), SavedMetaStatus:768, inspectSavedWorldMeta:769 (T2521), readSavedWorldMetaCandidate:784 (T2522), readSavedWorldMeta:787 (T2523), finishTallMetaRecovery:831 (T2524), readStoredSubchunk:844 (T2525)

### `firmware/minespclone/src/world/physics.h` (155 lines)

engineStepPhysics:3 (T2161)

### `firmware/minespclone/src/render/atlas.h` (208 lines)

AtlasByteRow:7, AtlasTable:13, AtlasIndexSequence:19, AtlasMakeIndexSequence:21, atlasGrassGreen:25 (T1248), atlasDirtBase:28 (T1249), atlasIntegerSqrt:31 (T1250), atlasWoodRing:35 (T1252), atlasWoodTopPixel:39 (T1253), atlasGlassPixel:47 (T1255), atlasCactusSidePixel:53 (T1256), atlasCactusTopPixel:56 (T1257), atlasLavaPixel:61 (T1258), atlasSidePixel:64 (T1259), atlasTopPixel:82 (T1260), texelCacheReset:145 (T1271), texelCacheApply:150 (T1272), __attribute__:171

### `firmware/minespclone/src/render/sky.h` (197 lines)

nightSkyColor:6 (T1438), skyColor:9 (T1439), renderSky:13 (T1440), cloudCoarse:39 (T1444), cloudFine:44 (T1445), cloudMapRow:50 (T1446), CloudMap:54, cloudRgb565:64 (T1451), cloudChannel:67 (T1452), cloudFadeEntry:70 (T1453), CloudFade:74, cloudDriftStep:87 (T1460), cloudFrameSetup:94 (T1462), __attribute__:104

### `firmware/minespclone/src/render/hdda.h` (525 lines)

hddaEmptySize:31 (T1294), hddaChunkEmptySize:42 (T1295), CubeExit:61, cubeCount8:62 (T1296), cubeExit8:70 (T1297), cubeAdvance:88 (T1298), hddaSkipCube:95 (T1299), blendSkyFog:157 (T1300), __attribute__:180, traceRaySpecialized:214 (T1306), traceCrosshairRay:411 (T1307), renderRowStart:437 (T1310)

### `firmware/minespclone/src/render/vertical_sweep.h` (510 lines)

__attribute__:15, SweepRows:24, sweepBankRange:40 (T1484), sweepOccupancy:43 (T1485), sweepUnknown:47 (T1486), reciprocalRefine:73 (T1487), reciprocalNoDiv:80 (T1488), sweepDelta:97 (T1489), sweepShadePal:116 (T1490), sweepShade:126 (T1491), sweepAdvance:136 (T1492), sweepChunkY:145 (T1493), renderVerticalSweep:459 (T1495)

### `firmware/minespclone/src/render/plane_sweep.h` (1019 lines)

__attribute__:24, PlaneScopedCarry:38, PlaneEdgeHistory:123, planeEdgeRevision:157 (T1348), PlaneLaneStorage:174, PlaneLaneView:186, planeLaneView:196 (T1351), releasePlaneLanesSoA:211 (T1353), preparePlaneLanesSoA:224 (T1354), PlaneLane:240, releasePlaneLanesAoS:253 (T1357), preparePlaneLanesAoS:260 (T1358), PlaneMask:274, planeSelectAxis:287 (T1366), renderPlaneSweepSoA:302 (T1367), renderPlaneSweepAoS:660 (T1368)

### `firmware/minespclone/src/app/device_platform.h` (751 lines)

platformHeapTraceP:31 (T326), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T329), displayI2cProbe:195 (T335), displayI2cRecover:220 (T336), displayFindOled:236 (T337), displayUsePins:243 (T338), displayReclaimOledPins:251 (T339), displayRestoreSerialRx:263 (T340), displayDetect:271 (T341), platformOledMenuDrawPixel:310 (T342), platformOledMenuClear:319 (T343), platformOledDirectProbe:325 (T344), platformSsd1306Clean:343 (T345), platformBeginSsd1306Menu:352 (T346), platformPresentOledMenu:369 (T347), LGFX_ESP8266_ST7735:379 (T348), platformSaveUiBegin:427, platformSaveUiProgress:429, platformIoProbe:447, platformOpen:455 (T350), platformFileWrite:467 (T351), platformFileRead:473 (T352), platformFileSize:485 (T353), platformFileTruncate:491 (T354), platformFileSeek:504 (T355), platformFileFlush:510 (T356), platformFileClose:515 (T357), platformFinishWrite:520 (T358), platformExists:525 (T359), platformMkdir:531 (T360), platformRemoveDirectory:536 (T361), platformRemove:568 (T362), platformRename:574 (T363), platformNextDirty:580 (T364), platformVisitRegionFiles:603 (T365), platformMaxFreeBlock:627 (T367), platformHeapFragPct:634 (T368), platformIramUsed:647 (T373), platformIramTotal:656 (T374), platformDramStatic:663 (T375), platformHeapTotal:673 (T377), platformFlashChipSize:682 (T378), platformFreeStack:689 (T379), platformYield:700 (T381), platformSavePollCancel:709 (T382), platformLcdPixels:733 (T385), platformPixels:743 (T388)

### `firmware/minespclone/src/app/device_session.h` (408 lines)

AppState:4, BenchCamera:37, deviceSelectRenderer:66 (T413), deviceSetSweepWidth:71 (T414), deviceBenchWidthAllowed:76 (T415), deviceRenderViewport:80 (T416), viewDeviceResolution:101 (T418), viewApplyConfig:119 (T419), viewRequestedPool:128 (T420), viewRemotePoolAllowed:131 (T421), viewSetRemotePool:134 (T422), viewPrepareWorld:141 (T423), viewLogWorldAllocation:151 (T424), viewReadConfig:158 (T425), viewWriteConfig:179 (T426), loadConfig:192 (T427), saveConfig:312 (T428), startWorldFromMenu:348 (T429), stopWorldFromMenu:382 (T430)

### `firmware/minespclone/src/app/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T268), clearCameraInput:116 (T271), handleCameraCommand:121 (T272), appLoop:173 (T273)

### `firmware/minespclone/src/ui/device_ui.h` (261 lines)

menuLogSelectionHint:40 (T1566), menuTitleForState:88 (T1567), menuRenderDiagFinish:119 (T1568), drawSplashScreen:142 (T1569), wifiCaretBlinkTick:195 (T1570), renderMenuScreen:213 (T1571), renderFrame:251 (T1572)

### `firmware/minespclone/src/ui/menu_model.h` (402 lines)

DeviceMenuItem:8, tftNameLinkOk:54 (T1805), tftStatusPageTick:60 (T1808), menuStatusSync:71 (T1809), menuContainsIgnoreCase:101 (T1810), menuSetItem:127 (T1812), menuPageForState:137 (T1813), menuStateForPage:163 (T1814), menuTftItemIdForIndex:189 (T1815), menuSetTftDescription:207 (T1816), menuPx1Hint:216 (T1818), menuPx1BenchHint:254 (T1819), menuPoolCapacity:279 (T1820), menuPoolHint:294 (T1821), menuViewHint:315 (T1822), menuViewLocked:329 (T1823), menuViewSave:336 (T1824), menuWindowBaseFor:346 (T1826), menuAssignTftDescriptions:352 (T1827), menuItemCountForState:383 (T1828), menuRowOfItem:390 (T1829), menuLabelForRow:398 (T1831)

### `firmware/minespclone/src/ui/log_viewer.h` (260 lines)

menuLogReadVisualRow:8 (T1710), menuLogCountVisualRows:29 (T1711), menuLogViewRows:55 (T1712), menuLogScrollClamp:61 (T1713), menuLogOpenSaved:69 (T1714), menuLogFetchSavedWindow:81 (T1715), menuAboutLogoSlice:241 (T1718), menuAboutTitle:246 (T1719), menuOpenAbout:249 (T1720)

### `firmware/minespclone/src/ui/menu_settings.h` (759 lines)

MenuInput:20, MenuSetting:21, menuResFeatureFlip:196 (T1889), menuWifiModePick:266 (T1923), menuLogToggleCategory:339 (T1939), menuLogConvert:365 (T1957), menuLogPickStart:370 (T1958), menuLogApplyLimit:388 (T1965), menuEraseAndRestart:474 (T1979), menuSettingFor:699 (T2004), menuBuildItems:711 (T2005)

### `firmware/minespclone/src/ui/wifi_manager.h` (248 lines)

wifiManagerStartScan:35 (T2036), wifiManagerPollScan:55 (T2037), wifiManagerBeginPassword:88 (T2038), wifiManagerConnectCandidate:107 (T2039), wifiKeyboardNavigate:141 (T2041), wifiKeyboardType:147 (T2043), wifiManagerKeyboardAction:151 (T2044), wifiManagerHandleInput:208 (T2045)

### `firmware/minespclone/src/ui/menu_input.h` (458 lines)

menuEnterPage:7 (T1761), menuLeavePage:26 (T1762), menuRunDescriptorAction:44 (T1763), uiTrace:55 (T1764), menuRowRepeats:90 (T1766), menuCursorRepeats:101 (T1767), menuO2SettingRow:109 (T1768), handleMenuAction:136 (T1769), activeSerialKeyMask:251 (T1772), dispatchSerialRemotePacket:255 (T1773), updateMenuInput:318 (T1774)

### `firmware/minespclone/src/ui/device_ui_tft.h` (742 lines)

deviceUiDrawText:8 (T1617), deviceUiDrawTextfP:16 (T1618), saveUiColor:31 (T1619), saveUiGeometry:38 (T1620), saveUiDrawTextAndBar:50 (T1621), platformSaveUiBegin:63 (T1623), platformSaveUiProgress:76 (T1624), platformSaveUiClearMap:83 (T1625), platformSaveUiPaintRect:91 (T1626), tftGrassBlock:108 (T1627), menuAboutTitleTft:137 (T1629), menuAboutSpriteTft:144 (T1630), menuLogRenderSavedFile:152 (T1631), menuDescriptionBasicColor:189 (T1632), menuDescriptionIndexedColor:200 (T1633), menuDescriptionApplySgr:212 (T1634), menuTftDescriptionChar:234 (T1635), menuTftNextWordWidth:241 (T1636), menuRenderDescription:265 (T1637), menuRenderConsole:347 (T1638), wifiKeyboardTftText:406 (T1643), wifiKeyboardTftTextWidth:409 (T1644), renderWifiManagerTft:418 (T1646), __attribute__:490, renderMenuScreenTft:615 (T1649), renderServerStatsDisplay:700 (T1650), renderLcdWorld:724 (T1651)

### `firmware/minespclone/src/ui/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1585), oledMenuAnimationTick:50 (T1593), ensureOledMenuCanvas:67 (T1595), oledMenuAttachPanel:80 (T1597), oledMenuReattach:95 (T1598), oledMenuPresent:106 (T1599), __attribute__:133, renderOledSpecialScreen:225 (T1604), renderOledMenuScreen:316 (T1606), greyDiffuseRow:332 (T1607), oledGameplayPixelsImpl:349 (T1608), oledGameplayPixels:391 (T1609), OledGameTiming:399, oledGameTimingReport:401 (T1611), renderOledWorld:428 (T1612)

### `firmware/minespclone/src/log/device_log.h` (719 lines)

LogPx1Table:27, logPx1TableName:31 (T567), LogPx1Writer:50, logPx1WriterBytesFor:58 (T572), logPx1WriterBytesOf:63 (T573), logPx1Choose:70 (T575), logPx1FormatBytes:90 (T576), logLimitMaxIndex:117 (T586), logLimitEffective:126 (T587), logLimitBytes:131 (T588), menuLogEnsureDirectory:141 (T593), menuLogWriteFile:149 (T595), menuLogPx1Drain:156 (T596), menuLogRecordWrite:167 (T597), menuLogRecordFlush:175 (T598), menuLogCloseRecorder:183 (T599), menuLogSessionId:203 (T600), menuLogStartSession:212 (T601), menuLogReleasePx1ForWorld:284 (T602), LogUsage:299, menuLogScanUsage:300 (T603), menuLogTrimTo:329 (T604), menuLogRefreshUsage:346 (T605), menuLogPersistRecordSetting:352 (T606), menuLogSetWs:363 (T607), menuLogSaveOptions:375 (T608), menuLogLoadOptions:387 (T609), menuLogLoadRecordSetting:416 (T610), menuLogSetRecording:441 (T611), LogTiming:463, menuLogAppend:466 (T614), menuLogRefreshFiles:506 (T615), menuLogRemoveSessions:559 (T616), LogReader:610, platformLogImpl_P:664 (T629), platformLogImpl:666

### `firmware/minespclone/src/ui/device_player.h` (233 lines)

updatePlayer:7 (T1562)

### `firmware/minespclone/src/log/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20 (T661), Why:31, whyText:32 (T662), Phase:49, Result:51, State:58, Work:73, runConfig:78 (T666), runTableName:84 (T667), resultLine:90 (T668), syntheticLine:96 (T669), cleanup:112 (T671), finish:125 (T672), start:149 (T673), stepSource:173 (T675), openRun:208 (T676), timedWrite:237 (T677), encodeAndWrite:243 (T678), endRun:252 (T679), reportRun:265 (T680), stepRun:297 (T681), stepVerify:316 (T682), service:339 (T683)

### `firmware/minespclone/src/oled/grey_spi.h` (306 lines)

oled2:3, spiWiring:20 (T1130), spiAvailable:28 (T1132), transportForBoard:34 (T1133), transportName:41 (T1136), transportTag:45 (T1137), planesOf:49 (T1138), drawPlanes:57 (T1140), cyclesPerUs:64 (T1144), nowCycles:71 (T1145), spiLoad:82 (T1146), spiPump:95 (T1149), spiTimerIsr:105 (T1150), spiWaitIdle:112 (T1151), spiSendRaw:113 (T1160), spiOpen:117 (T1155), spiAsyncStop:132 (T1157), spiClose:141 (T1156), spiPrepare:152 (T1153), spiAsyncStart:156 (T1158), spiSendAll:165 (T1159), spiWaitOne:189, spiQueue:194, spiRun:238, spiTask:258

### `firmware/minespclone/src/oled/grey_i2s.h` (235 lines)

oled2:3, SlcItem:17, i2sFill:32 (T973), i2sIsr:48 (T974), i2sSetDividers:61 (T975), i2sDmaStart:69 (T976), i2sDmaStop:85 (T977), i2sProbeBit:92 (T979), i2sOpen:117 (T983), i2sWaitSent:170 (T980), i2sSendRaw:174 (T988), i2sAsyncStop:184 (T985), i2sClose:192 (T984), i2sPrepareStream:205 (T981), i2sAsyncStart:208 (T986), i2sSendAll:215 (T987)

### `firmware/minespclone/src/oled/grey_session.h` (499 lines)

oled2:3, i2cCommands:14 (T1017), hudPages:24 (T1018), buildStreams:34 (T1021), sendSetup:94 (T1022), hudChanged:122 (T1027), heapPlaneBytes:132 (T1028), heapDmaBytes:139 (T1030), freeBuffers:149 (T1034), panelAcks:162 (T1035), sessionStart:176 (T1036), sessionStop:281 (T1038), sessionBegin:299 (T1039), sessionEnd:305 (T1040), holdUntil:314 (T1041), present:323 (T1042), updateRate:407 (T1043), gameplayHeapReserve:423 (T1044), settingsLoad:452 (T1045), settingsSave:486 (T1046)

### `firmware/minespclone/src/oled/grey_demo.h` (358 lines)

oled2:3, probeStop:11 (T921), probeStart:25 (T922), probeService:52 (T923), gameWorldEnd:85 (T941), gameWorldBegin:90 (T942), drawBodyText:134 (T943), gameBody:141 (T944), demoDrawInto:166 (T945), drawPrompt:190 (T947), demoStart:217 (T949), demoExit:231 (T950), demoApply:241 (T951), labLogRow:279 (T952), demoInput:284 (T953), service:333 (T954)

### `firmware/minespclone/src/oled/phase_encoder.h` (211 lines)

oled2:4, copyP:7 (T1184), appendP:14 (T1185), FlashText:20 (T1186), pairOf:30 (T1189), phasesFor:38 (T1193), phaseTiming:42 (T1194), PhaseWriter:66, phaseHold:95 (T1202), tablesInit:100 (T1210), expandByte:112 (T1211), buildCommands:117 (T1212), buildHead:130 (T1213), buildDataHead:142 (T1214), buildPageHeader:164 (T1215), buildHeadCommands:174 (T1216), buildTail:183 (T1217), mirrorByteAt:192 (T1219), planeByte:196 (T1220), mirrorPlane:202 (T1221)

### `firmware/minespclone/src/oled/plane_stream.h` (273 lines)

oled2:4, PlaneStream:25, ChunkPrefetch:146, levelOf:155 (T1232), Planes:163, Demo:175, drawDemoBody:182 (T1240), drawHud:239 (T1241)

### `firmware/minespclone/src/oled/grey_settings.h` (472 lines)

oled2:4, Transport:10, FastFamily:11, transportForFamily:17 (T1054), transportFromBits:27 (T1056), WriteMode:54, Settings:55, i2cClockHz:105 (T1060), spiClockIndexFor:110 (T1061), i2sSclHzFor:120 (T1062), i2cClockTop:132 (T1063), transportSclHz:137 (T1064), MuxMode:153, muxHoldStep:161 (T1065), settingsDefault:175 (T1066), planeTimeStep:198 (T1069), planeT10Of:215 (T1070), planeTimeOwn:220 (T1072), planeTimeStepOf:225 (T1073), muxHighOf:232 (T1074), muxHighCut:236 (T1075), muxHighMixed:240 (T1076), muxHighMax:244 (T1077), muxHighMin:249 (T1078), offsetAdjUsed:259 (T1080), startAdjUsed:263 (T1081), planeMapPerPlane:269 (T1084), lowMuxCommands:290 (T1089), lowStartLine:298 (T1090), planeOffset:311 (T1092), planeStartLine:315 (T1093), lowRestoreCommands:324 (T1094), planeMuxCommands:334 (T1095), startLineDelayUs:351 (T1096), releasePage:360 (T1097), parkwGapUs:366 (T1098), parkwShowUs:373 (T1099), startLineWaitUs:382 (T1101), settingsClamp:388 (T1102), setupCommands:413 (T1103), ssd1306CommandLen:430 (T1104), setupChunkLen:439 (T1105), sessionCommands:448 (T1106), refreshEstimateHz:456 (T1107), showMaskFor:465 (T1109)

### `firmware/minespclone/src/oled/grey_rows.h` (258 lines)

oled2:4, Row:6, PageItem:17, rowOpenTarget:26 (T998), rowVisible:33 (T999), rowStep:44 (T1000), planeTimeText:50 (T1001), hzShort:56 (T1002), rowText:63 (T1003), Change:180, rowRepeats:182 (T1004), rowAdjust:188 (T1006)

### `firmware/minespclone/src/oled/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121 (T1176), slotOfPulse:134 (T1177), probeLag:155 (T1178), Dividers:164, dividersFor:166 (T1179), idleFramesFor:179 (T1180)

### `firmware/minespclone/src/app/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269 (T280), checksumWords:304 (T290), stageNameP:317 (T291), stageName:429 (T292), storageOperationNameP:435 (T293), storageOperationName:456 (T294), storageContextNameP:462 (T295), storageContextName:487 (T296), storagePathHash:493 (T297), writeStorageOperationRecord:503 (T300), beginStorageOperation:512 (T301), endStorageOperation:537 (T302), readStorageOperationRecord:545 (T303), readBreadcrumb:554 (T304), readCrashRecord:562 (T305), readHeapSnapshotAt:573 (T306), readHeapSnapshot:581 (T307), readAdminPreHeapSnapshot:585 (T308), readAdminPostHeapSnapshot:589 (T309), readContStackSnapshot:593 (T310), contStackProbeIndex:600 (T311), recordContStackProbe:611 (T312), recordSplashHeapSnapshot:659 (T313), recordAdminHeapSnapshot:693 (T314), storeStage:721 (T315), stageForAppState:745 (T319), trackAppState:768 (T320), beginBoot:775 (T321), custom_crash_callback:892 (T322), setStorageContext:1021 (T298), setStage:1025 (T316), setStageQuiet:1026 (T317)

### `firmware/minespclone/src/oled/device_oled_menu.h` (465 lines)

pixel:41 (T844), OledMenuCanvas:42 (T847), OledMenuItem:51, oledMenuFontPixel:317 (T875), renderOledMenu:325 (T876), oledMarqueeOverflowPx:402 (T877), oledMarqueeScrollPx:406 (T878), OledMarqueeState:411, oledMarqueeReset:417 (T879), oledMarqueeTick:421 (T880), oledMenuSplitDescription:443 (T881)

### `firmware/minespclone/src/ui/menu_console.h` (269 lines)

MenuConsole:10 (T1724)

### `firmware/minespclone/src/ui/menu_database.h` (269 lines)

MenuPageId:21, MenuItemId:47, MenuAction:193, MenuParamType:201, MenuActionParam:214, MenuDescriptor:221, menuDatabaseRead:232 (T1753), menuDatabaseReadChar:243 (T1754), menuDatabaseReadU16:251 (T1755), menuDatabaseIdValid:266 (T1757)

### `firmware/minespclone/src/ui/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1663), font_resetClip:55 (T1664), font_load:61 (T1665), isPointerInFlash:86 (T1668), __attribute__:93, font_drawfunc:103 (T1671), font_draw:110 (T1672), font_text:221 (T1673), font_drawargs:231, font_string:252 (T1675), font_motionargs:258, font_string_motion:281 (T1678), font_width:295 (T1679)

### `firmware/minespclone/src/net/device_files.h` (988 lines)

filesPathOk:34 (T740), filesParam:49 (T741), filesNumParam:54 (T742), filesGate:67 (T743), filesJsonName:82 (T744), filesApiList:96 (T745), filesApiStat:156 (T746), filesApiRead:171 (T747), filesIsActiveLogUnder:211 (T750), filesIsDir:218 (T751), FilesOp:230, filesTreeSize:234 (T754), filesFirstChild:253 (T755), filesRemoveTree:269 (T756), filesCopyFile:279 (T757), filesCopyTree:298 (T758), filesServiceOps:323 (T759), filesReplyJson:351 (T760), filesApiOp:356 (T761), filesApiOpStatus:392 (T762), filesApiLogFlush:401 (T763), FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535 (T771), FilesUpload:558, filesUploadDrop:577 (T776), filesUploadBlock:583 (T777), filesUploadBody:601 (T778), filesApiUpload:651 (T779), filesApiDownload:676 (T780), px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974 (T781)

### `firmware/minespclone/src/net/server.h` (927 lines)

netPortalApply:39 (T802), netPortalService:59 (T803), WsControlState:68, netPortalForeignHost:92 (T807), netPortalLanding:103 (T808), sendSerialRaw:244, sendCmd:245, updateConsoleStatus:246, disconnectSerial:252, connectSerial:260, remoteLog:286, remoteRenderLog:287, remoteConsoleMaxWidth:293, setRemoteConsoleWidth:294, setRemoteConsoleOpen:295, endRemoteConsoleResize:299, pushKeys:310, sendRemoteKeyMask:311, selBlk:313, connectWS:318, resetJoy:404, joystickMove:405, bindHold:409, bindTap:412, addPreset:458, cameraCmd:473, restoreCamera:478, cameraResult:483, benchSelect:491, nextBench:492, runBench:501, stopBench:510, copyBench:511, benchResult:512, applyWifiConfig:518 (T809), pollWifiStatusAsync:580 (T810), AdminCommand:652, serviceAdmin:658 (T816), adminSeed:707 (T819), adminRoutes:711 (T820), MscRouter:727, onAsyncWsEvent:745 (T826), initWifiAndWebSocket:858 (T827), broadcastTelemetry:889 (T828)

### `platforms/nosdk32/nosdk32_boot.c` (729 lines)

read_ccount:126, nosdk_cycles:145, nosdk_micros:152, nosdk_millis:157, nosdk_delay_us:162, nosdk_delay_ms:167, nosdk_yield:171, nosdk_uart_putc:176, nosdk_uart_write:185, nosdk_uart_available:189, nosdk_uart_read:197, nosdk_pin_mode:207, nosdk_digital_write:223, nosdk_digital_read:238, nosdk32_vspi_wait:250, nosdk32_vspi_init:256, nosdk32_vspi_write_bytes:289, nosdk32_vspi_write_byte:315, nosdk_flash_read:320, nosdk_flash_write:329, nosdk_flash_erase_sector:338, nosdk_restart:347, reg_set_field:361, nosdk32_xtal_mhz:365, nosdk32_cpu_mhz_from_regs:372, nosdk32_set_cpu_pll:387, nosdk32_clock_init:446, nosdk32_partitions_init:478, heap_init:524, malloc:534, free:555, calloc:569, realloc:576, nosdk_heap_total:588, nosdk_free_heap:592, nosdk_max_free_block:598, call_start_cpu0:605, nosdk_flash_write_sector:653, _reent:662, pthread_setcancelstate:668, _write_r:680, _read_r:690, _close_r:695, _lseek_r:700, _fstat_r:705, _getpid_r:714, _kill_r:719, _exit:724

### `platforms/nosdk32/shim/Arduino.h` (380 lines)

__FlashStringHelper:40, snprintf_P:54, vTaskDelay:91, vTaskDelete:92, timer0_write:127, nosdk_ccount:135, nosdk_cycles64:148, delayMicroseconds:156, delay:161, yield:164, optimistic_yield:165, String:173, Print:270, Stream:310, NosdkSerial:318, NosdkESP:338

### `desktop/native_platform.h` (169 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:78, platformFileRead:81, platformFileSize:84, platformFileSeek:92, platformFileTruncate:97, platformFileClose:106, platformFinishWrite:110, platformMkdir:117, platformRemove:120, platformRename:123, platformRemoveDirectory:128, platformVisitRegionFiles:132, platformYield:149, platformBeginPixels:156, platformEndPixels:157, platformPixels:158, platformSaveUiBegin:163, platformSaveUiProgress:164, platformSaveUiClearMap:165, platformSaveUiPaintRect:166, platformSaveUiReset:167, saveConfig:168

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (813 lines)

malloc:41 (T33), free:47 (T34), std:51, PlatformFile:56, platformMkdir:66 (T53), platformVisitRegionFiles:73 (T58), platformSaveUiBegin:76 (T59), platformSaveUiProgress:77 (T60), platformSaveUiClearMap:78 (T61), platformSaveUiPaintRect:79 (T62), platformSaveUiReset:80 (T63), platformYield:83 (T66), BrowserSerialShim:89, sscanf:92 (T72), platformLog:114 (T80), platformBeginPixels:128 (T82), LabRayEvent:130, NativeRay:144, SweepTraceEvent:164, sweepTraceBegin:174 (T112), sweepTraceEvent:179 (T113), sweepTraceEnd:184 (T114), planeTraceRow:199 (T120), planeTraceEvent:204 (T121), browserGuardAllocate:224 (T126), browserWindowAllocate:230 (T129), browserWindowFree:235 (T130), saveConfig:238, labChunk:277 (T168), labStoredChunk:289 (T171), labAnalyzeRaw:295 (T172), labStorageTest:304 (T173), labTraceRay:321 (T182), labStepAnalog:340 (T183), labCommandRun:369 (T189), labLimits:378 (T193), ChunkInspectRam:408, chunkInspectCell:418 (T200), labChunkVoxels:440 (T203), labChunkInspect:447 (T204), labPlaneCache:483 (T208), labResFeatures:496 (T211), labSweepTraceSlice:506 (T213), labPlaneTraceSlice:517 (T214), fog888:550 (T232), metricFor:560 (T238), heatColor:567 (T240), diagnosticShade:570 (T241), DiagnosticCube:577, representative:579 (T244), entryAxis:586 (T245), occupancyColor:593 (T246), hierarchyRGB:600 (T247), renderVisitRGB:607 (T248), wirePlane:620 (T249), wireColor:626 (T250), renderWireframe:636 (T252), faceWireEdge:650 (T253), normalMapColor:656 (T254), renderNormalMap:665 (T255), localNormalMapColor:674 (T256), renderLocalNormalMap:699 (T257), renderFaceWireframe:706 (T258), distanceSample:714 (T259), finishDistance:719 (T260), labDiagnostic:728 (T261), renderHSweepCacheRate:772 (T262), labNativeDiagnostic:795 (T263)

### `web/simulator.html` (526 lines)

decodeBase64:128, storeGet:134, storeSet:135, isTouchDevice:148, say:157, setTouchVisible:159, applyScreenButtons:189, nextZoom:198, refreshZoomButtons:211, applyZoom:219, setZoom:226, pushKeys:257, sync:259, boot:269, restart:328, resetJoy:357, joystickMove:364, x:366, bindHoldButton:393, bindTapButton:409, endLookDrag:450, setLookMode:456, startLookDrag:478

### `web/map.js` (1645 lines)

hasWorkingWorld:7, readWorkingWorldLegacy:16, writeWorkingWorldLegacy:47, bin:100, worldHeight:103, syncHeightControls:104, get:111, dims:129, loc:132, ramp:136, topMaterial:139, paint:154, encodingStats:175, surface:221, heightAt:252, drawSurface:256, distribution:292, row:320, inspect:337, bounds:370, selectionBounds:378, centerSelection:381, previewBounds:396, viewKey:399, buildAtlasRaster:402, buildRaster:446, draw:541, drawAtlas:600, atlasColor:630, requestDraw:668, zoom:674, settle:682, localPoint:690, showSelection:694, clearSelection:698, validPresetVersion:813, applySeed:816, voxelAt:871, fieldAt:878, fieldColor:881, isUnderground:887, drawVoxelChanges:890, drawUnderground:909, inspectVolume:944, renderVolume:1001, renderCanvasVolume:1038, refreshSceneList:1172, syncSceneButtons:1184, invalidateSceneView:1197, compareChunks:1206, jumpToCamera:1227, attachScene:1238, detachScene:1270, drawSceneOverlay:1284, sceneTask:1339, transportLab:1353, currentScene:1356, compactCurrent:1391, loadSceneValue:1394, clampVolPan:1505

### `web/scene.js` (121 lines)

equal:10, b64:11, un64:12, code64:13, uncode64:14, memoryStorage:15, concat:16, transform:17, hash:18, recordHash:19, validateWorld:20, defaults:21, finite:24, pick:28, labSettings:29, settings:30, readMeta:34, workingHeight:35, writeMeta:36, configure:37, validateRecord:38, snapshotKeys:39, crc32:40, dirtyKeys:43, validateCoord:75, validateRaw:76, sorted:77, fromLegacy:78, recordHeader:91, packRows:92, groupRows:100, unpack:101, xor:102, sparse:103, validateBounds:104, encode:105, binaryArchive:108, decode:109, toLegacy:115, namedKeys:116, downloadArchive:117, camera:118

### `web/lab.js` (37 lines)

createLab:2, mem:4, keys:6, chunkStats:21, chunkRam:22

### `web/ray_inspector.js` (27 lines)

createRayInspector:2, dot:4, axis:6, pos:7, line:11, point:12, screenDraw:13, clip:15, cube:16, rebuild:17, draw:18, pixel:23

### `web/doc.html` (261 lines)

normalizeDocPath:57, resolveRel:65, slugify:76, esc:81, inlineMd:82, fallbackRender:86, flushP:88, closeL:89, postProcess:110, load:133, renderDocTree:164, q:168, highlightSidebar:214, loadDocIndex:227, start:247

### `tests/ui/ui_harness.cpp` (326 lines)

esc:25, StateInfo:30, resetWorld:46, dumpCfg:60, snapshotItems:68, oledSection:90, main:228

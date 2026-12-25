# Code map

Generated 2026-12-25 17:37:36 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `e3765a07b383` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/src/core/engine_state.h` | 3572 | 105 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/src/core/engine_config.h` | 1545 | 50 | Compile-time limits and defaults. |
| `firmware/minespclone/src/core/engine.h` | 589 | 24 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/src/world/generator.h` | 17032 | 327 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/src/world/world.h` | 587 | 20 | World core entry (Refactor v2 Phase 4): includes the six parts below in order. |
| `firmware/minespclone/src/world/pool.h` | 40059 | 868 | World part: subchunk pool, eviction diagnostics, chunk/voxel record access. |
| `firmware/minespclone/src/world/world_console.h` | 17934 | 319 | World part: chunk-fail state, stream stats, console commands. |
| `firmware/minespclone/src/world/voxels.h` | 9989 | 216 | World part: worldGetVoxel/worldSetVoxel, residency queries, region log, unloadSubChunk. |
| `firmware/minespclone/src/world/gen_jobs.h` | 9990 | 180 | World part: LoadResult, worldCommitGenerated, terrain generation jobs. |
| `firmware/minespclone/src/world/streaming.h` | 41654 | 749 | World part: loadSingleSubChunk, evictFarthestSubChunk, stream order, update3DChunkStreaming. |
| `firmware/minespclone/src/world/pool_lifecycle.h` | 22411 | 488 | World part: pool window allocation, view distance, resetPoolAndGrid, initNewWorld, shiftWorldRing. |
| `firmware/minespclone/src/world/region.h` | 29696 | 516 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/src/world/storage.h` | 44845 | 857 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/src/world/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/src/world/physics.h` | 7241 | 155 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/src/render/renderer.h` | 4494 | 98 | Rendering entry: includes the render pieces below in order, then engineRenderViewport. |
| `firmware/minespclone/src/render/atlas.h` | 11682 | 208 | Texture atlas tables, palette LUT, texel cache (split from renderer.h). |
| `firmware/minespclone/src/render/sky.h` | 14237 | 197 | Sky colour and clouds (split from renderer.h). |
| `firmware/minespclone/src/render/palette.h` | 3774 | 68 | Strip buffer, RGB565 palette, initTexturesAndPalette (split from renderer.h). |
| `firmware/minespclone/src/render/hdda.h` | 23393 | 531 | HDDA tracer (traceRaySpecialized) and strip renderer (split from renderer.h). |
| `firmware/minespclone/src/render/vertical_sweep.h` | 27072 | 510 | Vertical sweep renderer (split from renderer.h). |
| `firmware/minespclone/src/render/plane_sweep.h` | 50897 | 1019 | Plane sweep renderer, SoA and AoS (split from renderer.h). |
| `firmware/minespclone/src/app/device_platform.h` | 34033 | 751 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/src/app/device_session.h` | 22895 | 412 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/src/app/device_app.h` | 23330 | 491 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/src/ui/device_ui.h` | 13550 | 261 | UI entry (Refactor v2 Phase 4): includes the menu parts in order and keeps the pinned-status helpers, splash, caret blink, renderMenuScreen and renderFrame. |
| `firmware/minespclone/src/ui/menu_model.h` | 21784 | 405 | UI part: menu item record, menu/status state, TFT status footer, page/state maps, descriptions, pool/view hints. |
| `firmware/minespclone/src/ui/log_viewer.h` | 8803 | 260 | UI part: saved-log viewer (visual rows, scroll, file window) and the About screen. |
| `firmware/minespclone/src/ui/menu_settings.h` | 39479 | 759 | UI part: MenuInput/MenuSetting, per-row value and action functions, menu_settings[] table, menuBuildItems. |
| `firmware/minespclone/src/ui/wifi_manager.h` | 12050 | 250 | UI part: Wi-Fi manager state, scan polling, connect, password keyboard actions, page input. |
| `firmware/minespclone/src/ui/menu_input.h` | 21916 | 458 | UI part: page enter/leave, descriptor actions, handleMenuAction, serial remote, updateMenuInput. |
| `firmware/minespclone/src/ui/device_ui_tft.h` | 37071 | 742 | ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD. |
| `firmware/minespclone/src/ui/device_ui_oled.h` | 26961 | 512 | SSD1306 drawing (V63cs): menu canvas/panel/preview, special screens, menu screen, OLED-only gameplay. |
| `firmware/minespclone/src/log/device_log.h` | 35558 | 724 | Session-log recorder (V63cs): Log to Flash state, PX1 writer, sessions, trimming, options, LogReader, platformLogImpl. |
| `firmware/minespclone/src/ui/device_player.h` | 9524 | 233 | Gameplay input to engineStepPhysics (V63cs). |
| `firmware/minespclone/src/log/device_px1_bench.h` | 17254 | 350 | Experimental > Benchmark PX1-K: every log option timed on the device, results in /logs/px1bench.txt (V63dk). |
| `firmware/minespclone/src/oled/device_oled_2bit.h` | 3649 | 68 | Experimental > OLED Special Mode: grey-mode settings (saved/live) and declarations used by the menu (V63dz/V63ea). |
| `firmware/minespclone/src/oled/device_oled_2bit_impl.h` | 2890 | 53 | Includes grey_spi.h, grey_i2s.h, grey_session.h, grey_demo.h. OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) / I2S / I2S Async (SLC DMA) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea). |
| `firmware/minespclone/src/oled/grey_spi.h` | 15327 | 306 | OLED grey piece of device_oled_2bit_impl.h (Refactor v2 Phase 4): wiring, session globals, SPI FIFO + Timer1 and ESP32 DMA transports. |
| `firmware/minespclone/src/oled/grey_i2s.h` | 12099 | 235 | OLED grey piece of device_oled_2bit_impl.h: I2S + SLC DMA transport (ESP8266). |
| `firmware/minespclone/src/oled/grey_session.h` | 30752 | 499 | OLED grey piece of device_oled_2bit_impl.h: transport dispatch, panel commands, streams, session start/stop, present, /oled2.cfg. |
| `firmware/minespclone/src/oled/grey_demo.h` | 20019 | 362 | OLED grey piece of device_oled_2bit_impl.h: SPI probe, gameplay body, tuning demo and lab. |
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
| `firmware/minespclone/src/net/server.h` | 65371 | 936 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `platforms/nosdk32/nosdk32_boot.c` | 25689 | 729 | nosdk32 (bare-metal classic ESP32) runtime: call_start_cpu0 entry, watchdog disable, CCOUNT timing, polled UART0/GPIO/VSPI, ROM SPI flash calls, free-list heap, newlib stubs. |
| `platforms/nosdk32/main.cpp` | 1359 | 37 | nosdk32 entry translation unit: includes the firmware headers against platforms/nosdk32/shim and calls appSetup/appLoop. |
| `platforms/nosdk32/build-nosdk32.sh` | 3110 | 69 | Builds nosdk32 with xtensa-esp32-elf-gcc (MAIN_MHZ=240/160/80) into an app image for 0x10000. |
| `platforms/nosdk32/make-merged-bin.py` | 4103 | 88 | Wraps a nosdk32 0x10000 app image with bootloader + partitions into a 4 MB merged image for emulators. |
| `platforms/nosdk32/shim/Arduino.h` | 15938 | 380 | nosdk32 Arduino shim (String, Serial, millis, pins) over nosdk32_boot.c. |
| `desktop/native_platform.h` | 6836 | 169 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6492 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 3371 | 88 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 62663 | 813 | WASM adapter and lab/diagnostic exports used by the browser. |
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
| `tests/cpp/streaming_failure_test.cpp` | 34635 | 631 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 17031 | 147 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 22370 | 326 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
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
| `tests/cpp/native_test.cpp` | 28650 | 400 | Main native engine regression suite. |
| `scripts/build-wasm.sh` | 2743 | 91 | Build the WASM simulator. |
| `scripts/run-webserver.bat` | 102 | 4 | Serve the web/ folder locally. |

Other files present (not described above): `firmware/minespclone/iram_tier2.ld`, `firmware/minespclone/iram_tier3.ld`, `firmware/minespclone/platformio.ini`, `firmware/minespclone/src/core/firmware_version.h`, `firmware/minespclone/src/core/flash_guard.h`, `firmware/minespclone/src/core/iram_tiers.h`, `firmware/minespclone/src/core/log_filter.h`, `firmware/minespclone/src/core/platform_flash.h`, `firmware/minespclone/src/core/text_copy.h`, `firmware/minespclone/src/core/view_distance.h`, `firmware/minespclone/src/log/device_log_convert.h`, `firmware/minespclone/src/log/px1.h`, `firmware/minespclone/src/net/net_names.h`, `firmware/minespclone/src/net/route_table.h`, `firmware/minespclone/src/oled/device_oled_screens.h`, `firmware/minespclone/src/oled/ssd1306_clean.h`, `firmware/minespclone/src/render/display_mode.h`, `firmware/minespclone/src/render/render_output.h`, `firmware/minespclone/src/render/renderer_hsweep.h`, `firmware/minespclone/src/render/renderer_ysweep_region.h`, `firmware/minespclone/src/ui/about_sprites.h`, `firmware/minespclone/src/ui/device_mem_view.h`, `firmware/minespclone/src/ui/keyboard_layout.h`, `firmware/minespclone/src/ui/menu_pages.h`, `firmware/minespclone/src/usb/usb_host.h`, `firmware/minespclone/src/usb/usb_ls.h`, `firmware/minespclone/src/world/flash_cache.h`, `firmware/minespclone/src/world/flash_mirror.h`, `firmware/minespclone/src/world/flash_tier.h`, `firmware/minespclone/src/world/r55_live_batch.h`, `firmware/minespclone/src/world/region_batch.h`, `firmware/minespclone/src/world/region_segment.h`, `firmware/minespclone/src/world/residency.h`, `firmware/minespclone/src/world/surface_pool.h`, `desktop/README.md`, `desktop/build-device-sdl.bat`, `desktop/build-device-sdl.sh`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/device_host.h`, `desktop/device_sdl.cpp`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/STUB_LICENSE.md`, `web/chunk_inspector.js`, `web/doc.css`, `web/docs_index.json`, `web/emulator.css`, `web/emulator.html`, `web/flasher.html`, `web/home.html`, `web/map.css`, `web/remote.html`, `web/renderlab.css`, `web/renderlab.html`, `web/sim-nosdk.js`, `web/sim_main.cpp`, `web/simulator.css` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces. `(T812)` after a name means line 812 of [MAP-TREE.md](MAP-TREE.md), which lists what that function calls, which globals it reads and writes, and what calls it.

### `firmware/minespclone/src/core/types.h` (305 lines)

EngineConfig:17, DeviceConfigV1:38, decodeDeviceConfig:47 (T516), encodeDeviceConfig:56 (T517), BenchRequest:71, SweepStats:73, BlockID:153, __attribute__:179, SubChunkResidency:201, ChunkColumn:212, chunkSetNonempty:227 (T526), chunkSetDirty:235 (T528), chunkBinaryTag:239 (T529), chunkSetBinaryTag:243 (T531), chunkSubChunkResidency:247 (T532), chunkSetSubChunkResidency:251 (T533), chunkSubChunkIsResident:259 (T534), RayHit:266, PlayerState:273, SavedWorldMeta:289

### `firmware/minespclone/src/world/generator.h` (327 lines)

fieldSeed:17 (T2010), riverDistance:25 (T2011), coastInfluence:35 (T2016), desertSuitability:40 (T2017), climateAt:48 (T2018), riverAvailability:59 (T2019), carveRegionalRiver:68 (T2020), terrainHeight:80 (T2022), shoreType:131 (T2023), terrainCave:153 (T2024), generateTrees:164 (T2028), cactusAllowed:202 (T2029), cactusHeightAt:208 (T2030), generateCacti:216 (T2031), LavaChamber:244, terrainLavaChamber:245 (T2032), terrainLavaMaterial:268 (T2033), generateSubchunk:277 (T2034), applyWorldPreset:320 (T2035)

### `firmware/minespclone/src/world/pool.h` (868 lines)

WorldPoolPlacement:57, worldPsramFreeBytes:61 (T2059), worldPsramLargestBlock:68 (T2060), worldNowMs:87 (T2063), DirtySaveBatch:104, dirtyBatchEdited:110 (T2066), worldFreeHeap:120 (T2067), StreamStats:132, PoolRecentEviction:167, PoolDiag:175, worldPoolRecordPhysicsRequest:191 (T2079), worldPoolSlotRecentlyRequestedByPhysics:199 (T2081), worldPlayerProtectionBounds:211 (T2083), worldSubChunkProtectsPlayer:230 (T2084), worldPoolDiagResetWindow:245 (T2085), worldPoolDiagReset:249 (T2086), worldPoolDiagRecordLoad:256 (T2087), worldPoolDiagRecordEviction:273 (T2088), WorldStallKind:283, worldStallNote:288 (T2092), worldStallReport:296 (T2093), worldPoolDiagReport:307 (T2094), poolTake:331 (T2097), poolRelease:346 (T2098), poolSplitSlots:352 (T2100), poolHalfFree:359 (T2102), poolHalfTake:365 (T2103), poolHalfRelease:384 (T2104), poolResetFree:396 (T2105), poolHalfBytes:430 (T2117), __attribute__:433, subchunkGetVoxel:446 (T2119), subchunkSetVoxelRaw:451 (T2121), subchunkRebuildPyramid:457 (T2122), rawVoxelAt:461 (T2123), subchunkRebuildPyramidRaw:467 (T2124), subchunkUnpack:484 (T2125), subchunkMatchesRaw:492 (T2126), rawKinds:497 (T2127), subchunkStore:511 (T2128), poolReleaseSub:544 (T2129), poolTakeFor:551 (T2131), worldHalfCodecEnabled:569 (T2135), inlineSlabEncode:573 (T2136), inlineSlabVoxel:576 (T2137), inlineSlabMask:579 (T2138), inlineSlabFind:582 (T2139), chunkWriteInline:596 (T2140), alignas:599, binaryStoreFrom:608 (T2141), binaryStore:617 (T2142), binaryVoxel:621 (T2143), binaryVertical:626 (T2144), chunkHalf:632 (T2145), binaryHalf:635 (T2146), chunkBinary:638 (T2147), chunkFull:641 (T2148), chunkVoxel:644 (T2149), chunkYMask:657 (T2150), chunkVertical:669 (T2151), chunkCoarse:681 (T2152), chunkExtended:698 (T2153), chunkUnpack:701 (T2154), chunkMatchesRaw:722 (T2155), chunkBumpRevision:738 (T2156), chunkWriteBinary:747 (T2158), chunkChooseHalf:755 (T2159), chunkTakeRecord:760 (T2160), chunkReleaseRecord:776 (T2161), chunkReplaceRecordImpl:787 (T2162), chunkReplaceRecord:835 (T2163), chunkColumnDirty:861 (T2166), chunkColumnNonempty:864 (T2167)

### `firmware/minespclone/src/world/world_console.h` (319 lines)

WorldRetryState:19, chunkFailByte:28 (T2447), chunkFailSet:36 (T2449), chunkFailClear:46 (T2450), chunkFailDropColumn:53 (T2451), chunkVictimBlock:57 (T2453), chunkVictimExpire:62 (T2454), chunkFailResetAll:67 (T2455), worldLoadProbe:74, worldStreamStatsReport:84 (T2456), worldPrintChunksStatus:112 (T2457), worldCommandTokenEq:153 (T2458), worldPrintCommandHelp:168 (T2459), worldHandleConsoleCommand:191 (T2460)

### `firmware/minespclone/src/world/voxels.h` (216 lines)

rebuildRenderYBounds:6 (T2427), worldGetVoxel:30 (T2428), worldSubChunkResidency:51 (T2429), worldSubChunkIsKnown:58 (T2430), worldSetVoxel:65 (T2431), worldShiftLineLo:125 (T2432), worldShiftLineHi:129 (T2433), WorldRegionLogEntry:137, worldRegionFileBytes:140 (T2436), worldLogRegionAccess:145 (T2437), worldLogSlotEvent:165 (T2438), releaseWorldMemoryAfterSave:175 (T2440), subchunkDistSq3D:192 (T2441), unloadSubChunk:200 (T2442)

### `firmware/minespclone/src/world/gen_jobs.h` (180 lines)

LoadResult:7, worldCommitGenerated:24 (T1999), GenJobState:65, GenJob:66, GenStats:76, genJobFind:79, genQueueFull:86, genJobSubmit:92, genJobRunOne:108, worldGenJobsReset:128, worldGenStatsReport:140, worldGenCommit:147

### `firmware/minespclone/src/world/streaming.h` (749 lines)

loadSubChunkResult:15 (T2396), loadSubChunkResultImpl:25 (T2397), loadSingleSubChunk:146 (T2398), worldPreloadSpawnArea:165 (T2403), evictFarthestSubChunk:286 (T2404), worldHeapLowWarn:347 (T2405), streamRetryOneFailed:363 (T2406), StreamOrder:405, resNearRadius:413 (T2407), streamOrderPrepare:419 (T2408), streamOrderClass:462 (T2409), evictForLoad:502 (T2410), update3DChunkStreamingImpl:568 (T2411), update3DChunkStreaming:730 (T2412), update3DChunkStreamingTick:738 (T2413)

### `firmware/minespclone/src/world/pool_lifecycle.h` (488 lines)

worldPoolWindowLimit:7 (T2171), worldInternalAllocate:12 (T2172), tryAllocatePoolBuffer:19 (T2173), worldWindowBytes:42 (T2174), worldAllocateWindow:53 (T2175), worldFreeWindow:60 (T2176), worldInstallWindow:67 (T2177), worldReleaseWindow:80 (T2178), WorldViewDistance:93, worldApplyViewDistance:100 (T2179), WorldViewPlan:125, worldPlanViewDistance:131 (T2180), worldAllocationFailed:156 (T2181), resetPoolAndGrid:164 (T2182), worldRegrowPoolForSpawn:303 (T2183), worldPreloadSpawnWithRetry:315 (T2184), initNewWorld:325 (T2185), continueSavedWorld:379 (T2186), shiftWorldRingImpl:437 (T2187), shiftWorldRing:481 (T2188)

### `firmware/minespclone/src/world/region.h` (516 lines)

regionstore:7, path:13 (T2195), parseRegionPath:18 (T2197), CacheEntry:44, CacheStats:47, resizeCache:59 (T2206), RegionReadScratch:83, RegionScratchLock:87 (T2217), CompactWorkspace:100, CompactWorkspaceLease:111 (T2220), indexDirty:126 (T2223), dirtyLookup:166 (T2224), ScanSource:176, ScanStatus:179, ScanInfo:180, scanDetailedImpl:181 (T2228), scanDetailed:204 (T2230), snapshotMapStatuses:211 (T2232), mapFileStatuses:227 (T2233), mapRecordStatus:240 (T2234), compact:248 (T2242), appendFailName:253 (T2238), append:258 (T2239), compactColumnMaskFromTable:289 (T2241), DirtyCountContext:377, countDirtyVisitor:378 (T2243), NearestDirtyContext:382, nearestDirtyVisitor:383 (T2245), nextDirtyNearest:391 (T2246), DirtyRegionRef:398, regionDistanceSquared:399 (T2247), dirtyRegionLess:405 (T2248), dirtyRegionSiftDown:411 (T2249), sortDirtyRegionRefs:419 (T2250), DirtyRegionCollectContext:426, collectDirtyRegionVisitor:427 (T2251), compactOneRegion:433 (T2252), compactWorld:447 (T2253)

### `firmware/minespclone/src/world/storage.h` (857 lines)

getMetaFilePath:17 (T2358), refreshSavedWorldFlag:21 (T2359), PendingVerify:35, saveBytesChecksum:40 (T2361), SaveState:51, saveEnterFlashFull:71 (T2364), saveFlashGate:82 (T2365), saveLogFsUsage:99 (T2366), saveClearDirty:108 (T2367), saveOneDirtySubChunk:119 (T2368), saveColumnIfDirty:225 (T2369), verifyPendingSave:245 (T2372), saveQueueEdgeColumn:287 (T2373), serviceDirtySaveQueue:309 (T2374), SaveDiscoveryContext:395, saveDiscoveryVisitor:400 (T2375), saveProgressDraw:410 (T2376), saveProgressPaintChunkColumn:418 (T2377), SaveMapBuildContext:423, saveMapBuildVisitor:424 (T2378), saveProgressRefresh:455 (T2379), saveMapPaintRegionRecords:475 (T2380), saveCompactionProgress:485 (T2381), saveShouldStopCompaction:526 (T2382), writeSavedWorldMetaAtomic:531 (T2383), saveFullWorldStateToFlash:568 (T2384), saveFullWorldStateToFlashImpl:576 (T2385), deleteSavedWorldSlot:761 (T2386), SavedMetaStatus:772, inspectSavedWorldMeta:773 (T2387), readSavedWorldMetaCandidate:788 (T2388), readSavedWorldMeta:791 (T2389), finishTallMetaRecovery:835 (T2390), readStoredSubchunk:848 (T2391)

### `firmware/minespclone/src/world/physics.h` (155 lines)

engineStepPhysics:3 (T2039)

### `firmware/minespclone/src/render/atlas.h` (208 lines)

AtlasByteRow:7, AtlasTable:13, AtlasIndexSequence:19, AtlasMakeIndexSequence:21, atlasGrassGreen:25 (T1192), atlasDirtBase:28 (T1193), atlasIntegerSqrt:31 (T1194), atlasWoodRing:35 (T1196), atlasWoodTopPixel:39 (T1197), atlasGlassPixel:47 (T1199), atlasCactusSidePixel:53 (T1200), atlasCactusTopPixel:56 (T1201), atlasLavaPixel:61 (T1202), atlasSidePixel:64 (T1203), atlasTopPixel:82 (T1204), texelCacheReset:145 (T1215), texelCacheApply:150 (T1216), __attribute__:171

### `firmware/minespclone/src/render/sky.h` (197 lines)

nightSkyColor:6 (T1371), skyColor:9 (T1372), renderSky:13 (T1373), cloudCoarse:39 (T1377), cloudFine:44 (T1378), cloudMapRow:50 (T1379), CloudMap:54, cloudRgb565:64 (T1384), cloudChannel:67 (T1385), cloudFadeEntry:70 (T1386), CloudFade:74, cloudDriftStep:87 (T1393), cloudFrameSetup:94 (T1395), __attribute__:104

### `firmware/minespclone/src/render/hdda.h` (531 lines)

hddaEmptySize:31 (T1233), hddaChunkEmptySize:42 (T1234), CubeExit:67, cubeCount8:68 (T1235), __attribute__:76, cubeAdvance:94 (T1237), hddaSkipCube:101 (T1238), blendSkyFog:163 (T1239), traceRaySpecialized:220 (T1245), traceCrosshairRay:417 (T1246), renderRowStart:443 (T1249)

### `firmware/minespclone/src/render/vertical_sweep.h` (510 lines)

__attribute__:15, SweepRows:24, sweepBankRange:40 (T1417), sweepOccupancy:43 (T1418), sweepUnknown:47 (T1419), reciprocalRefine:73 (T1420), reciprocalNoDiv:80 (T1421), sweepDelta:97 (T1422), sweepShadePal:116 (T1423), sweepShade:126 (T1424), sweepAdvance:136 (T1425), sweepChunkY:145 (T1426), renderVerticalSweep:459 (T1428)

### `firmware/minespclone/src/render/plane_sweep.h` (1019 lines)

__attribute__:24, PlaneScopedCarry:38, PlaneEdgeHistory:123, planeEdgeRevision:157 (T1287), PlaneLaneStorage:174, PlaneLaneView:186, planeLaneView:196 (T1290), releasePlaneLanesSoA:211 (T1292), preparePlaneLanesSoA:224 (T1293), PlaneLane:240, releasePlaneLanesAoS:253 (T1296), preparePlaneLanesAoS:260 (T1297), PlaneMask:274, planeSelectAxis:287 (T1305), renderPlaneSweepSoA:302 (T1306), renderPlaneSweepAoS:660 (T1307)

### `firmware/minespclone/src/app/device_platform.h` (751 lines)

platformHeapTraceP:31 (T326), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T329), displayI2cProbe:195 (T335), displayI2cRecover:220 (T336), displayFindOled:236 (T337), displayUsePins:243 (T338), displayReclaimOledPins:251 (T339), displayRestoreSerialRx:263 (T340), displayDetect:271 (T341), platformOledMenuDrawPixel:310 (T342), platformOledMenuClear:319 (T343), platformOledDirectProbe:325 (T344), platformSsd1306Clean:343 (T345), platformBeginSsd1306Menu:352 (T346), platformPresentOledMenu:369 (T347), LGFX_ESP8266_ST7735:379 (T348), platformSaveUiBegin:427, platformSaveUiProgress:429, platformIoProbe:447, platformOpen:455 (T350), platformFileWrite:467 (T351), platformFileRead:473 (T352), platformFileSize:485 (T353), platformFileTruncate:491 (T354), platformFileSeek:504 (T355), platformFileFlush:510 (T356), platformFileClose:515 (T357), platformFinishWrite:520 (T358), platformExists:525 (T359), platformMkdir:531 (T360), platformRemoveDirectory:536 (T361), platformRemove:568 (T362), platformRename:574 (T363), platformNextDirty:580 (T364), platformVisitRegionFiles:603 (T365), platformMaxFreeBlock:627 (T367), platformHeapFragPct:634 (T368), platformIramUsed:647 (T373), platformIramTotal:656 (T374), platformDramStatic:663 (T375), platformHeapTotal:673 (T377), platformFlashChipSize:682 (T378), platformFreeStack:689 (T379), platformYield:700 (T381), platformSavePollCancel:709 (T382), platformLcdPixels:733 (T385), platformPixels:743 (T388)

### `firmware/minespclone/src/app/device_session.h` (412 lines)

AppState:4, BenchCamera:37, WifiSession:47, deviceSelectRenderer:69 (T409), deviceSetSweepWidth:74 (T410), deviceBenchWidthAllowed:79 (T411), deviceRenderViewport:83 (T412), viewDeviceResolution:104 (T414), viewApplyConfig:122 (T415), viewRequestedPool:131 (T416), viewRemotePoolAllowed:134 (T417), viewSetRemotePool:137 (T418), viewPrepareWorld:144 (T419), viewLogWorldAllocation:154 (T420), viewReadConfig:161 (T421), viewWriteConfig:182 (T422), loadConfig:195 (T423), saveConfig:316 (T424), startWorldFromMenu:352 (T425), stopWorldFromMenu:386 (T426)

### `firmware/minespclone/src/app/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T268), clearCameraInput:116 (T271), handleCameraCommand:121 (T272), appLoop:173 (T273)

### `firmware/minespclone/src/ui/device_ui.h` (261 lines)

menuLogSelectionHint:40 (T1499), menuTitleForState:88 (T1500), menuRenderDiagFinish:119 (T1501), drawSplashScreen:142 (T1502), wifiCaretBlinkTick:195 (T1503), renderMenuScreen:213 (T1504), renderFrame:251 (T1505)

### `firmware/minespclone/src/ui/menu_model.h` (405 lines)

DeviceMenuItem:8, MenuState:15, tftNameLinkOk:59 (T1713), tftStatusPageTick:63 (T1714), menuStatusSync:74 (T1715), menuContainsIgnoreCase:104 (T1716), menuSetItem:130 (T1718), menuPageForState:140 (T1719), menuStateForPage:166 (T1720), menuTftItemIdForIndex:192 (T1721), menuSetTftDescription:210 (T1722), menuPx1Hint:219 (T1724), menuPx1BenchHint:257 (T1725), menuPoolCapacity:282 (T1726), menuPoolHint:297 (T1727), menuViewHint:318 (T1728), menuViewLocked:332 (T1729), menuViewSave:339 (T1730), menuWindowBaseFor:349 (T1732), menuAssignTftDescriptions:355 (T1733), menuItemCountForState:386 (T1734), menuRowOfItem:393 (T1735), menuLabelForRow:401 (T1737)

### `firmware/minespclone/src/ui/log_viewer.h` (260 lines)

menuLogReadVisualRow:8 (T1643), menuLogCountVisualRows:29 (T1644), menuLogViewRows:55 (T1645), menuLogScrollClamp:61 (T1646), menuLogOpenSaved:69 (T1647), menuLogFetchSavedWindow:81 (T1648), menuAboutLogoSlice:241 (T1651), menuAboutTitle:246 (T1652), menuOpenAbout:249 (T1653)

### `firmware/minespclone/src/ui/menu_settings.h` (759 lines)

MenuInput:20, MenuSetting:21, menuResFeatureFlip:196 (T1795), menuWifiModePick:266 (T1829), menuLogToggleCategory:339 (T1845), menuLogConvert:365 (T1863), menuLogPickStart:370 (T1864), menuLogApplyLimit:388 (T1871), menuEraseAndRestart:474 (T1885), menuSettingFor:699 (T1910), menuBuildItems:711 (T1911)

### `firmware/minespclone/src/ui/wifi_manager.h` (250 lines)

WifiUiState:8, wifiManagerStartScan:37 (T1925), wifiManagerPollScan:57 (T1926), wifiManagerBeginPassword:90 (T1927), wifiManagerConnectCandidate:109 (T1928), wifiKeyboardNavigate:143 (T1930), wifiKeyboardType:149 (T1932), wifiManagerKeyboardAction:153 (T1933), wifiManagerHandleInput:210 (T1934)

### `firmware/minespclone/src/ui/menu_input.h` (458 lines)

menuEnterPage:7 (T1694), menuLeavePage:26 (T1695), menuRunDescriptorAction:44 (T1696), uiTrace:55 (T1697), menuRowRepeats:90 (T1699), menuCursorRepeats:101 (T1700), menuO2SettingRow:109 (T1701), handleMenuAction:136 (T1702), activeSerialKeyMask:251 (T1705), dispatchSerialRemotePacket:255 (T1706), updateMenuInput:318 (T1707)

### `firmware/minespclone/src/ui/device_ui_tft.h` (742 lines)

deviceUiDrawText:8 (T1550), deviceUiDrawTextfP:16 (T1551), saveUiColor:31 (T1552), saveUiGeometry:38 (T1553), saveUiDrawTextAndBar:50 (T1554), platformSaveUiBegin:63 (T1556), platformSaveUiProgress:76 (T1557), platformSaveUiClearMap:83 (T1558), platformSaveUiPaintRect:91 (T1559), tftGrassBlock:108 (T1560), menuAboutTitleTft:137 (T1562), menuAboutSpriteTft:144 (T1563), menuLogRenderSavedFile:152 (T1564), menuDescriptionBasicColor:189 (T1565), menuDescriptionIndexedColor:200 (T1566), menuDescriptionApplySgr:212 (T1567), menuTftDescriptionChar:234 (T1568), menuTftNextWordWidth:241 (T1569), menuRenderDescription:265 (T1570), menuRenderConsole:347 (T1571), wifiKeyboardTftText:406 (T1576), wifiKeyboardTftTextWidth:409 (T1577), renderWifiManagerTft:418 (T1579), __attribute__:490, renderMenuScreenTft:615 (T1582), renderServerStatsDisplay:700 (T1583), renderLcdWorld:724 (T1584)

### `firmware/minespclone/src/ui/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1518), oledMenuAnimationTick:50 (T1526), ensureOledMenuCanvas:67 (T1528), oledMenuAttachPanel:80 (T1530), oledMenuReattach:95 (T1531), oledMenuPresent:106 (T1532), __attribute__:133, renderOledSpecialScreen:225 (T1537), renderOledMenuScreen:316 (T1539), greyDiffuseRow:332 (T1540), oledGameplayPixelsImpl:349 (T1541), oledGameplayPixels:391 (T1542), OledGameTiming:399, oledGameTimingReport:401 (T1544), renderOledWorld:428 (T1545)

### `firmware/minespclone/src/log/device_log.h` (724 lines)

LogState:7, LogPx1Table:42, logPx1TableName:46 (T548), LogPx1Writer:64, logPx1WriterBytesFor:72 (T552), logPx1WriterBytesOf:77 (T553), logPx1Choose:84 (T555), logPx1FormatBytes:104 (T556), logLimitMaxIndex:124 (T558), logLimitEffective:133 (T559), logLimitBytes:138 (T560), menuLogEnsureDirectory:148 (T565), menuLogWriteFile:155 (T566), menuLogPx1Drain:162 (T567), menuLogRecordWrite:173 (T568), menuLogRecordFlush:181 (T569), menuLogCloseRecorder:189 (T570), menuLogSessionId:209 (T571), menuLogStartSession:218 (T572), menuLogReleasePx1ForWorld:290 (T573), LogUsage:305, menuLogScanUsage:306 (T574), menuLogTrimTo:335 (T575), menuLogRefreshUsage:352 (T576), menuLogPersistRecordSetting:358 (T577), menuLogSetWs:369 (T578), menuLogSaveOptions:381 (T579), menuLogLoadOptions:393 (T580), menuLogLoadRecordSetting:422 (T581), menuLogSetRecording:447 (T582), LogTiming:469, menuLogAppend:471 (T584), menuLogRefreshFiles:511 (T585), menuLogRemoveSessions:564 (T586), LogReader:615, platformLogImpl_P:669 (T599), platformLogImpl:671

### `firmware/minespclone/src/ui/device_player.h` (233 lines)

updatePlayer:7 (T1495)

### `firmware/minespclone/src/log/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20 (T631), Why:31, whyText:32 (T632), Phase:49, Result:51, State:58, Work:73, runConfig:78 (T636), runTableName:84 (T637), resultLine:90 (T638), syntheticLine:96 (T639), cleanup:112 (T641), finish:125 (T642), start:149 (T643), stepSource:173 (T645), openRun:208 (T646), timedWrite:237 (T647), encodeAndWrite:243 (T648), endRun:252 (T649), reportRun:265 (T650), stepRun:297 (T651), stepVerify:316 (T652), service:339 (T653)

### `firmware/minespclone/src/oled/grey_spi.h` (306 lines)

oled2:3, spiWiring:20 (T1074), spiAvailable:28 (T1076), transportForBoard:34 (T1077), transportName:41 (T1080), transportTag:45 (T1081), planesOf:49 (T1082), drawPlanes:57 (T1084), cyclesPerUs:64 (T1088), nowCycles:71 (T1089), spiLoad:82 (T1090), spiPump:95 (T1093), spiTimerIsr:105 (T1094), spiWaitIdle:112 (T1095), spiSendRaw:113 (T1104), spiOpen:117 (T1099), spiAsyncStop:132 (T1101), spiClose:141 (T1100), spiPrepare:152 (T1097), spiAsyncStart:156 (T1102), spiSendAll:165 (T1103), spiWaitOne:189, spiQueue:194, spiRun:238, spiTask:258

### `firmware/minespclone/src/oled/grey_i2s.h` (235 lines)

oled2:3, SlcItem:17, i2sFill:32 (T917), i2sIsr:48 (T918), i2sSetDividers:61 (T919), i2sDmaStart:69 (T920), i2sDmaStop:85 (T921), i2sProbeBit:92 (T923), i2sOpen:117 (T927), i2sWaitSent:170 (T924), i2sSendRaw:174 (T932), i2sAsyncStop:184 (T929), i2sClose:192 (T928), i2sPrepareStream:205 (T925), i2sAsyncStart:208 (T930), i2sSendAll:215 (T931)

### `firmware/minespclone/src/oled/grey_session.h` (499 lines)

oled2:3, i2cCommands:14 (T961), hudPages:24 (T962), buildStreams:34 (T965), sendSetup:94 (T966), hudChanged:122 (T971), heapPlaneBytes:132 (T972), heapDmaBytes:139 (T974), freeBuffers:149 (T978), panelAcks:162 (T979), sessionStart:176 (T980), sessionStop:281 (T982), sessionBegin:299 (T983), sessionEnd:305 (T984), holdUntil:314 (T985), present:323 (T986), updateRate:407 (T987), gameplayHeapReserve:423 (T988), settingsLoad:452 (T989), settingsSave:486 (T990)

### `firmware/minespclone/src/oled/grey_demo.h` (362 lines)

oled2:3, DemoState:8, probeStop:27 (T881), probeStart:41 (T882), probeService:68 (T883), gameWorldEnd:89 (T885), gameWorldBegin:94 (T886), drawBodyText:138 (T887), gameBody:145 (T888), demoDrawInto:170 (T889), drawPrompt:194 (T891), demoStart:221 (T893), demoExit:235 (T894), demoApply:245 (T895), labLogRow:283 (T896), demoInput:288 (T897), service:337 (T898)

### `firmware/minespclone/src/oled/phase_encoder.h` (211 lines)

oled2:4, copyP:7 (T1128), appendP:14 (T1129), FlashText:20 (T1130), pairOf:30 (T1133), phasesFor:38 (T1137), phaseTiming:42 (T1138), PhaseWriter:66, phaseHold:95 (T1146), tablesInit:100 (T1154), expandByte:112 (T1155), buildCommands:117 (T1156), buildHead:130 (T1157), buildDataHead:142 (T1158), buildPageHeader:164 (T1159), buildHeadCommands:174 (T1160), buildTail:183 (T1161), mirrorByteAt:192 (T1163), planeByte:196 (T1164), mirrorPlane:202 (T1165)

### `firmware/minespclone/src/oled/plane_stream.h` (273 lines)

oled2:4, PlaneStream:25, ChunkPrefetch:146, levelOf:155 (T1176), Planes:163, Demo:175, drawDemoBody:182 (T1184), drawHud:239 (T1185)

### `firmware/minespclone/src/oled/grey_settings.h` (472 lines)

oled2:4, Transport:10, FastFamily:11, transportForFamily:17 (T998), transportFromBits:27 (T1000), WriteMode:54, Settings:55, i2cClockHz:105 (T1004), spiClockIndexFor:110 (T1005), i2sSclHzFor:120 (T1006), i2cClockTop:132 (T1007), transportSclHz:137 (T1008), MuxMode:153, muxHoldStep:161 (T1009), settingsDefault:175 (T1010), planeTimeStep:198 (T1013), planeT10Of:215 (T1014), planeTimeOwn:220 (T1016), planeTimeStepOf:225 (T1017), muxHighOf:232 (T1018), muxHighCut:236 (T1019), muxHighMixed:240 (T1020), muxHighMax:244 (T1021), muxHighMin:249 (T1022), offsetAdjUsed:259 (T1024), startAdjUsed:263 (T1025), planeMapPerPlane:269 (T1028), lowMuxCommands:290 (T1033), lowStartLine:298 (T1034), planeOffset:311 (T1036), planeStartLine:315 (T1037), lowRestoreCommands:324 (T1038), planeMuxCommands:334 (T1039), startLineDelayUs:351 (T1040), releasePage:360 (T1041), parkwGapUs:366 (T1042), parkwShowUs:373 (T1043), startLineWaitUs:382 (T1045), settingsClamp:388 (T1046), setupCommands:413 (T1047), ssd1306CommandLen:430 (T1048), setupChunkLen:439 (T1049), sessionCommands:448 (T1050), refreshEstimateHz:456 (T1051), showMaskFor:465 (T1053)

### `firmware/minespclone/src/oled/grey_rows.h` (258 lines)

oled2:4, Row:6, PageItem:17, rowOpenTarget:26 (T942), rowVisible:33 (T943), rowStep:44 (T944), planeTimeText:50 (T945), hzShort:56 (T946), rowText:63 (T947), Change:180, rowRepeats:182 (T948), rowAdjust:188 (T950)

### `firmware/minespclone/src/oled/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121 (T1120), slotOfPulse:134 (T1121), probeLag:155 (T1122), Dividers:164, dividersFor:166 (T1123), idleFramesFor:179 (T1124)

### `firmware/minespclone/src/app/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269 (T280), checksumWords:304 (T290), stageNameP:317 (T291), stageName:429 (T292), storageOperationNameP:435 (T293), storageOperationName:456 (T294), storageContextNameP:462 (T295), storageContextName:487 (T296), storagePathHash:493 (T297), writeStorageOperationRecord:503 (T300), beginStorageOperation:512 (T301), endStorageOperation:537 (T302), readStorageOperationRecord:545 (T303), readBreadcrumb:554 (T304), readCrashRecord:562 (T305), readHeapSnapshotAt:573 (T306), readHeapSnapshot:581 (T307), readAdminPreHeapSnapshot:585 (T308), readAdminPostHeapSnapshot:589 (T309), readContStackSnapshot:593 (T310), contStackProbeIndex:600 (T311), recordContStackProbe:611 (T312), recordSplashHeapSnapshot:659 (T313), recordAdminHeapSnapshot:693 (T314), storeStage:721 (T315), stageForAppState:745 (T319), trackAppState:768 (T320), beginBoot:775 (T321), custom_crash_callback:892 (T322), setStorageContext:1021 (T298), setStage:1025 (T316), setStageQuiet:1026 (T317)

### `firmware/minespclone/src/oled/device_oled_menu.h` (465 lines)

pixel:41 (T807), OledMenuCanvas:42 (T810), OledMenuItem:51, oledMenuFontPixel:317 (T838), renderOledMenu:325 (T839), oledMarqueeOverflowPx:402 (T840), oledMarqueeScrollPx:406 (T841), OledMarqueeState:411, oledMarqueeReset:417 (T842), oledMarqueeTick:421 (T843), oledMenuSplitDescription:443 (T844)

### `firmware/minespclone/src/ui/menu_console.h` (269 lines)

MenuConsole:10 (T1657)

### `firmware/minespclone/src/ui/menu_database.h` (269 lines)

MenuPageId:21, MenuItemId:47, MenuAction:193, MenuParamType:201, MenuActionParam:214, MenuDescriptor:221, menuDatabaseRead:232 (T1686), menuDatabaseReadChar:243 (T1687), menuDatabaseReadU16:251 (T1688), menuDatabaseIdValid:266 (T1690)

### `firmware/minespclone/src/ui/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1596), font_resetClip:55 (T1597), font_load:61 (T1598), isPointerInFlash:86 (T1601), __attribute__:93, font_drawfunc:103 (T1604), font_draw:110 (T1605), font_text:221 (T1606), font_drawargs:231, font_string:252 (T1608), font_motionargs:258, font_string_motion:281 (T1611), font_width:295 (T1612)

### `firmware/minespclone/src/net/device_files.h` (988 lines)

filesPathOk:34 (T710), filesParam:49 (T711), filesNumParam:54 (T712), filesGate:67 (T713), filesJsonName:82 (T714), filesApiList:96 (T715), filesApiStat:156 (T716), filesApiRead:171 (T717), filesIsActiveLogUnder:211 (T720), filesIsDir:218 (T721), FilesOp:230, filesTreeSize:234 (T724), filesFirstChild:253 (T725), filesRemoveTree:269 (T726), filesCopyFile:279 (T727), filesCopyTree:298 (T728), filesServiceOps:323 (T729), filesReplyJson:351 (T730), filesApiOp:356 (T731), filesApiOpStatus:392 (T732), filesApiLogFlush:401 (T733), FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535 (T741), FilesUpload:558, filesUploadDrop:577 (T746), filesUploadBlock:583 (T747), filesUploadBody:601 (T748), filesApiUpload:651 (T749), filesApiDownload:676 (T750), px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974 (T751)

### `firmware/minespclone/src/net/server.h` (936 lines)

NetState:38, netPortalApply:45 (T769), netPortalService:65 (T770), WsControlState:73, netPortalForeignHost:97 (T773), netPortalLanding:108 (T774), sendSerialRaw:249, sendCmd:250, updateConsoleStatus:251, disconnectSerial:257, connectSerial:265, remoteLog:291, remoteRenderLog:292, remoteConsoleMaxWidth:298, setRemoteConsoleWidth:299, setRemoteConsoleOpen:300, endRemoteConsoleResize:304, pushKeys:315, sendRemoteKeyMask:316, selBlk:318, connectWS:323, resetJoy:409, joystickMove:410, bindHold:414, bindTap:417, addPreset:463, cameraCmd:478, restoreCamera:483, cameraResult:488, benchSelect:496, nextBench:497, runBench:506, stopBench:515, copyBench:516, benchResult:517, applyWifiConfig:523 (T775), pollWifiStatusAsync:585 (T776), AdminCommand:657, AdminState:659, serviceAdmin:667 (T779), adminSeed:716 (T782), adminRoutes:720 (T783), MscRouter:736, onAsyncWsEvent:754 (T789), initWifiAndWebSocket:867 (T790), broadcastTelemetry:898 (T791)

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

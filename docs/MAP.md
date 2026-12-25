# Code map

Generated 2026-12-25 13:49:32 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `beaf8517b0d7` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/src/world/pool.h` | 40054 | 865 | World part: subchunk pool, eviction diagnostics, chunk/voxel record access. |
| `firmware/minespclone/src/world/world_console.h` | 17644 | 315 | World part: chunk-fail state, stream stats, console commands. |
| `firmware/minespclone/src/world/voxels.h` | 9989 | 216 | World part: worldGetVoxel/worldSetVoxel, residency queries, region log, unloadSubChunk. |
| `firmware/minespclone/src/world/gen_jobs.h` | 9990 | 180 | World part: LoadResult, worldCommitGenerated, terrain generation jobs. |
| `firmware/minespclone/src/world/streaming.h` | 41542 | 749 | World part: loadSingleSubChunk, evictFarthestSubChunk, stream order, update3DChunkStreaming. |
| `firmware/minespclone/src/world/pool_lifecycle.h` | 22411 | 488 | World part: pool window allocation, view distance, resetPoolAndGrid, initNewWorld, shiftWorldRing. |
| `firmware/minespclone/src/world/region.h` | 29696 | 516 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/src/world/storage.h` | 44672 | 853 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/src/world/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/src/world/physics.h` | 7241 | 155 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/src/render/renderer.h` | 4494 | 98 | Rendering entry: includes the render pieces below in order, then engineRenderViewport. |
| `firmware/minespclone/src/render/atlas.h` | 11682 | 208 | Texture atlas tables, palette LUT, texel cache (split from renderer.h). |
| `firmware/minespclone/src/render/sky.h` | 14237 | 197 | Sky colour and clouds (split from renderer.h). |
| `firmware/minespclone/src/render/palette.h` | 3774 | 68 | Strip buffer, RGB565 palette, initTexturesAndPalette (split from renderer.h). |
| `firmware/minespclone/src/render/hdda.h` | 23362 | 531 | HDDA tracer (traceRaySpecialized) and strip renderer (split from renderer.h). |
| `firmware/minespclone/src/render/vertical_sweep.h` | 27072 | 510 | Vertical sweep renderer (split from renderer.h). |
| `firmware/minespclone/src/render/plane_sweep.h` | 50893 | 1019 | Plane sweep renderer, SoA and AoS (split from renderer.h). |
| `firmware/minespclone/src/app/device_platform.h` | 34033 | 751 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/src/app/device_session.h` | 22745 | 408 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/src/app/device_app.h` | 23224 | 491 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/src/ui/device_ui.h` | 13520 | 261 | UI entry (Refactor v2 Phase 4): includes the menu parts in order and keeps the pinned-status helpers, splash, caret blink, renderMenuScreen and renderFrame. |
| `firmware/minespclone/src/ui/menu_model.h` | 21784 | 405 | UI part: menu item record, menu/status state, TFT status footer, page/state maps, descriptions, pool/view hints. |
| `firmware/minespclone/src/ui/log_viewer.h` | 8803 | 260 | UI part: saved-log viewer (visual rows, scroll, file window) and the About screen. |
| `firmware/minespclone/src/ui/menu_settings.h` | 39479 | 759 | UI part: MenuInput/MenuSetting, per-row value and action functions, menu_settings[] table, menuBuildItems. |
| `firmware/minespclone/src/ui/wifi_manager.h` | 11690 | 250 | UI part: Wi-Fi manager state, scan polling, connect, password keyboard actions, page input. |
| `firmware/minespclone/src/ui/menu_input.h` | 21796 | 458 | UI part: page enter/leave, descriptor actions, handleMenuAction, serial remote, updateMenuInput. |
| `firmware/minespclone/src/ui/device_ui_tft.h` | 36911 | 742 | ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD. |
| `firmware/minespclone/src/ui/device_ui_oled.h` | 26891 | 512 | SSD1306 drawing (V63cs): menu canvas/panel/preview, special screens, menu screen, OLED-only gameplay. |
| `firmware/minespclone/src/log/device_log.h` | 35558 | 724 | Session-log recorder (V63cs): Log to Flash state, PX1 writer, sessions, trimming, options, LogReader, platformLogImpl. |
| `firmware/minespclone/src/ui/device_player.h` | 9524 | 233 | Gameplay input to engineStepPhysics (V63cs). |
| `firmware/minespclone/src/log/device_px1_bench.h` | 17254 | 350 | Experimental > Benchmark PX1-K: every log option timed on the device, results in /logs/px1bench.txt (V63dk). |
| `firmware/minespclone/src/oled/device_oled_2bit.h` | 3649 | 68 | Experimental > OLED Special Mode: grey-mode settings (saved/live) and declarations used by the menu (V63dz/V63ea). |
| `firmware/minespclone/src/oled/device_oled_2bit_impl.h` | 2890 | 53 | Includes grey_spi.h, grey_i2s.h, grey_session.h, grey_demo.h. OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) / I2S / I2S Async (SLC DMA) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea). |
| `firmware/minespclone/src/oled/grey_spi.h` | 15327 | 306 | OLED grey piece of device_oled_2bit_impl.h (Refactor v2 Phase 4): wiring, session globals, SPI FIFO + Timer1 and ESP32 DMA transports. |
| `firmware/minespclone/src/oled/grey_i2s.h` | 12099 | 235 | OLED grey piece of device_oled_2bit_impl.h: I2S + SLC DMA transport (ESP8266). |
| `firmware/minespclone/src/oled/grey_session.h` | 30752 | 499 | OLED grey piece of device_oled_2bit_impl.h: transport dispatch, panel commands, streams, session start/stop, present, /oled2.cfg. |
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
| `firmware/minespclone/src/net/server.h` | 65235 | 936 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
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
| `tests/ui/ui_harness.cpp` | 22310 | 326 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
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

Other files present (not described above): `firmware/minespclone/iram_tier2.ld`, `firmware/minespclone/iram_tier3.ld`, `firmware/minespclone/platformio.ini`, `firmware/minespclone/src/core/firmware_version.h`, `firmware/minespclone/src/core/flash_guard.h`, `firmware/minespclone/src/core/iram_tiers.h`, `firmware/minespclone/src/core/log_filter.h`, `firmware/minespclone/src/core/platform_flash.h`, `firmware/minespclone/src/core/text_copy.h`, `firmware/minespclone/src/core/view_distance.h`, `firmware/minespclone/src/log/device_log_convert.h`, `firmware/minespclone/src/log/px1.h`, `firmware/minespclone/src/net/net_names.h`, `firmware/minespclone/src/net/route_table.h`, `firmware/minespclone/src/oled/device_oled_screens.h`, `firmware/minespclone/src/oled/ssd1306_clean.h`, `firmware/minespclone/src/render/display_mode.h`, `firmware/minespclone/src/render/render_output.h`, `firmware/minespclone/src/render/renderer_hsweep.h`, `firmware/minespclone/src/render/renderer_ysweep_region.h`, `firmware/minespclone/src/ui/about_sprites.h`, `firmware/minespclone/src/ui/device_mem_view.h`, `firmware/minespclone/src/ui/keyboard_layout.h`, `firmware/minespclone/src/ui/menu_pages.h`, `firmware/minespclone/src/usb/usb_host.h`, `firmware/minespclone/src/usb/usb_ls.h`, `firmware/minespclone/src/world/flash_cache.h`, `firmware/minespclone/src/world/flash_mirror.h`, `firmware/minespclone/src/world/flash_tier.h`, `firmware/minespclone/src/world/r55_live_batch.h`, `firmware/minespclone/src/world/region_batch.h`, `firmware/minespclone/src/world/region_segment.h`, `firmware/minespclone/src/world/residency.h`, `firmware/minespclone/src/world/surface_pool.h`, `desktop/README.md`, `desktop/build-device-sdl.bat`, `desktop/build-device-sdl.sh`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/device_host.h`, `desktop/device_sdl.cpp`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/STUB_LICENSE.md`, `web/chunk_inspector.js`, `web/doc.css`, `web/docs_index.json`, `web/emulator.css`, `web/emulator.html`, `web/flasher.html`, `web/home.html`, `web/map.css`, `web/remote.html`, `web/renderlab.css`, `web/renderlab.html`, `web/sim-nosdk.js`, `web/sim_main.cpp`, `web/simulator.css` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces. `(T812)` after a name means line 812 of [MAP-TREE.md](MAP-TREE.md), which lists what that function calls, which globals it reads and writes, and what calls it.

### `firmware/minespclone/src/core/types.h` (305 lines)

EngineConfig:17, DeviceConfigV1:38, decodeDeviceConfig:47 (T532), encodeDeviceConfig:56 (T533), BenchRequest:71, SweepStats:73, BlockID:153, __attribute__:179, SubChunkResidency:201, ChunkColumn:212, chunkSetNonempty:227 (T542), chunkSetDirty:235 (T544), chunkBinaryTag:239 (T545), chunkSetBinaryTag:243 (T547), chunkSubChunkResidency:247 (T548), chunkSetSubChunkResidency:251 (T549), chunkSubChunkIsResident:259 (T550), RayHit:266, PlayerState:273, SavedWorldMeta:289

### `firmware/minespclone/src/world/generator.h` (327 lines)

fieldSeed:17 (T2096), riverDistance:25 (T2097), coastInfluence:35 (T2102), desertSuitability:40 (T2103), climateAt:48 (T2104), riverAvailability:59 (T2105), carveRegionalRiver:68 (T2106), terrainHeight:80 (T2108), shoreType:131 (T2109), terrainCave:153 (T2110), generateTrees:164 (T2114), cactusAllowed:202 (T2115), cactusHeightAt:208 (T2116), generateCacti:216 (T2117), LavaChamber:244, terrainLavaChamber:245 (T2118), terrainLavaMaterial:268 (T2119), generateSubchunk:277 (T2120), applyWorldPreset:320 (T2121)

### `firmware/minespclone/src/world/pool.h` (865 lines)

WorldPoolPlacement:57, worldPsramFreeBytes:61 (T2145), worldPsramLargestBlock:68 (T2146), worldNowMs:87 (T2149), DirtySaveBatch:104, dirtyBatchEdited:110 (T2152), worldFreeHeap:120 (T2153), StreamStats:132, PoolRecentEviction:167, worldPoolRecordPhysicsRequest:188 (T2169), worldPoolSlotRecentlyRequestedByPhysics:196 (T2171), worldPlayerProtectionBounds:208 (T2173), worldSubChunkProtectsPlayer:227 (T2174), worldPoolDiagResetWindow:242 (T2175), worldPoolDiagReset:246 (T2176), worldPoolDiagRecordLoad:253 (T2177), worldPoolDiagRecordEviction:270 (T2178), WorldStallKind:280, worldStallNote:285 (T2182), worldStallReport:293 (T2183), worldPoolDiagReport:304 (T2184), poolTake:328 (T2187), poolRelease:343 (T2188), poolSplitSlots:349 (T2190), poolHalfFree:356 (T2192), poolHalfTake:362 (T2193), poolHalfRelease:381 (T2194), poolResetFree:393 (T2195), poolHalfBytes:427 (T2207), __attribute__:430, subchunkGetVoxel:443 (T2209), subchunkSetVoxelRaw:448 (T2211), subchunkRebuildPyramid:454 (T2212), rawVoxelAt:458 (T2213), subchunkRebuildPyramidRaw:464 (T2214), subchunkUnpack:481 (T2215), subchunkMatchesRaw:489 (T2216), rawKinds:494 (T2217), subchunkStore:508 (T2218), poolReleaseSub:541 (T2219), poolTakeFor:548 (T2221), worldHalfCodecEnabled:566 (T2225), inlineSlabEncode:570 (T2226), inlineSlabVoxel:573 (T2227), inlineSlabMask:576 (T2228), inlineSlabFind:579 (T2229), chunkWriteInline:593 (T2230), alignas:596, binaryStoreFrom:605 (T2231), binaryStore:614 (T2232), binaryVoxel:618 (T2233), binaryVertical:623 (T2234), chunkHalf:629 (T2235), binaryHalf:632 (T2236), chunkBinary:635 (T2237), chunkFull:638 (T2238), chunkVoxel:641 (T2239), chunkYMask:654 (T2240), chunkVertical:666 (T2241), chunkCoarse:678 (T2242), chunkExtended:695 (T2243), chunkUnpack:698 (T2244), chunkMatchesRaw:719 (T2245), chunkBumpRevision:735 (T2246), chunkWriteBinary:744 (T2248), chunkChooseHalf:752 (T2249), chunkTakeRecord:757 (T2250), chunkReleaseRecord:773 (T2251), chunkReplaceRecordImpl:784, chunkReplaceRecord:832 (T2252), chunkColumnDirty:858 (T2255), chunkColumnNonempty:861 (T2256)

### `firmware/minespclone/src/world/world_console.h` (315 lines)

chunkFailByte:25 (T2550), chunkFailSet:33 (T2552), chunkFailClear:43 (T2553), chunkFailDropColumn:50 (T2554), chunkVictimBlock:54 (T2556), chunkVictimExpire:59 (T2557), chunkFailResetAll:64 (T2558), worldLoadProbe:71, worldStreamStatsReport:81 (T2559), worldPrintChunksStatus:109 (T2560), worldCommandTokenEq:150 (T2561), worldPrintCommandHelp:165 (T2562), worldHandleConsoleCommand:188 (T2563)

### `firmware/minespclone/src/world/voxels.h` (216 lines)

rebuildRenderYBounds:6 (T2525), worldGetVoxel:30 (T2526), worldSubChunkResidency:51 (T2527), worldSubChunkIsKnown:58 (T2528), worldSetVoxel:65 (T2529), worldShiftLineLo:125 (T2530), worldShiftLineHi:129 (T2531), WorldRegionLogEntry:137, worldRegionFileBytes:140 (T2534), worldLogRegionAccess:145 (T2535), worldLogSlotEvent:165 (T2536), releaseWorldMemoryAfterSave:175 (T2538), subchunkDistSq3D:192 (T2539), unloadSubChunk:200 (T2540)

### `firmware/minespclone/src/world/gen_jobs.h` (180 lines)

LoadResult:7, worldCommitGenerated:24 (T2085), GenJobState:65, GenJob:66, GenStats:76, genJobFind:79, genQueueFull:86, genJobSubmit:92, genJobRunOne:108, worldGenJobsReset:128, worldGenStatsReport:140, worldGenCommit:147

### `firmware/minespclone/src/world/streaming.h` (749 lines)

loadSubChunkResult:15 (T2494), loadSubChunkResultImpl:25 (T2495), loadSingleSubChunk:146 (T2496), worldPreloadSpawnArea:165 (T2501), evictFarthestSubChunk:286 (T2502), worldHeapLowWarn:347 (T2503), streamRetryOneFailed:363 (T2504), StreamOrder:405, resNearRadius:413 (T2505), streamOrderPrepare:419 (T2506), streamOrderClass:462 (T2507), evictForLoad:502 (T2508), update3DChunkStreamingImpl:568 (T2509), update3DChunkStreaming:730 (T2510), update3DChunkStreamingTick:738 (T2511)

### `firmware/minespclone/src/world/pool_lifecycle.h` (488 lines)

worldPoolWindowLimit:7 (T2260), worldInternalAllocate:12 (T2261), tryAllocatePoolBuffer:19 (T2262), worldWindowBytes:42 (T2263), worldAllocateWindow:53 (T2264), worldFreeWindow:60 (T2265), worldInstallWindow:67 (T2266), worldReleaseWindow:80 (T2267), WorldViewDistance:93, worldApplyViewDistance:100 (T2268), WorldViewPlan:125, worldPlanViewDistance:131 (T2269), worldAllocationFailed:156 (T2270), resetPoolAndGrid:164 (T2271), worldRegrowPoolForSpawn:303 (T2272), worldPreloadSpawnWithRetry:315 (T2273), initNewWorld:325 (T2274), continueSavedWorld:379 (T2275), shiftWorldRingImpl:437 (T2276), shiftWorldRing:481 (T2277)

### `firmware/minespclone/src/world/region.h` (516 lines)

regionstore:7, path:13 (T2284), parseRegionPath:18 (T2286), CacheEntry:44, CacheStats:47, resizeCache:59 (T2295), RegionReadScratch:83, RegionScratchLock:87 (T2306), CompactWorkspace:100, CompactWorkspaceLease:111 (T2309), indexDirty:126 (T2312), dirtyLookup:166 (T2313), ScanSource:176, ScanStatus:179, ScanInfo:180, scanDetailedImpl:181 (T2317), scanDetailed:204 (T2319), snapshotMapStatuses:211 (T2321), mapFileStatuses:227 (T2322), mapRecordStatus:240 (T2323), compact:248 (T2331), appendFailName:253 (T2327), append:258 (T2328), compactColumnMaskFromTable:289 (T2330), DirtyCountContext:377, countDirtyVisitor:378 (T2332), NearestDirtyContext:382, nearestDirtyVisitor:383 (T2334), nextDirtyNearest:391 (T2335), DirtyRegionRef:398, regionDistanceSquared:399 (T2336), dirtyRegionLess:405 (T2337), dirtyRegionSiftDown:411 (T2338), sortDirtyRegionRefs:419 (T2339), DirtyRegionCollectContext:426, collectDirtyRegionVisitor:427 (T2340), compactOneRegion:433 (T2341), compactWorld:447 (T2342)

### `firmware/minespclone/src/world/storage.h` (853 lines)

getMetaFilePath:17 (T2447), refreshSavedWorldFlag:21 (T2448), PendingVerify:35, saveBytesChecksum:40 (T2450), saveEnterFlashFull:64 (T2459), saveFlashGate:75 (T2460), saveLogFsUsage:92 (T2461), saveClearDirty:101 (T2462), saveOneDirtySubChunk:112 (T2463), saveColumnIfDirty:218 (T2464), verifyPendingSave:238 (T2467), saveQueueEdgeColumn:280 (T2468), serviceDirtySaveQueue:302 (T2469), SaveDiscoveryContext:391, saveDiscoveryVisitor:396 (T2473), saveProgressDraw:406 (T2474), saveProgressPaintChunkColumn:414 (T2475), SaveMapBuildContext:419, saveMapBuildVisitor:420 (T2476), saveProgressRefresh:451 (T2477), saveMapPaintRegionRecords:471 (T2478), saveCompactionProgress:481 (T2479), saveShouldStopCompaction:522 (T2480), writeSavedWorldMetaAtomic:527 (T2481), saveFullWorldStateToFlash:564 (T2482), saveFullWorldStateToFlashImpl:572 (T2483), deleteSavedWorldSlot:757 (T2484), SavedMetaStatus:768, inspectSavedWorldMeta:769 (T2485), readSavedWorldMetaCandidate:784 (T2486), readSavedWorldMeta:787 (T2487), finishTallMetaRecovery:831 (T2488), readStoredSubchunk:844 (T2489)

### `firmware/minespclone/src/world/physics.h` (155 lines)

engineStepPhysics:3 (T2125)

### `firmware/minespclone/src/render/atlas.h` (208 lines)

AtlasByteRow:7, AtlasTable:13, AtlasIndexSequence:19, AtlasMakeIndexSequence:21, atlasGrassGreen:25 (T1227), atlasDirtBase:28 (T1228), atlasIntegerSqrt:31 (T1229), atlasWoodRing:35 (T1231), atlasWoodTopPixel:39 (T1232), atlasGlassPixel:47 (T1234), atlasCactusSidePixel:53 (T1235), atlasCactusTopPixel:56 (T1236), atlasLavaPixel:61 (T1237), atlasSidePixel:64 (T1238), atlasTopPixel:82 (T1239), texelCacheReset:145 (T1250), texelCacheApply:150 (T1251), __attribute__:171

### `firmware/minespclone/src/render/sky.h` (197 lines)

nightSkyColor:6 (T1417), skyColor:9 (T1418), renderSky:13 (T1419), cloudCoarse:39 (T1423), cloudFine:44 (T1424), cloudMapRow:50 (T1425), CloudMap:54, cloudRgb565:64 (T1430), cloudChannel:67 (T1431), cloudFadeEntry:70 (T1432), CloudFade:74, cloudDriftStep:87 (T1439), cloudFrameSetup:94 (T1441), __attribute__:104

### `firmware/minespclone/src/render/hdda.h` (531 lines)

hddaEmptySize:31 (T1273), hddaChunkEmptySize:42 (T1274), CubeExit:67, cubeCount8:68 (T1275), cubeExit8:76 (T1276), cubeAdvance:94 (T1277), hddaSkipCube:101 (T1278), blendSkyFog:163 (T1279), __attribute__:186, traceRaySpecialized:220 (T1285), traceCrosshairRay:417 (T1286), renderRowStart:443 (T1289)

### `firmware/minespclone/src/render/vertical_sweep.h` (510 lines)

__attribute__:15, SweepRows:24, sweepBankRange:40 (T1463), sweepOccupancy:43 (T1464), sweepUnknown:47 (T1465), reciprocalRefine:73 (T1466), reciprocalNoDiv:80 (T1467), sweepDelta:97 (T1468), sweepShadePal:116 (T1469), sweepShade:126 (T1470), sweepAdvance:136 (T1471), sweepChunkY:145 (T1472), renderVerticalSweep:459 (T1474)

### `firmware/minespclone/src/render/plane_sweep.h` (1019 lines)

__attribute__:24, PlaneScopedCarry:38, PlaneEdgeHistory:123, planeEdgeRevision:157 (T1327), PlaneLaneStorage:174, PlaneLaneView:186, planeLaneView:196 (T1330), releasePlaneLanesSoA:211 (T1332), preparePlaneLanesSoA:224 (T1333), PlaneLane:240, releasePlaneLanesAoS:253 (T1336), preparePlaneLanesAoS:260 (T1337), PlaneMask:274, planeSelectAxis:287 (T1345), renderPlaneSweepSoA:302 (T1346), renderPlaneSweepAoS:660 (T1347)

### `firmware/minespclone/src/app/device_platform.h` (751 lines)

platformHeapTraceP:31 (T326), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T329), displayI2cProbe:195 (T335), displayI2cRecover:220 (T336), displayFindOled:236 (T337), displayUsePins:243 (T338), displayReclaimOledPins:251 (T339), displayRestoreSerialRx:263 (T340), displayDetect:271 (T341), platformOledMenuDrawPixel:310 (T342), platformOledMenuClear:319 (T343), platformOledDirectProbe:325 (T344), platformSsd1306Clean:343 (T345), platformBeginSsd1306Menu:352 (T346), platformPresentOledMenu:369 (T347), LGFX_ESP8266_ST7735:379 (T348), platformSaveUiBegin:427, platformSaveUiProgress:429, platformIoProbe:447, platformOpen:455 (T350), platformFileWrite:467 (T351), platformFileRead:473 (T352), platformFileSize:485 (T353), platformFileTruncate:491 (T354), platformFileSeek:504 (T355), platformFileFlush:510 (T356), platformFileClose:515 (T357), platformFinishWrite:520 (T358), platformExists:525 (T359), platformMkdir:531 (T360), platformRemoveDirectory:536 (T361), platformRemove:568 (T362), platformRename:574 (T363), platformNextDirty:580 (T364), platformVisitRegionFiles:603 (T365), platformMaxFreeBlock:627 (T367), platformHeapFragPct:634 (T368), platformIramUsed:647 (T373), platformIramTotal:656 (T374), platformDramStatic:663 (T375), platformHeapTotal:673 (T377), platformFlashChipSize:682 (T378), platformFreeStack:689 (T379), platformYield:700 (T381), platformSavePollCancel:709 (T382), platformLcdPixels:733 (T385), platformPixels:743 (T388)

### `firmware/minespclone/src/app/device_session.h` (408 lines)

AppState:4, BenchCamera:37, deviceSelectRenderer:66 (T413), deviceSetSweepWidth:71 (T414), deviceBenchWidthAllowed:76 (T415), deviceRenderViewport:80 (T416), viewDeviceResolution:101 (T418), viewApplyConfig:119 (T419), viewRequestedPool:128 (T420), viewRemotePoolAllowed:131 (T421), viewSetRemotePool:134 (T422), viewPrepareWorld:141 (T423), viewLogWorldAllocation:151 (T424), viewReadConfig:158 (T425), viewWriteConfig:179 (T426), loadConfig:192 (T427), saveConfig:312 (T428), startWorldFromMenu:348 (T429), stopWorldFromMenu:382 (T430)

### `firmware/minespclone/src/app/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T268), clearCameraInput:116 (T271), handleCameraCommand:121 (T272), appLoop:173 (T273)

### `firmware/minespclone/src/ui/device_ui.h` (261 lines)

menuLogSelectionHint:40 (T1545), menuTitleForState:88 (T1546), menuRenderDiagFinish:119 (T1547), drawSplashScreen:142 (T1548), wifiCaretBlinkTick:195 (T1549), renderMenuScreen:213 (T1550), renderFrame:251 (T1551)

### `firmware/minespclone/src/ui/menu_model.h` (405 lines)

DeviceMenuItem:8, MenuState:15, tftNameLinkOk:59 (T1784), tftStatusPageTick:63 (T1787), menuStatusSync:74 (T1788), menuContainsIgnoreCase:104 (T1789), menuSetItem:130 (T1791), menuPageForState:140 (T1792), menuStateForPage:166 (T1793), menuTftItemIdForIndex:192 (T1794), menuSetTftDescription:210 (T1795), menuPx1Hint:219 (T1797), menuPx1BenchHint:257 (T1798), menuPoolCapacity:282 (T1799), menuPoolHint:297 (T1800), menuViewHint:318 (T1801), menuViewLocked:332 (T1802), menuViewSave:339 (T1803), menuWindowBaseFor:349 (T1805), menuAssignTftDescriptions:355 (T1806), menuItemCountForState:386 (T1807), menuRowOfItem:393 (T1808), menuLabelForRow:401 (T1810)

### `firmware/minespclone/src/ui/log_viewer.h` (260 lines)

menuLogReadVisualRow:8 (T1689), menuLogCountVisualRows:29 (T1690), menuLogViewRows:55 (T1691), menuLogScrollClamp:61 (T1692), menuLogOpenSaved:69 (T1693), menuLogFetchSavedWindow:81 (T1694), menuAboutLogoSlice:241 (T1697), menuAboutTitle:246 (T1698), menuOpenAbout:249 (T1699)

### `firmware/minespclone/src/ui/menu_settings.h` (759 lines)

MenuInput:20, MenuSetting:21, menuResFeatureFlip:196 (T1868), menuWifiModePick:266 (T1902), menuLogToggleCategory:339 (T1918), menuLogConvert:365 (T1936), menuLogPickStart:370 (T1937), menuLogApplyLimit:388 (T1944), menuEraseAndRestart:474 (T1958), menuSettingFor:699 (T1983), menuBuildItems:711 (T1984)

### `firmware/minespclone/src/ui/wifi_manager.h` (250 lines)

WifiUiState:8, wifiManagerStartScan:37 (T2015), wifiManagerPollScan:57 (T2016), wifiManagerBeginPassword:90 (T2017), wifiManagerConnectCandidate:109 (T2018), wifiKeyboardNavigate:143 (T2020), wifiKeyboardType:149 (T2022), wifiManagerKeyboardAction:153 (T2023), wifiManagerHandleInput:210 (T2024)

### `firmware/minespclone/src/ui/menu_input.h` (458 lines)

menuEnterPage:7 (T1740), menuLeavePage:26 (T1741), menuRunDescriptorAction:44 (T1742), uiTrace:55 (T1743), menuRowRepeats:90 (T1745), menuCursorRepeats:101 (T1746), menuO2SettingRow:109 (T1747), handleMenuAction:136 (T1748), activeSerialKeyMask:251 (T1751), dispatchSerialRemotePacket:255 (T1752), updateMenuInput:318 (T1753)

### `firmware/minespclone/src/ui/device_ui_tft.h` (742 lines)

deviceUiDrawText:8 (T1596), deviceUiDrawTextfP:16 (T1597), saveUiColor:31 (T1598), saveUiGeometry:38 (T1599), saveUiDrawTextAndBar:50 (T1600), platformSaveUiBegin:63 (T1602), platformSaveUiProgress:76 (T1603), platformSaveUiClearMap:83 (T1604), platformSaveUiPaintRect:91 (T1605), tftGrassBlock:108 (T1606), menuAboutTitleTft:137 (T1608), menuAboutSpriteTft:144 (T1609), menuLogRenderSavedFile:152 (T1610), menuDescriptionBasicColor:189 (T1611), menuDescriptionIndexedColor:200 (T1612), menuDescriptionApplySgr:212 (T1613), menuTftDescriptionChar:234 (T1614), menuTftNextWordWidth:241 (T1615), menuRenderDescription:265 (T1616), menuRenderConsole:347 (T1617), wifiKeyboardTftText:406 (T1622), wifiKeyboardTftTextWidth:409 (T1623), renderWifiManagerTft:418 (T1625), __attribute__:490, renderMenuScreenTft:615 (T1628), renderServerStatsDisplay:700 (T1629), renderLcdWorld:724 (T1630)

### `firmware/minespclone/src/ui/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1564), oledMenuAnimationTick:50 (T1572), ensureOledMenuCanvas:67 (T1574), oledMenuAttachPanel:80 (T1576), oledMenuReattach:95 (T1577), oledMenuPresent:106 (T1578), __attribute__:133, renderOledSpecialScreen:225 (T1583), renderOledMenuScreen:316 (T1585), greyDiffuseRow:332 (T1586), oledGameplayPixelsImpl:349 (T1587), oledGameplayPixels:391 (T1588), OledGameTiming:399, oledGameTimingReport:401 (T1590), renderOledWorld:428 (T1591)

### `firmware/minespclone/src/log/device_log.h` (724 lines)

LogState:7, LogPx1Table:42, logPx1TableName:46 (T564), LogPx1Writer:64, logPx1WriterBytesFor:72 (T568), logPx1WriterBytesOf:77 (T569), logPx1Choose:84 (T571), logPx1FormatBytes:104 (T572), logLimitMaxIndex:124 (T574), logLimitEffective:133 (T575), logLimitBytes:138 (T576), menuLogEnsureDirectory:148 (T581), menuLogWriteFile:155 (T582), menuLogPx1Drain:162 (T583), menuLogRecordWrite:173 (T584), menuLogRecordFlush:181 (T585), menuLogCloseRecorder:189 (T586), menuLogSessionId:209 (T587), menuLogStartSession:218 (T588), menuLogReleasePx1ForWorld:290 (T589), LogUsage:305, menuLogScanUsage:306 (T590), menuLogTrimTo:335 (T591), menuLogRefreshUsage:352 (T592), menuLogPersistRecordSetting:358 (T593), menuLogSetWs:369 (T594), menuLogSaveOptions:381 (T595), menuLogLoadOptions:393 (T596), menuLogLoadRecordSetting:422 (T597), menuLogSetRecording:447 (T598), LogTiming:469, menuLogAppend:471 (T600), menuLogRefreshFiles:511 (T601), menuLogRemoveSessions:564 (T602), LogReader:615, platformLogImpl_P:669 (T615), platformLogImpl:671

### `firmware/minespclone/src/ui/device_player.h` (233 lines)

updatePlayer:7 (T1541)

### `firmware/minespclone/src/log/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20 (T647), Why:31, whyText:32 (T648), Phase:49, Result:51, State:58, Work:73, runConfig:78 (T652), runTableName:84 (T653), resultLine:90 (T654), syntheticLine:96 (T655), cleanup:112 (T657), finish:125 (T658), start:149 (T659), stepSource:173 (T661), openRun:208 (T662), timedWrite:237 (T663), encodeAndWrite:243 (T664), endRun:252 (T665), reportRun:265 (T666), stepRun:297 (T667), stepVerify:316 (T668), service:339 (T669)

### `firmware/minespclone/src/oled/grey_spi.h` (306 lines)

oled2:3, spiWiring:20 (T1109), spiAvailable:28 (T1111), transportForBoard:34 (T1112), transportName:41 (T1115), transportTag:45 (T1116), planesOf:49 (T1117), drawPlanes:57 (T1119), cyclesPerUs:64 (T1123), nowCycles:71 (T1124), spiLoad:82 (T1125), spiPump:95 (T1128), spiTimerIsr:105 (T1129), spiWaitIdle:112 (T1130), spiSendRaw:113 (T1139), spiOpen:117 (T1134), spiAsyncStop:132 (T1136), spiClose:141 (T1135), spiPrepare:152 (T1132), spiAsyncStart:156 (T1137), spiSendAll:165 (T1138), spiWaitOne:189, spiQueue:194, spiRun:238, spiTask:258

### `firmware/minespclone/src/oled/grey_i2s.h` (235 lines)

oled2:3, SlcItem:17, i2sFill:32 (T952), i2sIsr:48 (T953), i2sSetDividers:61 (T954), i2sDmaStart:69 (T955), i2sDmaStop:85 (T956), i2sProbeBit:92 (T958), i2sOpen:117 (T962), i2sWaitSent:170 (T959), i2sSendRaw:174 (T967), i2sAsyncStop:184 (T964), i2sClose:192 (T963), i2sPrepareStream:205 (T960), i2sAsyncStart:208 (T965), i2sSendAll:215 (T966)

### `firmware/minespclone/src/oled/grey_session.h` (499 lines)

oled2:3, i2cCommands:14 (T996), hudPages:24 (T997), buildStreams:34 (T1000), sendSetup:94 (T1001), hudChanged:122 (T1006), heapPlaneBytes:132 (T1007), heapDmaBytes:139 (T1009), freeBuffers:149 (T1013), panelAcks:162 (T1014), sessionStart:176 (T1015), sessionStop:281 (T1017), sessionBegin:299 (T1018), sessionEnd:305 (T1019), holdUntil:314 (T1020), present:323 (T1021), updateRate:407 (T1022), gameplayHeapReserve:423 (T1023), settingsLoad:452 (T1024), settingsSave:486 (T1025)

### `firmware/minespclone/src/oled/grey_demo.h` (358 lines)

oled2:3, probeStop:11 (T900), probeStart:25 (T901), probeService:52 (T902), gameWorldEnd:85 (T920), gameWorldBegin:90 (T921), drawBodyText:134 (T922), gameBody:141 (T923), demoDrawInto:166 (T924), drawPrompt:190 (T926), demoStart:217 (T928), demoExit:231 (T929), demoApply:241 (T930), labLogRow:279 (T931), demoInput:284 (T932), service:333 (T933)

### `firmware/minespclone/src/oled/phase_encoder.h` (211 lines)

oled2:4, copyP:7 (T1163), appendP:14 (T1164), FlashText:20 (T1165), pairOf:30 (T1168), phasesFor:38 (T1172), phaseTiming:42 (T1173), PhaseWriter:66, phaseHold:95 (T1181), tablesInit:100 (T1189), expandByte:112 (T1190), buildCommands:117 (T1191), buildHead:130 (T1192), buildDataHead:142 (T1193), buildPageHeader:164 (T1194), buildHeadCommands:174 (T1195), buildTail:183 (T1196), mirrorByteAt:192 (T1198), planeByte:196 (T1199), mirrorPlane:202 (T1200)

### `firmware/minespclone/src/oled/plane_stream.h` (273 lines)

oled2:4, PlaneStream:25, ChunkPrefetch:146, levelOf:155 (T1211), Planes:163, Demo:175, drawDemoBody:182 (T1219), drawHud:239 (T1220)

### `firmware/minespclone/src/oled/grey_settings.h` (472 lines)

oled2:4, Transport:10, FastFamily:11, transportForFamily:17 (T1033), transportFromBits:27 (T1035), WriteMode:54, Settings:55, i2cClockHz:105 (T1039), spiClockIndexFor:110 (T1040), i2sSclHzFor:120 (T1041), i2cClockTop:132 (T1042), transportSclHz:137 (T1043), MuxMode:153, muxHoldStep:161 (T1044), settingsDefault:175 (T1045), planeTimeStep:198 (T1048), planeT10Of:215 (T1049), planeTimeOwn:220 (T1051), planeTimeStepOf:225 (T1052), muxHighOf:232 (T1053), muxHighCut:236 (T1054), muxHighMixed:240 (T1055), muxHighMax:244 (T1056), muxHighMin:249 (T1057), offsetAdjUsed:259 (T1059), startAdjUsed:263 (T1060), planeMapPerPlane:269 (T1063), lowMuxCommands:290 (T1068), lowStartLine:298 (T1069), planeOffset:311 (T1071), planeStartLine:315 (T1072), lowRestoreCommands:324 (T1073), planeMuxCommands:334 (T1074), startLineDelayUs:351 (T1075), releasePage:360 (T1076), parkwGapUs:366 (T1077), parkwShowUs:373 (T1078), startLineWaitUs:382 (T1080), settingsClamp:388 (T1081), setupCommands:413 (T1082), ssd1306CommandLen:430 (T1083), setupChunkLen:439 (T1084), sessionCommands:448 (T1085), refreshEstimateHz:456 (T1086), showMaskFor:465 (T1088)

### `firmware/minespclone/src/oled/grey_rows.h` (258 lines)

oled2:4, Row:6, PageItem:17, rowOpenTarget:26 (T977), rowVisible:33 (T978), rowStep:44 (T979), planeTimeText:50 (T980), hzShort:56 (T981), rowText:63 (T982), Change:180, rowRepeats:182 (T983), rowAdjust:188 (T985)

### `firmware/minespclone/src/oled/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121 (T1155), slotOfPulse:134 (T1156), probeLag:155 (T1157), Dividers:164, dividersFor:166 (T1158), idleFramesFor:179 (T1159)

### `firmware/minespclone/src/app/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269 (T280), checksumWords:304 (T290), stageNameP:317 (T291), stageName:429 (T292), storageOperationNameP:435 (T293), storageOperationName:456 (T294), storageContextNameP:462 (T295), storageContextName:487 (T296), storagePathHash:493 (T297), writeStorageOperationRecord:503 (T300), beginStorageOperation:512 (T301), endStorageOperation:537 (T302), readStorageOperationRecord:545 (T303), readBreadcrumb:554 (T304), readCrashRecord:562 (T305), readHeapSnapshotAt:573 (T306), readHeapSnapshot:581 (T307), readAdminPreHeapSnapshot:585 (T308), readAdminPostHeapSnapshot:589 (T309), readContStackSnapshot:593 (T310), contStackProbeIndex:600 (T311), recordContStackProbe:611 (T312), recordSplashHeapSnapshot:659 (T313), recordAdminHeapSnapshot:693 (T314), storeStage:721 (T315), stageForAppState:745 (T319), trackAppState:768 (T320), beginBoot:775 (T321), custom_crash_callback:892 (T322), setStorageContext:1021 (T298), setStage:1025 (T316), setStageQuiet:1026 (T317)

### `firmware/minespclone/src/oled/device_oled_menu.h` (465 lines)

pixel:41 (T823), OledMenuCanvas:42 (T826), OledMenuItem:51, oledMenuFontPixel:317 (T854), renderOledMenu:325 (T855), oledMarqueeOverflowPx:402 (T856), oledMarqueeScrollPx:406 (T857), OledMarqueeState:411, oledMarqueeReset:417 (T858), oledMarqueeTick:421 (T859), oledMenuSplitDescription:443 (T860)

### `firmware/minespclone/src/ui/menu_console.h` (269 lines)

MenuConsole:10 (T1703)

### `firmware/minespclone/src/ui/menu_database.h` (269 lines)

MenuPageId:21, MenuItemId:47, MenuAction:193, MenuParamType:201, MenuActionParam:214, MenuDescriptor:221, menuDatabaseRead:232 (T1732), menuDatabaseReadChar:243 (T1733), menuDatabaseReadU16:251 (T1734), menuDatabaseIdValid:266 (T1736)

### `firmware/minespclone/src/ui/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1642), font_resetClip:55 (T1643), font_load:61 (T1644), isPointerInFlash:86 (T1647), __attribute__:93, font_drawfunc:103 (T1650), font_draw:110 (T1651), font_text:221 (T1652), font_drawargs:231, font_string:252 (T1654), font_motionargs:258, font_string_motion:281 (T1657), font_width:295 (T1658)

### `firmware/minespclone/src/net/device_files.h` (988 lines)

filesPathOk:34 (T726), filesParam:49 (T727), filesNumParam:54 (T728), filesGate:67 (T729), filesJsonName:82 (T730), filesApiList:96 (T731), filesApiStat:156 (T732), filesApiRead:171 (T733), filesIsActiveLogUnder:211 (T736), filesIsDir:218 (T737), FilesOp:230, filesTreeSize:234 (T740), filesFirstChild:253 (T741), filesRemoveTree:269 (T742), filesCopyFile:279 (T743), filesCopyTree:298 (T744), filesServiceOps:323 (T745), filesReplyJson:351 (T746), filesApiOp:356 (T747), filesApiOpStatus:392 (T748), filesApiLogFlush:401 (T749), FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535 (T757), FilesUpload:558, filesUploadDrop:577 (T762), filesUploadBlock:583 (T763), filesUploadBody:601 (T764), filesApiUpload:651 (T765), filesApiDownload:676 (T766), px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974 (T767)

### `firmware/minespclone/src/net/server.h` (936 lines)

NetState:38, netPortalApply:45 (T785), netPortalService:65 (T786), WsControlState:73, netPortalForeignHost:97 (T789), netPortalLanding:108 (T790), sendSerialRaw:249, sendCmd:250, updateConsoleStatus:251, disconnectSerial:257, connectSerial:265, remoteLog:291, remoteRenderLog:292, remoteConsoleMaxWidth:298, setRemoteConsoleWidth:299, setRemoteConsoleOpen:300, endRemoteConsoleResize:304, pushKeys:315, sendRemoteKeyMask:316, selBlk:318, connectWS:323, resetJoy:409, joystickMove:410, bindHold:414, bindTap:417, addPreset:463, cameraCmd:478, restoreCamera:483, cameraResult:488, benchSelect:496, nextBench:497, runBench:506, stopBench:515, copyBench:516, benchResult:517, applyWifiConfig:523 (T791), pollWifiStatusAsync:585 (T792), AdminCommand:657, AdminState:659, serviceAdmin:667 (T795), adminSeed:716 (T798), adminRoutes:720 (T799), MscRouter:736, onAsyncWsEvent:754 (T805), initWifiAndWebSocket:867 (T806), broadcastTelemetry:898 (T807)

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

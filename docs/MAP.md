# Code map

Generated 2026-12-28 20:58:33 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `90919df81d68` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/src/core/engine.h` | 613 | 25 | Single-translation-unit include order for the engine core. |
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
| `firmware/minespclone/src/world/physics.h` | 7316 | 155 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/src/render/renderer.h` | 3577 | 71 | Rendering entry: includes the render pieces below in order, then engineRenderViewport. |
| `firmware/minespclone/src/render/atlas.h` | 11682 | 208 | Texture atlas tables, palette LUT, texel cache (split from renderer.h). |
| `firmware/minespclone/src/render/sky.h` | 14284 | 197 | Sky colour and clouds (split from renderer.h). |
| `firmware/minespclone/src/render/palette.h` | 3774 | 68 | Strip buffer, RGB565 palette, initTexturesAndPalette (split from renderer.h). |
| `firmware/minespclone/src/render/hdda.h` | 23393 | 531 | HDDA tracer (traceRaySpecialized) and strip renderer (split from renderer.h). |
| `firmware/minespclone/src/render/vertical_sweep.h` | 26931 | 510 | Vertical sweep renderer (split from renderer.h). |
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
| `platforms/nosdk32/nosdk32_boot.c` | 26157 | 735 | nosdk32 (bare-metal classic ESP32) runtime: call_start_cpu0 entry, watchdog disable, CCOUNT timing, polled UART0/GPIO/VSPI, ROM SPI flash calls, free-list heap, newlib stubs. |
| `platforms/nosdk32/main.cpp` | 1359 | 37 | nosdk32 entry translation unit: includes the firmware headers against platforms/nosdk32/shim and calls appSetup/appLoop. |
| `platforms/nosdk32/build-nosdk32.sh` | 3110 | 69 | Builds nosdk32 with xtensa-esp32-elf-gcc (MAIN_MHZ=240/160/80) into an app image for 0x10000. |
| `platforms/nosdk32/make-merged-bin.py` | 4103 | 88 | Wraps a nosdk32 0x10000 app image with bootloader + partitions into a 4 MB merged image for emulators. |
| `platforms/nosdk32/shim/Arduino.h` | 15938 | 380 | nosdk32 Arduino shim (String, Serial, millis, pins) over nosdk32_boot.c. |
| `desktop/native_platform.h` | 6836 | 169 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6492 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 3371 | 88 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 62512 | 813 | WASM adapter and lab/diagnostic exports used by the browser. |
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

Other files present (not described above): `firmware/minespclone/iram_tier2.ld`, `firmware/minespclone/iram_tier3.ld`, `firmware/minespclone/platformio.ini`, `firmware/minespclone/src/core/firmware_version.h`, `firmware/minespclone/src/core/flash_guard.h`, `firmware/minespclone/src/core/float_bits.h`, `firmware/minespclone/src/core/iram_tiers.h`, `firmware/minespclone/src/core/log_filter.h`, `firmware/minespclone/src/core/platform_flash.h`, `firmware/minespclone/src/core/text_copy.h`, `firmware/minespclone/src/core/view_distance.h`, `firmware/minespclone/src/log/device_log_convert.h`, `firmware/minespclone/src/log/px1.h`, `firmware/minespclone/src/net/net_names.h`, `firmware/minespclone/src/net/route_table.h`, `firmware/minespclone/src/oled/device_oled_screens.h`, `firmware/minespclone/src/oled/ssd1306_clean.h`, `firmware/minespclone/src/render/camera_fixed.h`, `firmware/minespclone/src/render/display_mode.h`, `firmware/minespclone/src/render/render_output.h`, `firmware/minespclone/src/render/renderer_hsweep.h`, `firmware/minespclone/src/render/renderer_ysweep_region.h`, `firmware/minespclone/src/ui/about_sprites.h`, `firmware/minespclone/src/ui/device_mem_view.h`, `firmware/minespclone/src/ui/keyboard_layout.h`, `firmware/minespclone/src/ui/menu_pages.h`, `firmware/minespclone/src/usb/usb_host.h`, `firmware/minespclone/src/usb/usb_ls.h`, `firmware/minespclone/src/world/flash_cache.h`, `firmware/minespclone/src/world/flash_mirror.h`, `firmware/minespclone/src/world/flash_tier.h`, `firmware/minespclone/src/world/r55_live_batch.h`, `firmware/minespclone/src/world/region_batch.h`, `firmware/minespclone/src/world/region_segment.h`, `firmware/minespclone/src/world/residency.h`, `firmware/minespclone/src/world/surface_pool.h`, `desktop/README.md`, `desktop/build-device-sdl.bat`, `desktop/build-device-sdl.sh`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/device_host.h`, `desktop/device_sdl.cpp`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/STUB_LICENSE.md`, `web/chunk_inspector.js`, `web/doc.css`, `web/docs_index.json`, `web/emulator.css`, `web/emulator.html`, `web/flasher.html`, `web/home.html`, `web/map.css`, `web/remote.html`, `web/renderlab.css`, `web/renderlab.html`, `web/sim-nosdk.js` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces. `(T812)` after a name means line 812 of [MAP-TREE.md](MAP-TREE.md), which lists what that function calls, which globals it reads and writes, and what calls it.

### `firmware/minespclone/src/core/types.h` (305 lines)

EngineConfig:17, DeviceConfigV1:38, decodeDeviceConfig:47 (T527), encodeDeviceConfig:56 (T528), BenchRequest:71, SweepStats:73, BlockID:153, __attribute__:179, SubChunkResidency:201, ChunkColumn:212, chunkSetNonempty:227 (T537), chunkSetDirty:235 (T539), chunkBinaryTag:239 (T540), chunkSetBinaryTag:243 (T542), chunkSubChunkResidency:247 (T543), chunkSetSubChunkResidency:251 (T544), chunkSubChunkIsResident:259 (T545), RayHit:266, PlayerState:273, SavedWorldMeta:289

### `firmware/minespclone/src/world/generator.h` (327 lines)

fieldSeed:17 (T2031), riverDistance:25 (T2032), coastInfluence:35 (T2037), desertSuitability:40 (T2038), climateAt:48 (T2039), riverAvailability:59 (T2040), carveRegionalRiver:68 (T2041), terrainHeight:80 (T2043), shoreType:131 (T2044), terrainCave:153 (T2045), generateTrees:164 (T2049), cactusAllowed:202 (T2050), cactusHeightAt:208 (T2051), generateCacti:216 (T2052), LavaChamber:244, terrainLavaChamber:245 (T2053), terrainLavaMaterial:268 (T2054), generateSubchunk:277 (T2055), applyWorldPreset:320 (T2056)

### `firmware/minespclone/src/world/pool.h` (868 lines)

WorldPoolPlacement:57, worldPsramFreeBytes:61 (T2080), worldPsramLargestBlock:68 (T2081), worldNowMs:87 (T2084), DirtySaveBatch:104, dirtyBatchEdited:110 (T2087), worldFreeHeap:120 (T2088), StreamStats:132, PoolRecentEviction:167, PoolDiag:175, worldPoolRecordPhysicsRequest:191 (T2100), worldPoolSlotRecentlyRequestedByPhysics:199 (T2102), worldPlayerProtectionBounds:211 (T2104), worldSubChunkProtectsPlayer:230 (T2105), worldPoolDiagResetWindow:245 (T2106), worldPoolDiagReset:249 (T2107), worldPoolDiagRecordLoad:256 (T2108), worldPoolDiagRecordEviction:273 (T2109), WorldStallKind:283, worldStallNote:288 (T2113), worldStallReport:296 (T2114), worldPoolDiagReport:307 (T2115), poolTake:331 (T2118), poolRelease:346 (T2119), poolSplitSlots:352 (T2121), poolHalfFree:359 (T2123), poolHalfTake:365 (T2124), poolHalfRelease:384 (T2125), poolResetFree:396 (T2126), poolHalfBytes:430 (T2138), __attribute__:433, subchunkGetVoxel:446 (T2140), subchunkSetVoxelRaw:451 (T2142), subchunkRebuildPyramid:457 (T2143), rawVoxelAt:461 (T2144), subchunkRebuildPyramidRaw:467 (T2145), subchunkUnpack:484 (T2146), subchunkMatchesRaw:492 (T2147), rawKinds:497 (T2148), subchunkStore:511 (T2149), poolReleaseSub:544 (T2150), poolTakeFor:551 (T2152), worldHalfCodecEnabled:569 (T2156), inlineSlabEncode:573 (T2157), inlineSlabVoxel:576 (T2158), inlineSlabMask:579 (T2159), inlineSlabFind:582 (T2160), chunkWriteInline:596 (T2161), alignas:599, binaryStoreFrom:608 (T2162), binaryStore:617 (T2163), binaryVoxel:621 (T2164), binaryVertical:626 (T2165), chunkHalf:632 (T2166), binaryHalf:635 (T2167), chunkBinary:638 (T2168), chunkFull:641 (T2169), chunkVoxel:644 (T2170), chunkYMask:657 (T2171), chunkVertical:669 (T2172), chunkCoarse:681 (T2173), chunkExtended:698 (T2174), chunkUnpack:701 (T2175), chunkMatchesRaw:722 (T2176), chunkBumpRevision:738 (T2177), chunkWriteBinary:747 (T2179), chunkChooseHalf:755 (T2180), chunkTakeRecord:760 (T2181), chunkReleaseRecord:776 (T2182), chunkReplaceRecordImpl:787 (T2183), chunkReplaceRecord:835 (T2184), chunkColumnDirty:861 (T2187), chunkColumnNonempty:864 (T2188)

### `firmware/minespclone/src/world/world_console.h` (319 lines)

WorldRetryState:19, chunkFailByte:28 (T2469), chunkFailSet:36 (T2471), chunkFailClear:46 (T2472), chunkFailDropColumn:53 (T2473), chunkVictimBlock:57 (T2475), chunkVictimExpire:62 (T2476), chunkFailResetAll:67 (T2477), worldLoadProbe:74, worldStreamStatsReport:84 (T2478), worldPrintChunksStatus:112 (T2479), worldCommandTokenEq:153 (T2480), worldPrintCommandHelp:168 (T2481), worldHandleConsoleCommand:191 (T2482)

### `firmware/minespclone/src/world/voxels.h` (216 lines)

rebuildRenderYBounds:6 (T2449), worldGetVoxel:30 (T2450), worldSubChunkResidency:51 (T2451), worldSubChunkIsKnown:58 (T2452), worldSetVoxel:65 (T2453), worldShiftLineLo:125 (T2454), worldShiftLineHi:129 (T2455), WorldRegionLogEntry:137, worldRegionFileBytes:140 (T2458), worldLogRegionAccess:145 (T2459), worldLogSlotEvent:165 (T2460), releaseWorldMemoryAfterSave:175 (T2462), subchunkDistSq3D:192 (T2463), unloadSubChunk:200 (T2464)

### `firmware/minespclone/src/world/gen_jobs.h` (180 lines)

LoadResult:7, worldCommitGenerated:24 (T2020), GenJobState:65, GenJob:66, GenStats:76, genJobFind:79, genQueueFull:86, genJobSubmit:92, genJobRunOne:108, worldGenJobsReset:128, worldGenStatsReport:140, worldGenCommit:147

### `firmware/minespclone/src/world/streaming.h` (749 lines)

loadSubChunkResult:15 (T2418), loadSubChunkResultImpl:25 (T2419), loadSingleSubChunk:146 (T2420), worldPreloadSpawnArea:165 (T2425), evictFarthestSubChunk:286 (T2426), worldHeapLowWarn:347 (T2427), streamRetryOneFailed:363 (T2428), StreamOrder:405, resNearRadius:413 (T2429), streamOrderPrepare:419 (T2430), streamOrderClass:462 (T2431), evictForLoad:502 (T2432), update3DChunkStreamingImpl:568 (T2433), update3DChunkStreaming:730 (T2434), update3DChunkStreamingTick:738 (T2435)

### `firmware/minespclone/src/world/pool_lifecycle.h` (488 lines)

worldPoolWindowLimit:7 (T2192), worldInternalAllocate:12 (T2193), tryAllocatePoolBuffer:19 (T2194), worldWindowBytes:42 (T2195), worldAllocateWindow:53 (T2196), worldFreeWindow:60 (T2197), worldInstallWindow:67 (T2198), worldReleaseWindow:80 (T2199), WorldViewDistance:93, worldApplyViewDistance:100 (T2200), WorldViewPlan:125, worldPlanViewDistance:131 (T2201), worldAllocationFailed:156 (T2202), resetPoolAndGrid:164 (T2203), worldRegrowPoolForSpawn:303 (T2204), worldPreloadSpawnWithRetry:315 (T2205), initNewWorld:325 (T2206), continueSavedWorld:379 (T2207), shiftWorldRingImpl:437 (T2208), shiftWorldRing:481 (T2209)

### `firmware/minespclone/src/world/region.h` (516 lines)

regionstore:7, path:13 (T2216), parseRegionPath:18 (T2218), CacheEntry:44, CacheStats:47, resizeCache:59 (T2227), RegionReadScratch:83, RegionScratchLock:87 (T2238), CompactWorkspace:100, CompactWorkspaceLease:111 (T2241), indexDirty:126 (T2244), dirtyLookup:166 (T2245), ScanSource:176, ScanStatus:179, ScanInfo:180, scanDetailedImpl:181 (T2249), scanDetailed:204 (T2251), snapshotMapStatuses:211 (T2253), mapFileStatuses:227 (T2254), mapRecordStatus:240 (T2255), compact:248 (T2263), appendFailName:253 (T2259), append:258 (T2260), compactColumnMaskFromTable:289 (T2262), DirtyCountContext:377, countDirtyVisitor:378 (T2264), NearestDirtyContext:382, nearestDirtyVisitor:383 (T2266), nextDirtyNearest:391 (T2267), DirtyRegionRef:398, regionDistanceSquared:399 (T2268), dirtyRegionLess:405 (T2269), dirtyRegionSiftDown:411 (T2270), sortDirtyRegionRefs:419 (T2271), DirtyRegionCollectContext:426, collectDirtyRegionVisitor:427 (T2272), compactOneRegion:433 (T2273), compactWorld:447 (T2274)

### `firmware/minespclone/src/world/storage.h` (857 lines)

getMetaFilePath:17 (T2380), refreshSavedWorldFlag:21 (T2381), PendingVerify:35, saveBytesChecksum:40 (T2383), SaveState:51, saveEnterFlashFull:71 (T2386), saveFlashGate:82 (T2387), saveLogFsUsage:99 (T2388), saveClearDirty:108 (T2389), saveOneDirtySubChunk:119 (T2390), saveColumnIfDirty:225 (T2391), verifyPendingSave:245 (T2394), saveQueueEdgeColumn:287 (T2395), serviceDirtySaveQueue:309 (T2396), SaveDiscoveryContext:395, saveDiscoveryVisitor:400 (T2397), saveProgressDraw:410 (T2398), saveProgressPaintChunkColumn:418 (T2399), SaveMapBuildContext:423, saveMapBuildVisitor:424 (T2400), saveProgressRefresh:455 (T2401), saveMapPaintRegionRecords:475 (T2402), saveCompactionProgress:485 (T2403), saveShouldStopCompaction:526 (T2404), writeSavedWorldMetaAtomic:531 (T2405), saveFullWorldStateToFlash:568 (T2406), saveFullWorldStateToFlashImpl:576 (T2407), deleteSavedWorldSlot:761 (T2408), SavedMetaStatus:772, inspectSavedWorldMeta:773 (T2409), readSavedWorldMetaCandidate:788 (T2410), readSavedWorldMeta:791 (T2411), finishTallMetaRecovery:835 (T2412), readStoredSubchunk:848 (T2413)

### `firmware/minespclone/src/world/physics.h` (155 lines)

engineStepPhysics:3 (T2060)

### `firmware/minespclone/src/render/atlas.h` (208 lines)

AtlasByteRow:7, AtlasTable:13, AtlasIndexSequence:19, AtlasMakeIndexSequence:21, atlasGrassGreen:25 (T1203), atlasDirtBase:28 (T1204), atlasIntegerSqrt:31 (T1205), atlasWoodRing:35 (T1207), atlasWoodTopPixel:39 (T1208), atlasGlassPixel:47 (T1210), atlasCactusSidePixel:53 (T1211), atlasCactusTopPixel:56 (T1212), atlasLavaPixel:61 (T1213), atlasSidePixel:64 (T1214), atlasTopPixel:82 (T1215), texelCacheReset:145 (T1226), texelCacheApply:150 (T1227), __attribute__:171

### `firmware/minespclone/src/render/sky.h` (197 lines)

nightSkyColor:6 (T1392), skyColor:9 (T1393), renderSky:13 (T1394), cloudCoarse:39 (T1398), cloudFine:44 (T1399), cloudMapRow:50 (T1400), CloudMap:54, cloudRgb565:64 (T1405), cloudChannel:67 (T1406), cloudFadeEntry:70 (T1407), CloudFade:74, cloudDriftStep:87 (T1414), cloudFrameSetup:94 (T1416), __attribute__:104

### `firmware/minespclone/src/render/hdda.h` (531 lines)

hddaEmptySize:31 (T1254), hddaChunkEmptySize:42 (T1255), CubeExit:67, cubeCount8:68 (T1256), __attribute__:76, cubeAdvance:94 (T1258), hddaSkipCube:101 (T1259), blendSkyFog:163 (T1260), traceRaySpecialized:220 (T1266), traceCrosshairRay:417 (T1267), renderRowStart:443 (T1270)

### `firmware/minespclone/src/render/vertical_sweep.h` (510 lines)

__attribute__:15, SweepRows:24, sweepBankRange:40 (T1438), sweepOccupancy:43 (T1439), sweepUnknown:47 (T1440), reciprocalRefine:73 (T1441), reciprocalNoDiv:80 (T1442), sweepDelta:97 (T1443), sweepShadePal:116 (T1444), sweepShade:126 (T1445), sweepAdvance:136 (T1446), sweepChunkY:145 (T1447), renderVerticalSweep:459 (T1449)

### `firmware/minespclone/src/render/plane_sweep.h` (1019 lines)

__attribute__:24, PlaneScopedCarry:38, PlaneEdgeHistory:123, planeEdgeRevision:157 (T1308), PlaneLaneStorage:174, PlaneLaneView:186, planeLaneView:196 (T1311), releasePlaneLanesSoA:211 (T1313), preparePlaneLanesSoA:224 (T1314), PlaneLane:240, releasePlaneLanesAoS:253 (T1317), preparePlaneLanesAoS:260 (T1318), PlaneMask:274, planeSelectAxis:287 (T1326), renderPlaneSweepSoA:302 (T1327), renderPlaneSweepAoS:660 (T1328)

### `firmware/minespclone/src/app/device_platform.h` (751 lines)

platformHeapTraceP:31 (T326), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T329), displayI2cProbe:195 (T335), displayI2cRecover:220 (T336), displayFindOled:236 (T337), displayUsePins:243 (T338), displayReclaimOledPins:251 (T339), displayRestoreSerialRx:263 (T340), displayDetect:271 (T341), platformOledMenuDrawPixel:310 (T342), platformOledMenuClear:319 (T343), platformOledDirectProbe:325 (T344), platformSsd1306Clean:343 (T345), platformBeginSsd1306Menu:352 (T346), platformPresentOledMenu:369 (T347), LGFX_ESP8266_ST7735:379 (T348), platformSaveUiBegin:427, platformSaveUiProgress:429, platformIoProbe:447, platformOpen:455 (T350), platformFileWrite:467 (T351), platformFileRead:473 (T352), platformFileSize:485 (T353), platformFileTruncate:491 (T354), platformFileSeek:504 (T355), platformFileFlush:510 (T356), platformFileClose:515 (T357), platformFinishWrite:520 (T358), platformExists:525 (T359), platformMkdir:531 (T360), platformRemoveDirectory:536 (T361), platformRemove:568 (T362), platformRename:574 (T363), platformNextDirty:580 (T364), platformVisitRegionFiles:603 (T365), platformMaxFreeBlock:627 (T367), platformHeapFragPct:634 (T368), platformIramUsed:647 (T373), platformIramTotal:656 (T374), platformDramStatic:663 (T375), platformHeapTotal:673 (T377), platformFlashChipSize:682 (T378), platformFreeStack:689 (T379), platformYield:700 (T381), platformSavePollCancel:709 (T382), platformLcdPixels:733 (T385), platformPixels:743 (T388)

### `firmware/minespclone/src/app/device_session.h` (412 lines)

AppState:4, BenchCamera:37, WifiSession:47, deviceSelectRenderer:69 (T409), deviceSetSweepWidth:74 (T410), deviceBenchWidthAllowed:79 (T411), deviceRenderViewport:83 (T412), viewDeviceResolution:104 (T414), viewApplyConfig:122 (T415), viewRequestedPool:131 (T416), viewRemotePoolAllowed:134 (T417), viewSetRemotePool:137 (T418), viewPrepareWorld:144 (T419), viewLogWorldAllocation:154 (T420), viewReadConfig:161 (T421), viewWriteConfig:182 (T422), loadConfig:195 (T423), saveConfig:316 (T424), startWorldFromMenu:352 (T425), stopWorldFromMenu:386 (T426)

### `firmware/minespclone/src/app/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T268), clearCameraInput:116 (T271), handleCameraCommand:121 (T272), appLoop:173 (T273)

### `firmware/minespclone/src/ui/device_ui.h` (261 lines)

menuLogSelectionHint:40 (T1520), menuTitleForState:88 (T1521), menuRenderDiagFinish:119 (T1522), drawSplashScreen:142 (T1523), wifiCaretBlinkTick:195 (T1524), renderMenuScreen:213 (T1525), renderFrame:251 (T1526)

### `firmware/minespclone/src/ui/menu_model.h` (405 lines)

DeviceMenuItem:8, MenuState:15, tftNameLinkOk:59 (T1734), tftStatusPageTick:63 (T1735), menuStatusSync:74 (T1736), menuContainsIgnoreCase:104 (T1737), menuSetItem:130 (T1739), menuPageForState:140 (T1740), menuStateForPage:166 (T1741), menuTftItemIdForIndex:192 (T1742), menuSetTftDescription:210 (T1743), menuPx1Hint:219 (T1745), menuPx1BenchHint:257 (T1746), menuPoolCapacity:282 (T1747), menuPoolHint:297 (T1748), menuViewHint:318 (T1749), menuViewLocked:332 (T1750), menuViewSave:339 (T1751), menuWindowBaseFor:349 (T1753), menuAssignTftDescriptions:355 (T1754), menuItemCountForState:386 (T1755), menuRowOfItem:393 (T1756), menuLabelForRow:401 (T1758)

### `firmware/minespclone/src/ui/log_viewer.h` (260 lines)

menuLogReadVisualRow:8 (T1664), menuLogCountVisualRows:29 (T1665), menuLogViewRows:55 (T1666), menuLogScrollClamp:61 (T1667), menuLogOpenSaved:69 (T1668), menuLogFetchSavedWindow:81 (T1669), menuAboutLogoSlice:241 (T1672), menuAboutTitle:246 (T1673), menuOpenAbout:249 (T1674)

### `firmware/minespclone/src/ui/menu_settings.h` (759 lines)

MenuInput:20, MenuSetting:21, menuResFeatureFlip:196 (T1816), menuWifiModePick:266 (T1850), menuLogToggleCategory:339 (T1866), menuLogConvert:365 (T1884), menuLogPickStart:370 (T1885), menuLogApplyLimit:388 (T1892), menuEraseAndRestart:474 (T1906), menuSettingFor:699 (T1931), menuBuildItems:711 (T1932)

### `firmware/minespclone/src/ui/wifi_manager.h` (250 lines)

WifiUiState:8, wifiManagerStartScan:37 (T1946), wifiManagerPollScan:57 (T1947), wifiManagerBeginPassword:90 (T1948), wifiManagerConnectCandidate:109 (T1949), wifiKeyboardNavigate:143 (T1951), wifiKeyboardType:149 (T1953), wifiManagerKeyboardAction:153 (T1954), wifiManagerHandleInput:210 (T1955)

### `firmware/minespclone/src/ui/menu_input.h` (458 lines)

menuEnterPage:7 (T1715), menuLeavePage:26 (T1716), menuRunDescriptorAction:44 (T1717), uiTrace:55 (T1718), menuRowRepeats:90 (T1720), menuCursorRepeats:101 (T1721), menuO2SettingRow:109 (T1722), handleMenuAction:136 (T1723), activeSerialKeyMask:251 (T1726), dispatchSerialRemotePacket:255 (T1727), updateMenuInput:318 (T1728)

### `firmware/minespclone/src/ui/device_ui_tft.h` (742 lines)

deviceUiDrawText:8 (T1571), deviceUiDrawTextfP:16 (T1572), saveUiColor:31 (T1573), saveUiGeometry:38 (T1574), saveUiDrawTextAndBar:50 (T1575), platformSaveUiBegin:63 (T1577), platformSaveUiProgress:76 (T1578), platformSaveUiClearMap:83 (T1579), platformSaveUiPaintRect:91 (T1580), tftGrassBlock:108 (T1581), menuAboutTitleTft:137 (T1583), menuAboutSpriteTft:144 (T1584), menuLogRenderSavedFile:152 (T1585), menuDescriptionBasicColor:189 (T1586), menuDescriptionIndexedColor:200 (T1587), menuDescriptionApplySgr:212 (T1588), menuTftDescriptionChar:234 (T1589), menuTftNextWordWidth:241 (T1590), menuRenderDescription:265 (T1591), menuRenderConsole:347 (T1592), wifiKeyboardTftText:406 (T1597), wifiKeyboardTftTextWidth:409 (T1598), renderWifiManagerTft:418 (T1600), __attribute__:490, renderMenuScreenTft:615 (T1603), renderServerStatsDisplay:700 (T1604), renderLcdWorld:724 (T1605)

### `firmware/minespclone/src/ui/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1539), oledMenuAnimationTick:50 (T1547), ensureOledMenuCanvas:67 (T1549), oledMenuAttachPanel:80 (T1551), oledMenuReattach:95 (T1552), oledMenuPresent:106 (T1553), __attribute__:133, renderOledSpecialScreen:225 (T1558), renderOledMenuScreen:316 (T1560), greyDiffuseRow:332 (T1561), oledGameplayPixelsImpl:349 (T1562), oledGameplayPixels:391 (T1563), OledGameTiming:399, oledGameTimingReport:401 (T1565), renderOledWorld:428 (T1566)

### `firmware/minespclone/src/log/device_log.h` (724 lines)

LogState:7, LogPx1Table:42, logPx1TableName:46 (T559), LogPx1Writer:64, logPx1WriterBytesFor:72 (T563), logPx1WriterBytesOf:77 (T564), logPx1Choose:84 (T566), logPx1FormatBytes:104 (T567), logLimitMaxIndex:124 (T569), logLimitEffective:133 (T570), logLimitBytes:138 (T571), menuLogEnsureDirectory:148 (T576), menuLogWriteFile:155 (T577), menuLogPx1Drain:162 (T578), menuLogRecordWrite:173 (T579), menuLogRecordFlush:181 (T580), menuLogCloseRecorder:189 (T581), menuLogSessionId:209 (T582), menuLogStartSession:218 (T583), menuLogReleasePx1ForWorld:290 (T584), LogUsage:305, menuLogScanUsage:306 (T585), menuLogTrimTo:335 (T586), menuLogRefreshUsage:352 (T587), menuLogPersistRecordSetting:358 (T588), menuLogSetWs:369 (T589), menuLogSaveOptions:381 (T590), menuLogLoadOptions:393 (T591), menuLogLoadRecordSetting:422 (T592), menuLogSetRecording:447 (T593), LogTiming:469, menuLogAppend:471 (T595), menuLogRefreshFiles:511 (T596), menuLogRemoveSessions:564 (T597), LogReader:615, platformLogImpl_P:669 (T610), platformLogImpl:671

### `firmware/minespclone/src/ui/device_player.h` (233 lines)

updatePlayer:7 (T1516)

### `firmware/minespclone/src/log/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20 (T642), Why:31, whyText:32 (T643), Phase:49, Result:51, State:58, Work:73, runConfig:78 (T647), runTableName:84 (T648), resultLine:90 (T649), syntheticLine:96 (T650), cleanup:112 (T652), finish:125 (T653), start:149 (T654), stepSource:173 (T656), openRun:208 (T657), timedWrite:237 (T658), encodeAndWrite:243 (T659), endRun:252 (T660), reportRun:265 (T661), stepRun:297 (T662), stepVerify:316 (T663), service:339 (T664)

### `firmware/minespclone/src/oled/grey_spi.h` (306 lines)

oled2:3, spiWiring:20 (T1085), spiAvailable:28 (T1087), transportForBoard:34 (T1088), transportName:41 (T1091), transportTag:45 (T1092), planesOf:49 (T1093), drawPlanes:57 (T1095), cyclesPerUs:64 (T1099), nowCycles:71 (T1100), spiLoad:82 (T1101), spiPump:95 (T1104), spiTimerIsr:105 (T1105), spiWaitIdle:112 (T1106), spiSendRaw:113 (T1115), spiOpen:117 (T1110), spiAsyncStop:132 (T1112), spiClose:141 (T1111), spiPrepare:152 (T1108), spiAsyncStart:156 (T1113), spiSendAll:165 (T1114), spiWaitOne:189, spiQueue:194, spiRun:238, spiTask:258

### `firmware/minespclone/src/oled/grey_i2s.h` (235 lines)

oled2:3, SlcItem:17, i2sFill:32 (T928), i2sIsr:48 (T929), i2sSetDividers:61 (T930), i2sDmaStart:69 (T931), i2sDmaStop:85 (T932), i2sProbeBit:92 (T934), i2sOpen:117 (T938), i2sWaitSent:170 (T935), i2sSendRaw:174 (T943), i2sAsyncStop:184 (T940), i2sClose:192 (T939), i2sPrepareStream:205 (T936), i2sAsyncStart:208 (T941), i2sSendAll:215 (T942)

### `firmware/minespclone/src/oled/grey_session.h` (499 lines)

oled2:3, i2cCommands:14 (T972), hudPages:24 (T973), buildStreams:34 (T976), sendSetup:94 (T977), hudChanged:122 (T982), heapPlaneBytes:132 (T983), heapDmaBytes:139 (T985), freeBuffers:149 (T989), panelAcks:162 (T990), sessionStart:176 (T991), sessionStop:281 (T993), sessionBegin:299 (T994), sessionEnd:305 (T995), holdUntil:314 (T996), present:323 (T997), updateRate:407 (T998), gameplayHeapReserve:423 (T999), settingsLoad:452 (T1000), settingsSave:486 (T1001)

### `firmware/minespclone/src/oled/grey_demo.h` (362 lines)

oled2:3, DemoState:8, probeStop:27 (T892), probeStart:41 (T893), probeService:68 (T894), gameWorldEnd:89 (T896), gameWorldBegin:94 (T897), drawBodyText:138 (T898), gameBody:145 (T899), demoDrawInto:170 (T900), drawPrompt:194 (T902), demoStart:221 (T904), demoExit:235 (T905), demoApply:245 (T906), labLogRow:283 (T907), demoInput:288 (T908), service:337 (T909)

### `firmware/minespclone/src/oled/phase_encoder.h` (211 lines)

oled2:4, copyP:7 (T1139), appendP:14 (T1140), FlashText:20 (T1141), pairOf:30 (T1144), phasesFor:38 (T1148), phaseTiming:42 (T1149), PhaseWriter:66, phaseHold:95 (T1157), tablesInit:100 (T1165), expandByte:112 (T1166), buildCommands:117 (T1167), buildHead:130 (T1168), buildDataHead:142 (T1169), buildPageHeader:164 (T1170), buildHeadCommands:174 (T1171), buildTail:183 (T1172), mirrorByteAt:192 (T1174), planeByte:196 (T1175), mirrorPlane:202 (T1176)

### `firmware/minespclone/src/oled/plane_stream.h` (273 lines)

oled2:4, PlaneStream:25, ChunkPrefetch:146, levelOf:155 (T1187), Planes:163, Demo:175, drawDemoBody:182 (T1195), drawHud:239 (T1196)

### `firmware/minespclone/src/oled/grey_settings.h` (472 lines)

oled2:4, Transport:10, FastFamily:11, transportForFamily:17 (T1009), transportFromBits:27 (T1011), WriteMode:54, Settings:55, i2cClockHz:105 (T1015), spiClockIndexFor:110 (T1016), i2sSclHzFor:120 (T1017), i2cClockTop:132 (T1018), transportSclHz:137 (T1019), MuxMode:153, muxHoldStep:161 (T1020), settingsDefault:175 (T1021), planeTimeStep:198 (T1024), planeT10Of:215 (T1025), planeTimeOwn:220 (T1027), planeTimeStepOf:225 (T1028), muxHighOf:232 (T1029), muxHighCut:236 (T1030), muxHighMixed:240 (T1031), muxHighMax:244 (T1032), muxHighMin:249 (T1033), offsetAdjUsed:259 (T1035), startAdjUsed:263 (T1036), planeMapPerPlane:269 (T1039), lowMuxCommands:290 (T1044), lowStartLine:298 (T1045), planeOffset:311 (T1047), planeStartLine:315 (T1048), lowRestoreCommands:324 (T1049), planeMuxCommands:334 (T1050), startLineDelayUs:351 (T1051), releasePage:360 (T1052), parkwGapUs:366 (T1053), parkwShowUs:373 (T1054), startLineWaitUs:382 (T1056), settingsClamp:388 (T1057), setupCommands:413 (T1058), ssd1306CommandLen:430 (T1059), setupChunkLen:439 (T1060), sessionCommands:448 (T1061), refreshEstimateHz:456 (T1062), showMaskFor:465 (T1064)

### `firmware/minespclone/src/oled/grey_rows.h` (258 lines)

oled2:4, Row:6, PageItem:17, rowOpenTarget:26 (T953), rowVisible:33 (T954), rowStep:44 (T955), planeTimeText:50 (T956), hzShort:56 (T957), rowText:63 (T958), Change:180, rowRepeats:182 (T959), rowAdjust:188 (T961)

### `firmware/minespclone/src/oled/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121 (T1131), slotOfPulse:134 (T1132), probeLag:155 (T1133), Dividers:164, dividersFor:166 (T1134), idleFramesFor:179 (T1135)

### `firmware/minespclone/src/app/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269 (T280), checksumWords:304 (T290), stageNameP:317 (T291), stageName:429 (T292), storageOperationNameP:435 (T293), storageOperationName:456 (T294), storageContextNameP:462 (T295), storageContextName:487 (T296), storagePathHash:493 (T297), writeStorageOperationRecord:503 (T300), beginStorageOperation:512 (T301), endStorageOperation:537 (T302), readStorageOperationRecord:545 (T303), readBreadcrumb:554 (T304), readCrashRecord:562 (T305), readHeapSnapshotAt:573 (T306), readHeapSnapshot:581 (T307), readAdminPreHeapSnapshot:585 (T308), readAdminPostHeapSnapshot:589 (T309), readContStackSnapshot:593 (T310), contStackProbeIndex:600 (T311), recordContStackProbe:611 (T312), recordSplashHeapSnapshot:659 (T313), recordAdminHeapSnapshot:693 (T314), storeStage:721 (T315), stageForAppState:745 (T319), trackAppState:768 (T320), beginBoot:775 (T321), custom_crash_callback:892 (T322), setStorageContext:1021 (T298), setStage:1025 (T316), setStageQuiet:1026 (T317)

### `firmware/minespclone/src/oled/device_oled_menu.h` (465 lines)

pixel:41 (T818), OledMenuCanvas:42 (T821), OledMenuItem:51, oledMenuFontPixel:317 (T849), renderOledMenu:325 (T850), oledMarqueeOverflowPx:402 (T851), oledMarqueeScrollPx:406 (T852), OledMarqueeState:411, oledMarqueeReset:417 (T853), oledMarqueeTick:421 (T854), oledMenuSplitDescription:443 (T855)

### `firmware/minespclone/src/ui/menu_console.h` (269 lines)

MenuConsole:10 (T1678)

### `firmware/minespclone/src/ui/menu_database.h` (269 lines)

MenuPageId:21, MenuItemId:47, MenuAction:193, MenuParamType:201, MenuActionParam:214, MenuDescriptor:221, menuDatabaseRead:232 (T1707), menuDatabaseReadChar:243 (T1708), menuDatabaseReadU16:251 (T1709), menuDatabaseIdValid:266 (T1711)

### `firmware/minespclone/src/ui/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1617), font_resetClip:55 (T1618), font_load:61 (T1619), isPointerInFlash:86 (T1622), __attribute__:93, font_drawfunc:103 (T1625), font_draw:110 (T1626), font_text:221 (T1627), font_drawargs:231, font_string:252 (T1629), font_motionargs:258, font_string_motion:281 (T1632), font_width:295 (T1633)

### `firmware/minespclone/src/net/device_files.h` (988 lines)

filesPathOk:34 (T721), filesParam:49 (T722), filesNumParam:54 (T723), filesGate:67 (T724), filesJsonName:82 (T725), filesApiList:96 (T726), filesApiStat:156 (T727), filesApiRead:171 (T728), filesIsActiveLogUnder:211 (T731), filesIsDir:218 (T732), FilesOp:230, filesTreeSize:234 (T735), filesFirstChild:253 (T736), filesRemoveTree:269 (T737), filesCopyFile:279 (T738), filesCopyTree:298 (T739), filesServiceOps:323 (T740), filesReplyJson:351 (T741), filesApiOp:356 (T742), filesApiOpStatus:392 (T743), filesApiLogFlush:401 (T744), FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535 (T752), FilesUpload:558, filesUploadDrop:577 (T757), filesUploadBlock:583 (T758), filesUploadBody:601 (T759), filesApiUpload:651 (T760), filesApiDownload:676 (T761), px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974 (T762)

### `firmware/minespclone/src/net/server.h` (936 lines)

NetState:38, netPortalApply:45 (T780), netPortalService:65 (T781), WsControlState:73, netPortalForeignHost:97 (T784), netPortalLanding:108 (T785), sendSerialRaw:249, sendCmd:250, updateConsoleStatus:251, disconnectSerial:257, connectSerial:265, remoteLog:291, remoteRenderLog:292, remoteConsoleMaxWidth:298, setRemoteConsoleWidth:299, setRemoteConsoleOpen:300, endRemoteConsoleResize:304, pushKeys:315, sendRemoteKeyMask:316, selBlk:318, connectWS:323, resetJoy:409, joystickMove:410, bindHold:414, bindTap:417, addPreset:463, cameraCmd:478, restoreCamera:483, cameraResult:488, benchSelect:496, nextBench:497, runBench:506, stopBench:515, copyBench:516, benchResult:517, applyWifiConfig:523 (T786), pollWifiStatusAsync:585 (T787), AdminCommand:657, AdminState:659, serviceAdmin:667 (T790), adminSeed:716 (T793), adminRoutes:720 (T794), MscRouter:736, onAsyncWsEvent:754 (T800), initWifiAndWebSocket:867 (T801), broadcastTelemetry:898 (T802)

### `platforms/nosdk32/nosdk32_boot.c` (735 lines)

read_ccount:126, nosdk_cycles:145, nosdk_micros:152, nosdk_millis:157, nosdk_delay_us:162, nosdk_delay_ms:167, nosdk_yield:171, nosdk_uart_putc:176, nosdk_uart_write:185, nosdk_uart_available:189, nosdk_uart_read:197, nosdk_pin_mode:207, nosdk_digital_write:223, nosdk_digital_read:238, nosdk32_vspi_wait:250, nosdk32_vspi_init:256, nosdk32_vspi_write_bytes:289, nosdk32_vspi_write_byte:315, nosdk_flash_read:320, nosdk_flash_write:329, nosdk_flash_erase_sector:338, nosdk_restart:347, reg_set_field:361, nosdk32_xtal_mhz:365, nosdk32_cpu_mhz_from_regs:372, nosdk32_set_cpu_pll:387, nosdk32_clock_init:446, nosdk32_partitions_init:478, heap_init:524, malloc:534, free:555, calloc:569, realloc:576, nosdk_heap_total:588, nosdk_free_heap:592, nosdk_max_free_block:598, call_start_cpu0:605, nosdk_flash_write_sector:659, _reent:668, pthread_setcancelstate:674, _write_r:686, _read_r:696, _close_r:701, _lseek_r:706, _fstat_r:711, _getpid_r:720, _kill_r:725, _exit:730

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

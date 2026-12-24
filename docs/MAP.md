# Code map

Generated 2026-12-24 14:25:53 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `7520326dc8af` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| Menus (TFT/OLED) | device_ui.h: menuBuildItems, handleMenuAction; device_ui_tft.h: renderMenuScreenTft; device_ui_oled.h: renderOledMenuScreen; menu_database.h for IDs |
| Menu log / console on device | device_log.h: menuLog* recorder, LogReader, platformLogImpl; device_ui.h: saved-log viewer; device_ui_tft.h: menuRenderConsole; menu_console.h |
| Wi-Fi setup | device_ui.h: wifiManager* logic; device_ui_tft.h / device_ui_oled.h: its screens; server.h: applyWifiConfig, initWifiAndWebSocket |
| Web server, WebSocket, admin | server.h: adminRoutes, onAsyncWsEvent, serviceAdmin, broadcastTelemetry |
| Crash / heap / stack diagnostics | device_diagnostics.h |
| File access on ESP | device_platform.h: platformOpen ... platformVisitRegionFiles |
| WASM exports and lab diagnostics | engine/simulator.cpp: lab* functions |
| Browser scene import/export | web/scene.js: SceneCodec (fromLegacy, encode, decode, namedKeys) |
| Map inspector | web/map.js, web/map.html |
| menu behaviour (pages, items, Select/adjust) | device_ui.h: menuBuildItems, menuTftItemIdForIndex, handleMenuAction; pinned by tests/ui/golden/menu_snapshot.txt (TFT) and menu_snapshot_oled.txt (OLED) |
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
| `firmware/minespclone/src/core/types.h` | 13574 | 305 | Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta. |
| `firmware/minespclone/src/core/noise.h` | 1606 | 33 | Deterministic hashing and 2D/3D noise. |
| `firmware/minespclone/src/core/codec.h` | 4401 | 53 | R55 record framing and FNV-style checksum. |
| `firmware/minespclone/src/core/engine_state.h` | 3432 | 100 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/src/core/engine_config.h` | 1545 | 50 | Compile-time limits and defaults. |
| `firmware/minespclone/src/core/engine.h` | 596 | 24 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/src/world/generator.h` | 17058 | 327 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/src/world/world.h` | 136574 | 2702 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/src/world/region.h` | 29732 | 516 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/src/world/storage.h` | 44784 | 853 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/src/world/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/src/world/physics.h` | 7269 | 155 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/src/render/renderer.h` | 134189 | 2595 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/src/app/device_platform.h` | 34097 | 751 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/src/app/device_session.h` | 23084 | 408 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/src/app/device_app.h` | 23319 | 491 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/src/ui/device_ui.h` | 117095 | 2378 | Shared UI (V63cs): menu model and settings, Wi-Fi manager logic, input, page changes, splash, frame dispatch; includes the files below. |
| `firmware/minespclone/src/ui/device_ui_tft.h` | 36949 | 742 | ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD. |
| `firmware/minespclone/src/ui/device_ui_oled.h` | 26961 | 512 | SSD1306 drawing (V63cs): menu canvas/panel/preview, special screens, menu screen, OLED-only gameplay. |
| `firmware/minespclone/src/log/device_log.h` | 35608 | 719 | Session-log recorder (V63cs): Log to Flash state, PX1 writer, sessions, trimming, options, LogReader, platformLogImpl. |
| `firmware/minespclone/src/ui/device_player.h` | 9590 | 233 | Gameplay input to engineStepPhysics (V63cs). |
| `firmware/minespclone/src/log/device_px1_bench.h` | 17312 | 350 | Experimental > Benchmark PX1-K: every log option timed on the device, results in /logs/px1bench.txt (V63dk). |
| `firmware/minespclone/src/oled/device_oled_2bit.h` | 3696 | 68 | Experimental > OLED Special Mode: grey-mode settings (saved/live) and declarations used by the menu (V63dz/V63ea). |
| `firmware/minespclone/src/oled/device_oled_2bit_impl.h` | 2917 | 53 | Includes grey_spi.h, grey_i2s.h, grey_session.h, grey_demo.h. OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) / I2S / I2S Async (SLC DMA) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea). |
| `firmware/minespclone/src/oled/grey_spi.h` | 15427 | 306 | OLED grey piece of device_oled_2bit_impl.h (Refactor v2 Phase 4): wiring, session globals, SPI FIFO + Timer1 and ESP32 DMA transports. |
| `firmware/minespclone/src/oled/grey_i2s.h` | 12133 | 235 | OLED grey piece of device_oled_2bit_impl.h: I2S + SLC DMA transport (ESP8266). |
| `firmware/minespclone/src/oled/grey_session.h` | 31747 | 499 | OLED grey piece of device_oled_2bit_impl.h: transport dispatch, panel commands, streams, session start/stop, present, /oled2.cfg. |
| `firmware/minespclone/src/oled/grey_demo.h` | 19519 | 358 | OLED grey piece of device_oled_2bit_impl.h: SPI probe, gameplay body, tuning demo and lab. |
| `firmware/minespclone/src/oled/oled_2bit_core.h` | 2287 | 46 | OLED grey core (V63ea, host-tested): shared preamble; includes the four pieces below in order. |
| `firmware/minespclone/src/oled/phase_encoder.h` | 13902 | 211 | OLED grey core piece: FlashText helpers and the I2C phase encoder for the SPI FIFO. |
| `firmware/minespclone/src/oled/plane_stream.h` | 18452 | 273 | OLED grey core piece: PlaneStream, ChunkPrefetch, levels, demo drawing, HUD, SPI probe. |
| `firmware/minespclone/src/oled/grey_settings.h` | 33490 | 472 | OLED grey core piece: Transport, Settings, mux, plane time, clamp, session commands. |
| `firmware/minespclone/src/oled/grey_rows.h` | 19803 | 258 | OLED grey core piece: settings Row/PageItem, rowText, rowAdjust. |
| `firmware/minespclone/src/oled/esp8266_slc_i2s_regs.h` | 2961 | 81 | SLC DMA + I2S register macros, SLC IRQ and audio-clock enable for the bare-metal nosdk8266 / nonos8266 I2S OLED transports (VNEXT). |
| `firmware/minespclone/src/oled/oled_2bit_i2s.h` | 11225 | 187 | OLED grey over the ESP8266 I2S transmitter: phase stream -> one 32-bit word per SCL cycle (WS = SCL, DOUT = SDA), slot map + calibration, I2S dividers (VNEXT, host-tested). |
| `firmware/minespclone/src/app/device_diagnostics.h` | 50211 | 1062 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/src/app/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/src/ui/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/src/oled/device_oled_menu.h` | 20005 | 465 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/src/oled/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/src/ui/device_ui_keyboard_renderer.h` | 6030 | 130 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/src/ui/menu_console.h` | 10555 | 269 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/src/ui/menu_database.h` | 9265 | 269 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/src/ui/menu_tft_descriptions.h` | 41177 | 374 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/src/ui/fonts.h` | 10338 | 305 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/src/net/device_files.h` | 64582 | 988 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/src/net/server.h` | 64946 | 927 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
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
| `web/scene.js` | 20948 | 112 | SceneCodec: portable scene encode/decode, legacy import/export, archives. |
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

fieldSeed:17 (T2095), riverDistance:25 (T2096), coastInfluence:35 (T2101), desertSuitability:40 (T2102), climateAt:48 (T2103), riverAvailability:59 (T2104), carveRegionalRiver:68 (T2105), terrainHeight:80 (T2107), shoreType:131 (T2108), terrainCave:153 (T2109), generateTrees:164 (T2113), cactusAllowed:202 (T2114), cactusHeightAt:208 (T2115), generateCacti:216 (T2116), LavaChamber:244, terrainLavaChamber:245 (T2117), terrainLavaMaterial:268 (T2118), generateSubchunk:277 (T2119), applyWorldPreset:320 (T2120)

### `firmware/minespclone/src/world/world.h` (2702 lines)

WorldPoolPlacement:55, worldPsramFreeBytes:59 (T2366), worldPsramLargestBlock:66 (T2367), worldNowMs:85 (T2370), DirtySaveBatch:102, dirtyBatchEdited:108 (T2373), worldFreeHeap:118 (T2374), StreamStats:130, PoolRecentEviction:165, worldPoolRecordPhysicsRequest:186 (T2390), worldPoolSlotRecentlyRequestedByPhysics:194 (T2392), worldPlayerProtectionBounds:206 (T2394), worldSubChunkProtectsPlayer:225 (T2395), worldPoolDiagResetWindow:240 (T2396), worldPoolDiagReset:244 (T2397), worldPoolDiagRecordLoad:251 (T2398), worldPoolDiagRecordEviction:268 (T2399), WorldStallKind:278, worldStallNote:283 (T2403), worldStallReport:291 (T2404), worldPoolDiagReport:302 (T2405), poolTake:326 (T2408), poolRelease:341 (T2409), poolSplitSlots:347 (T2411), poolHalfFree:354 (T2413), poolHalfTake:360 (T2414), poolHalfRelease:377 (T2415), poolResetFree:388 (T2416), poolHalfBytes:421 (T2428), __attribute__:424, subchunkGetVoxel:437 (T2430), subchunkSetVoxelRaw:442 (T2432), subchunkRebuildPyramid:448 (T2433), rawVoxelAt:452 (T2434), subchunkRebuildPyramidRaw:458 (T2435), subchunkUnpack:475 (T2436), subchunkMatchesRaw:483 (T2437), rawKinds:488 (T2438), subchunkStore:502 (T2439), poolReleaseSub:535 (T2440), poolTakeFor:542 (T2442), worldHalfCodecEnabled:560 (T2446), inlineSlabEncode:564 (T2447), inlineSlabVoxel:567 (T2448), inlineSlabMask:570 (T2449), inlineSlabFind:573 (T2450), chunkWriteInline:587 (T2451), alignas:590, binaryStoreFrom:599 (T2452), binaryStore:608 (T2453), binaryVoxel:612 (T2454), binaryVertical:617 (T2455), chunkHalf:622 (T2456), binaryHalf:625 (T2457), chunkBinary:628 (T2458), chunkFull:631 (T2459), chunkVoxel:634 (T2460), chunkYMask:639 (T2461), chunkVertical:643 (T2462), chunkCoarse:647 (T2463), chunkExtended:656 (T2464), chunkUnpack:659 (T2465), chunkMatchesRaw:672 (T2466), chunkBumpRevision:680 (T2467), chunkWriteBinary:688 (T2469), chunkChooseHalf:695 (T2470), chunkTakeRecord:700 (T2471), chunkReleaseRecord:716 (T2472), chunkReplaceRecord:724 (T2473), chunkColumnDirty:784 (T2476), chunkColumnNonempty:787 (T2477), chunkFailByte:813 (T2484), chunkFailSet:821 (T2486), chunkFailClear:831 (T2487), chunkFailDropColumn:838 (T2488), chunkVictimBlock:842 (T2490), chunkVictimExpire:847 (T2491), chunkFailResetAll:852 (T2492), worldLoadProbe:859, worldStreamStatsReport:869 (T2493), worldPrintChunksStatus:897 (T2494), worldCommandTokenEq:938 (T2495), worldPrintCommandHelp:953 (T2496), worldHandleConsoleCommand:976 (T2497), rebuildRenderYBounds:1090 (T2498), worldGetVoxel:1114 (T2499), worldSubChunkResidency:1135 (T2500), worldSubChunkIsKnown:1142 (T2501), worldSetVoxel:1149 (T2502), worldShiftLineLo:1209 (T2503), worldShiftLineHi:1213 (T2504), WorldRegionLogEntry:1221, worldRegionFileBytes:1224 (T2507), worldLogRegionAccess:1229 (T2508), worldLogSlotEvent:1249 (T2509), releaseWorldMemoryAfterSave:1259 (T2511), subchunkDistSq3D:1276 (T2512), unloadSubChunk:1284 (T2513), LoadResult:1304, worldCommitGenerated:1321 (T2514), GenJobState:1359, GenJob:1360, GenStats:1370, genJobFind:1373, genQueueFull:1380, genJobSubmit:1386, genJobRunOne:1402, worldGenJobsReset:1422, worldGenStatsReport:1434, worldGenCommit:1441, loadSubChunkResult:1486 (T2516), loadSubChunkResultImpl:1496 (T2517), loadSingleSubChunk:1614 (T2518), worldPreloadSpawnArea:1633 (T2523), evictFarthestSubChunk:1754 (T2524), worldHeapLowWarn:1815 (T2525), streamRetryOneFailed:1831 (T2526), StreamOrder:1873, resNearRadius:1881 (T2527), streamOrderPrepare:1887 (T2528), streamOrderClass:1930 (T2529), evictForLoad:1970 (T2530), update3DChunkStreamingImpl:2036 (T2531), update3DChunkStreaming:2198 (T2532), update3DChunkStreamingTick:2206 (T2533), worldPoolWindowLimit:2221 (T2534), worldInternalAllocate:2226 (T2535), tryAllocatePoolBuffer:2233 (T2536), worldWindowBytes:2256 (T2537), worldAllocateWindow:2267 (T2538), worldFreeWindow:2274 (T2539), worldInstallWindow:2281 (T2540), worldReleaseWindow:2294 (T2541), WorldViewDistance:2307, worldApplyViewDistance:2314 (T2542), WorldViewPlan:2339, worldPlanViewDistance:2345 (T2543), worldAllocationFailed:2370 (T2544), resetPoolAndGrid:2378 (T2545), worldRegrowPoolForSpawn:2517 (T2546), worldPreloadSpawnWithRetry:2529 (T2547), initNewWorld:2539 (T2548), continueSavedWorld:2593 (T2549), shiftWorldRingImpl:2651 (T2550), shiftWorldRing:2695 (T2551)

### `firmware/minespclone/src/world/region.h` (516 lines)

regionstore:7, path:13 (T2131), parseRegionPath:18 (T2133), CacheEntry:44, CacheStats:47, resizeCache:59 (T2142), RegionReadScratch:83, RegionScratchLock:87 (T2153), CompactWorkspace:100, CompactWorkspaceLease:111 (T2156), indexDirty:126 (T2159), dirtyLookup:166 (T2160), ScanSource:176, ScanStatus:179, ScanInfo:180, scanDetailedImpl:181 (T2164), scanDetailed:204 (T2166), snapshotMapStatuses:211 (T2168), mapFileStatuses:227 (T2169), mapRecordStatus:240 (T2170), compact:248 (T2178), appendFailName:253 (T2174), append:258 (T2175), compactColumnMaskFromTable:289 (T2177), DirtyCountContext:377, countDirtyVisitor:378 (T2179), NearestDirtyContext:382, nearestDirtyVisitor:383 (T2181), nextDirtyNearest:391 (T2182), DirtyRegionRef:398, regionDistanceSquared:399 (T2183), dirtyRegionLess:405 (T2184), dirtyRegionSiftDown:411 (T2185), sortDirtyRegionRefs:419 (T2186), DirtyRegionCollectContext:426, collectDirtyRegionVisitor:427 (T2187), compactOneRegion:433 (T2188), compactWorld:447 (T2189)

### `firmware/minespclone/src/world/storage.h` (853 lines)

getMetaFilePath:17 (T2294), refreshSavedWorldFlag:21 (T2295), PendingVerify:35, saveBytesChecksum:40 (T2297), saveEnterFlashFull:64 (T2306), saveFlashGate:75 (T2307), saveLogFsUsage:92 (T2308), saveClearDirty:101 (T2309), saveOneDirtySubChunk:112 (T2310), saveColumnIfDirty:218 (T2311), verifyPendingSave:238 (T2314), saveQueueEdgeColumn:280 (T2315), serviceDirtySaveQueue:302 (T2316), SaveDiscoveryContext:391, saveDiscoveryVisitor:396 (T2320), saveProgressDraw:406 (T2321), saveProgressPaintChunkColumn:414 (T2322), SaveMapBuildContext:419, saveMapBuildVisitor:420 (T2323), saveProgressRefresh:451 (T2324), saveMapPaintRegionRecords:471 (T2325), saveCompactionProgress:481 (T2326), saveShouldStopCompaction:522 (T2327), writeSavedWorldMetaAtomic:527 (T2328), saveFullWorldStateToFlash:564 (T2329), saveFullWorldStateToFlashImpl:572 (T2330), deleteSavedWorldSlot:757 (T2331), SavedMetaStatus:768, inspectSavedWorldMeta:769 (T2332), readSavedWorldMetaCandidate:784 (T2333), readSavedWorldMeta:787 (T2334), finishTallMetaRecovery:831 (T2335), readStoredSubchunk:844 (T2336)

### `firmware/minespclone/src/world/physics.h` (155 lines)

engineStepPhysics:3 (T2124)

### `firmware/minespclone/src/render/renderer.h` (2595 lines)

RenderProf:8, AtlasByteRow:19, AtlasTable:25, AtlasIndexSequence:31, AtlasMakeIndexSequence:33, atlasGrassGreen:37 (T1301), atlasDirtBase:40 (T1302), atlasIntegerSqrt:43 (T1303), atlasWoodRing:47 (T1305), atlasWoodTopPixel:51 (T1306), atlasGlassPixel:59 (T1308), atlasCactusSidePixel:65 (T1309), atlasCactusTopPixel:68 (T1310), atlasLavaPixel:73 (T1311), atlasSidePixel:76 (T1312), atlasTopPixel:94 (T1313), texelCacheReset:157 (T1324), texelCacheApply:162 (T1325), __attribute__:183, nightSkyColor:223 (T1329), skyColor:226 (T1330), renderSky:230 (T1331), cloudCoarse:256 (T1335), cloudFine:261 (T1336), cloudMapRow:267 (T1337), CloudMap:271, cloudRgb565:281 (T1342), cloudChannel:284 (T1343), cloudFadeEntry:287 (T1344), CloudFade:291, cloudDriftStep:304 (T1351), cloudFrameSetup:311 (T1353), renderPixels:419 (T1364), renderPixelsClose:423 (T1365), rgb565:430 (T1366), rebuildRenderPalette:455 (T1368), setSkyNight:467 (T1369), initTexturesAndPalette:472 (T1370), hddaEmptySize:505 (T1371), hddaChunkEmptySize:516 (T1372), CubeExit:535, cubeCount8:536 (T1373), cubeExit8:544 (T1374), cubeAdvance:562 (T1375), hddaSkipCube:569 (T1376), blendSkyFog:631 (T1377), traceRaySpecialized:688 (T1383), traceCrosshairRay:885 (T1384), renderRowStart:911 (T1387), SweepRows:1019, sweepBankRange:1035 (T1399), sweepOccupancy:1038 (T1400), sweepUnknown:1042 (T1401), reciprocalRefine:1068 (T1402), reciprocalNoDiv:1075 (T1403), sweepDelta:1092 (T1404), sweepShadePal:1111 (T1405), sweepShade:1121 (T1406), sweepAdvance:1131 (T1407), sweepChunkY:1140 (T1408), renderVerticalSweep:1454 (T1410), PlaneScopedCarry:1539, PlaneEdgeHistory:1624, planeEdgeRevision:1658 (T1432), PlaneLaneStorage:1675, PlaneLaneView:1687, planeLaneView:1697 (T1435), releasePlaneLanesSoA:1712 (T1437), preparePlaneLanesSoA:1725 (T1438), PlaneLane:1741, releasePlaneLanesAoS:1754 (T1441), preparePlaneLanesAoS:1761 (T1442), PlaneMask:1775, planeSelectAxis:1788 (T1450), renderPlaneSweepSoA:1803 (T1451), renderPlaneSweepAoS:2161 (T1452), engineRenderViewport:2523 (T1453)

### `firmware/minespclone/src/app/device_platform.h` (751 lines)

platformHeapTraceP:31 (T326), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T329), displayI2cProbe:195 (T335), displayI2cRecover:220 (T336), displayFindOled:236 (T337), displayUsePins:243 (T338), displayReclaimOledPins:251 (T339), displayRestoreSerialRx:263 (T340), displayDetect:271 (T341), platformOledMenuDrawPixel:310 (T342), platformOledMenuClear:319 (T343), platformOledDirectProbe:325 (T344), platformSsd1306Clean:343 (T345), platformBeginSsd1306Menu:352 (T346), platformPresentOledMenu:369 (T347), LGFX_ESP8266_ST7735:379 (T348), platformSaveUiBegin:427, platformSaveUiProgress:429, platformIoProbe:447, platformOpen:455 (T350), platformFileWrite:467 (T351), platformFileRead:473 (T352), platformFileSize:485 (T353), platformFileTruncate:491 (T354), platformFileSeek:504 (T355), platformFileFlush:510 (T356), platformFileClose:515 (T357), platformFinishWrite:520 (T358), platformExists:525 (T359), platformMkdir:531 (T360), platformRemoveDirectory:536 (T361), platformRemove:568 (T362), platformRename:574 (T363), platformNextDirty:580 (T364), platformVisitRegionFiles:603 (T365), platformMaxFreeBlock:627 (T367), platformHeapFragPct:634 (T368), platformIramUsed:647 (T373), platformIramTotal:656 (T374), platformDramStatic:663 (T375), platformHeapTotal:673 (T377), platformFlashChipSize:682 (T378), platformFreeStack:689 (T379), platformYield:700 (T381), platformSavePollCancel:709 (T382), platformLcdPixels:733 (T385), platformPixels:743 (T388)

### `firmware/minespclone/src/app/device_session.h` (408 lines)

AppState:4, BenchCamera:37, deviceSelectRenderer:66 (T413), deviceSetSweepWidth:71 (T414), deviceBenchWidthAllowed:76 (T415), deviceRenderViewport:80 (T416), viewDeviceResolution:101 (T418), viewApplyConfig:119 (T419), viewRequestedPool:128 (T420), viewRemotePoolAllowed:131 (T421), viewSetRemotePool:134 (T422), viewPrepareWorld:141 (T423), viewLogWorldAllocation:151 (T424), viewReadConfig:158 (T425), viewWriteConfig:179 (T426), loadConfig:192 (T427), saveConfig:312 (T428), startWorldFromMenu:348 (T429), stopWorldFromMenu:382 (T430)

### `firmware/minespclone/src/app/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T268), clearCameraInput:116 (T271), handleCameraCommand:121 (T272), appLoop:173 (T273)

### `firmware/minespclone/src/ui/device_ui.h` (2378 lines)

DeviceMenuItem:35, MemDiag:106, memDiagTrack:107 (T1590), memDiagSample:112 (T1591), menuOpenMemDiag:121 (T1594), memDiagTick:129 (T1595), tftNameLinkOk:136 (T1596), tftStatusPageTick:142 (T1599), menuStatusSync:153 (T1600), menuContainsIgnoreCase:183 (T1601), menuLogReadVisualRow:208 (T1603), menuLogCountVisualRows:229 (T1604), menuLogViewRows:255 (T1605), menuLogScrollClamp:261 (T1606), menuLogOpenSaved:269 (T1607), menuLogFetchSavedWindow:281 (T1608), menuAboutLogoSlice:441 (T1611), menuAboutTitle:446 (T1612), menuOpenAbout:449 (T1613), menuSetItem:462 (T1614), menuPageForState:472 (T1615), menuStateForPage:498 (T1616), menuTftItemIdForIndex:524 (T1617), menuSetTftDescription:542 (T1618), menuPx1Hint:551 (T1620), menuPx1BenchHint:589 (T1621), menuPoolCapacity:614 (T1622), menuPoolHint:629 (T1623), menuViewHint:650 (T1624), menuViewLocked:664 (T1625), menuViewSave:671 (T1626), menuWindowBaseFor:681 (T1628), menuAssignTftDescriptions:687 (T1629), menuItemCountForState:718 (T1630), menuRowOfItem:725 (T1631), menuLabelForRow:733 (T1633), MenuInput:752, MenuSetting:753, menuResFeatureFlip:928 (T1683), menuWifiModePick:998 (T1717), menuLogToggleCategory:1071 (T1733), menuLogConvert:1097 (T1751), menuLogPickStart:1102 (T1752), menuLogApplyLimit:1120 (T1759), menuEraseAndRestart:1206 (T1773), menuSettingFor:1431 (T1798), menuBuildItems:1443 (T1799), menuLogSelectionHint:1494 (T1800), menuTitleForState:1542 (T1801), menuRenderDiagFinish:1573 (T1802), wifiManagerStartScan:1591 (T1803), wifiManagerPollScan:1611 (T1804), wifiManagerBeginPassword:1644 (T1805), wifiManagerConnectCandidate:1663 (T1806), wifiKeyboardNavigate:1697 (T1808), wifiKeyboardType:1703 (T1810), wifiManagerKeyboardAction:1707 (T1811), wifiManagerHandleInput:1764 (T1812), drawSplashScreen:1809 (T1813), wifiCaretBlinkTick:1862 (T1814), renderMenuScreen:1880 (T1815), menuEnterPage:1916 (T1816), menuLeavePage:1935 (T1817), menuRunDescriptorAction:1953 (T1818), uiTrace:1964 (T1819), menuRowRepeats:1999 (T1821), menuCursorRepeats:2010 (T1822), menuO2SettingRow:2018 (T1823), handleMenuAction:2045 (T1824), activeSerialKeyMask:2160 (T1827), dispatchSerialRemotePacket:2164 (T1828), updateMenuInput:2227 (T1829), renderFrame:2369 (T1830)

### `firmware/minespclone/src/ui/device_ui_tft.h` (742 lines)

deviceUiDrawText:8 (T1875), deviceUiDrawTextfP:16 (T1876), saveUiColor:31 (T1877), saveUiGeometry:38 (T1878), saveUiDrawTextAndBar:50 (T1879), platformSaveUiBegin:63 (T1881), platformSaveUiProgress:76 (T1882), platformSaveUiClearMap:83 (T1883), platformSaveUiPaintRect:91 (T1884), tftGrassBlock:108 (T1885), menuAboutTitleTft:137 (T1887), menuAboutSpriteTft:144 (T1888), menuLogRenderSavedFile:152 (T1889), menuDescriptionBasicColor:189 (T1890), menuDescriptionIndexedColor:200 (T1891), menuDescriptionApplySgr:212 (T1892), menuTftDescriptionChar:234 (T1893), menuTftNextWordWidth:241 (T1894), menuRenderDescription:265 (T1895), menuRenderConsole:347 (T1896), wifiKeyboardTftText:406 (T1901), wifiKeyboardTftTextWidth:409 (T1902), renderWifiManagerTft:418 (T1904), __attribute__:490, renderMenuScreenTft:615 (T1907), renderServerStatsDisplay:700 (T1908), renderLcdWorld:724 (T1909)

### `firmware/minespclone/src/ui/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1843), oledMenuAnimationTick:50 (T1851), ensureOledMenuCanvas:67 (T1853), oledMenuAttachPanel:80 (T1855), oledMenuReattach:95 (T1856), oledMenuPresent:106 (T1857), __attribute__:133, renderOledSpecialScreen:225 (T1862), renderOledMenuScreen:316 (T1864), greyDiffuseRow:332 (T1865), oledGameplayPixelsImpl:349 (T1866), oledGameplayPixels:391 (T1867), OledGameTiming:399, oledGameTimingReport:401 (T1869), renderOledWorld:428 (T1870)

### `firmware/minespclone/src/log/device_log.h` (719 lines)

LogPx1Table:27, logPx1TableName:31 (T567), LogPx1Writer:50, logPx1WriterBytesFor:58 (T572), logPx1WriterBytesOf:63 (T573), logPx1Choose:70 (T575), logPx1FormatBytes:90 (T576), logLimitMaxIndex:117 (T586), logLimitEffective:126 (T587), logLimitBytes:131 (T588), menuLogEnsureDirectory:141 (T593), menuLogWriteFile:149 (T595), menuLogPx1Drain:156 (T596), menuLogRecordWrite:167 (T597), menuLogRecordFlush:175 (T598), menuLogCloseRecorder:183 (T599), menuLogSessionId:203 (T600), menuLogStartSession:212 (T601), menuLogReleasePx1ForWorld:284 (T602), LogUsage:299, menuLogScanUsage:300 (T603), menuLogTrimTo:329 (T604), menuLogRefreshUsage:346 (T605), menuLogPersistRecordSetting:352 (T606), menuLogSetWs:363 (T607), menuLogSaveOptions:375 (T608), menuLogLoadOptions:387 (T609), menuLogLoadRecordSetting:416 (T610), menuLogSetRecording:441 (T611), LogTiming:463, menuLogAppend:466 (T614), menuLogRefreshFiles:506 (T615), menuLogRemoveSessions:559 (T616), LogReader:610, platformLogImpl_P:664 (T629), platformLogImpl:666

### `firmware/minespclone/src/ui/device_player.h` (233 lines)

updatePlayer:7 (T1536)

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

MenuConsole:10 (T1968)

### `firmware/minespclone/src/ui/menu_database.h` (269 lines)

MenuPageId:21, MenuItemId:47, MenuAction:193, MenuParamType:201, MenuActionParam:214, MenuDescriptor:221, menuDatabaseRead:232 (T1997), menuDatabaseReadChar:243 (T1998), menuDatabaseReadU16:251 (T1999), menuDatabaseIdValid:266 (T2001)

### `firmware/minespclone/src/ui/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1921), font_resetClip:55 (T1922), font_load:61 (T1923), isPointerInFlash:86 (T1926), __attribute__:93, font_drawfunc:103 (T1929), font_draw:110 (T1930), font_text:221 (T1931), font_drawargs:231, font_string:252 (T1933), font_motionargs:258, font_string_motion:281 (T1936), font_width:295 (T1937)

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

### `web/scene.js` (112 lines)

equal:10, b64:11, un64:12, code64:13, uncode64:14, memoryStorage:15, concat:16, transform:17, hash:18, recordHash:19, validateWorld:20, defaults:21, settings:22, readMeta:25, workingHeight:26, writeMeta:27, configure:28, validateRecord:29, snapshotKeys:30, crc32:31, dirtyKeys:34, validateCoord:66, validateRaw:67, sorted:68, fromLegacy:69, recordHeader:82, packRows:83, groupRows:91, unpack:92, xor:93, sparse:94, validateBounds:95, encode:96, binaryArchive:99, decode:100, toLegacy:106, namedKeys:107, downloadArchive:108, camera:109

### `web/lab.js` (37 lines)

createLab:2, mem:4, keys:6, chunkStats:21, chunkRam:22

### `web/ray_inspector.js` (27 lines)

createRayInspector:2, dot:4, axis:6, pos:7, line:11, point:12, screenDraw:13, clip:15, cube:16, rebuild:17, draw:18, pixel:23

### `web/doc.html` (261 lines)

normalizeDocPath:57, resolveRel:65, slugify:76, esc:81, inlineMd:82, fallbackRender:86, flushP:88, closeL:89, postProcess:110, load:133, renderDocTree:164, q:168, highlightSidebar:214, loadDocIndex:227, start:247

### `tests/ui/ui_harness.cpp` (326 lines)

esc:25, StateInfo:30, resetWorld:46, dumpCfg:60, snapshotItems:68, oledSection:90, main:228

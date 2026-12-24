# Code map

Generated 2026-12-24 14:02:46 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `e00dee4db9d2` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/src/oled/device_oled_2bit_impl.h` | 80406 | 1428 | OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) / I2S / I2S Async (SLC DMA) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea). |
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

fieldSeed:17 (T2086), riverDistance:25 (T2087), coastInfluence:35 (T2092), desertSuitability:40 (T2093), climateAt:48 (T2094), riverAvailability:59 (T2095), carveRegionalRiver:68 (T2096), terrainHeight:80 (T2098), shoreType:131 (T2099), terrainCave:153 (T2100), generateTrees:164 (T2104), cactusAllowed:202 (T2105), cactusHeightAt:208 (T2106), generateCacti:216 (T2107), LavaChamber:244, terrainLavaChamber:245 (T2108), terrainLavaMaterial:268 (T2109), generateSubchunk:277 (T2110), applyWorldPreset:320 (T2111)

### `firmware/minespclone/src/world/world.h` (2702 lines)

WorldPoolPlacement:55, worldPsramFreeBytes:59 (T2357), worldPsramLargestBlock:66 (T2358), worldNowMs:85 (T2361), DirtySaveBatch:102, dirtyBatchEdited:108 (T2364), worldFreeHeap:118 (T2365), StreamStats:130, PoolRecentEviction:165, worldPoolRecordPhysicsRequest:186 (T2381), worldPoolSlotRecentlyRequestedByPhysics:194 (T2383), worldPlayerProtectionBounds:206 (T2385), worldSubChunkProtectsPlayer:225 (T2386), worldPoolDiagResetWindow:240 (T2387), worldPoolDiagReset:244 (T2388), worldPoolDiagRecordLoad:251 (T2389), worldPoolDiagRecordEviction:268 (T2390), WorldStallKind:278, worldStallNote:283 (T2394), worldStallReport:291 (T2395), worldPoolDiagReport:302 (T2396), poolTake:326 (T2399), poolRelease:341 (T2400), poolSplitSlots:347 (T2402), poolHalfFree:354 (T2404), poolHalfTake:360 (T2405), poolHalfRelease:377 (T2406), poolResetFree:388 (T2407), poolHalfBytes:421 (T2419), __attribute__:424, subchunkGetVoxel:437 (T2421), subchunkSetVoxelRaw:442 (T2423), subchunkRebuildPyramid:448 (T2424), rawVoxelAt:452 (T2425), subchunkRebuildPyramidRaw:458 (T2426), subchunkUnpack:475 (T2427), subchunkMatchesRaw:483 (T2428), rawKinds:488 (T2429), subchunkStore:502 (T2430), poolReleaseSub:535 (T2431), poolTakeFor:542 (T2433), worldHalfCodecEnabled:560 (T2437), inlineSlabEncode:564 (T2438), inlineSlabVoxel:567 (T2439), inlineSlabMask:570 (T2440), inlineSlabFind:573 (T2441), chunkWriteInline:587 (T2442), alignas:590, binaryStoreFrom:599 (T2443), binaryStore:608 (T2444), binaryVoxel:612 (T2445), binaryVertical:617 (T2446), chunkHalf:622 (T2447), binaryHalf:625 (T2448), chunkBinary:628 (T2449), chunkFull:631 (T2450), chunkVoxel:634 (T2451), chunkYMask:639 (T2452), chunkVertical:643 (T2453), chunkCoarse:647 (T2454), chunkExtended:656 (T2455), chunkUnpack:659 (T2456), chunkMatchesRaw:672 (T2457), chunkBumpRevision:680 (T2458), chunkWriteBinary:688 (T2460), chunkChooseHalf:695 (T2461), chunkTakeRecord:700 (T2462), chunkReleaseRecord:716 (T2463), chunkReplaceRecord:724 (T2464), chunkColumnDirty:784 (T2467), chunkColumnNonempty:787 (T2468), chunkFailByte:813 (T2475), chunkFailSet:821 (T2477), chunkFailClear:831 (T2478), chunkFailDropColumn:838 (T2479), chunkVictimBlock:842 (T2481), chunkVictimExpire:847 (T2482), chunkFailResetAll:852 (T2483), worldLoadProbe:859, worldStreamStatsReport:869 (T2484), worldPrintChunksStatus:897 (T2485), worldCommandTokenEq:938 (T2486), worldPrintCommandHelp:953 (T2487), worldHandleConsoleCommand:976 (T2488), rebuildRenderYBounds:1090 (T2489), worldGetVoxel:1114 (T2490), worldSubChunkResidency:1135 (T2491), worldSubChunkIsKnown:1142 (T2492), worldSetVoxel:1149 (T2493), worldShiftLineLo:1209 (T2494), worldShiftLineHi:1213 (T2495), WorldRegionLogEntry:1221, worldRegionFileBytes:1224 (T2498), worldLogRegionAccess:1229 (T2499), worldLogSlotEvent:1249 (T2500), releaseWorldMemoryAfterSave:1259 (T2502), subchunkDistSq3D:1276 (T2503), unloadSubChunk:1284 (T2504), LoadResult:1304, worldCommitGenerated:1321 (T2505), GenJobState:1359, GenJob:1360, GenStats:1370, genJobFind:1373, genQueueFull:1380, genJobSubmit:1386, genJobRunOne:1402, worldGenJobsReset:1422, worldGenStatsReport:1434, worldGenCommit:1441, loadSubChunkResult:1486 (T2507), loadSubChunkResultImpl:1496 (T2508), loadSingleSubChunk:1614 (T2509), worldPreloadSpawnArea:1633 (T2514), evictFarthestSubChunk:1754 (T2515), worldHeapLowWarn:1815 (T2516), streamRetryOneFailed:1831 (T2517), StreamOrder:1873, resNearRadius:1881 (T2518), streamOrderPrepare:1887 (T2519), streamOrderClass:1930 (T2520), evictForLoad:1970 (T2521), update3DChunkStreamingImpl:2036 (T2522), update3DChunkStreaming:2198 (T2523), update3DChunkStreamingTick:2206 (T2524), worldPoolWindowLimit:2221 (T2525), worldInternalAllocate:2226 (T2526), tryAllocatePoolBuffer:2233 (T2527), worldWindowBytes:2256 (T2528), worldAllocateWindow:2267 (T2529), worldFreeWindow:2274 (T2530), worldInstallWindow:2281 (T2531), worldReleaseWindow:2294 (T2532), WorldViewDistance:2307, worldApplyViewDistance:2314 (T2533), WorldViewPlan:2339, worldPlanViewDistance:2345 (T2534), worldAllocationFailed:2370 (T2535), resetPoolAndGrid:2378 (T2536), worldRegrowPoolForSpawn:2517 (T2537), worldPreloadSpawnWithRetry:2529 (T2538), initNewWorld:2539 (T2539), continueSavedWorld:2593 (T2540), shiftWorldRingImpl:2651 (T2541), shiftWorldRing:2695 (T2542)

### `firmware/minespclone/src/world/region.h` (516 lines)

regionstore:7, path:13 (T2122), parseRegionPath:18 (T2124), CacheEntry:44, CacheStats:47, resizeCache:59 (T2133), RegionReadScratch:83, RegionScratchLock:87 (T2144), CompactWorkspace:100, CompactWorkspaceLease:111 (T2147), indexDirty:126 (T2150), dirtyLookup:166 (T2151), ScanSource:176, ScanStatus:179, ScanInfo:180, scanDetailedImpl:181 (T2155), scanDetailed:204 (T2157), snapshotMapStatuses:211 (T2159), mapFileStatuses:227 (T2160), mapRecordStatus:240 (T2161), compact:248 (T2169), appendFailName:253 (T2165), append:258 (T2166), compactColumnMaskFromTable:289 (T2168), DirtyCountContext:377, countDirtyVisitor:378 (T2170), NearestDirtyContext:382, nearestDirtyVisitor:383 (T2172), nextDirtyNearest:391 (T2173), DirtyRegionRef:398, regionDistanceSquared:399 (T2174), dirtyRegionLess:405 (T2175), dirtyRegionSiftDown:411 (T2176), sortDirtyRegionRefs:419 (T2177), DirtyRegionCollectContext:426, collectDirtyRegionVisitor:427 (T2178), compactOneRegion:433 (T2179), compactWorld:447 (T2180)

### `firmware/minespclone/src/world/storage.h` (853 lines)

getMetaFilePath:17 (T2285), refreshSavedWorldFlag:21 (T2286), PendingVerify:35, saveBytesChecksum:40 (T2288), saveEnterFlashFull:64 (T2297), saveFlashGate:75 (T2298), saveLogFsUsage:92 (T2299), saveClearDirty:101 (T2300), saveOneDirtySubChunk:112 (T2301), saveColumnIfDirty:218 (T2302), verifyPendingSave:238 (T2305), saveQueueEdgeColumn:280 (T2306), serviceDirtySaveQueue:302 (T2307), SaveDiscoveryContext:391, saveDiscoveryVisitor:396 (T2311), saveProgressDraw:406 (T2312), saveProgressPaintChunkColumn:414 (T2313), SaveMapBuildContext:419, saveMapBuildVisitor:420 (T2314), saveProgressRefresh:451 (T2315), saveMapPaintRegionRecords:471 (T2316), saveCompactionProgress:481 (T2317), saveShouldStopCompaction:522 (T2318), writeSavedWorldMetaAtomic:527 (T2319), saveFullWorldStateToFlash:564 (T2320), saveFullWorldStateToFlashImpl:572 (T2321), deleteSavedWorldSlot:757 (T2322), SavedMetaStatus:768, inspectSavedWorldMeta:769 (T2323), readSavedWorldMetaCandidate:784 (T2324), readSavedWorldMeta:787 (T2325), finishTallMetaRecovery:831 (T2326), readStoredSubchunk:844 (T2327)

### `firmware/minespclone/src/world/physics.h` (155 lines)

engineStepPhysics:3 (T2115)

### `firmware/minespclone/src/render/renderer.h` (2595 lines)

RenderProf:8, AtlasByteRow:19, AtlasTable:25, AtlasIndexSequence:31, AtlasMakeIndexSequence:33, atlasGrassGreen:37 (T1292), atlasDirtBase:40 (T1293), atlasIntegerSqrt:43 (T1294), atlasWoodRing:47 (T1296), atlasWoodTopPixel:51 (T1297), atlasGlassPixel:59 (T1299), atlasCactusSidePixel:65 (T1300), atlasCactusTopPixel:68 (T1301), atlasLavaPixel:73 (T1302), atlasSidePixel:76 (T1303), atlasTopPixel:94 (T1304), texelCacheReset:157 (T1315), texelCacheApply:162 (T1316), __attribute__:183, nightSkyColor:223 (T1320), skyColor:226 (T1321), renderSky:230 (T1322), cloudCoarse:256 (T1326), cloudFine:261 (T1327), cloudMapRow:267 (T1328), CloudMap:271, cloudRgb565:281 (T1333), cloudChannel:284 (T1334), cloudFadeEntry:287 (T1335), CloudFade:291, cloudDriftStep:304 (T1342), cloudFrameSetup:311 (T1344), renderPixels:419 (T1355), renderPixelsClose:423 (T1356), rgb565:430 (T1357), rebuildRenderPalette:455 (T1359), setSkyNight:467 (T1360), initTexturesAndPalette:472 (T1361), hddaEmptySize:505 (T1362), hddaChunkEmptySize:516 (T1363), CubeExit:535, cubeCount8:536 (T1364), cubeExit8:544 (T1365), cubeAdvance:562 (T1366), hddaSkipCube:569 (T1367), blendSkyFog:631 (T1368), traceRaySpecialized:688 (T1374), traceCrosshairRay:885 (T1375), renderRowStart:911 (T1378), SweepRows:1019, sweepBankRange:1035 (T1390), sweepOccupancy:1038 (T1391), sweepUnknown:1042 (T1392), reciprocalRefine:1068 (T1393), reciprocalNoDiv:1075 (T1394), sweepDelta:1092 (T1395), sweepShadePal:1111 (T1396), sweepShade:1121 (T1397), sweepAdvance:1131 (T1398), sweepChunkY:1140 (T1399), renderVerticalSweep:1454 (T1401), PlaneScopedCarry:1539, PlaneEdgeHistory:1624, planeEdgeRevision:1658 (T1423), PlaneLaneStorage:1675, PlaneLaneView:1687, planeLaneView:1697 (T1426), releasePlaneLanesSoA:1712 (T1428), preparePlaneLanesSoA:1725 (T1429), PlaneLane:1741, releasePlaneLanesAoS:1754 (T1432), preparePlaneLanesAoS:1761 (T1433), PlaneMask:1775, planeSelectAxis:1788 (T1441), renderPlaneSweepSoA:1803 (T1442), renderPlaneSweepAoS:2161 (T1443), engineRenderViewport:2523 (T1444)

### `firmware/minespclone/src/app/device_platform.h` (751 lines)

platformHeapTraceP:31 (T326), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T329), displayI2cProbe:195 (T335), displayI2cRecover:220 (T336), displayFindOled:236 (T337), displayUsePins:243 (T338), displayReclaimOledPins:251 (T339), displayRestoreSerialRx:263 (T340), displayDetect:271 (T341), platformOledMenuDrawPixel:310 (T342), platformOledMenuClear:319 (T343), platformOledDirectProbe:325 (T344), platformSsd1306Clean:343 (T345), platformBeginSsd1306Menu:352 (T346), platformPresentOledMenu:369 (T347), LGFX_ESP8266_ST7735:379 (T348), platformSaveUiBegin:427, platformSaveUiProgress:429, platformIoProbe:447, platformOpen:455 (T350), platformFileWrite:467 (T351), platformFileRead:473 (T352), platformFileSize:485 (T353), platformFileTruncate:491 (T354), platformFileSeek:504 (T355), platformFileFlush:510 (T356), platformFileClose:515 (T357), platformFinishWrite:520 (T358), platformExists:525 (T359), platformMkdir:531 (T360), platformRemoveDirectory:536 (T361), platformRemove:568 (T362), platformRename:574 (T363), platformNextDirty:580 (T364), platformVisitRegionFiles:603 (T365), platformMaxFreeBlock:627 (T367), platformHeapFragPct:634 (T368), platformIramUsed:647 (T373), platformIramTotal:656 (T374), platformDramStatic:663 (T375), platformHeapTotal:673 (T377), platformFlashChipSize:682 (T378), platformFreeStack:689 (T379), platformYield:700 (T381), platformSavePollCancel:709 (T382), platformLcdPixels:733 (T385), platformPixels:743 (T388)

### `firmware/minespclone/src/app/device_session.h` (408 lines)

AppState:4, BenchCamera:37, deviceSelectRenderer:66 (T413), deviceSetSweepWidth:71 (T414), deviceBenchWidthAllowed:76 (T415), deviceRenderViewport:80 (T416), viewDeviceResolution:101 (T418), viewApplyConfig:119 (T419), viewRequestedPool:128 (T420), viewRemotePoolAllowed:131 (T421), viewSetRemotePool:134 (T422), viewPrepareWorld:141 (T423), viewLogWorldAllocation:151 (T424), viewReadConfig:158 (T425), viewWriteConfig:179 (T426), loadConfig:192 (T427), saveConfig:312 (T428), startWorldFromMenu:348 (T429), stopWorldFromMenu:382 (T430)

### `firmware/minespclone/src/app/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T268), clearCameraInput:116 (T271), handleCameraCommand:121 (T272), appLoop:173 (T273)

### `firmware/minespclone/src/ui/device_ui.h` (2378 lines)

DeviceMenuItem:35, MemDiag:106, memDiagTrack:107 (T1581), memDiagSample:112 (T1582), menuOpenMemDiag:121 (T1585), memDiagTick:129 (T1586), tftNameLinkOk:136 (T1587), tftStatusPageTick:142 (T1590), menuStatusSync:153 (T1591), menuContainsIgnoreCase:183 (T1592), menuLogReadVisualRow:208 (T1594), menuLogCountVisualRows:229 (T1595), menuLogViewRows:255 (T1596), menuLogScrollClamp:261 (T1597), menuLogOpenSaved:269 (T1598), menuLogFetchSavedWindow:281 (T1599), menuAboutLogoSlice:441 (T1602), menuAboutTitle:446 (T1603), menuOpenAbout:449 (T1604), menuSetItem:462 (T1605), menuPageForState:472 (T1606), menuStateForPage:498 (T1607), menuTftItemIdForIndex:524 (T1608), menuSetTftDescription:542 (T1609), menuPx1Hint:551 (T1611), menuPx1BenchHint:589 (T1612), menuPoolCapacity:614 (T1613), menuPoolHint:629 (T1614), menuViewHint:650 (T1615), menuViewLocked:664 (T1616), menuViewSave:671 (T1617), menuWindowBaseFor:681 (T1619), menuAssignTftDescriptions:687 (T1620), menuItemCountForState:718 (T1621), menuRowOfItem:725 (T1622), menuLabelForRow:733 (T1624), MenuInput:752, MenuSetting:753, menuResFeatureFlip:928 (T1674), menuWifiModePick:998 (T1708), menuLogToggleCategory:1071 (T1724), menuLogConvert:1097 (T1742), menuLogPickStart:1102 (T1743), menuLogApplyLimit:1120 (T1750), menuEraseAndRestart:1206 (T1764), menuSettingFor:1431 (T1789), menuBuildItems:1443 (T1790), menuLogSelectionHint:1494 (T1791), menuTitleForState:1542 (T1792), menuRenderDiagFinish:1573 (T1793), wifiManagerStartScan:1591 (T1794), wifiManagerPollScan:1611 (T1795), wifiManagerBeginPassword:1644 (T1796), wifiManagerConnectCandidate:1663 (T1797), wifiKeyboardNavigate:1697 (T1799), wifiKeyboardType:1703 (T1801), wifiManagerKeyboardAction:1707 (T1802), wifiManagerHandleInput:1764 (T1803), drawSplashScreen:1809 (T1804), wifiCaretBlinkTick:1862 (T1805), renderMenuScreen:1880 (T1806), menuEnterPage:1916 (T1807), menuLeavePage:1935 (T1808), menuRunDescriptorAction:1953 (T1809), uiTrace:1964 (T1810), menuRowRepeats:1999 (T1812), menuCursorRepeats:2010 (T1813), menuO2SettingRow:2018 (T1814), handleMenuAction:2045 (T1815), activeSerialKeyMask:2160 (T1818), dispatchSerialRemotePacket:2164 (T1819), updateMenuInput:2227 (T1820), renderFrame:2369 (T1821)

### `firmware/minespclone/src/ui/device_ui_tft.h` (742 lines)

deviceUiDrawText:8 (T1866), deviceUiDrawTextfP:16 (T1867), saveUiColor:31 (T1868), saveUiGeometry:38 (T1869), saveUiDrawTextAndBar:50 (T1870), platformSaveUiBegin:63 (T1872), platformSaveUiProgress:76 (T1873), platformSaveUiClearMap:83 (T1874), platformSaveUiPaintRect:91 (T1875), tftGrassBlock:108 (T1876), menuAboutTitleTft:137 (T1878), menuAboutSpriteTft:144 (T1879), menuLogRenderSavedFile:152 (T1880), menuDescriptionBasicColor:189 (T1881), menuDescriptionIndexedColor:200 (T1882), menuDescriptionApplySgr:212 (T1883), menuTftDescriptionChar:234 (T1884), menuTftNextWordWidth:241 (T1885), menuRenderDescription:265 (T1886), menuRenderConsole:347 (T1887), wifiKeyboardTftText:406 (T1892), wifiKeyboardTftTextWidth:409 (T1893), renderWifiManagerTft:418 (T1895), __attribute__:490, renderMenuScreenTft:615 (T1898), renderServerStatsDisplay:700 (T1899), renderLcdWorld:724 (T1900)

### `firmware/minespclone/src/ui/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1834), oledMenuAnimationTick:50 (T1842), ensureOledMenuCanvas:67 (T1844), oledMenuAttachPanel:80 (T1846), oledMenuReattach:95 (T1847), oledMenuPresent:106 (T1848), __attribute__:133, renderOledSpecialScreen:225 (T1853), renderOledMenuScreen:316 (T1855), greyDiffuseRow:332 (T1856), oledGameplayPixelsImpl:349 (T1857), oledGameplayPixels:391 (T1858), OledGameTiming:399, oledGameTimingReport:401 (T1860), renderOledWorld:428 (T1861)

### `firmware/minespclone/src/log/device_log.h` (719 lines)

LogPx1Table:27, logPx1TableName:31 (T567), LogPx1Writer:50, logPx1WriterBytesFor:58 (T572), logPx1WriterBytesOf:63 (T573), logPx1Choose:70 (T575), logPx1FormatBytes:90 (T576), logLimitMaxIndex:117 (T586), logLimitEffective:126 (T587), logLimitBytes:131 (T588), menuLogEnsureDirectory:141 (T593), menuLogWriteFile:149 (T595), menuLogPx1Drain:156 (T596), menuLogRecordWrite:167 (T597), menuLogRecordFlush:175 (T598), menuLogCloseRecorder:183 (T599), menuLogSessionId:203 (T600), menuLogStartSession:212 (T601), menuLogReleasePx1ForWorld:284 (T602), LogUsage:299, menuLogScanUsage:300 (T603), menuLogTrimTo:329 (T604), menuLogRefreshUsage:346 (T605), menuLogPersistRecordSetting:352 (T606), menuLogSetWs:363 (T607), menuLogSaveOptions:375 (T608), menuLogLoadOptions:387 (T609), menuLogLoadRecordSetting:416 (T610), menuLogSetRecording:441 (T611), LogTiming:463, menuLogAppend:466 (T614), menuLogRefreshFiles:506 (T615), menuLogRemoveSessions:559 (T616), LogReader:610, platformLogImpl_P:664 (T629), platformLogImpl:666

### `firmware/minespclone/src/ui/device_player.h` (233 lines)

updatePlayer:7 (T1527)

### `firmware/minespclone/src/log/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20 (T661), Why:31, whyText:32 (T662), Phase:49, Result:51, State:58, Work:73, runConfig:78 (T666), runTableName:84 (T667), resultLine:90 (T668), syntheticLine:96 (T669), cleanup:112 (T671), finish:125 (T672), start:149 (T673), stepSource:173 (T675), openRun:208 (T676), timedWrite:237 (T677), encodeAndWrite:243 (T678), endRun:252 (T679), reportRun:265 (T680), stepRun:297 (T681), stepVerify:316 (T682), service:339 (T683)

### `firmware/minespclone/src/oled/device_oled_2bit_impl.h` (1428 lines)

oled2:48, spiWiring:65 (T861), spiAvailable:73 (T863), transportForBoard:79 (T864), transportName:86 (T867), transportTag:90 (T868), planesOf:94 (T869), drawPlanes:102 (T871), cyclesPerUs:109 (T875), nowCycles:116 (T876), spiLoad:127 (T877), spiPump:140 (T880), spiTimerIsr:150 (T881), spiWaitIdle:157 (T882), spiSendRaw:158 (T891), spiOpen:162 (T886), spiAsyncStop:177 (T888), spiClose:186 (T887), spiPrepare:197 (T884), spiAsyncStart:201 (T889), spiSendAll:210 (T890), spiWaitOne:234, spiQueue:239, spiRun:283, spiTask:303, SlcItem:363, i2sFill:378 (T907), i2sIsr:394 (T908), i2sSetDividers:407 (T909), i2sDmaStart:415 (T910), i2sDmaStop:431 (T911), i2sProbeBit:438 (T913), i2sOpen:463 (T917), i2sWaitSent:516 (T914), i2sSendRaw:520 (T922), i2sAsyncStop:530 (T919), i2sClose:538 (T918), i2sPrepareStream:551 (T915), i2sAsyncStart:554 (T920), i2sSendAll:561 (T921), i2cCommands:590 (T931), hudPages:600 (T932), buildStreams:610 (T935), sendSetup:670 (T936), hudChanged:698 (T941), heapPlaneBytes:708 (T942), heapDmaBytes:715 (T944), freeBuffers:725 (T948), panelAcks:738 (T949), sessionStart:752 (T950), sessionStop:857 (T952), sessionBegin:875 (T953), sessionEnd:881 (T954), holdUntil:890 (T955), present:899 (T956), updateRate:983 (T957), gameplayHeapReserve:999 (T958), settingsLoad:1028 (T959), settingsSave:1062 (T960), probeStop:1081 (T967), probeStart:1095 (T968), probeService:1122 (T969), gameWorldEnd:1155 (T987), gameWorldBegin:1160 (T988), drawBodyText:1204 (T989), gameBody:1211 (T990), demoDrawInto:1236 (T991), drawPrompt:1260 (T993), demoStart:1287 (T995), demoExit:1301 (T996), demoApply:1311 (T997), labLogRow:1349 (T998), demoInput:1354 (T999), service:1403 (T1000)

### `firmware/minespclone/src/oled/phase_encoder.h` (211 lines)

oled2:4, copyP:7 (T1175), appendP:14 (T1176), FlashText:20 (T1177), pairOf:30 (T1180), phasesFor:38 (T1184), phaseTiming:42 (T1185), PhaseWriter:66, phaseHold:95 (T1193), tablesInit:100 (T1201), expandByte:112 (T1202), buildCommands:117 (T1203), buildHead:130 (T1204), buildDataHead:142 (T1205), buildPageHeader:164 (T1206), buildHeadCommands:174 (T1207), buildTail:183 (T1208), mirrorByteAt:192 (T1210), planeByte:196 (T1211), mirrorPlane:202 (T1212)

### `firmware/minespclone/src/oled/plane_stream.h` (273 lines)

oled2:4, PlaneStream:25, ChunkPrefetch:146, levelOf:155 (T1223), Planes:163, Demo:175, drawDemoBody:182 (T1231), drawHud:239 (T1232)

### `firmware/minespclone/src/oled/grey_settings.h` (472 lines)

oled2:4, Transport:10, FastFamily:11, transportForFamily:17 (T1096), transportFromBits:27 (T1098), WriteMode:54, Settings:55, i2cClockHz:105 (T1102), spiClockIndexFor:110 (T1103), i2sSclHzFor:120 (T1104), i2cClockTop:132 (T1105), transportSclHz:137 (T1106), MuxMode:153, muxHoldStep:161 (T1107), settingsDefault:175 (T1108), planeTimeStep:198 (T1111), planeT10Of:215 (T1112), planeTimeOwn:220 (T1114), planeTimeStepOf:225 (T1115), muxHighOf:232 (T1116), muxHighCut:236 (T1117), muxHighMixed:240 (T1118), muxHighMax:244 (T1119), muxHighMin:249 (T1120), offsetAdjUsed:259 (T1122), startAdjUsed:263 (T1123), planeMapPerPlane:269 (T1126), lowMuxCommands:290 (T1131), lowStartLine:298 (T1132), planeOffset:311 (T1134), planeStartLine:315 (T1135), lowRestoreCommands:324 (T1136), planeMuxCommands:334 (T1137), startLineDelayUs:351 (T1138), releasePage:360 (T1139), parkwGapUs:366 (T1140), parkwShowUs:373 (T1141), startLineWaitUs:382 (T1143), settingsClamp:388 (T1144), setupCommands:413 (T1145), ssd1306CommandLen:430 (T1146), setupChunkLen:439 (T1147), sessionCommands:448 (T1148), refreshEstimateHz:456 (T1149), showMaskFor:465 (T1151)

### `firmware/minespclone/src/oled/grey_rows.h` (258 lines)

oled2:4, Row:6, PageItem:17, rowOpenTarget:26 (T1080), rowVisible:33 (T1081), rowStep:44 (T1082), planeTimeText:50 (T1083), hzShort:56 (T1084), rowText:63 (T1085), Change:180, rowRepeats:182 (T1086), rowAdjust:188 (T1088)

### `firmware/minespclone/src/oled/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121 (T1167), slotOfPulse:134 (T1168), probeLag:155 (T1169), Dividers:164, dividersFor:166 (T1170), idleFramesFor:179 (T1171)

### `firmware/minespclone/src/app/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269 (T280), checksumWords:304 (T290), stageNameP:317 (T291), stageName:429 (T292), storageOperationNameP:435 (T293), storageOperationName:456 (T294), storageContextNameP:462 (T295), storageContextName:487 (T296), storagePathHash:493 (T297), writeStorageOperationRecord:503 (T300), beginStorageOperation:512 (T301), endStorageOperation:537 (T302), readStorageOperationRecord:545 (T303), readBreadcrumb:554 (T304), readCrashRecord:562 (T305), readHeapSnapshotAt:573 (T306), readHeapSnapshot:581 (T307), readAdminPreHeapSnapshot:585 (T308), readAdminPostHeapSnapshot:589 (T309), readContStackSnapshot:593 (T310), contStackProbeIndex:600 (T311), recordContStackProbe:611 (T312), recordSplashHeapSnapshot:659 (T313), recordAdminHeapSnapshot:693 (T314), storeStage:721 (T315), stageForAppState:745 (T319), trackAppState:768 (T320), beginBoot:775 (T321), custom_crash_callback:892 (T322), setStorageContext:1021 (T298), setStage:1025 (T316), setStageQuiet:1026 (T317)

### `firmware/minespclone/src/oled/device_oled_menu.h` (465 lines)

pixel:41 (T1004), OledMenuCanvas:42 (T1007), OledMenuItem:51, oledMenuFontPixel:317 (T1035), renderOledMenu:325 (T1036), oledMarqueeOverflowPx:402 (T1037), oledMarqueeScrollPx:406 (T1038), OledMarqueeState:411, oledMarqueeReset:417 (T1039), oledMarqueeTick:421 (T1040), oledMenuSplitDescription:443 (T1041)

### `firmware/minespclone/src/ui/menu_console.h` (269 lines)

MenuConsole:10 (T1959)

### `firmware/minespclone/src/ui/menu_database.h` (269 lines)

MenuPageId:21, MenuItemId:47, MenuAction:193, MenuParamType:201, MenuActionParam:214, MenuDescriptor:221, menuDatabaseRead:232 (T1988), menuDatabaseReadChar:243 (T1989), menuDatabaseReadU16:251 (T1990), menuDatabaseIdValid:266 (T1992)

### `firmware/minespclone/src/ui/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1912), font_resetClip:55 (T1913), font_load:61 (T1914), isPointerInFlash:86 (T1917), __attribute__:93, font_drawfunc:103 (T1920), font_draw:110 (T1921), font_text:221 (T1922), font_drawargs:231, font_string:252 (T1924), font_motionargs:258, font_string_motion:281 (T1927), font_width:295 (T1928)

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

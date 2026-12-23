# Code map

Generated 2026-12-24 05:55:15 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `d7e644093cdb` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/minespclone.ino` | 528 | 10 | Arduino entry: streaming diagnostics option, setup() and loop(). |
| `firmware/minespclone/minespclone_app.h` | 371 | 13 | Application include order for the sketch, bare-metal ports and host adapters. |
| `firmware/minespclone/types.h` | 13574 | 305 | Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta. |
| `firmware/minespclone/noise.h` | 1606 | 33 | Deterministic hashing and 2D/3D noise. |
| `firmware/minespclone/codec.h` | 4401 | 53 | R55 record framing and FNV-style checksum. |
| `firmware/minespclone/engine_state.h` | 3423 | 100 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/engine_config.h` | 1545 | 50 | Compile-time limits and defaults. |
| `firmware/minespclone/engine.h` | 568 | 24 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/generator.h` | 17042 | 327 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/world.h` | 136558 | 2702 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 29700 | 516 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 44776 | 853 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 7269 | 155 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 134181 | 2595 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 34079 | 751 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 23062 | 408 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 23311 | 491 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 117026 | 2378 | Shared UI (V63cs): menu model and settings, Wi-Fi manager logic, input, page changes, splash, frame dispatch; includes the files below. |
| `firmware/minespclone/device_ui_tft.h` | 36949 | 742 | ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD. |
| `firmware/minespclone/device_ui_oled.h` | 26953 | 512 | SSD1306 drawing (V63cs): menu canvas/panel/preview, special screens, menu screen, OLED-only gameplay. |
| `firmware/minespclone/device_log.h` | 35608 | 719 | Session-log recorder (V63cs): Log to Flash state, PX1 writer, sessions, trimming, options, LogReader, platformLogImpl. |
| `firmware/minespclone/device_player.h` | 9590 | 233 | Gameplay input to engineStepPhysics (V63cs). |
| `firmware/minespclone/device_px1_bench.h` | 17312 | 350 | Experimental > Benchmark PX1-K: every log option timed on the device, results in /logs/px1bench.txt (V63dk). |
| `firmware/minespclone/device_oled_2bit.h` | 3696 | 68 | Experimental > OLED Special Mode: grey-mode settings (saved/live) and declarations used by the menu (V63dz/V63ea). |
| `firmware/minespclone/device_oled_2bit_impl.h` | 80406 | 1428 | OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) / I2S / I2S Async (SLC DMA) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea). |
| `firmware/minespclone/oled_2bit_core.h` | 86377 | 1232 | OLED grey core: I2C phase encoder for the SPI FIFO, N-plane stream, levels, demos, HUD, settings rows (V63ea, host-tested). |
| `firmware/minespclone/esp8266_slc_i2s_regs.h` | 2961 | 81 | SLC DMA + I2S register macros, SLC IRQ and audio-clock enable for the bare-metal nosdk8266 / nonos8266 I2S OLED transports (VNEXT). |
| `firmware/minespclone/oled_2bit_i2s.h` | 11225 | 187 | OLED grey over the ESP8266 I2S transmitter: phase stream -> one 32-bit word per SCL cycle (WS = SCL, DOUT = SDA), slot map + calibration, I2S dividers (VNEXT, host-tested). |
| `firmware/minespclone/device_diagnostics.h` | 50195 | 1062 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/device_oled_menu.h` | 19999 | 465 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/device_ui_keyboard_renderer.h` | 6030 | 130 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/menu_console.h` | 10555 | 269 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/menu_database.h` | 9265 | 269 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 41170 | 374 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10338 | 305 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 64559 | 988 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 64930 | 927 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `platforms/nosdk32/nosdk32_boot.c` | 25689 | 729 | nosdk32 (bare-metal classic ESP32) runtime: call_start_cpu0 entry, watchdog disable, CCOUNT timing, polled UART0/GPIO/VSPI, ROM SPI flash calls, free-list heap, newlib stubs. |
| `platforms/nosdk32/main.cpp` | 1355 | 37 | nosdk32 entry translation unit: includes the firmware headers against platforms/nosdk32/shim and calls appSetup/appLoop. |
| `platforms/nosdk32/build-nosdk32.sh` | 3110 | 69 | Builds nosdk32 with xtensa-esp32-elf-gcc (MAIN_MHZ=240/160/80) into an app image for 0x10000. |
| `platforms/nosdk32/make-merged-bin.py` | 4103 | 88 | Wraps a nosdk32 0x10000 app image with bootloader + partitions into a 4 MB merged image for emulators. |
| `platforms/nosdk32/shim/Arduino.h` | 15938 | 380 | nosdk32 Arduino shim (String, Serial, millis, pins) over nosdk32_boot.c. |
| `desktop/native_platform.h` | 6828 | 169 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6483 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 3362 | 88 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 62623 | 813 | WASM adapter and lab/diagnostic exports used by the browser. |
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
| `tests/cpp/streaming_failure_test.cpp` | 34464 | 631 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 17023 | 147 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 22093 | 326 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
| `tests/ui/run.sh` | 12869 | 155 | Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it). |
| `tools/paths.py` | 358 | 11 | Repository-relative firmware directory and version header for tools and workflows. |
| `tools/release_bump.py` | 10030 | 256 | Assigns version IDs to merged changelog fragments (docs/changes/*.md): CHANGELOG entry, version_history note, MINESPCLONE_VERSION, DEVELOPMENT.md header, VNEXT placeholder; --check / --dry-run. Run by .github/workflows/version-bump.yml. |
| `tests/cpp/release_bump_test.sh` | 4841 | 73 | Host test for tools/release_bump.py on a scratch copy (ID sequence, two fragments, version override, bad fragments). |
| `docs/changes/README.md` | 2683 | 54 | Changelog fragment format: PRs add docs/changes/<name>.md instead of bumping the version. |
| `tests/ui/web_routes_test.cpp` | 3454 | 48 | Host test: real initWifiAndWebSocket() registers all routes behind one handler; methods, 404s, trailing slash. |
| `tests/cpp/route_table_test.cpp` | 1619 | 33 | Native test for the compact route table (route_table.h). |
| `tests/ui/golden/menu_snapshot_oled.txt` | 20525 | 210 | Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor. |
| `tests/cpp/oled_marquee_state_test.cpp` | 3334 | 62 | Native test for the OLED description split and marquee state machine (device_oled_menu.h). |
| `tests/ui/golden/menu_snapshot.txt` | 99829 | 848 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 9027 | 172 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 5583 | 109 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2388 | 46 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 5993 | 88 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 6107 | 91 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 11306 | 86 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 28617 | 400 | Main native engine regression suite. |
| `scripts/build-wasm.sh` | 2743 | 91 | Build the WASM simulator. |
| `scripts/run-webserver.bat` | 102 | 4 | Serve the web/ folder locally. |

Other files present (not described above): `firmware/minespclone/about_sprites.h`, `firmware/minespclone/device_log_convert.h`, `firmware/minespclone/device_mem_view.h`, `firmware/minespclone/device_oled_screens.h`, `firmware/minespclone/display_mode.h`, `firmware/minespclone/firmware_version.h`, `firmware/minespclone/flash_guard.h`, `firmware/minespclone/iram_tier2.ld`, `firmware/minespclone/iram_tier3.ld`, `firmware/minespclone/iram_tiers.h`, `firmware/minespclone/keyboard_layout.h`, `firmware/minespclone/log_filter.h`, `firmware/minespclone/menu_pages.h`, `firmware/minespclone/net_names.h`, `firmware/minespclone/platform_flash.h`, `firmware/minespclone/platformio.ini`, `firmware/minespclone/px1.h`, `firmware/minespclone/r55_live_batch.h`, `firmware/minespclone/region_batch.h`, `firmware/minespclone/region_segment.h`, `firmware/minespclone/render_output.h`, `firmware/minespclone/renderer_hsweep.h`, `firmware/minespclone/renderer_ysweep_region.h`, `firmware/minespclone/residency.h`, `firmware/minespclone/route_table.h`, `firmware/minespclone/ssd1306_clean.h`, `firmware/minespclone/surface_pool.h`, `firmware/minespclone/text_copy.h`, `firmware/minespclone/usb_host.h`, `firmware/minespclone/usb_ls.h`, `firmware/minespclone/view_distance.h`, `desktop/README.md`, `desktop/build-device-sdl.bat`, `desktop/build-device-sdl.sh`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/device_host.h`, `desktop/device_sdl.cpp`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/STUB_LICENSE.md`, `web/chunk_inspector.js`, `web/doc.css`, `web/docs_index.json`, `web/emulator.css`, `web/emulator.html`, `web/flasher.html`, `web/home.html`, `web/map.css`, `web/remote.html`, `web/renderlab.css`, `web/renderlab.html`, `web/sim-nosdk.js`, `web/sim_main.cpp`, `web/simulator.css`, `web/theme.css`, `web/volume_gl.js`, `tests/cpp/bayer42_test.cpp` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces. `(T812)` after a name means line 812 of [MAP-TREE.md](MAP-TREE.md), which lists what that function calls, which globals it reads and writes, and what calls it.

### `firmware/minespclone/types.h` (305 lines)

EngineConfig:17, DeviceConfigV1:38, decodeDeviceConfig:47 (T2229), encodeDeviceConfig:56 (T2230), BenchRequest:71, SweepStats:73, BlockID:153, __attribute__:179, SubChunkResidency:201, ChunkColumn:212, chunkSetNonempty:227 (T2239), chunkSetDirty:235 (T2241), chunkBinaryTag:239 (T2242), chunkSetBinaryTag:243 (T2244), chunkSubChunkResidency:247 (T2245), chunkSetSubChunkResidency:251 (T2246), chunkSubChunkIsResident:259 (T2247), RayHit:266, PlayerState:273, SavedWorldMeta:289

### `firmware/minespclone/generator.h` (327 lines)

fieldSeed:17 (T1405), riverDistance:25 (T1406), coastInfluence:35 (T1411), desertSuitability:40 (T1412), climateAt:48 (T1413), riverAvailability:59 (T1414), carveRegionalRiver:68 (T1415), terrainHeight:80 (T1417), shoreType:131 (T1418), terrainCave:153 (T1419), generateTrees:164 (T1423), cactusAllowed:202 (T1424), cactusHeightAt:208 (T1425), generateCacti:216 (T1426), LavaChamber:244, terrainLavaChamber:245 (T1427), terrainLavaMaterial:268 (T1428), generateSubchunk:277 (T1429), applyWorldPreset:320 (T1430)

### `firmware/minespclone/world.h` (2702 lines)

WorldPoolPlacement:55, worldPsramFreeBytes:59 (T2348), worldPsramLargestBlock:66 (T2349), worldNowMs:85 (T2352), DirtySaveBatch:102, dirtyBatchEdited:108 (T2355), worldFreeHeap:118 (T2356), StreamStats:130, PoolRecentEviction:165, worldPoolRecordPhysicsRequest:186 (T2372), worldPoolSlotRecentlyRequestedByPhysics:194 (T2374), worldPlayerProtectionBounds:206 (T2376), worldSubChunkProtectsPlayer:225 (T2377), worldPoolDiagResetWindow:240 (T2378), worldPoolDiagReset:244 (T2379), worldPoolDiagRecordLoad:251 (T2380), worldPoolDiagRecordEviction:268 (T2381), WorldStallKind:278, worldStallNote:283 (T2385), worldStallReport:291 (T2386), worldPoolDiagReport:302 (T2387), poolTake:326 (T2390), poolRelease:341 (T2391), poolSplitSlots:347 (T2393), poolHalfFree:354 (T2395), poolHalfTake:360 (T2396), poolHalfRelease:377 (T2397), poolResetFree:388 (T2398), poolHalfBytes:421 (T2410), __attribute__:424, subchunkGetVoxel:437 (T2412), subchunkSetVoxelRaw:442 (T2414), subchunkRebuildPyramid:448 (T2415), rawVoxelAt:452 (T2416), subchunkRebuildPyramidRaw:458 (T2417), subchunkUnpack:475 (T2418), subchunkMatchesRaw:483 (T2419), rawKinds:488 (T2420), subchunkStore:502 (T2421), poolReleaseSub:535 (T2422), poolTakeFor:542 (T2424), worldHalfCodecEnabled:560 (T2428), inlineSlabEncode:564 (T2429), inlineSlabVoxel:567 (T2430), inlineSlabMask:570 (T2431), inlineSlabFind:573 (T2432), chunkWriteInline:587 (T2433), alignas:590, binaryStoreFrom:599 (T2434), binaryStore:608 (T2435), binaryVoxel:612 (T2436), binaryVertical:617 (T2437), chunkHalf:622 (T2438), binaryHalf:625 (T2439), chunkBinary:628 (T2440), chunkFull:631 (T2441), chunkVoxel:634 (T2442), chunkYMask:639 (T2443), chunkVertical:643 (T2444), chunkCoarse:647 (T2445), chunkExtended:656 (T2446), chunkUnpack:659 (T2447), chunkMatchesRaw:672 (T2448), chunkBumpRevision:680 (T2449), chunkWriteBinary:688 (T2451), chunkChooseHalf:695 (T2452), chunkTakeRecord:700 (T2453), chunkReleaseRecord:716 (T2454), chunkReplaceRecord:724 (T2455), chunkColumnDirty:784 (T2458), chunkColumnNonempty:787 (T2459), chunkFailByte:813 (T2466), chunkFailSet:821 (T2468), chunkFailClear:831 (T2469), chunkFailDropColumn:838 (T2470), chunkVictimBlock:842 (T2472), chunkVictimExpire:847 (T2473), chunkFailResetAll:852 (T2474), worldLoadProbe:859, worldStreamStatsReport:869 (T2475), worldPrintChunksStatus:897 (T2476), worldCommandTokenEq:938 (T2477), worldPrintCommandHelp:953 (T2478), worldHandleConsoleCommand:976 (T2479), rebuildRenderYBounds:1090 (T2480), worldGetVoxel:1114 (T2481), worldSubChunkResidency:1135 (T2482), worldSubChunkIsKnown:1142 (T2483), worldSetVoxel:1149 (T2484), worldShiftLineLo:1209 (T2485), worldShiftLineHi:1213 (T2486), WorldRegionLogEntry:1221, worldRegionFileBytes:1224 (T2489), worldLogRegionAccess:1229 (T2490), worldLogSlotEvent:1249 (T2491), releaseWorldMemoryAfterSave:1259 (T2493), subchunkDistSq3D:1276 (T2494), unloadSubChunk:1284 (T2495), LoadResult:1304, worldCommitGenerated:1321 (T2496), GenJobState:1359, GenJob:1360, GenStats:1370, genJobFind:1373, genQueueFull:1380, genJobSubmit:1386, genJobRunOne:1402, worldGenJobsReset:1422, worldGenStatsReport:1434, worldGenCommit:1441, loadSubChunkResult:1486 (T2498), loadSubChunkResultImpl:1496 (T2499), loadSingleSubChunk:1614 (T2500), worldPreloadSpawnArea:1633 (T2505), evictFarthestSubChunk:1754 (T2506), worldHeapLowWarn:1815 (T2507), streamRetryOneFailed:1831 (T2508), StreamOrder:1873, resNearRadius:1881 (T2509), streamOrderPrepare:1887 (T2510), streamOrderClass:1930 (T2511), evictForLoad:1970 (T2512), update3DChunkStreamingImpl:2036 (T2513), update3DChunkStreaming:2198 (T2514), update3DChunkStreamingTick:2206 (T2515), worldPoolWindowLimit:2221 (T2516), worldInternalAllocate:2226 (T2517), tryAllocatePoolBuffer:2233 (T2518), worldWindowBytes:2256 (T2519), worldAllocateWindow:2267 (T2520), worldFreeWindow:2274 (T2521), worldInstallWindow:2281 (T2522), worldReleaseWindow:2294 (T2523), WorldViewDistance:2307, worldApplyViewDistance:2314 (T2524), WorldViewPlan:2339, worldPlanViewDistance:2345 (T2525), worldAllocationFailed:2370 (T2526), resetPoolAndGrid:2378 (T2527), worldRegrowPoolForSpawn:2517 (T2528), worldPreloadSpawnWithRetry:2529 (T2529), initNewWorld:2539 (T2530), continueSavedWorld:2593 (T2531), shiftWorldRingImpl:2651 (T2532), shiftWorldRing:2695 (T2533)

### `firmware/minespclone/region.h` (516 lines)

regionstore:7, path:13 (T1738), parseRegionPath:18 (T1740), CacheEntry:44, CacheStats:47, resizeCache:59 (T1749), RegionReadScratch:83, RegionScratchLock:87 (T1760), CompactWorkspace:100, CompactWorkspaceLease:111 (T1763), indexDirty:126 (T1766), dirtyLookup:166 (T1767), ScanSource:176, ScanStatus:179, ScanInfo:180, scanDetailedImpl:181 (T1771), scanDetailed:204 (T1773), snapshotMapStatuses:211 (T1775), mapFileStatuses:227 (T1776), mapRecordStatus:240 (T1777), compact:248 (T1785), appendFailName:253 (T1781), append:258 (T1782), compactColumnMaskFromTable:289 (T1784), DirtyCountContext:377, countDirtyVisitor:378 (T1786), NearestDirtyContext:382, nearestDirtyVisitor:383 (T1788), nextDirtyNearest:391 (T1789), DirtyRegionRef:398, regionDistanceSquared:399 (T1790), dirtyRegionLess:405 (T1791), dirtyRegionSiftDown:411 (T1792), sortDirtyRegionRefs:419 (T1793), DirtyRegionCollectContext:426, collectDirtyRegionVisitor:427 (T1794), compactOneRegion:433 (T1795), compactWorld:447 (T1796)

### `firmware/minespclone/storage.h` (853 lines)

getMetaFilePath:17 (T2168), refreshSavedWorldFlag:21 (T2169), PendingVerify:35, saveBytesChecksum:40 (T2171), saveEnterFlashFull:64 (T2180), saveFlashGate:75 (T2181), saveLogFsUsage:92 (T2182), saveClearDirty:101 (T2183), saveOneDirtySubChunk:112 (T2184), saveColumnIfDirty:218 (T2185), verifyPendingSave:238 (T2188), saveQueueEdgeColumn:280 (T2189), serviceDirtySaveQueue:302 (T2190), SaveDiscoveryContext:391, saveDiscoveryVisitor:396 (T2194), saveProgressDraw:406 (T2195), saveProgressPaintChunkColumn:414 (T2196), SaveMapBuildContext:419, saveMapBuildVisitor:420 (T2197), saveProgressRefresh:451 (T2198), saveMapPaintRegionRecords:471 (T2199), saveCompactionProgress:481 (T2200), saveShouldStopCompaction:522 (T2201), writeSavedWorldMetaAtomic:527 (T2202), saveFullWorldStateToFlash:564 (T2203), saveFullWorldStateToFlashImpl:572 (T2204), deleteSavedWorldSlot:757 (T2205), SavedMetaStatus:768, inspectSavedWorldMeta:769 (T2206), readSavedWorldMetaCandidate:784 (T2207), readSavedWorldMeta:787 (T2208), finishTallMetaRecovery:831 (T2209), readStoredSubchunk:844 (T2210)

### `firmware/minespclone/physics.h` (155 lines)

engineStepPhysics:3 (T1674)

### `firmware/minespclone/renderer.h` (2595 lines)

RenderProf:8, AtlasByteRow:19, AtlasTable:25, AtlasIndexSequence:31, AtlasMakeIndexSequence:33, atlasGrassGreen:37 (T1857), atlasDirtBase:40 (T1858), atlasIntegerSqrt:43 (T1859), atlasWoodRing:47 (T1861), atlasWoodTopPixel:51 (T1862), atlasGlassPixel:59 (T1864), atlasCactusSidePixel:65 (T1865), atlasCactusTopPixel:68 (T1866), atlasLavaPixel:73 (T1867), atlasSidePixel:76 (T1868), atlasTopPixel:94 (T1869), texelCacheReset:157 (T1880), texelCacheApply:162 (T1881), __attribute__:183, nightSkyColor:223 (T1885), skyColor:226 (T1886), renderSky:230 (T1887), cloudCoarse:256 (T1891), cloudFine:261 (T1892), cloudMapRow:267 (T1893), CloudMap:271, cloudRgb565:281 (T1898), cloudChannel:284 (T1899), cloudFadeEntry:287 (T1900), CloudFade:291, cloudDriftStep:304 (T1907), cloudFrameSetup:311 (T1909), renderPixels:419 (T1920), renderPixelsClose:423 (T1921), rgb565:430 (T1922), rebuildRenderPalette:455 (T1924), setSkyNight:467 (T1925), initTexturesAndPalette:472 (T1926), hddaEmptySize:505 (T1927), hddaChunkEmptySize:516 (T1928), CubeExit:535, cubeCount8:536 (T1929), cubeExit8:544 (T1930), cubeAdvance:562 (T1931), hddaSkipCube:569 (T1932), blendSkyFog:631 (T1933), traceRaySpecialized:688 (T1939), traceCrosshairRay:885 (T1940), renderRowStart:911 (T1943), SweepRows:1019, sweepBankRange:1035 (T1955), sweepOccupancy:1038 (T1956), sweepUnknown:1042 (T1957), reciprocalRefine:1068 (T1958), reciprocalNoDiv:1075 (T1959), sweepDelta:1092 (T1960), sweepShadePal:1111 (T1961), sweepShade:1121 (T1962), sweepAdvance:1131 (T1963), sweepChunkY:1140 (T1964), renderVerticalSweep:1454 (T1966), PlaneScopedCarry:1539, PlaneEdgeHistory:1624, planeEdgeRevision:1658 (T1988), PlaneLaneStorage:1675, PlaneLaneView:1687, planeLaneView:1697 (T1991), releasePlaneLanesSoA:1712 (T1993), preparePlaneLanesSoA:1725 (T1994), PlaneLane:1741, releasePlaneLanesAoS:1754 (T1997), preparePlaneLanesAoS:1761 (T1998), PlaneMask:1775, planeSelectAxis:1788 (T2006), renderPlaneSweepSoA:1803 (T2007), renderPlaneSweepAoS:2161 (T2008), engineRenderViewport:2523 (T2009)

### `firmware/minespclone/device_platform.h` (751 lines)

platformHeapTraceP:31 (T781), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T784), displayI2cProbe:195 (T790), displayI2cRecover:220 (T791), displayFindOled:236 (T792), displayUsePins:243 (T793), displayReclaimOledPins:251 (T794), displayRestoreSerialRx:263 (T795), displayDetect:271 (T796), platformOledMenuDrawPixel:310 (T797), platformOledMenuClear:319 (T798), platformOledDirectProbe:325 (T799), platformSsd1306Clean:343 (T800), platformBeginSsd1306Menu:352 (T801), platformPresentOledMenu:369 (T802), LGFX_ESP8266_ST7735:379 (T803), platformSaveUiBegin:427, platformSaveUiProgress:429, platformIoProbe:447, platformOpen:455 (T805), platformFileWrite:467 (T806), platformFileRead:473 (T807), platformFileSize:485 (T808), platformFileTruncate:491 (T809), platformFileSeek:504 (T810), platformFileFlush:510 (T811), platformFileClose:515 (T812), platformFinishWrite:520 (T813), platformExists:525 (T814), platformMkdir:531 (T815), platformRemoveDirectory:536 (T816), platformRemove:568 (T817), platformRename:574 (T818), platformNextDirty:580 (T819), platformVisitRegionFiles:603 (T820), platformMaxFreeBlock:627 (T822), platformHeapFragPct:634 (T823), platformIramUsed:647 (T828), platformIramTotal:656 (T829), platformDramStatic:663 (T830), platformHeapTotal:673 (T832), platformFlashChipSize:682 (T833), platformFreeStack:689 (T834), platformYield:700 (T836), platformSavePollCancel:709 (T837), platformLcdPixels:733 (T840), platformPixels:743 (T843)

### `firmware/minespclone/device_session.h` (408 lines)

AppState:4, BenchCamera:37, deviceSelectRenderer:66 (T899), deviceSetSweepWidth:71 (T900), deviceBenchWidthAllowed:76 (T901), deviceRenderViewport:80 (T902), viewDeviceResolution:101 (T904), viewApplyConfig:119 (T905), viewRequestedPool:128 (T906), viewRemotePoolAllowed:131 (T907), viewSetRemotePool:134 (T908), viewPrepareWorld:141 (T909), viewLogWorldAllocation:151 (T910), viewReadConfig:158 (T911), viewWriteConfig:179 (T912), loadConfig:192 (T913), saveConfig:312 (T914), startWorldFromMenu:348 (T915), stopWorldFromMenu:382 (T916)

### `firmware/minespclone/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T290), clearCameraInput:116 (T293), handleCameraCommand:121 (T294), appLoop:173 (T295)

### `firmware/minespclone/device_ui.h` (2378 lines)

DeviceMenuItem:35, MemDiag:106, memDiagTrack:107 (T970), memDiagSample:112 (T971), menuOpenMemDiag:121 (T974), memDiagTick:129 (T975), tftNameLinkOk:136 (T976), tftStatusPageTick:142 (T979), menuStatusSync:153 (T980), menuContainsIgnoreCase:183 (T981), menuLogReadVisualRow:208 (T983), menuLogCountVisualRows:229 (T984), menuLogViewRows:255 (T985), menuLogScrollClamp:261 (T986), menuLogOpenSaved:269 (T987), menuLogFetchSavedWindow:281 (T988), menuAboutLogoSlice:441 (T991), menuAboutTitle:446 (T992), menuOpenAbout:449 (T993), menuSetItem:462 (T994), menuPageForState:472 (T995), menuStateForPage:498 (T996), menuTftItemIdForIndex:524 (T997), menuSetTftDescription:542 (T998), menuPx1Hint:551 (T1000), menuPx1BenchHint:589 (T1001), menuPoolCapacity:614 (T1002), menuPoolHint:629 (T1003), menuViewHint:650 (T1004), menuViewLocked:664 (T1005), menuViewSave:671 (T1006), menuWindowBaseFor:681 (T1008), menuAssignTftDescriptions:687 (T1009), menuItemCountForState:718 (T1010), menuRowOfItem:725 (T1011), menuLabelForRow:733 (T1013), MenuInput:752, MenuSetting:753, menuResFeatureFlip:928 (T1063), menuWifiModePick:998 (T1097), menuLogToggleCategory:1071 (T1113), menuLogConvert:1097 (T1131), menuLogPickStart:1102 (T1132), menuLogApplyLimit:1120 (T1139), menuEraseAndRestart:1206 (T1153), menuSettingFor:1431 (T1178), menuBuildItems:1443 (T1179), menuLogSelectionHint:1494 (T1180), menuTitleForState:1542 (T1181), menuRenderDiagFinish:1573 (T1182), wifiManagerStartScan:1591 (T1183), wifiManagerPollScan:1611 (T1184), wifiManagerBeginPassword:1644 (T1185), wifiManagerConnectCandidate:1663 (T1186), wifiKeyboardNavigate:1697 (T1188), wifiKeyboardType:1703 (T1190), wifiManagerKeyboardAction:1707 (T1191), wifiManagerHandleInput:1764 (T1192), drawSplashScreen:1809 (T1193), wifiCaretBlinkTick:1862 (T1194), renderMenuScreen:1880 (T1195), menuEnterPage:1916 (T1196), menuLeavePage:1935 (T1197), menuRunDescriptorAction:1953 (T1198), uiTrace:1964 (T1199), menuRowRepeats:1999 (T1201), menuCursorRepeats:2010 (T1202), menuO2SettingRow:2018 (T1203), handleMenuAction:2045 (T1204), activeSerialKeyMask:2160 (T1207), dispatchSerialRemotePacket:2164 (T1208), updateMenuInput:2227 (T1209), renderFrame:2369 (T1210)

### `firmware/minespclone/device_ui_tft.h` (742 lines)

deviceUiDrawText:8 (T1255), deviceUiDrawTextfP:16 (T1256), saveUiColor:31 (T1257), saveUiGeometry:38 (T1258), saveUiDrawTextAndBar:50 (T1259), platformSaveUiBegin:63 (T1261), platformSaveUiProgress:76 (T1262), platformSaveUiClearMap:83 (T1263), platformSaveUiPaintRect:91 (T1264), tftGrassBlock:108 (T1265), menuAboutTitleTft:137 (T1267), menuAboutSpriteTft:144 (T1268), menuLogRenderSavedFile:152 (T1269), menuDescriptionBasicColor:189 (T1270), menuDescriptionIndexedColor:200 (T1271), menuDescriptionApplySgr:212 (T1272), menuTftDescriptionChar:234 (T1273), menuTftNextWordWidth:241 (T1274), menuRenderDescription:265 (T1275), menuRenderConsole:347 (T1276), wifiKeyboardTftText:406 (T1281), wifiKeyboardTftTextWidth:409 (T1282), renderWifiManagerTft:418 (T1284), __attribute__:490, renderMenuScreenTft:615 (T1287), renderServerStatsDisplay:700 (T1288), renderLcdWorld:724 (T1289)

### `firmware/minespclone/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1223), oledMenuAnimationTick:50 (T1231), ensureOledMenuCanvas:67 (T1233), oledMenuAttachPanel:80 (T1235), oledMenuReattach:95 (T1236), oledMenuPresent:106 (T1237), __attribute__:133, renderOledSpecialScreen:225 (T1242), renderOledMenuScreen:316 (T1244), greyDiffuseRow:332 (T1245), oledGameplayPixelsImpl:349 (T1246), oledGameplayPixels:391 (T1247), OledGameTiming:399, oledGameTimingReport:401 (T1249), renderOledWorld:428 (T1250)

### `firmware/minespclone/device_log.h` (719 lines)

LogPx1Table:27, logPx1TableName:31 (T410), LogPx1Writer:50, logPx1WriterBytesFor:58 (T415), logPx1WriterBytesOf:63 (T416), logPx1Choose:70 (T418), logPx1FormatBytes:90 (T419), logLimitMaxIndex:117 (T429), logLimitEffective:126 (T430), logLimitBytes:131 (T431), menuLogEnsureDirectory:141 (T436), menuLogWriteFile:149 (T438), menuLogPx1Drain:156 (T439), menuLogRecordWrite:167 (T440), menuLogRecordFlush:175 (T441), menuLogCloseRecorder:183 (T442), menuLogSessionId:203 (T443), menuLogStartSession:212 (T444), menuLogReleasePx1ForWorld:284 (T445), LogUsage:299, menuLogScanUsage:300 (T446), menuLogTrimTo:329 (T447), menuLogRefreshUsage:346 (T448), menuLogPersistRecordSetting:352 (T449), menuLogSetWs:363 (T450), menuLogSaveOptions:375 (T451), menuLogLoadOptions:387 (T452), menuLogLoadRecordSetting:416 (T453), menuLogSetRecording:441 (T454), LogTiming:463, menuLogAppend:466 (T457), menuLogRefreshFiles:506 (T458), menuLogRemoveSessions:559 (T459), LogReader:610, platformLogImpl_P:664 (T472), platformLogImpl:666

### `firmware/minespclone/device_player.h` (233 lines)

updatePlayer:7 (T847)

### `firmware/minespclone/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20 (T852), Why:31, whyText:32 (T853), Phase:49, Result:51, State:58, Work:73, runConfig:78 (T857), runTableName:84 (T858), resultLine:90 (T859), syntheticLine:96 (T860), cleanup:112 (T862), finish:125 (T863), start:149 (T864), stepSource:173 (T866), openRun:208 (T867), timedWrite:237 (T868), encodeAndWrite:243 (T869), endRun:252 (T870), reportRun:265 (T871), stepRun:297 (T872), stepVerify:316 (T873), service:339 (T874)

### `firmware/minespclone/device_oled_2bit_impl.h` (1428 lines)

oled2:48, spiWiring:65 (T567), spiAvailable:73 (T569), transportForBoard:79 (T570), transportName:86 (T573), transportTag:90 (T574), planesOf:94 (T575), drawPlanes:102 (T577), cyclesPerUs:109 (T581), nowCycles:116 (T582), spiLoad:127 (T583), spiPump:140 (T586), spiTimerIsr:150 (T587), spiWaitIdle:157 (T588), spiSendRaw:158 (T597), spiOpen:162 (T592), spiAsyncStop:177 (T594), spiClose:186 (T593), spiPrepare:197 (T590), spiAsyncStart:201 (T595), spiSendAll:210 (T596), spiWaitOne:234, spiQueue:239, spiRun:283, spiTask:303, SlcItem:363, i2sFill:378 (T613), i2sIsr:394 (T614), i2sSetDividers:407 (T615), i2sDmaStart:415 (T616), i2sDmaStop:431 (T617), i2sProbeBit:438 (T619), i2sOpen:463 (T623), i2sWaitSent:516 (T620), i2sSendRaw:520 (T628), i2sAsyncStop:530 (T625), i2sClose:538 (T624), i2sPrepareStream:551 (T621), i2sAsyncStart:554 (T626), i2sSendAll:561 (T627), i2cCommands:590 (T637), hudPages:600 (T638), buildStreams:610 (T641), sendSetup:670 (T642), hudChanged:698 (T647), heapPlaneBytes:708 (T648), heapDmaBytes:715 (T650), freeBuffers:725 (T654), panelAcks:738 (T655), sessionStart:752 (T656), sessionStop:857 (T658), sessionBegin:875 (T659), sessionEnd:881 (T660), holdUntil:890 (T661), present:899 (T662), updateRate:983 (T663), gameplayHeapReserve:999 (T664), settingsLoad:1028 (T665), settingsSave:1062 (T666), probeStop:1081 (T673), probeStart:1095 (T674), probeService:1122 (T675), gameWorldEnd:1155 (T693), gameWorldBegin:1160 (T694), drawBodyText:1204 (T695), gameBody:1211 (T696), demoDrawInto:1236 (T697), drawPrompt:1260 (T699), demoStart:1287 (T701), demoExit:1301 (T702), demoApply:1311 (T703), labLogRow:1349 (T704), demoInput:1354 (T705), service:1403 (T706)

### `firmware/minespclone/oled_2bit_core.h` (1232 lines)

oled2:41, copyP:44 (T1522), appendP:51 (T1523), FlashText:57 (T1524), pairOf:67 (T1527), phasesFor:75 (T1531), phaseTiming:79 (T1532), PhaseWriter:103, phaseHold:132 (T1540), tablesInit:137 (T1548), expandByte:149 (T1549), buildCommands:154 (T1550), buildHead:167 (T1551), buildDataHead:179 (T1552), buildPageHeader:201 (T1553), buildHeadCommands:211 (T1554), buildTail:220 (T1555), mirrorByteAt:229 (T1557), planeByte:233 (T1558), mirrorPlane:239 (T1559), PlaneStream:267, ChunkPrefetch:388, levelOf:397 (T1567), Planes:405, Demo:417, drawDemoBody:424 (T1575), drawHud:481 (T1576), Transport:519, FastFamily:520, transportForFamily:526 (T1581), transportFromBits:536 (T1583), WriteMode:563, Settings:564, i2cClockHz:614 (T1587), spiClockIndexFor:619 (T1588), i2sSclHzFor:629 (T1589), i2cClockTop:641 (T1590), transportSclHz:646 (T1591), MuxMode:662, muxHoldStep:670 (T1592), settingsDefault:684 (T1593), planeTimeStep:707 (T1596), planeT10Of:724 (T1597), planeTimeOwn:729 (T1599), planeTimeStepOf:734 (T1600), muxHighOf:741 (T1601), muxHighCut:745 (T1602), muxHighMixed:749 (T1603), muxHighMax:753 (T1604), muxHighMin:758 (T1605), offsetAdjUsed:768 (T1607), startAdjUsed:772 (T1608), planeMapPerPlane:778 (T1611), lowMuxCommands:799 (T1616), lowStartLine:807 (T1617), planeOffset:820 (T1619), planeStartLine:824 (T1620), lowRestoreCommands:833 (T1621), planeMuxCommands:843 (T1622), startLineDelayUs:860 (T1623), releasePage:869 (T1624), parkwGapUs:875 (T1625), parkwShowUs:882 (T1626), startLineWaitUs:891 (T1628), settingsClamp:897 (T1629), setupCommands:922 (T1630), ssd1306CommandLen:939 (T1631), setupChunkLen:948 (T1632), sessionCommands:957 (T1633), refreshEstimateHz:965 (T1634), showMaskFor:974 (T1636), Row:980, PageItem:991, rowOpenTarget:1000 (T1642), rowVisible:1007 (T1643), rowStep:1018 (T1644), planeTimeText:1024 (T1645), hzShort:1030 (T1646), rowText:1037 (T1647), Change:1154, rowRepeats:1156 (T1648), rowAdjust:1162 (T1650)

### `firmware/minespclone/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121 (T1666), slotOfPulse:134 (T1667), probeLag:155 (T1668), Dividers:164, dividersFor:166 (T1669), idleFramesFor:179 (T1670)

### `firmware/minespclone/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269 (T302), checksumWords:304 (T312), stageNameP:317 (T313), stageName:429 (T314), storageOperationNameP:435 (T315), storageOperationName:456 (T316), storageContextNameP:462 (T317), storageContextName:487 (T318), storagePathHash:493 (T319), writeStorageOperationRecord:503 (T322), beginStorageOperation:512 (T323), endStorageOperation:537 (T324), readStorageOperationRecord:545 (T325), readBreadcrumb:554 (T326), readCrashRecord:562 (T327), readHeapSnapshotAt:573 (T328), readHeapSnapshot:581 (T329), readAdminPreHeapSnapshot:585 (T330), readAdminPostHeapSnapshot:589 (T331), readContStackSnapshot:593 (T332), contStackProbeIndex:600 (T333), recordContStackProbe:611 (T334), recordSplashHeapSnapshot:659 (T335), recordAdminHeapSnapshot:693 (T336), storeStage:721 (T337), stageForAppState:745 (T341), trackAppState:768 (T342), beginBoot:775 (T343), custom_crash_callback:892 (T344), setStorageContext:1021 (T320), setStage:1025 (T338), setStageQuiet:1026 (T339)

### `firmware/minespclone/device_oled_menu.h` (465 lines)

pixel:41 (T710), OledMenuCanvas:42 (T713), OledMenuItem:51, oledMenuFontPixel:317 (T741), renderOledMenu:325 (T742), oledMarqueeOverflowPx:402 (T743), oledMarqueeScrollPx:406 (T744), OledMarqueeState:411, oledMarqueeReset:417 (T745), oledMarqueeTick:421 (T746), oledMenuSplitDescription:443 (T747)

### `firmware/minespclone/menu_console.h` (269 lines)

MenuConsole:10 (T1463)

### `firmware/minespclone/menu_database.h` (269 lines)

MenuPageId:21, MenuItemId:47, MenuAction:193, MenuParamType:201, MenuActionParam:214, MenuDescriptor:221, menuDatabaseRead:232 (T1492), menuDatabaseReadChar:243 (T1493), menuDatabaseReadU16:251 (T1494), menuDatabaseIdValid:266 (T1496)

### `firmware/minespclone/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1370), font_resetClip:55 (T1371), font_load:61 (T1372), isPointerInFlash:86 (T1375), __attribute__:93, font_drawfunc:103 (T1378), font_draw:110 (T1379), font_text:221 (T1380), font_drawargs:231, font_string:252 (T1382), font_motionargs:258, font_string_motion:281 (T1385), font_width:295 (T1386)

### `firmware/minespclone/device_files.h` (988 lines)

filesPathOk:34 (T349), filesParam:49 (T350), filesNumParam:54 (T351), filesGate:67 (T352), filesJsonName:82 (T353), filesApiList:96 (T354), filesApiStat:156 (T355), filesApiRead:171 (T356), filesIsActiveLogUnder:211 (T359), filesIsDir:218 (T360), FilesOp:230, filesTreeSize:234 (T363), filesFirstChild:253 (T364), filesRemoveTree:269 (T365), filesCopyFile:279 (T366), filesCopyTree:298 (T367), filesServiceOps:323 (T368), filesReplyJson:351 (T369), filesApiOp:356 (T370), filesApiOpStatus:392 (T371), filesApiLogFlush:401 (T372), FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535 (T380), FilesUpload:558, filesUploadDrop:577 (T385), filesUploadBlock:583 (T386), filesUploadBody:601 (T387), filesApiUpload:651 (T388), filesApiDownload:676 (T389), px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974 (T390)

### `firmware/minespclone/server.h` (927 lines)

netPortalApply:39 (T2138), netPortalService:59 (T2139), WsControlState:68, netPortalForeignHost:92 (T2143), netPortalLanding:103 (T2144), sendSerialRaw:244, sendCmd:245, updateConsoleStatus:246, disconnectSerial:252, connectSerial:260, remoteLog:286, remoteRenderLog:287, remoteConsoleMaxWidth:293, setRemoteConsoleWidth:294, setRemoteConsoleOpen:295, endRemoteConsoleResize:299, pushKeys:310, sendRemoteKeyMask:311, selBlk:313, connectWS:318, resetJoy:404, joystickMove:405, bindHold:409, bindTap:412, addPreset:458, cameraCmd:473, restoreCamera:478, cameraResult:483, benchSelect:491, nextBench:492, runBench:501, stopBench:510, copyBench:511, benchResult:512, applyWifiConfig:518 (T2145), pollWifiStatusAsync:580 (T2146), AdminCommand:652, serviceAdmin:658 (T2152), adminSeed:707 (T2155), adminRoutes:711 (T2156), MscRouter:727, onAsyncWsEvent:745 (T2162), initWifiAndWebSocket:858 (T2163), broadcastTelemetry:889 (T2164)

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

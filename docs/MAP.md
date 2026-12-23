# Code map

Generated 2026-12-23 10:54:07 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `72ee6a08b044` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/types.h` | 13180 | 295 | Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta. |
| `firmware/minespclone/noise.h` | 1606 | 33 | Deterministic hashing and 2D/3D noise. |
| `firmware/minespclone/codec.h` | 4401 | 53 | R55 record framing and FNV-style checksum. |
| `firmware/minespclone/engine_state.h` | 3423 | 100 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/engine_config.h` | 1547 | 50 | Compile-time limits and defaults. |
| `firmware/minespclone/engine.h` | 568 | 24 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/generator.h` | 15112 | 289 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/world.h` | 132625 | 2592 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 28741 | 492 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 41946 | 791 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 7269 | 155 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 129828 | 2505 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 33423 | 742 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 22976 | 406 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 23311 | 491 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 116776 | 2375 | Shared UI (V63cs): menu model and settings, Wi-Fi manager logic, input, page changes, splash, frame dispatch; includes the files below. |
| `firmware/minespclone/device_ui_tft.h` | 36399 | 732 | ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD. |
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
| `firmware/minespclone/menu_database.h` | 9235 | 268 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 40907 | 371 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10338 | 305 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 64559 | 988 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 64930 | 927 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `platforms/nosdk32/nosdk32_boot.c` | 25689 | 729 | nosdk32 (bare-metal classic ESP32) runtime: call_start_cpu0 entry, watchdog disable, CCOUNT timing, polled UART0/GPIO/VSPI, ROM SPI flash calls, free-list heap, newlib stubs. |
| `platforms/nosdk32/main.cpp` | 1355 | 37 | nosdk32 entry translation unit: includes the firmware headers against platforms/nosdk32/shim and calls appSetup/appLoop. |
| `platforms/nosdk32/build-nosdk32.sh` | 3110 | 69 | Builds nosdk32 with xtensa-esp32-elf-gcc (MAIN_MHZ=240/160/80) into an app image for 0x10000. |
| `platforms/nosdk32/make-merged-bin.py` | 4103 | 88 | Wraps a nosdk32 0x10000 app image with bootloader + partitions into a 4 MB merged image for emulators. |
| `platforms/nosdk32/shim/Arduino.h` | 15938 | 380 | nosdk32 Arduino shim (String, Serial, millis, pins) over nosdk32_boot.c. |
| `desktop/native_platform.h` | 6451 | 163 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6483 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 2144 | 62 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 62089 | 812 | WASM adapter and lab/diagnostic exports used by the browser. |
| `web/simulator.html` | 24123 | 526 | Browser simulator UI: viewport, controls, touch, console, scenes, settings. |
| `web/map.html` | 17309 | 401 | Map / volumetric inspector page markup and styles. |
| `web/map.js` | 68291 | 1645 | Map / volumetric inspector logic (inside one IIFE). |
| `web/scene.js` | 18858 | 78 | SceneCodec: portable scene encode/decode, legacy import/export, archives. |
| `web/lab.js` | 10393 | 37 | createLab: wrapper around the WASM exports. |
| `web/ray_inspector.js` | 6214 | 27 | createRayInspector: ray plot panel. |
| `web/preview.js` | 2779 | 12 | Preview helper. |
| `web/status.html` | 590 | 15 | Opens the status board: redirects to doc.html?f=docs/DEVELOPMENT.md with a 60 s reload. |
| `web/doc.html` | 13912 | 261 | GitHub-style Markdown viewer for Pages (marked + GitHub CSS from CDN, built-in fallback renderer); ?f=path.md, ?refresh=seconds. |
| `web/index.html` | 250 | 12 | Web entry page. |
| `tests/cpp/streaming_failure_test.cpp` | 34191 | 624 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 17023 | 147 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 22093 | 326 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
| `tests/ui/run.sh` | 12869 | 155 | Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it). |
| `tools/paths.py` | 358 | 11 | Repository-relative firmware directory and version header for tools and workflows. |
| `tools/release_bump.py` | 9935 | 255 | Assigns version IDs to merged changelog fragments (docs/changes/*.md): CHANGELOG entry, version_history note, MINESPCLONE_VERSION, DEVELOPMENT.md header, VNEXT placeholder; --check / --dry-run. Run by .github/workflows/version-bump.yml. |
| `tests/cpp/release_bump_test.sh` | 4439 | 68 | Host test for tools/release_bump.py on a scratch copy (ID sequence, two fragments, version override, bad fragments). |
| `docs/changes/README.md` | 2683 | 54 | Changelog fragment format: PRs add docs/changes/<name>.md instead of bumping the version. |
| `tests/ui/web_routes_test.cpp` | 3454 | 48 | Host test: real initWifiAndWebSocket() registers all routes behind one handler; methods, 404s, trailing slash. |
| `tests/cpp/route_table_test.cpp` | 1619 | 33 | Native test for the compact route table (route_table.h). |
| `tests/ui/golden/menu_snapshot_oled.txt` | 20395 | 209 | Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor. |
| `tests/cpp/oled_marquee_state_test.cpp` | 3334 | 62 | Native test for the OLED description split and marquee state machine (device_oled_menu.h). |
| `tests/ui/golden/menu_snapshot.txt` | 99033 | 841 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 9027 | 172 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 5583 | 109 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2388 | 46 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 5993 | 88 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 6107 | 91 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 11306 | 86 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 27598 | 382 | Main native engine regression suite. |
| `scripts/build-wasm.sh` | 2712 | 90 | Build the WASM simulator. |
| `scripts/run-webserver.bat` | 102 | 4 | Serve the web/ folder locally. |

Other files present (not described above): `firmware/minespclone/about_sprites.h`, `firmware/minespclone/device_log_convert.h`, `firmware/minespclone/device_mem_view.h`, `firmware/minespclone/device_oled_screens.h`, `firmware/minespclone/display_mode.h`, `firmware/minespclone/firmware_version.h`, `firmware/minespclone/flash_guard.h`, `firmware/minespclone/iram_tier2.ld`, `firmware/minespclone/iram_tier3.ld`, `firmware/minespclone/iram_tiers.h`, `firmware/minespclone/keyboard_layout.h`, `firmware/minespclone/log_filter.h`, `firmware/minespclone/menu_pages.h`, `firmware/minespclone/net_names.h`, `firmware/minespclone/platform_flash.h`, `firmware/minespclone/platformio.ini`, `firmware/minespclone/px1.h`, `firmware/minespclone/render_output.h`, `firmware/minespclone/renderer_hsweep.h`, `firmware/minespclone/residency.h`, `firmware/minespclone/route_table.h`, `firmware/minespclone/ssd1306_clean.h`, `firmware/minespclone/surface_pool.h`, `firmware/minespclone/text_copy.h`, `firmware/minespclone/usb_host.h`, `firmware/minespclone/usb_ls.h`, `firmware/minespclone/view_distance.h`, `desktop/README.md`, `desktop/build-device-sdl.bat`, `desktop/build-device-sdl.sh`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/device_host.h`, `desktop/device_sdl.cpp`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/STUB_LICENSE.md`, `web/chunk_inspector.js`, `web/doc.css`, `web/docs_index.json`, `web/emulator.css`, `web/emulator.html`, `web/flasher.html`, `web/home.html`, `web/map.css`, `web/remote.html`, `web/renderlab.css`, `web/renderlab.html`, `web/sim-nosdk.js`, `web/sim_main.cpp`, `web/simulator.css`, `web/theme.css`, `web/volume_gl.js`, `tests/cpp/bayer42_test.cpp`, `tests/cpp/codec_test.cpp`, `tests/cpp/deferred_verify_test.cpp`, `tests/cpp/display_detect_test.cpp`, `tests/cpp/flash_full_test.cpp` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces. `(T812)` after a name means line 812 of [MAP-TREE.md](MAP-TREE.md), which lists what that function calls, which globals it reads and writes, and what calls it.

### `firmware/minespclone/types.h` (295 lines)

EngineConfig:17, DeviceConfigV1:38, decodeDeviceConfig:47 (T2198), encodeDeviceConfig:56 (T2199), BenchRequest:71, SweepStats:73, BlockID:153, __attribute__:179, SubChunkResidency:201, ChunkColumn:208, chunkSetNonempty:223 (T2208), chunkSetDirty:228 (T2210), chunkBinaryTag:232 (T2211), chunkSetBinaryTag:236 (T2213), chunkSubChunkResidency:240 (T2214), chunkSetSubChunkResidency:244 (T2215), chunkSubChunkIsResident:249 (T2216), RayHit:256, PlayerState:263, SavedWorldMeta:279

### `firmware/minespclone/generator.h` (289 lines)

fieldSeed:17 (T1401), riverDistance:25 (T1402), coastInfluence:35 (T1407), desertSuitability:40 (T1408), climateAt:48 (T1409), riverAvailability:59 (T1410), carveRegionalRiver:68 (T1411), terrainHeight:80 (T1413), shoreType:131 (T1414), terrainCave:153 (T1415), generateTrees:164 (T1419), cactusAllowed:202 (T1420), cactusHeightAt:208 (T1421), generateCacti:216 (T1422), generateSubchunk:242 (T1423), applyWorldPreset:282 (T1424)

### `firmware/minespclone/world.h` (2592 lines)

WorldPoolPlacement:55, worldPsramFreeBytes:59 (T2317), worldPsramLargestBlock:66 (T2318), worldNowMs:85 (T2321), worldFreeHeap:91 (T2322), StreamStats:103, PoolRecentEviction:138, worldPoolRecordPhysicsRequest:159 (T2338), worldPoolSlotRecentlyRequestedByPhysics:167 (T2340), worldPlayerProtectionBounds:179 (T2342), worldSubChunkProtectsPlayer:198 (T2343), worldPoolDiagResetWindow:213 (T2344), worldPoolDiagReset:217 (T2345), worldPoolDiagRecordLoad:224 (T2346), worldPoolDiagRecordEviction:241 (T2347), WorldStallKind:251, worldStallNote:256 (T2351), worldStallReport:264 (T2352), worldPoolDiagReport:275 (T2353), poolTake:299 (T2356), poolRelease:314 (T2357), poolSplitSlots:320 (T2359), poolHalfFree:327 (T2361), poolHalfTake:333 (T2362), poolHalfRelease:350 (T2363), poolResetFree:361 (T2364), poolHalfBytes:394 (T2376), __attribute__:397, subchunkGetVoxel:410 (T2378), subchunkSetVoxelRaw:415 (T2380), subchunkRebuildPyramid:421 (T2381), rawVoxelAt:425 (T2382), subchunkRebuildPyramidRaw:431 (T2383), subchunkUnpack:448 (T2384), subchunkMatchesRaw:456 (T2385), rawKinds:461 (T2386), subchunkStore:475 (T2387), poolReleaseSub:508 (T2388), poolTakeFor:515 (T2390), worldHalfCodecEnabled:533 (T2394), inlineSlabEncode:537 (T2395), inlineSlabVoxel:540 (T2396), inlineSlabMask:543 (T2397), inlineSlabFind:546 (T2398), chunkWriteInline:560 (T2399), alignas:563, binaryStoreFrom:572 (T2400), binaryStore:581 (T2401), binaryVoxel:585 (T2402), binaryVertical:590 (T2403), chunkHalf:595 (T2404), binaryHalf:598 (T2405), chunkBinary:601 (T2406), chunkFull:604 (T2407), chunkVoxel:607 (T2408), chunkYMask:612 (T2409), chunkVertical:616 (T2410), chunkCoarse:620 (T2411), chunkExtended:629 (T2412), chunkUnpack:632 (T2413), chunkMatchesRaw:645 (T2414), chunkBumpRevision:653 (T2415), chunkWriteBinary:661 (T2417), chunkChooseHalf:668 (T2418), chunkTakeRecord:673 (T2419), chunkReleaseRecord:689 (T2420), chunkReplaceRecord:697 (T2421), chunkColumnDirty:757 (T2424), chunkColumnNonempty:760 (T2425), chunkFailByte:786 (T2432), chunkFailSet:794 (T2434), chunkFailClear:804 (T2435), chunkFailDropColumn:811 (T2436), chunkVictimBlock:815 (T2438), chunkVictimExpire:820 (T2439), chunkFailResetAll:825 (T2440), worldLoadProbe:832, worldStreamStatsReport:842 (T2441), worldPrintChunksStatus:870 (T2442), worldCommandTokenEq:911 (T2443), worldPrintCommandHelp:926 (T2444), worldHandleConsoleCommand:949 (T2445), rebuildRenderYBounds:1063 (T2446), worldGetVoxel:1087 (T2447), worldSubChunkResidency:1108 (T2448), worldSubChunkIsKnown:1115 (T2449), worldSetVoxel:1122 (T2450), worldShiftLineLo:1173 (T2451), worldShiftLineHi:1177 (T2452), WorldRegionLogEntry:1185, worldRegionFileBytes:1188 (T2455), worldLogRegionAccess:1193 (T2456), worldLogSlotEvent:1213 (T2457), releaseWorldMemoryAfterSave:1223 (T2459), subchunkDistSq3D:1237 (T2460), unloadSubChunk:1245 (T2461), LoadResult:1265, worldCommitGenerated:1282 (T2462), GenJobState:1320, GenJob:1321, GenStats:1331, genJobFind:1334, genQueueFull:1341, genJobSubmit:1347, genJobRunOne:1363, worldGenJobsReset:1383, worldGenStatsReport:1395, worldGenCommit:1402, loadSubChunkResult:1437 (T2464), loadSubChunkResultImpl:1447 (T2465), loadSingleSubChunk:1554 (T2466), worldPreloadSpawnArea:1573 (T2471), evictFarthestSubChunk:1694 (T2472), worldHeapLowWarn:1755 (T2473), streamRetryOneFailed:1771 (T2474), StreamOrder:1813, resNearRadius:1821 (T2475), streamOrderPrepare:1827 (T2476), streamOrderClass:1870 (T2477), evictForLoad:1910 (T2478), update3DChunkStreamingImpl:1976 (T2479), update3DChunkStreaming:2100 (T2480), update3DChunkStreamingTick:2108 (T2481), worldPoolWindowLimit:2123 (T2482), worldInternalAllocate:2128 (T2483), tryAllocatePoolBuffer:2135 (T2484), worldWindowBytes:2158 (T2485), worldAllocateWindow:2169 (T2486), worldFreeWindow:2176 (T2487), worldInstallWindow:2183 (T2488), worldReleaseWindow:2196 (T2489), WorldViewDistance:2206, worldApplyViewDistance:2213 (T2490), WorldViewPlan:2238, worldPlanViewDistance:2244 (T2491), worldAllocationFailed:2269 (T2492), resetPoolAndGrid:2277 (T2493), worldRegrowPoolForSpawn:2410 (T2494), worldPreloadSpawnWithRetry:2422 (T2495), initNewWorld:2432 (T2496), continueSavedWorld:2486 (T2497), shiftWorldRingImpl:2544 (T2498), shiftWorldRing:2585 (T2499)

### `firmware/minespclone/region.h` (492 lines)

regionstore:7, path:13 (T1732), parseRegionPath:18 (T1734), CacheEntry:41, CacheStats:42, resizeCache:54 (T1743), RegionReadScratch:78, RegionScratchLock:82 (T1754), CompactWorkspace:93, CompactWorkspaceLease:104 (T1757), indexDirty:119 (T1760), dirtyLookup:144 (T1761), ScanSource:154, ScanStatus:157, ScanInfo:158, scanDetailedImpl:159 (T1765), scanDetailed:182 (T1767), snapshotMapStatuses:189 (T1769), mapFileStatuses:205 (T1770), mapRecordStatus:218 (T1771), compact:226 (T1779), appendFailName:231 (T1775), append:236 (T1776), compactColumnMaskFromTable:265 (T1778), DirtyCountContext:353, countDirtyVisitor:354 (T1780), NearestDirtyContext:358, nearestDirtyVisitor:359 (T1782), nextDirtyNearest:367 (T1783), DirtyRegionRef:374, regionDistanceSquared:375 (T1784), dirtyRegionLess:381 (T1785), dirtyRegionSiftDown:387 (T1786), sortDirtyRegionRefs:395 (T1787), DirtyRegionCollectContext:402, collectDirtyRegionVisitor:403 (T1788), compactOneRegion:409 (T1789), compactWorld:423 (T1790)

### `firmware/minespclone/storage.h` (791 lines)

getMetaFilePath:17 (T2138), refreshSavedWorldFlag:21 (T2139), PendingVerify:35, saveBytesChecksum:40 (T2141), saveEnterFlashFull:64 (T2150), saveFlashGate:75 (T2151), saveLogFsUsage:92 (T2152), saveOneDirtySubChunk:101 (T2153), saveColumnIfDirty:205 (T2154), verifyPendingSave:225 (T2157), saveQueueEdgeColumn:267 (T2158), serviceDirtySaveQueue:289 (T2159), SaveDiscoveryContext:329, saveDiscoveryVisitor:334 (T2163), saveProgressDraw:344 (T2164), saveProgressPaintChunkColumn:352 (T2165), SaveMapBuildContext:357, saveMapBuildVisitor:358 (T2166), saveProgressRefresh:389 (T2167), saveMapPaintRegionRecords:409 (T2168), saveCompactionProgress:419 (T2169), saveShouldStopCompaction:460 (T2170), writeSavedWorldMetaAtomic:465 (T2171), saveFullWorldStateToFlash:502 (T2172), saveFullWorldStateToFlashImpl:510 (T2173), deleteSavedWorldSlot:695 (T2174), SavedMetaStatus:706, inspectSavedWorldMeta:707 (T2175), readSavedWorldMetaCandidate:722 (T2176), readSavedWorldMeta:725 (T2177), finishTallMetaRecovery:769 (T2178), readStoredSubchunk:782 (T2179)

### `firmware/minespclone/physics.h` (155 lines)

engineStepPhysics:3 (T1668)

### `firmware/minespclone/renderer.h` (2505 lines)

RenderProf:8, AtlasByteRow:19, AtlasTable:25, AtlasIndexSequence:31, AtlasMakeIndexSequence:33, atlasGrassGreen:37 (T1834), atlasDirtBase:40 (T1835), atlasIntegerSqrt:43 (T1836), atlasWoodRing:47 (T1838), atlasWoodTopPixel:51 (T1839), atlasGlassPixel:59 (T1841), atlasCactusSidePixel:65 (T1842), atlasCactusTopPixel:68 (T1843), atlasSidePixel:72 (T1844), atlasTopPixel:90 (T1845), texelCacheReset:153 (T1856), texelCacheApply:158 (T1857), __attribute__:179, renderSky:218 (T1860), cloudCoarse:244 (T1864), cloudFine:249 (T1865), cloudMapRow:255 (T1866), CloudMap:259, cloudRgb565:268 (T1870), cloudChannel:271 (T1871), cloudFadeEntry:274 (T1872), CloudFade:278, cloudDriftStep:290 (T1879), cloudFrameSetup:297 (T1881), renderPixels:398 (T1892), renderPixelsClose:402 (T1893), rgb565:409 (T1894), initTexturesAndPalette:432 (T1896), hddaEmptySize:473 (T1897), hddaChunkEmptySize:484 (T1898), CubeExit:503, cubeCount8:504 (T1899), cubeExit8:512 (T1900), cubeAdvance:530 (T1901), hddaSkipCube:537 (T1902), blendSkyFog:599 (T1903), traceRaySpecialized:656 (T1909), traceCrosshairRay:853 (T1910), renderRowStart:879 (T1913), SweepRows:987, sweepBankRange:1003 (T1925), sweepOccupancy:1006 (T1926), sweepUnknown:1010 (T1927), reciprocalRefine:1036 (T1928), reciprocalNoDiv:1043 (T1929), sweepDelta:1060 (T1930), sweepShadePal:1079 (T1931), sweepShade:1089 (T1932), sweepAdvance:1099 (T1933), sweepChunkY:1104 (T1934), renderVerticalSweep:1374 (T1936), PlaneScopedCarry:1449, PlaneEdgeHistory:1534, planeEdgeRevision:1568 (T1958), PlaneLaneStorage:1585, PlaneLaneView:1597, planeLaneView:1607 (T1961), releasePlaneLanesSoA:1622 (T1963), preparePlaneLanesSoA:1635 (T1964), PlaneLane:1651, releasePlaneLanesAoS:1664 (T1967), preparePlaneLanesAoS:1671 (T1968), PlaneMask:1685, planeSelectAxis:1698 (T1976), renderPlaneSweepSoA:1713 (T1977), renderPlaneSweepAoS:2071 (T1978), engineRenderViewport:2433 (T1979)

### `firmware/minespclone/device_platform.h` (742 lines)

platformHeapTraceP:31 (T780), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T783), displayI2cProbe:195 (T789), displayI2cRecover:220 (T790), displayFindOled:236 (T791), displayUsePins:243 (T792), displayReclaimOledPins:251 (T793), displayDetect:263 (T794), platformOledMenuDrawPixel:301 (T795), platformOledMenuClear:310 (T796), platformOledDirectProbe:316 (T797), platformSsd1306Clean:334 (T798), platformBeginSsd1306Menu:343 (T799), platformPresentOledMenu:360 (T800), LGFX_ESP8266_ST7735:370 (T801), platformSaveUiBegin:418, platformSaveUiProgress:420, platformIoProbe:438, platformOpen:446 (T803), platformFileWrite:458 (T804), platformFileRead:464 (T805), platformFileSize:476 (T806), platformFileTruncate:482 (T807), platformFileSeek:495 (T808), platformFileFlush:501 (T809), platformFileClose:506 (T810), platformFinishWrite:511 (T811), platformExists:516 (T812), platformMkdir:522 (T813), platformRemoveDirectory:527 (T814), platformRemove:559 (T815), platformRename:565 (T816), platformNextDirty:571 (T817), platformVisitRegionFiles:594 (T818), platformMaxFreeBlock:618 (T820), platformHeapFragPct:625 (T821), platformIramUsed:638 (T826), platformIramTotal:647 (T827), platformDramStatic:654 (T828), platformHeapTotal:664 (T830), platformFlashChipSize:673 (T831), platformFreeStack:680 (T832), platformYield:691 (T834), platformSavePollCancel:700 (T835), platformLcdPixels:724 (T838), platformPixels:734 (T841)

### `firmware/minespclone/device_session.h` (406 lines)

AppState:4, BenchCamera:37, deviceSelectRenderer:66 (T897), deviceSetSweepWidth:71 (T898), deviceBenchWidthAllowed:76 (T899), deviceRenderViewport:80 (T900), viewDeviceResolution:101 (T902), viewApplyConfig:119 (T903), viewRequestedPool:128 (T904), viewRemotePoolAllowed:131 (T905), viewSetRemotePool:134 (T906), viewPrepareWorld:141 (T907), viewLogWorldAllocation:151 (T908), viewReadConfig:158 (T909), viewWriteConfig:179 (T910), loadConfig:192 (T911), saveConfig:310 (T912), startWorldFromMenu:346 (T913), stopWorldFromMenu:380 (T914)

### `firmware/minespclone/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T289), clearCameraInput:116 (T292), handleCameraCommand:121 (T293), appLoop:173 (T294)

### `firmware/minespclone/device_ui.h` (2375 lines)

DeviceMenuItem:35, MemDiag:106, memDiagTrack:107 (T968), memDiagSample:112 (T969), menuOpenMemDiag:121 (T972), memDiagTick:129 (T973), tftNameLinkOk:136 (T974), tftStatusPageTick:142 (T977), menuStatusSync:153 (T978), menuContainsIgnoreCase:183 (T979), menuLogReadVisualRow:208 (T981), menuLogCountVisualRows:229 (T982), menuLogViewRows:255 (T983), menuLogScrollClamp:261 (T984), menuLogOpenSaved:269 (T985), menuLogFetchSavedWindow:281 (T986), menuAboutLogoSlice:441 (T989), menuAboutTitle:446 (T990), menuOpenAbout:449 (T991), menuSetItem:462 (T992), menuPageForState:472 (T993), menuStateForPage:498 (T994), menuTftItemIdForIndex:524 (T995), menuSetTftDescription:542 (T996), menuPx1Hint:551 (T998), menuPx1BenchHint:589 (T999), menuPoolCapacity:614 (T1000), menuPoolHint:629 (T1001), menuViewHint:650 (T1002), menuViewLocked:664 (T1003), menuViewSave:671 (T1004), menuWindowBaseFor:681 (T1006), menuAssignTftDescriptions:687 (T1007), menuItemCountForState:718 (T1008), menuRowOfItem:725 (T1009), menuLabelForRow:733 (T1011), MenuInput:752, MenuSetting:753, menuResFeatureFlip:926 (T1059), menuWifiModePick:996 (T1093), menuLogToggleCategory:1069 (T1109), menuLogConvert:1095 (T1127), menuLogPickStart:1100 (T1128), menuLogApplyLimit:1118 (T1135), menuEraseAndRestart:1204 (T1149), menuSettingFor:1428 (T1174), menuBuildItems:1440 (T1175), menuLogSelectionHint:1491 (T1176), menuTitleForState:1539 (T1177), menuRenderDiagFinish:1570 (T1178), wifiManagerStartScan:1588 (T1179), wifiManagerPollScan:1608 (T1180), wifiManagerBeginPassword:1641 (T1181), wifiManagerConnectCandidate:1660 (T1182), wifiKeyboardNavigate:1694 (T1184), wifiKeyboardType:1700 (T1186), wifiManagerKeyboardAction:1704 (T1187), wifiManagerHandleInput:1761 (T1188), drawSplashScreen:1806 (T1189), wifiCaretBlinkTick:1859 (T1190), renderMenuScreen:1877 (T1191), menuEnterPage:1913 (T1192), menuLeavePage:1932 (T1193), menuRunDescriptorAction:1950 (T1194), uiTrace:1961 (T1195), menuRowRepeats:1996 (T1197), menuCursorRepeats:2007 (T1198), menuO2SettingRow:2015 (T1199), handleMenuAction:2042 (T1200), activeSerialKeyMask:2157 (T1203), dispatchSerialRemotePacket:2161 (T1204), updateMenuInput:2224 (T1205), renderFrame:2366 (T1206)

### `firmware/minespclone/device_ui_tft.h` (732 lines)

deviceUiDrawText:8 (T1251), deviceUiDrawTextfP:16 (T1252), saveUiColor:31 (T1253), saveUiGeometry:38 (T1254), saveUiDrawTextAndBar:50 (T1255), platformSaveUiBegin:63 (T1257), platformSaveUiProgress:76 (T1258), platformSaveUiClearMap:83 (T1259), platformSaveUiPaintRect:91 (T1260), tftGrassBlock:108 (T1261), menuAboutTitleTft:137 (T1263), menuAboutSpriteTft:144 (T1264), menuLogRenderSavedFile:152 (T1265), menuDescriptionBasicColor:189 (T1266), menuDescriptionIndexedColor:200 (T1267), menuDescriptionApplySgr:212 (T1268), menuTftDescriptionChar:234 (T1269), menuTftNextWordWidth:241 (T1270), menuRenderDescription:265 (T1271), menuRenderConsole:347 (T1272), wifiKeyboardTftText:406 (T1277), wifiKeyboardTftTextWidth:409 (T1278), renderWifiManagerTft:418 (T1280), __attribute__:490, renderMenuScreenTft:605 (T1283), renderServerStatsDisplay:690 (T1284), renderLcdWorld:714 (T1285)

### `firmware/minespclone/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1219), oledMenuAnimationTick:50 (T1227), ensureOledMenuCanvas:67 (T1229), oledMenuAttachPanel:80 (T1231), oledMenuReattach:95 (T1232), oledMenuPresent:106 (T1233), __attribute__:133, renderOledSpecialScreen:225 (T1238), renderOledMenuScreen:316 (T1240), greyDiffuseRow:332 (T1241), oledGameplayPixelsImpl:349 (T1242), oledGameplayPixels:391 (T1243), OledGameTiming:399, oledGameTimingReport:401 (T1245), renderOledWorld:428 (T1246)

### `firmware/minespclone/device_log.h` (719 lines)

LogPx1Table:27, logPx1TableName:31 (T409), LogPx1Writer:50, logPx1WriterBytesFor:58 (T414), logPx1WriterBytesOf:63 (T415), logPx1Choose:70 (T417), logPx1FormatBytes:90 (T418), logLimitMaxIndex:117 (T428), logLimitEffective:126 (T429), logLimitBytes:131 (T430), menuLogEnsureDirectory:141 (T435), menuLogWriteFile:149 (T437), menuLogPx1Drain:156 (T438), menuLogRecordWrite:167 (T439), menuLogRecordFlush:175 (T440), menuLogCloseRecorder:183 (T441), menuLogSessionId:203 (T442), menuLogStartSession:212 (T443), menuLogReleasePx1ForWorld:284 (T444), LogUsage:299, menuLogScanUsage:300 (T445), menuLogTrimTo:329 (T446), menuLogRefreshUsage:346 (T447), menuLogPersistRecordSetting:352 (T448), menuLogSetWs:363 (T449), menuLogSaveOptions:375 (T450), menuLogLoadOptions:387 (T451), menuLogLoadRecordSetting:416 (T452), menuLogSetRecording:441 (T453), LogTiming:463, menuLogAppend:466 (T456), menuLogRefreshFiles:506 (T457), menuLogRemoveSessions:559 (T458), LogReader:610, platformLogImpl_P:664 (T471), platformLogImpl:666

### `firmware/minespclone/device_player.h` (233 lines)

updatePlayer:7 (T845)

### `firmware/minespclone/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20 (T850), Why:31, whyText:32 (T851), Phase:49, Result:51, State:58, Work:73, runConfig:78 (T855), runTableName:84 (T856), resultLine:90 (T857), syntheticLine:96 (T858), cleanup:112 (T860), finish:125 (T861), start:149 (T862), stepSource:173 (T864), openRun:208 (T865), timedWrite:237 (T866), encodeAndWrite:243 (T867), endRun:252 (T868), reportRun:265 (T869), stepRun:297 (T870), stepVerify:316 (T871), service:339 (T872)

### `firmware/minespclone/device_oled_2bit_impl.h` (1428 lines)

oled2:48, spiWiring:65 (T566), spiAvailable:73 (T568), transportForBoard:79 (T569), transportName:86 (T572), transportTag:90 (T573), planesOf:94 (T574), drawPlanes:102 (T576), cyclesPerUs:109 (T580), nowCycles:116 (T581), spiLoad:127 (T582), spiPump:140 (T585), spiTimerIsr:150 (T586), spiWaitIdle:157 (T587), spiSendRaw:158 (T596), spiOpen:162 (T591), spiAsyncStop:177 (T593), spiClose:186 (T592), spiPrepare:197 (T589), spiAsyncStart:201 (T594), spiSendAll:210 (T595), spiWaitOne:234, spiQueue:239, spiRun:283, spiTask:303, SlcItem:363, i2sFill:378 (T612), i2sIsr:394 (T613), i2sSetDividers:407 (T614), i2sDmaStart:415 (T615), i2sDmaStop:431 (T616), i2sProbeBit:438 (T618), i2sOpen:463 (T622), i2sWaitSent:516 (T619), i2sSendRaw:520 (T627), i2sAsyncStop:530 (T624), i2sClose:538 (T623), i2sPrepareStream:551 (T620), i2sAsyncStart:554 (T625), i2sSendAll:561 (T626), i2cCommands:590 (T636), hudPages:600 (T637), buildStreams:610 (T640), sendSetup:670 (T641), hudChanged:698 (T646), heapPlaneBytes:708 (T647), heapDmaBytes:715 (T649), freeBuffers:725 (T653), panelAcks:738 (T654), sessionStart:752 (T655), sessionStop:857 (T657), sessionBegin:875 (T658), sessionEnd:881 (T659), holdUntil:890 (T660), present:899 (T661), updateRate:983 (T662), gameplayHeapReserve:999 (T663), settingsLoad:1028 (T664), settingsSave:1062 (T665), probeStop:1081 (T672), probeStart:1095 (T673), probeService:1122 (T674), gameWorldEnd:1155 (T692), gameWorldBegin:1160 (T693), drawBodyText:1204 (T694), gameBody:1211 (T695), demoDrawInto:1236 (T696), drawPrompt:1260 (T698), demoStart:1287 (T700), demoExit:1301 (T701), demoApply:1311 (T702), labLogRow:1349 (T703), demoInput:1354 (T704), service:1403 (T705)

### `firmware/minespclone/oled_2bit_core.h` (1232 lines)

oled2:41, copyP:44 (T1516), appendP:51 (T1517), FlashText:57 (T1518), pairOf:67 (T1521), phasesFor:75 (T1525), phaseTiming:79 (T1526), PhaseWriter:103, phaseHold:132 (T1534), tablesInit:137 (T1542), expandByte:149 (T1543), buildCommands:154 (T1544), buildHead:167 (T1545), buildDataHead:179 (T1546), buildPageHeader:201 (T1547), buildHeadCommands:211 (T1548), buildTail:220 (T1549), mirrorByteAt:229 (T1551), planeByte:233 (T1552), mirrorPlane:239 (T1553), PlaneStream:267, ChunkPrefetch:388, levelOf:397 (T1561), Planes:405, Demo:417, drawDemoBody:424 (T1569), drawHud:481 (T1570), Transport:519, FastFamily:520, transportForFamily:526 (T1575), transportFromBits:536 (T1577), WriteMode:563, Settings:564, i2cClockHz:614 (T1581), spiClockIndexFor:619 (T1582), i2sSclHzFor:629 (T1583), i2cClockTop:641 (T1584), transportSclHz:646 (T1585), MuxMode:662, muxHoldStep:670 (T1586), settingsDefault:684 (T1587), planeTimeStep:707 (T1590), planeT10Of:724 (T1591), planeTimeOwn:729 (T1593), planeTimeStepOf:734 (T1594), muxHighOf:741 (T1595), muxHighCut:745 (T1596), muxHighMixed:749 (T1597), muxHighMax:753 (T1598), muxHighMin:758 (T1599), offsetAdjUsed:768 (T1601), startAdjUsed:772 (T1602), planeMapPerPlane:778 (T1605), lowMuxCommands:799 (T1610), lowStartLine:807 (T1611), planeOffset:820 (T1613), planeStartLine:824 (T1614), lowRestoreCommands:833 (T1615), planeMuxCommands:843 (T1616), startLineDelayUs:860 (T1617), releasePage:869 (T1618), parkwGapUs:875 (T1619), parkwShowUs:882 (T1620), startLineWaitUs:891 (T1622), settingsClamp:897 (T1623), setupCommands:922 (T1624), ssd1306CommandLen:939 (T1625), setupChunkLen:948 (T1626), sessionCommands:957 (T1627), refreshEstimateHz:965 (T1628), showMaskFor:974 (T1630), Row:980, PageItem:991, rowOpenTarget:1000 (T1636), rowVisible:1007 (T1637), rowStep:1018 (T1638), planeTimeText:1024 (T1639), hzShort:1030 (T1640), rowText:1037 (T1641), Change:1154, rowRepeats:1156 (T1642), rowAdjust:1162 (T1644)

### `firmware/minespclone/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121 (T1660), slotOfPulse:134 (T1661), probeLag:155 (T1662), Dividers:164, dividersFor:166 (T1663), idleFramesFor:179 (T1664)

### `firmware/minespclone/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269 (T301), checksumWords:304 (T311), stageNameP:317 (T312), stageName:429 (T313), storageOperationNameP:435 (T314), storageOperationName:456 (T315), storageContextNameP:462 (T316), storageContextName:487 (T317), storagePathHash:493 (T318), writeStorageOperationRecord:503 (T321), beginStorageOperation:512 (T322), endStorageOperation:537 (T323), readStorageOperationRecord:545 (T324), readBreadcrumb:554 (T325), readCrashRecord:562 (T326), readHeapSnapshotAt:573 (T327), readHeapSnapshot:581 (T328), readAdminPreHeapSnapshot:585 (T329), readAdminPostHeapSnapshot:589 (T330), readContStackSnapshot:593 (T331), contStackProbeIndex:600 (T332), recordContStackProbe:611 (T333), recordSplashHeapSnapshot:659 (T334), recordAdminHeapSnapshot:693 (T335), storeStage:721 (T336), stageForAppState:745 (T340), trackAppState:768 (T341), beginBoot:775 (T342), custom_crash_callback:892 (T343), setStorageContext:1021 (T319), setStage:1025 (T337), setStageQuiet:1026 (T338)

### `firmware/minespclone/device_oled_menu.h` (465 lines)

pixel:41 (T709), OledMenuCanvas:42 (T712), OledMenuItem:51, oledMenuFontPixel:317 (T740), renderOledMenu:325 (T741), oledMarqueeOverflowPx:402 (T742), oledMarqueeScrollPx:406 (T743), OledMarqueeState:411, oledMarqueeReset:417 (T744), oledMarqueeTick:421 (T745), oledMenuSplitDescription:443 (T746)

### `firmware/minespclone/menu_console.h` (269 lines)

MenuConsole:10 (T1457)

### `firmware/minespclone/menu_database.h` (268 lines)

MenuPageId:21, MenuItemId:47, MenuAction:192, MenuParamType:200, MenuActionParam:213, MenuDescriptor:220, menuDatabaseRead:231 (T1486), menuDatabaseReadChar:242 (T1487), menuDatabaseReadU16:250 (T1488), menuDatabaseIdValid:265 (T1490)

### `firmware/minespclone/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1366), font_resetClip:55 (T1367), font_load:61 (T1368), isPointerInFlash:86 (T1371), __attribute__:93, font_drawfunc:103 (T1374), font_draw:110 (T1375), font_text:221 (T1376), font_drawargs:231, font_string:252 (T1378), font_motionargs:258, font_string_motion:281 (T1381), font_width:295 (T1382)

### `firmware/minespclone/device_files.h` (988 lines)

filesPathOk:34 (T348), filesParam:49 (T349), filesNumParam:54 (T350), filesGate:67 (T351), filesJsonName:82 (T352), filesApiList:96 (T353), filesApiStat:156 (T354), filesApiRead:171 (T355), filesIsActiveLogUnder:211 (T358), filesIsDir:218 (T359), FilesOp:230, filesTreeSize:234 (T362), filesFirstChild:253 (T363), filesRemoveTree:269 (T364), filesCopyFile:279 (T365), filesCopyTree:298 (T366), filesServiceOps:323 (T367), filesReplyJson:351 (T368), filesApiOp:356 (T369), filesApiOpStatus:392 (T370), filesApiLogFlush:401 (T371), FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535 (T379), FilesUpload:558, filesUploadDrop:577 (T384), filesUploadBlock:583 (T385), filesUploadBody:601 (T386), filesApiUpload:651 (T387), filesApiDownload:676 (T388), px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974 (T389)

### `firmware/minespclone/server.h` (927 lines)

netPortalApply:39 (T2108), netPortalService:59 (T2109), WsControlState:68, netPortalForeignHost:92 (T2113), netPortalLanding:103 (T2114), sendSerialRaw:244, sendCmd:245, updateConsoleStatus:246, disconnectSerial:252, connectSerial:260, remoteLog:286, remoteRenderLog:287, remoteConsoleMaxWidth:293, setRemoteConsoleWidth:294, setRemoteConsoleOpen:295, endRemoteConsoleResize:299, pushKeys:310, sendRemoteKeyMask:311, selBlk:313, connectWS:318, resetJoy:404, joystickMove:405, bindHold:409, bindTap:412, addPreset:458, cameraCmd:473, restoreCamera:478, cameraResult:483, benchSelect:491, nextBench:492, runBench:501, stopBench:510, copyBench:511, benchResult:512, applyWifiConfig:518 (T2115), pollWifiStatusAsync:580 (T2116), AdminCommand:652, serviceAdmin:658 (T2122), adminSeed:707 (T2125), adminRoutes:711 (T2126), MscRouter:727, onAsyncWsEvent:745 (T2132), initWifiAndWebSocket:858 (T2133), broadcastTelemetry:889 (T2134)

### `platforms/nosdk32/nosdk32_boot.c` (729 lines)

read_ccount:126, nosdk_cycles:145, nosdk_micros:152, nosdk_millis:157, nosdk_delay_us:162, nosdk_delay_ms:167, nosdk_yield:171, nosdk_uart_putc:176, nosdk_uart_write:185, nosdk_uart_available:189, nosdk_uart_read:197, nosdk_pin_mode:207, nosdk_digital_write:223, nosdk_digital_read:238, nosdk32_vspi_wait:250, nosdk32_vspi_init:256, nosdk32_vspi_write_bytes:289, nosdk32_vspi_write_byte:315, nosdk_flash_read:320, nosdk_flash_write:329, nosdk_flash_erase_sector:338, nosdk_restart:347, reg_set_field:361, nosdk32_xtal_mhz:365, nosdk32_cpu_mhz_from_regs:372, nosdk32_set_cpu_pll:387, nosdk32_clock_init:446, nosdk32_partitions_init:478, heap_init:524, malloc:534, free:555, calloc:569, realloc:576, nosdk_heap_total:588, nosdk_free_heap:592, nosdk_max_free_block:598, call_start_cpu0:605, nosdk_flash_write_sector:653, _reent:662, pthread_setcancelstate:668, _write_r:680, _read_r:690, _close_r:695, _lseek_r:700, _fstat_r:705, _getpid_r:714, _kill_r:719, _exit:724

### `platforms/nosdk32/shim/Arduino.h` (380 lines)

__FlashStringHelper:40, snprintf_P:54, vTaskDelay:91, vTaskDelete:92, timer0_write:127, nosdk_ccount:135, nosdk_cycles64:148, delayMicroseconds:156, delay:161, yield:164, optimistic_yield:165, String:173, Print:270, Stream:310, NosdkSerial:318, NosdkESP:338

### `desktop/native_platform.h` (163 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:72, platformFileRead:75, platformFileSize:78, platformFileSeek:86, platformFileTruncate:91, platformFileClose:100, platformFinishWrite:104, platformMkdir:111, platformRemove:114, platformRename:117, platformRemoveDirectory:122, platformVisitRegionFiles:126, platformYield:143, platformBeginPixels:150, platformEndPixels:151, platformPixels:152, platformSaveUiBegin:157, platformSaveUiProgress:158, platformSaveUiClearMap:159, platformSaveUiPaintRect:160, platformSaveUiReset:161, saveConfig:162

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (812 lines)

malloc:41 (T33), free:47 (T34), std:51, PlatformFile:56, platformMkdir:66 (T53), platformVisitRegionFiles:73 (T58), platformSaveUiBegin:76 (T59), platformSaveUiProgress:77 (T60), platformSaveUiClearMap:78 (T61), platformSaveUiPaintRect:79 (T62), platformSaveUiReset:80 (T63), platformYield:83 (T66), BrowserSerialShim:89, sscanf:92 (T72), platformLog:114 (T80), platformBeginPixels:128 (T82), LabRayEvent:130, NativeRay:144, SweepTraceEvent:164, sweepTraceBegin:174 (T112), sweepTraceEvent:179 (T113), sweepTraceEnd:184 (T114), planeTraceRow:199 (T120), planeTraceEvent:204 (T121), browserGuardAllocate:224 (T126), browserWindowAllocate:230 (T129), browserWindowFree:235 (T130), saveConfig:238, labChunk:277 (T168), labStoredChunk:289 (T171), labAnalyzeRaw:295 (T172), labStorageTest:304 (T173), labTraceRay:321 (T182), labStepAnalog:340 (T183), labCommandRun:369 (T189), labLimits:378 (T193), ChunkInspectRam:408, chunkInspectCell:418 (T200), labChunkVoxels:440 (T203), labChunkInspect:447 (T204), labPlaneCache:483 (T208), labResFeatures:495 (T210), labSweepTraceSlice:505 (T212), labPlaneTraceSlice:516 (T213), fog888:549 (T231), metricFor:559 (T237), heatColor:566 (T239), diagnosticShade:569 (T240), DiagnosticCube:576, representative:578 (T243), entryAxis:585 (T244), occupancyColor:592 (T245), hierarchyRGB:599 (T246), renderVisitRGB:606 (T247), wirePlane:619 (T248), wireColor:625 (T249), renderWireframe:635 (T251), faceWireEdge:649 (T252), normalMapColor:655 (T253), renderNormalMap:664 (T254), localNormalMapColor:673 (T255), renderLocalNormalMap:698 (T256), renderFaceWireframe:705 (T257), distanceSample:713 (T258), finishDistance:718 (T259), labDiagnostic:727 (T260), renderHSweepCacheRate:771 (T261), labNativeDiagnostic:794 (T262)

### `web/simulator.html` (526 lines)

decodeBase64:128, storeGet:134, storeSet:135, isTouchDevice:148, say:157, setTouchVisible:159, applyScreenButtons:189, nextZoom:198, refreshZoomButtons:211, applyZoom:219, setZoom:226, pushKeys:257, sync:259, boot:269, restart:328, resetJoy:357, joystickMove:364, x:366, bindHoldButton:393, bindTapButton:409, endLookDrag:450, setLookMode:456, startLookDrag:478

### `web/map.js` (1645 lines)

hasWorkingWorld:7, readWorkingWorldLegacy:16, writeWorkingWorldLegacy:47, bin:100, worldHeight:103, syncHeightControls:104, get:111, dims:129, loc:132, ramp:136, topMaterial:139, paint:154, encodingStats:175, surface:221, heightAt:252, drawSurface:256, distribution:292, row:320, inspect:337, bounds:370, selectionBounds:378, centerSelection:381, previewBounds:396, viewKey:399, buildAtlasRaster:402, buildRaster:446, draw:541, drawAtlas:600, atlasColor:630, requestDraw:668, zoom:674, settle:682, localPoint:690, showSelection:694, clearSelection:698, validPresetVersion:813, applySeed:816, voxelAt:871, fieldAt:878, fieldColor:881, isUnderground:887, drawVoxelChanges:890, drawUnderground:909, inspectVolume:944, renderVolume:1001, renderCanvasVolume:1038, refreshSceneList:1172, syncSceneButtons:1184, invalidateSceneView:1197, compareChunks:1206, jumpToCamera:1227, attachScene:1238, detachScene:1270, drawSceneOverlay:1284, sceneTask:1339, transportLab:1353, currentScene:1356, compactCurrent:1391, loadSceneValue:1394, clampVolPan:1505

### `web/scene.js` (78 lines)

equal:10, b64:11, un64:12, code64:13, uncode64:14, memoryStorage:15, concat:16, transform:17, hash:18, recordHash:19, validateWorld:20, defaults:21, settings:22, readMeta:25, workingHeight:26, writeMeta:27, configure:28, validateRecord:29, snapshotKeys:30, dirtyKeys:31, validateCoord:32, validateRaw:33, sorted:34, fromLegacy:35, recordHeader:48, packRows:49, groupRows:57, unpack:58, xor:59, sparse:60, validateBounds:61, encode:62, binaryArchive:65, decode:66, toLegacy:72, namedKeys:73, downloadArchive:74, camera:75

### `web/lab.js` (37 lines)

createLab:2, mem:4, keys:6, chunkStats:21, chunkRam:22

### `web/ray_inspector.js` (27 lines)

createRayInspector:2, dot:4, axis:6, pos:7, line:11, point:12, screenDraw:13, clip:15, cube:16, rebuild:17, draw:18, pixel:23

### `web/doc.html` (261 lines)

normalizeDocPath:57, resolveRel:65, slugify:76, esc:81, inlineMd:82, fallbackRender:86, flushP:88, closeL:89, postProcess:110, load:133, renderDocTree:164, q:168, highlightSidebar:214, loadDocIndex:227, start:247

### `tests/ui/ui_harness.cpp` (326 lines)

esc:25, StateInfo:30, resetWorld:46, dumpCfg:60, snapshotItems:68, oledSection:90, main:228

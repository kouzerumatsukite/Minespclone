# Code map

Generated 2026-12-23 10:12:56 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `0927be200f0b` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/types.h` | 11776 | 281 | Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta. |
| `firmware/minespclone/noise.h` | 1606 | 33 | Deterministic hashing and 2D/3D noise. |
| `firmware/minespclone/codec.h` | 4401 | 53 | R55 record framing and FNV-style checksum. |
| `firmware/minespclone/engine_state.h` | 3423 | 100 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/engine_config.h` | 1547 | 50 | Compile-time limits and defaults. |
| `firmware/minespclone/engine.h` | 568 | 24 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/generator.h` | 13906 | 276 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/world.h` | 130506 | 2567 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 27670 | 479 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 39534 | 759 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 7269 | 155 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 127667 | 2488 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 33423 | 742 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 22486 | 399 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 23299 | 491 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 115842 | 2366 | Shared UI (V63cs): menu model and settings, Wi-Fi manager logic, input, page changes, splash, frame dispatch; includes the files below. |
| `firmware/minespclone/device_ui_tft.h` | 36399 | 732 | ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD. |
| `firmware/minespclone/device_ui_oled.h` | 26953 | 512 | SSD1306 drawing (V63cs): menu canvas/panel/preview, special screens, menu screen, OLED-only gameplay. |
| `firmware/minespclone/device_log.h` | 35608 | 719 | Session-log recorder (V63cs): Log to Flash state, PX1 writer, sessions, trimming, options, LogReader, platformLogImpl. |
| `firmware/minespclone/device_player.h` | 9590 | 233 | Gameplay input to engineStepPhysics (V63cs). |
| `firmware/minespclone/device_px1_bench.h` | 17312 | 350 | Experimental > Benchmark PX1-K: every log option timed on the device, results in /logs/px1bench.txt (V63dk). |
| `firmware/minespclone/device_oled_2bit.h` | 3696 | 68 | Experimental > OLED Special Mode: grey-mode settings (saved/live) and declarations used by the menu (V63dz/V63ea). |
| `firmware/minespclone/device_oled_2bit_impl.h` | 80394 | 1428 | OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) / I2S / I2S Async (SLC DMA) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea). |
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
| `firmware/minespclone/menu_database.h` | 9205 | 267 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 40521 | 368 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10338 | 305 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 64559 | 988 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 64921 | 927 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `platforms/nosdk32/nosdk32_boot.c` | 25689 | 729 | nosdk32 (bare-metal classic ESP32) runtime: call_start_cpu0 entry, watchdog disable, CCOUNT timing, polled UART0/GPIO/VSPI, ROM SPI flash calls, free-list heap, newlib stubs. |
| `platforms/nosdk32/main.cpp` | 1355 | 37 | nosdk32 entry translation unit: includes the firmware headers against platforms/nosdk32/shim and calls appSetup/appLoop. |
| `platforms/nosdk32/build-nosdk32.sh` | 3110 | 69 | Builds nosdk32 with xtensa-esp32-elf-gcc (MAIN_MHZ=240/160/80) into an app image for 0x10000. |
| `platforms/nosdk32/make-merged-bin.py` | 4103 | 88 | Wraps a nosdk32 0x10000 app image with bootloader + partitions into a 4 MB merged image for emulators. |
| `platforms/nosdk32/shim/Arduino.h` | 15938 | 380 | nosdk32 Arduino shim (String, Serial, millis, pins) over nosdk32_boot.c. |
| `desktop/native_platform.h` | 6451 | 163 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6483 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 2144 | 62 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 61505 | 807 | WASM adapter and lab/diagnostic exports used by the browser. |
| `web/simulator.html` | 24123 | 526 | Browser simulator UI: viewport, controls, touch, console, scenes, settings. |
| `web/map.html` | 16976 | 397 | Map / volumetric inspector page markup and styles. |
| `web/map.js` | 67003 | 1631 | Map / volumetric inspector logic (inside one IIFE). |
| `web/scene.js` | 17527 | 68 | SceneCodec: portable scene encode/decode, legacy import/export, archives. |
| `web/lab.js` | 10189 | 37 | createLab: wrapper around the WASM exports. |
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
| `tests/ui/golden/menu_snapshot_oled.txt` | 20191 | 208 | Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor. |
| `tests/cpp/oled_marquee_state_test.cpp` | 3334 | 62 | Native test for the OLED description split and marquee state machine (device_oled_menu.h). |
| `tests/ui/golden/menu_snapshot.txt` | 98088 | 834 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 9027 | 172 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 5583 | 109 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2388 | 46 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 5993 | 88 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 6107 | 91 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 11306 | 86 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 27598 | 382 | Main native engine regression suite. |
| `scripts/build-wasm.sh` | 2603 | 87 | Build the WASM simulator. |
| `scripts/run-webserver.bat` | 102 | 4 | Serve the web/ folder locally. |

Other files present (not described above): `firmware/minespclone/about_sprites.h`, `firmware/minespclone/device_log_convert.h`, `firmware/minespclone/device_mem_view.h`, `firmware/minespclone/device_oled_screens.h`, `firmware/minespclone/display_mode.h`, `firmware/minespclone/firmware_version.h`, `firmware/minespclone/flash_guard.h`, `firmware/minespclone/iram_tier2.ld`, `firmware/minespclone/iram_tier3.ld`, `firmware/minespclone/iram_tiers.h`, `firmware/minespclone/keyboard_layout.h`, `firmware/minespclone/log_filter.h`, `firmware/minespclone/menu_pages.h`, `firmware/minespclone/net_names.h`, `firmware/minespclone/platform_flash.h`, `firmware/minespclone/platformio.ini`, `firmware/minespclone/px1.h`, `firmware/minespclone/render_output.h`, `firmware/minespclone/renderer_hsweep.h`, `firmware/minespclone/residency.h`, `firmware/minespclone/route_table.h`, `firmware/minespclone/ssd1306_clean.h`, `firmware/minespclone/surface_pool.h`, `firmware/minespclone/text_copy.h`, `firmware/minespclone/usb_host.h`, `firmware/minespclone/usb_ls.h`, `firmware/minespclone/view_distance.h`, `desktop/README.md`, `desktop/build-device-sdl.bat`, `desktop/build-device-sdl.sh`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/device_host.h`, `desktop/device_sdl.cpp`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/STUB_LICENSE.md`, `web/chunk_inspector.js`, `web/doc.css`, `web/docs_index.json`, `web/emulator.css`, `web/emulator.html`, `web/flasher.html`, `web/home.html`, `web/map.css`, `web/remote.html`, `web/renderlab.css`, `web/renderlab.html`, `web/sim-nosdk.js`, `web/sim_main.cpp`, `web/simulator.css`, `web/theme.css`, `web/volume_gl.js`, `tests/cpp/bayer42_test.cpp`, `tests/cpp/codec_test.cpp`, `tests/cpp/deferred_verify_test.cpp`, `tests/cpp/display_detect_test.cpp`, `tests/cpp/flash_full_test.cpp` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces. `(T812)` after a name means line 812 of [MAP-TREE.md](MAP-TREE.md), which lists what that function calls, which globals it reads and writes, and what calls it.

### `firmware/minespclone/types.h` (281 lines)

EngineConfig:17, DeviceConfigV1:38, decodeDeviceConfig:47 (T2173), encodeDeviceConfig:56 (T2174), BenchRequest:71, SweepStats:73, BlockID:150, __attribute__:176, SubChunkResidency:198, ChunkColumn:205, chunkBinaryTag:214 (T2177), chunkSetBinaryTag:218 (T2179), chunkSubChunkResidency:222 (T2180), chunkSetSubChunkResidency:227 (T2181), chunkSubChunkIsResident:235 (T2182), RayHit:243, PlayerState:250, SavedWorldMeta:265

### `firmware/minespclone/generator.h` (276 lines)

fieldSeed:9 (T1388), riverDistance:17 (T1389), coastInfluence:27 (T1394), desertSuitability:32 (T1395), climateAt:40 (T1396), riverAvailability:51 (T1397), carveRegionalRiver:60 (T1398), terrainHeight:72 (T1400), shoreType:121 (T1401), terrainCave:143 (T1402), generateTrees:154 (T1406), cactusAllowed:192 (T1407), cactusHeightAt:198 (T1408), generateCacti:206 (T1409), generateSubchunk:232 (T1410), applyWorldPreset:269 (T1411)

### `firmware/minespclone/world.h` (2567 lines)

WorldPoolPlacement:55, worldPsramFreeBytes:59 (T2283), worldPsramLargestBlock:66 (T2284), worldNowMs:85 (T2287), worldFreeHeap:91 (T2288), StreamStats:103, PoolRecentEviction:138, worldPoolRecordPhysicsRequest:159 (T2304), worldPoolSlotRecentlyRequestedByPhysics:167 (T2306), worldPlayerProtectionBounds:179 (T2308), worldSubChunkProtectsPlayer:198 (T2309), worldPoolDiagResetWindow:213 (T2310), worldPoolDiagReset:217 (T2311), worldPoolDiagRecordLoad:224 (T2312), worldPoolDiagRecordEviction:241 (T2313), WorldStallKind:251, worldStallNote:256 (T2317), worldStallReport:264 (T2318), worldPoolDiagReport:275 (T2319), poolTake:299 (T2322), poolRelease:314 (T2323), poolSplitSlots:320 (T2325), poolHalfFree:327 (T2327), poolHalfTake:333 (T2328), poolHalfRelease:350 (T2329), poolResetFree:361 (T2330), poolHalfBytes:393 (T2341), __attribute__:396, subchunkGetVoxel:409 (T2343), subchunkSetVoxelRaw:414 (T2345), subchunkRebuildPyramid:420 (T2346), rawVoxelAt:424 (T2347), subchunkRebuildPyramidRaw:430 (T2348), subchunkUnpack:447 (T2349), subchunkMatchesRaw:455 (T2350), rawKinds:460 (T2351), subchunkStore:474 (T2352), poolReleaseSub:507 (T2353), poolTakeFor:514 (T2355), worldHalfCodecEnabled:532 (T2359), inlineSlabEncode:536 (T2360), inlineSlabVoxel:539 (T2361), inlineSlabMask:542 (T2362), inlineSlabFind:545 (T2363), chunkWriteInline:559 (T2364), alignas:562, binaryStoreFrom:571 (T2365), binaryStore:580 (T2366), binaryVoxel:584 (T2367), binaryVertical:589 (T2368), chunkHalf:594 (T2369), binaryHalf:597 (T2370), chunkBinary:600 (T2371), chunkFull:603 (T2372), chunkVoxel:606 (T2373), chunkYMask:611 (T2374), chunkVertical:615 (T2375), chunkCoarse:619 (T2376), chunkExtended:628 (T2377), chunkUnpack:631 (T2378), chunkMatchesRaw:644 (T2379), chunkBumpRevision:652 (T2380), chunkWriteBinary:660 (T2382), chunkChooseHalf:667 (T2383), chunkTakeRecord:672 (T2384), chunkReleaseRecord:688 (T2385), chunkReplaceRecord:696 (T2386), chunkFailByte:779 (T2395), chunkFailSet:787 (T2397), chunkFailClear:796 (T2398), chunkFailDropColumn:802 (T2399), chunkVictimBlock:808 (T2401), chunkVictimExpire:813 (T2402), chunkFailResetAll:818 (T2403), worldLoadProbe:825, worldStreamStatsReport:835 (T2404), worldPrintChunksStatus:863 (T2405), worldCommandTokenEq:904 (T2406), worldPrintCommandHelp:919 (T2407), worldHandleConsoleCommand:942 (T2408), rebuildRenderYBounds:1056 (T2409), worldGetVoxel:1069 (T2410), worldSubChunkResidency:1090 (T2411), worldSubChunkIsKnown:1097 (T2412), worldSetVoxel:1104 (T2413), worldShiftLineLo:1155 (T2414), worldShiftLineHi:1159 (T2415), WorldRegionLogEntry:1167, worldRegionFileBytes:1170 (T2418), worldLogRegionAccess:1175 (T2419), worldLogSlotEvent:1195 (T2420), releaseWorldMemoryAfterSave:1205 (T2422), subchunkDistSq3D:1219 (T2423), unloadSubChunk:1227 (T2424), LoadResult:1247, worldCommitGenerated:1264 (T2425), GenJobState:1302, GenJob:1303, GenStats:1313, genJobFind:1316, genQueueFull:1323, genJobSubmit:1329, genJobRunOne:1345, worldGenJobsReset:1365, worldGenStatsReport:1377, worldGenCommit:1384, loadSubChunkResult:1419 (T2427), loadSubChunkResultImpl:1429 (T2428), loadSingleSubChunk:1536 (T2429), worldPreloadSpawnArea:1555 (T2434), evictFarthestSubChunk:1669 (T2435), worldHeapLowWarn:1730 (T2436), streamRetryOneFailed:1746 (T2437), StreamOrder:1788, resNearRadius:1796 (T2438), streamOrderPrepare:1802 (T2439), streamOrderClass:1845 (T2440), evictForLoad:1885 (T2441), update3DChunkStreamingImpl:1951 (T2442), update3DChunkStreaming:2075 (T2443), update3DChunkStreamingTick:2083 (T2444), worldPoolWindowLimit:2098 (T2445), worldInternalAllocate:2103 (T2446), tryAllocatePoolBuffer:2110 (T2447), worldWindowBytes:2133 (T2448), worldAllocateWindow:2139 (T2449), worldFreeWindow:2146 (T2450), worldInstallWindow:2153 (T2451), worldReleaseWindow:2166 (T2452), WorldViewDistance:2176, worldApplyViewDistance:2183 (T2453), WorldViewPlan:2208, worldPlanViewDistance:2214 (T2454), worldAllocationFailed:2239 (T2455), resetPoolAndGrid:2247 (T2456), worldRegrowPoolForSpawn:2387 (T2457), worldPreloadSpawnWithRetry:2399 (T2458), initNewWorld:2409 (T2459), continueSavedWorld:2461 (T2460), shiftWorldRingImpl:2519 (T2461), shiftWorldRing:2560 (T2462)

### `firmware/minespclone/region.h` (479 lines)

regionstore:7, parseRegionPath:12 (T1720), CacheEntry:32, CacheStats:33, resizeCache:45 (T1729), RegionReadScratch:69, RegionScratchLock:73 (T1740), CompactWorkspace:84, CompactWorkspaceLease:95 (T1743), indexDirty:110 (T1746), dirtyLookup:135 (T1747), ScanSource:144, ScanStatus:147, ScanInfo:148, scanDetailedImpl:149 (T1750), scanDetailed:170 (T1752), snapshotMapStatuses:177 (T1754), mapFileStatuses:193 (T1755), mapRecordStatus:206 (T1756), compact:214 (T1764), appendFailName:219 (T1760), append:224 (T1761), compactColumnMaskFromTable:253 (T1763), DirtyCountContext:341, countDirtyVisitor:342 (T1765), NearestDirtyContext:346, nearestDirtyVisitor:347 (T1767), nextDirtyNearest:355 (T1768), DirtyRegionRef:362, regionDistanceSquared:363 (T1769), dirtyRegionLess:369 (T1770), dirtyRegionSiftDown:374 (T1771), sortDirtyRegionRefs:382 (T1772), DirtyRegionCollectContext:389, collectDirtyRegionVisitor:390 (T1773), compactOneRegion:396 (T1774), compactWorld:410 (T1775)

### `firmware/minespclone/storage.h` (759 lines)

getMetaFilePath:17 (T2115), refreshSavedWorldFlag:21 (T2116), PendingVerify:35, saveBytesChecksum:40 (T2118), saveEnterFlashFull:64 (T2127), saveFlashGate:75 (T2128), saveLogFsUsage:92 (T2129), saveOneDirtySubChunk:101 (T2130), saveColumnIfDirty:205 (T2131), verifyPendingSave:225 (T2134), saveQueueEdgeColumn:267 (T2135), serviceDirtySaveQueue:289 (T2136), SaveDiscoveryContext:329, saveDiscoveryVisitor:334 (T2140), saveProgressDraw:344 (T2141), saveProgressPaintChunkColumn:352 (T2142), SaveMapBuildContext:357, saveMapBuildVisitor:358 (T2143), saveProgressRefresh:389 (T2144), saveMapPaintRegionRecords:409 (T2145), saveCompactionProgress:419 (T2146), saveShouldStopCompaction:460 (T2147), writeSavedWorldMetaAtomic:465 (T2148), saveFullWorldStateToFlash:502 (T2149), saveFullWorldStateToFlashImpl:510 (T2150), deleteSavedWorldSlot:695 (T2151), readSavedWorldMetaCandidate:706 (T2152), readSavedWorldMeta:720 (T2153), readStoredSubchunk:751 (T2154)

### `firmware/minespclone/physics.h` (155 lines)

engineStepPhysics:3 (T1655)

### `firmware/minespclone/renderer.h` (2488 lines)

RenderProf:8, AtlasByteRow:19, AtlasTable:25, AtlasIndexSequence:31, AtlasMakeIndexSequence:33, atlasGrassGreen:37 (T1819), atlasDirtBase:40 (T1820), atlasIntegerSqrt:43 (T1821), atlasWoodRing:47 (T1823), atlasWoodTopPixel:51 (T1824), atlasGlassPixel:59 (T1826), atlasCactusSidePixel:65 (T1827), atlasCactusTopPixel:68 (T1828), atlasSidePixel:72 (T1829), atlasTopPixel:90 (T1830), texelCacheReset:153 (T1841), texelCacheApply:158 (T1842), __attribute__:179, renderSky:218 (T1845), cloudCoarse:244 (T1849), cloudFine:249 (T1850), cloudMapRow:255 (T1851), CloudMap:259, cloudRgb565:268 (T1855), cloudChannel:271 (T1856), cloudFadeEntry:274 (T1857), CloudFade:278, cloudDriftStep:290 (T1864), cloudFrameSetup:297 (T1866), renderPixels:398 (T1877), renderPixelsClose:402 (T1878), rgb565:409 (T1879), initTexturesAndPalette:432 (T1881), hddaEmptySize:473 (T1882), hddaChunkEmptySize:484 (T1883), CubeExit:503, cubeCount8:504 (T1884), cubeExit8:512 (T1885), cubeAdvance:530 (T1886), hddaSkipCube:537 (T1887), blendSkyFog:599 (T1888), traceRaySpecialized:656 (T1894), traceCrosshairRay:853 (T1895), renderRowStart:879 (T1898), sweepOccupancy:977 (T1902), reciprocalRefine:1018 (T1904), reciprocalNoDiv:1025 (T1905), sweepDelta:1042 (T1906), sweepShadePal:1061 (T1907), sweepShade:1071 (T1908), sweepAdvance:1081 (T1909), sweepChunkY:1086 (T1910), sweepColumn:1106 (T1911), renderVerticalSweep:1361 (T1912), PlaneScopedCarry:1432, PlaneEdgeHistory:1517, planeEdgeRevision:1551 (T1934), PlaneLaneStorage:1568, PlaneLaneView:1580, planeLaneView:1590 (T1937), releasePlaneLanesSoA:1605 (T1939), preparePlaneLanesSoA:1618 (T1940), PlaneLane:1634, releasePlaneLanesAoS:1647 (T1943), preparePlaneLanesAoS:1654 (T1944), PlaneMask:1668, planeSelectAxis:1681 (T1952), renderPlaneSweepSoA:1696 (T1953), renderPlaneSweepAoS:2054 (T1954), engineRenderViewport:2416 (T1955)

### `firmware/minespclone/device_platform.h` (742 lines)

platformHeapTraceP:31 (T775), MinespcloneSSD1306Panel:135, LGFX_SSD1306:140 (T778), displayI2cProbe:195 (T784), displayI2cRecover:220 (T785), displayFindOled:236 (T786), displayUsePins:243 (T787), displayReclaimOledPins:251 (T788), displayDetect:263 (T789), platformOledMenuDrawPixel:301 (T790), platformOledMenuClear:310 (T791), platformOledDirectProbe:316 (T792), platformSsd1306Clean:334 (T793), platformBeginSsd1306Menu:343 (T794), platformPresentOledMenu:360 (T795), LGFX_ESP8266_ST7735:370 (T796), platformSaveUiBegin:418, platformSaveUiProgress:420, platformIoProbe:438, platformOpen:446 (T798), platformFileWrite:458 (T799), platformFileRead:464 (T800), platformFileSize:476 (T801), platformFileTruncate:482 (T802), platformFileSeek:495 (T803), platformFileFlush:501 (T804), platformFileClose:506 (T805), platformFinishWrite:511 (T806), platformExists:516 (T807), platformMkdir:522 (T808), platformRemoveDirectory:527 (T809), platformRemove:559 (T810), platformRename:565 (T811), platformNextDirty:571 (T812), platformVisitRegionFiles:594 (T813), platformMaxFreeBlock:618 (T815), platformHeapFragPct:625 (T816), platformIramUsed:638 (T821), platformIramTotal:647 (T822), platformDramStatic:654 (T823), platformHeapTotal:664 (T825), platformFlashChipSize:673 (T826), platformFreeStack:680 (T827), platformYield:691 (T829), platformSavePollCancel:700 (T830), platformLcdPixels:724 (T833), platformPixels:734 (T836)

### `firmware/minespclone/device_session.h` (399 lines)

AppState:4, BenchCamera:37, deviceSelectRenderer:66 (T892), deviceSetSweepWidth:71 (T893), deviceBenchWidthAllowed:76 (T894), deviceRenderViewport:80 (T895), viewDeviceResolution:101 (T897), viewApplyConfig:119 (T898), viewRequestedPool:128 (T899), viewRemotePoolAllowed:131 (T900), viewSetRemotePool:134 (T901), viewPrepareWorld:141 (T902), viewLogWorldAllocation:151 (T903), viewReadConfig:158 (T904), viewWriteConfig:179 (T905), loadConfig:192 (T906), saveConfig:308 (T907), startWorldFromMenu:344 (T908), stopWorldFromMenu:373 (T909)

### `firmware/minespclone/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25 (T284), clearCameraInput:116 (T287), handleCameraCommand:121 (T288), appLoop:173 (T289)

### `firmware/minespclone/device_ui.h` (2366 lines)

DeviceMenuItem:35, MemDiag:106, memDiagTrack:107 (T963), memDiagSample:112 (T964), menuOpenMemDiag:121 (T967), memDiagTick:129 (T968), tftNameLinkOk:136 (T969), tftStatusPageTick:142 (T972), menuStatusSync:153 (T973), menuContainsIgnoreCase:183 (T974), menuLogReadVisualRow:208 (T976), menuLogCountVisualRows:229 (T977), menuLogViewRows:255 (T978), menuLogScrollClamp:261 (T979), menuLogOpenSaved:269 (T980), menuLogFetchSavedWindow:281 (T981), menuAboutLogoSlice:441 (T984), menuAboutTitle:446 (T985), menuOpenAbout:449 (T986), menuSetItem:462 (T987), menuPageForState:472 (T988), menuStateForPage:498 (T989), menuTftItemIdForIndex:524 (T990), menuSetTftDescription:542 (T991), menuPx1Hint:551 (T993), menuPx1BenchHint:589 (T994), menuPoolCapacity:614 (T995), menuPoolHint:629 (T996), menuViewHint:650 (T997), menuViewLocked:664 (T998), menuViewSave:671 (T999), menuWindowBaseFor:681 (T1001), menuAssignTftDescriptions:687 (T1002), menuItemCountForState:718 (T1003), menuRowOfItem:725 (T1004), menuLabelForRow:733 (T1006), MenuInput:752, MenuSetting:753, menuResFeatureFlip:919 (T1052), menuWifiModePick:989 (T1086), menuLogToggleCategory:1062 (T1102), menuLogConvert:1088 (T1120), menuLogPickStart:1093 (T1121), menuLogApplyLimit:1111 (T1128), menuEraseAndRestart:1197 (T1142), menuSettingFor:1420 (T1167), menuBuildItems:1432 (T1168), menuLogSelectionHint:1483 (T1169), menuTitleForState:1531 (T1170), menuRenderDiagFinish:1562 (T1171), wifiManagerStartScan:1580 (T1172), wifiManagerPollScan:1600 (T1173), wifiManagerBeginPassword:1633 (T1174), wifiManagerConnectCandidate:1652 (T1175), wifiKeyboardNavigate:1686 (T1177), wifiKeyboardType:1692 (T1179), wifiManagerKeyboardAction:1696 (T1180), wifiManagerHandleInput:1753 (T1181), drawSplashScreen:1798 (T1182), wifiCaretBlinkTick:1851 (T1183), renderMenuScreen:1869 (T1184), menuEnterPage:1905 (T1185), menuLeavePage:1923 (T1186), menuRunDescriptorAction:1941 (T1187), uiTrace:1952 (T1188), menuRowRepeats:1987 (T1190), menuCursorRepeats:1998 (T1191), menuO2SettingRow:2006 (T1192), handleMenuAction:2033 (T1193), activeSerialKeyMask:2148 (T1196), dispatchSerialRemotePacket:2152 (T1197), updateMenuInput:2215 (T1198), renderFrame:2357 (T1199)

### `firmware/minespclone/device_ui_tft.h` (732 lines)

deviceUiDrawText:8 (T1244), deviceUiDrawTextfP:16 (T1245), saveUiColor:31 (T1246), saveUiGeometry:38 (T1247), saveUiDrawTextAndBar:50 (T1248), platformSaveUiBegin:63 (T1250), platformSaveUiProgress:76 (T1251), platformSaveUiClearMap:83 (T1252), platformSaveUiPaintRect:91 (T1253), tftGrassBlock:108 (T1254), menuAboutTitleTft:137 (T1256), menuAboutSpriteTft:144 (T1257), menuLogRenderSavedFile:152 (T1258), menuDescriptionBasicColor:189 (T1259), menuDescriptionIndexedColor:200 (T1260), menuDescriptionApplySgr:212 (T1261), menuTftDescriptionChar:234 (T1262), menuTftNextWordWidth:241 (T1263), menuRenderDescription:265 (T1264), menuRenderConsole:347 (T1265), wifiKeyboardTftText:406 (T1270), wifiKeyboardTftTextWidth:409 (T1271), renderWifiManagerTft:418 (T1273), __attribute__:490, renderMenuScreenTft:605 (T1276), renderServerStatsDisplay:690 (T1277), renderLcdWorld:714 (T1278)

### `firmware/minespclone/device_ui_oled.h` (512 lines)

menuPlainDescription:15 (T1212), oledMenuAnimationTick:50 (T1220), ensureOledMenuCanvas:67 (T1222), oledMenuAttachPanel:80 (T1224), oledMenuReattach:95 (T1225), oledMenuPresent:106 (T1226), __attribute__:133, renderOledSpecialScreen:225 (T1231), renderOledMenuScreen:316 (T1233), greyDiffuseRow:332 (T1234), oledGameplayPixelsImpl:349 (T1235), oledGameplayPixels:391 (T1236), OledGameTiming:399, oledGameTimingReport:401 (T1238), renderOledWorld:428 (T1239)

### `firmware/minespclone/device_log.h` (719 lines)

LogPx1Table:27, logPx1TableName:31 (T404), LogPx1Writer:50, logPx1WriterBytesFor:58 (T409), logPx1WriterBytesOf:63 (T410), logPx1Choose:70 (T412), logPx1FormatBytes:90 (T413), logLimitMaxIndex:117 (T423), logLimitEffective:126 (T424), logLimitBytes:131 (T425), menuLogEnsureDirectory:141 (T430), menuLogWriteFile:149 (T432), menuLogPx1Drain:156 (T433), menuLogRecordWrite:167 (T434), menuLogRecordFlush:175 (T435), menuLogCloseRecorder:183 (T436), menuLogSessionId:203 (T437), menuLogStartSession:212 (T438), menuLogReleasePx1ForWorld:284 (T439), LogUsage:299, menuLogScanUsage:300 (T440), menuLogTrimTo:329 (T441), menuLogRefreshUsage:346 (T442), menuLogPersistRecordSetting:352 (T443), menuLogSetWs:363 (T444), menuLogSaveOptions:375 (T445), menuLogLoadOptions:387 (T446), menuLogLoadRecordSetting:416 (T447), menuLogSetRecording:441 (T448), LogTiming:463, menuLogAppend:466 (T451), menuLogRefreshFiles:506 (T452), menuLogRemoveSessions:559 (T453), LogReader:610, platformLogImpl_P:664 (T466), platformLogImpl:666

### `firmware/minespclone/device_player.h` (233 lines)

updatePlayer:7 (T840)

### `firmware/minespclone/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20 (T845), Why:31, whyText:32 (T846), Phase:49, Result:51, State:58, Work:73, runConfig:78 (T850), runTableName:84 (T851), resultLine:90 (T852), syntheticLine:96 (T853), cleanup:112 (T855), finish:125 (T856), start:149 (T857), stepSource:173 (T859), openRun:208 (T860), timedWrite:237 (T861), encodeAndWrite:243 (T862), endRun:252 (T863), reportRun:265 (T864), stepRun:297 (T865), stepVerify:316 (T866), service:339 (T867)

### `firmware/minespclone/device_oled_2bit_impl.h` (1428 lines)

oled2:48, spiWiring:65 (T561), spiAvailable:73 (T563), transportForBoard:79 (T564), transportName:86 (T567), transportTag:90 (T568), planesOf:94 (T569), drawPlanes:102 (T571), cyclesPerUs:109 (T575), nowCycles:116 (T576), spiLoad:127 (T577), spiPump:140 (T580), spiTimerIsr:150 (T581), spiWaitIdle:157 (T582), spiSendRaw:158 (T591), spiOpen:162 (T586), spiAsyncStop:177 (T588), spiClose:186 (T587), spiPrepare:197 (T584), spiAsyncStart:201 (T589), spiSendAll:210 (T590), spiWaitOne:234, spiQueue:239, spiRun:283, spiTask:303, SlcItem:363, i2sFill:378 (T607), i2sIsr:394 (T608), i2sSetDividers:407 (T609), i2sDmaStart:415 (T610), i2sDmaStop:431 (T611), i2sProbeBit:438 (T613), i2sOpen:463 (T617), i2sWaitSent:516 (T614), i2sSendRaw:520 (T622), i2sAsyncStop:530 (T619), i2sClose:538 (T618), i2sPrepareStream:551 (T615), i2sAsyncStart:554 (T620), i2sSendAll:561 (T621), i2cCommands:590 (T631), hudPages:600 (T632), buildStreams:610 (T635), sendSetup:670 (T636), hudChanged:698 (T641), heapPlaneBytes:708 (T642), heapDmaBytes:715 (T644), freeBuffers:725 (T648), panelAcks:738 (T649), sessionStart:752 (T650), sessionStop:857 (T652), sessionBegin:875 (T653), sessionEnd:881 (T654), holdUntil:890 (T655), present:899 (T656), updateRate:983 (T657), gameplayHeapReserve:999 (T658), settingsLoad:1028 (T659), settingsSave:1062 (T660), probeStop:1081 (T667), probeStart:1095 (T668), probeService:1122 (T669), gameWorldEnd:1155 (T687), gameWorldBegin:1160 (T688), drawBodyText:1204 (T689), gameBody:1211 (T690), demoDrawInto:1236 (T691), drawPrompt:1260 (T693), demoStart:1287 (T695), demoExit:1301 (T696), demoApply:1311 (T697), labLogRow:1349 (T698), demoInput:1354 (T699), service:1403 (T700)

### `firmware/minespclone/oled_2bit_core.h` (1232 lines)

oled2:41, copyP:44 (T1503), appendP:51 (T1504), FlashText:57 (T1505), pairOf:67 (T1508), phasesFor:75 (T1512), phaseTiming:79 (T1513), PhaseWriter:103, phaseHold:132 (T1521), tablesInit:137 (T1529), expandByte:149 (T1530), buildCommands:154 (T1531), buildHead:167 (T1532), buildDataHead:179 (T1533), buildPageHeader:201 (T1534), buildHeadCommands:211 (T1535), buildTail:220 (T1536), mirrorByteAt:229 (T1538), planeByte:233 (T1539), mirrorPlane:239 (T1540), PlaneStream:267, ChunkPrefetch:388, levelOf:397 (T1548), Planes:405, Demo:417, drawDemoBody:424 (T1556), drawHud:481 (T1557), Transport:519, FastFamily:520, transportForFamily:526 (T1562), transportFromBits:536 (T1564), WriteMode:563, Settings:564, i2cClockHz:614 (T1568), spiClockIndexFor:619 (T1569), i2sSclHzFor:629 (T1570), i2cClockTop:641 (T1571), transportSclHz:646 (T1572), MuxMode:662, muxHoldStep:670 (T1573), settingsDefault:684 (T1574), planeTimeStep:707 (T1577), planeT10Of:724 (T1578), planeTimeOwn:729 (T1580), planeTimeStepOf:734 (T1581), muxHighOf:741 (T1582), muxHighCut:745 (T1583), muxHighMixed:749 (T1584), muxHighMax:753 (T1585), muxHighMin:758 (T1586), offsetAdjUsed:768 (T1588), startAdjUsed:772 (T1589), planeMapPerPlane:778 (T1592), lowMuxCommands:799 (T1597), lowStartLine:807 (T1598), planeOffset:820 (T1600), planeStartLine:824 (T1601), lowRestoreCommands:833 (T1602), planeMuxCommands:843 (T1603), startLineDelayUs:860 (T1604), releasePage:869 (T1605), parkwGapUs:875 (T1606), parkwShowUs:882 (T1607), startLineWaitUs:891 (T1609), settingsClamp:897 (T1610), setupCommands:922 (T1611), ssd1306CommandLen:939 (T1612), setupChunkLen:948 (T1613), sessionCommands:957 (T1614), refreshEstimateHz:965 (T1615), showMaskFor:974 (T1617), Row:980, PageItem:991, rowOpenTarget:1000 (T1623), rowVisible:1007 (T1624), rowStep:1018 (T1625), planeTimeText:1024 (T1626), hzShort:1030 (T1627), rowText:1037 (T1628), Change:1154, rowRepeats:1156 (T1629), rowAdjust:1162 (T1631)

### `firmware/minespclone/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121 (T1647), slotOfPulse:134 (T1648), probeLag:155 (T1649), Dividers:164, dividersFor:166 (T1650), idleFramesFor:179 (T1651)

### `firmware/minespclone/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269 (T296), checksumWords:304 (T306), stageNameP:317 (T307), stageName:429 (T308), storageOperationNameP:435 (T309), storageOperationName:456 (T310), storageContextNameP:462 (T311), storageContextName:487 (T312), storagePathHash:493 (T313), writeStorageOperationRecord:503 (T316), beginStorageOperation:512 (T317), endStorageOperation:537 (T318), readStorageOperationRecord:545 (T319), readBreadcrumb:554 (T320), readCrashRecord:562 (T321), readHeapSnapshotAt:573 (T322), readHeapSnapshot:581 (T323), readAdminPreHeapSnapshot:585 (T324), readAdminPostHeapSnapshot:589 (T325), readContStackSnapshot:593 (T326), contStackProbeIndex:600 (T327), recordContStackProbe:611 (T328), recordSplashHeapSnapshot:659 (T329), recordAdminHeapSnapshot:693 (T330), storeStage:721 (T331), stageForAppState:745 (T335), trackAppState:768 (T336), beginBoot:775 (T337), custom_crash_callback:892 (T338), setStorageContext:1021 (T314), setStage:1025 (T332), setStageQuiet:1026 (T333)

### `firmware/minespclone/device_oled_menu.h` (465 lines)

pixel:41 (T704), OledMenuCanvas:42 (T707), OledMenuItem:51, oledMenuFontPixel:317 (T735), renderOledMenu:325 (T736), oledMarqueeOverflowPx:402 (T737), oledMarqueeScrollPx:406 (T738), OledMarqueeState:411, oledMarqueeReset:417 (T739), oledMarqueeTick:421 (T740), oledMenuSplitDescription:443 (T741)

### `firmware/minespclone/menu_console.h` (269 lines)

MenuConsole:10 (T1444)

### `firmware/minespclone/menu_database.h` (267 lines)

MenuPageId:21, MenuItemId:47, MenuAction:191, MenuParamType:199, MenuActionParam:212, MenuDescriptor:219, menuDatabaseRead:230 (T1473), menuDatabaseReadChar:241 (T1474), menuDatabaseReadU16:249 (T1475), menuDatabaseIdValid:264 (T1477)

### `firmware/minespclone/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48 (T1359), font_resetClip:55 (T1360), font_load:61 (T1361), isPointerInFlash:86 (T1364), __attribute__:93, font_drawfunc:103 (T1367), font_draw:110 (T1368), font_text:221 (T1369), font_drawargs:231, font_string:252 (T1371), font_motionargs:258, font_string_motion:281 (T1374), font_width:295 (T1375)

### `firmware/minespclone/device_files.h` (988 lines)

filesPathOk:34 (T343), filesParam:49 (T344), filesNumParam:54 (T345), filesGate:67 (T346), filesJsonName:82 (T347), filesApiList:96 (T348), filesApiStat:156 (T349), filesApiRead:171 (T350), filesIsActiveLogUnder:211 (T353), filesIsDir:218 (T354), FilesOp:230, filesTreeSize:234 (T357), filesFirstChild:253 (T358), filesRemoveTree:269 (T359), filesCopyFile:279 (T360), filesCopyTree:298 (T361), filesServiceOps:323 (T362), filesReplyJson:351 (T363), filesApiOp:356 (T364), filesApiOpStatus:392 (T365), filesApiLogFlush:401 (T366), FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535 (T374), FilesUpload:558, filesUploadDrop:577 (T379), filesUploadBlock:583 (T380), filesUploadBody:601 (T381), filesApiUpload:651 (T382), filesApiDownload:676 (T383), px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974 (T384)

### `firmware/minespclone/server.h` (927 lines)

netPortalApply:39 (T2085), netPortalService:59 (T2086), WsControlState:68, netPortalForeignHost:92 (T2090), netPortalLanding:103 (T2091), sendSerialRaw:244, sendCmd:245, updateConsoleStatus:246, disconnectSerial:252, connectSerial:260, remoteLog:286, remoteRenderLog:287, remoteConsoleMaxWidth:293, setRemoteConsoleWidth:294, setRemoteConsoleOpen:295, endRemoteConsoleResize:299, pushKeys:310, sendRemoteKeyMask:311, selBlk:313, connectWS:318, resetJoy:404, joystickMove:405, bindHold:409, bindTap:412, addPreset:458, cameraCmd:473, restoreCamera:478, cameraResult:483, benchSelect:491, nextBench:492, runBench:501, stopBench:510, copyBench:511, benchResult:512, applyWifiConfig:518 (T2092), pollWifiStatusAsync:580 (T2093), AdminCommand:652, serviceAdmin:658 (T2099), adminSeed:707 (T2102), adminRoutes:711 (T2103), MscRouter:727, onAsyncWsEvent:745 (T2109), initWifiAndWebSocket:858 (T2110), broadcastTelemetry:889 (T2111)

### `platforms/nosdk32/nosdk32_boot.c` (729 lines)

read_ccount:126, nosdk_cycles:145, nosdk_micros:152, nosdk_millis:157, nosdk_delay_us:162, nosdk_delay_ms:167, nosdk_yield:171, nosdk_uart_putc:176, nosdk_uart_write:185, nosdk_uart_available:189, nosdk_uart_read:197, nosdk_pin_mode:207, nosdk_digital_write:223, nosdk_digital_read:238, nosdk32_vspi_wait:250, nosdk32_vspi_init:256, nosdk32_vspi_write_bytes:289, nosdk32_vspi_write_byte:315, nosdk_flash_read:320, nosdk_flash_write:329, nosdk_flash_erase_sector:338, nosdk_restart:347, reg_set_field:361, nosdk32_xtal_mhz:365, nosdk32_cpu_mhz_from_regs:372, nosdk32_set_cpu_pll:387, nosdk32_clock_init:446, nosdk32_partitions_init:478, heap_init:524, malloc:534, free:555, calloc:569, realloc:576, nosdk_heap_total:588, nosdk_free_heap:592, nosdk_max_free_block:598, call_start_cpu0:605, nosdk_flash_write_sector:653, _reent:662, pthread_setcancelstate:668, _write_r:680, _read_r:690, _close_r:695, _lseek_r:700, _fstat_r:705, _getpid_r:714, _kill_r:719, _exit:724

### `platforms/nosdk32/shim/Arduino.h` (380 lines)

__FlashStringHelper:40, snprintf_P:54, vTaskDelay:91, vTaskDelete:92, timer0_write:127, nosdk_ccount:135, nosdk_cycles64:148, delayMicroseconds:156, delay:161, yield:164, optimistic_yield:165, String:173, Print:270, Stream:310, NosdkSerial:318, NosdkESP:338

### `desktop/native_platform.h` (163 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:72, platformFileRead:75, platformFileSize:78, platformFileSeek:86, platformFileTruncate:91, platformFileClose:100, platformFinishWrite:104, platformMkdir:111, platformRemove:114, platformRename:117, platformRemoveDirectory:122, platformVisitRegionFiles:126, platformYield:143, platformBeginPixels:150, platformEndPixels:151, platformPixels:152, platformSaveUiBegin:157, platformSaveUiProgress:158, platformSaveUiClearMap:159, platformSaveUiPaintRect:160, platformSaveUiReset:161, saveConfig:162

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (807 lines)

malloc:41 (T33), free:47 (T34), std:51, PlatformFile:56, platformMkdir:66 (T53), platformVisitRegionFiles:73 (T58), platformSaveUiBegin:76 (T59), platformSaveUiProgress:77 (T60), platformSaveUiClearMap:78 (T61), platformSaveUiPaintRect:79 (T62), platformSaveUiReset:80 (T63), platformYield:83 (T66), BrowserSerialShim:89, sscanf:92 (T72), platformLog:114 (T80), platformBeginPixels:128 (T82), LabRayEvent:130, NativeRay:144, SweepTraceEvent:164, sweepTraceBegin:174 (T112), sweepTraceEvent:179 (T113), sweepTraceEnd:184 (T114), planeTraceRow:199 (T120), planeTraceEvent:204 (T121), browserGuardAllocate:224 (T126), browserWindowAllocate:230 (T129), browserWindowFree:235 (T130), saveConfig:238, labChunk:272 (T163), labStoredChunk:284 (T166), labAnalyzeRaw:290 (T167), labStorageTest:299 (T168), labTraceRay:316 (T177), labStepAnalog:335 (T178), labCommandRun:364 (T184), labLimits:373 (T188), ChunkInspectRam:403, chunkInspectCell:413 (T195), labChunkVoxels:435 (T198), labChunkInspect:442 (T199), labPlaneCache:478 (T203), labResFeatures:490 (T205), labSweepTraceSlice:500 (T207), labPlaneTraceSlice:511 (T208), fog888:544 (T226), metricFor:554 (T232), heatColor:561 (T234), diagnosticShade:564 (T235), DiagnosticCube:571, representative:573 (T238), entryAxis:580 (T239), occupancyColor:587 (T240), hierarchyRGB:594 (T241), renderVisitRGB:601 (T242), wirePlane:614 (T243), wireColor:620 (T244), renderWireframe:630 (T246), faceWireEdge:644 (T247), normalMapColor:650 (T248), renderNormalMap:659 (T249), localNormalMapColor:668 (T250), renderLocalNormalMap:693 (T251), renderFaceWireframe:700 (T252), distanceSample:708 (T253), finishDistance:713 (T254), labDiagnostic:722 (T255), renderHSweepCacheRate:766 (T256), labNativeDiagnostic:789 (T257)

### `web/simulator.html` (526 lines)

decodeBase64:128, storeGet:134, storeSet:135, isTouchDevice:148, say:157, setTouchVisible:159, applyScreenButtons:189, nextZoom:198, refreshZoomButtons:211, applyZoom:219, setZoom:226, pushKeys:257, sync:259, boot:269, restart:328, resetJoy:357, joystickMove:364, x:366, bindHoldButton:393, bindTapButton:409, endLookDrag:450, setLookMode:456, startLookDrag:478

### `web/map.js` (1631 lines)

hasWorkingWorld:7, readWorkingWorldLegacy:16, writeWorkingWorldLegacy:46, bin:98, get:101, dims:119, loc:122, ramp:126, topMaterial:129, paint:144, encodingStats:165, surface:211, heightAt:242, drawSurface:246, distribution:282, row:310, inspect:327, bounds:360, selectionBounds:368, centerSelection:371, previewBounds:386, viewKey:389, buildAtlasRaster:392, buildRaster:436, draw:531, drawAtlas:590, atlasColor:620, requestDraw:658, zoom:664, settle:672, localPoint:680, showSelection:684, clearSelection:688, validPresetVersion:803, applySeed:806, voxelAt:860, fieldAt:867, fieldColor:870, isUnderground:876, drawVoxelChanges:879, drawUnderground:898, inspectVolume:933, renderVolume:990, renderCanvasVolume:1027, refreshSceneList:1161, syncSceneButtons:1173, invalidateSceneView:1186, compareChunks:1195, jumpToCamera:1216, attachScene:1227, detachScene:1258, drawSceneOverlay:1272, sceneTask:1327, transportLab:1341, currentScene:1344, compactCurrent:1378, loadSceneValue:1381, clampVolPan:1492

### `web/scene.js` (68 lines)

equal:10, b64:11, un64:12, code64:13, uncode64:14, memoryStorage:15, concat:16, transform:17, hash:18, recordHash:19, validateWorld:20, defaults:21, settings:22, readMeta:25, writeMeta:26, configure:27, validateRecord:28, snapshotKeys:29, dirtyKeys:30, validateCoord:31, validateRaw:32, sorted:33, fromLegacy:34, recordHeader:38, packRows:39, groupRows:47, unpack:48, xor:49, sparse:50, validateBounds:51, encode:52, binaryArchive:55, decode:56, toLegacy:62, namedKeys:63, downloadArchive:64, camera:65

### `web/lab.js` (37 lines)

createLab:2, mem:4, keys:6, chunkStats:21, chunkRam:22

### `web/ray_inspector.js` (27 lines)

createRayInspector:2, dot:4, axis:6, pos:7, line:11, point:12, screenDraw:13, clip:15, cube:16, rebuild:17, draw:18, pixel:23

### `web/doc.html` (261 lines)

normalizeDocPath:57, resolveRel:65, slugify:76, esc:81, inlineMd:82, fallbackRender:86, flushP:88, closeL:89, postProcess:110, load:133, renderDocTree:164, q:168, highlightSidebar:214, loadDocIndex:227, start:247

### `tests/ui/ui_harness.cpp` (326 lines)

esc:25, StateInfo:30, resetWorld:46, dumpCfg:60, snapshotItems:68, oledSection:90, main:228

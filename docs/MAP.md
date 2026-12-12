# Code map

Generated 2026-12-12 19:53:14 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `58a74221bd25` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

Purpose: give an AI (or yourself) enough structure to ask for one function or one file instead of pasting the whole project. Paste this file first, then send only the file or line range you need.

## Architecture in one paragraph

Single translation unit. `minespclone.ino` includes `device_platform.h` (the platform adapter), then `engine.h` (types, noise, codec, engine_state, world, renderer, engine_config, physics), then the device layer (session, UI, app). The same engine builds natively (`desktop/native_platform.h`) and for the browser (`engine/simulator.cpp`, WASM). Storage is R55 region files under `/wN/` (`region.h`, `storage.h`).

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
| Project status / roadmap | docs/DEVELOPMENT.md (live board, web/status.html), docs/ROADMAP.md |

## Files

| File | Bytes | Lines | Purpose |
|---:|---:|---:|---|
| `firmware/minespclone/minespclone.ino` | 759 | 16 | Arduino entry: include order (platform, engine, session, UI, app), setup() and loop(). |
| `firmware/minespclone/types.h` | 7159 | 202 | Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta. |
| `firmware/minespclone/noise.h` | 1606 | 33 | Deterministic hashing and 2D/3D noise. |
| `firmware/minespclone/codec.h` | 4401 | 53 | R55 record framing and FNV-style checksum. |
| `firmware/minespclone/engine_state.h` | 3428 | 101 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/engine_config.h` | 1442 | 47 | Compile-time limits and defaults. |
| `firmware/minespclone/engine.h` | 465 | 23 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/generator.h` | 12065 | 233 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/world.h` | 82447 | 1680 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 27670 | 479 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 37732 | 723 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 6762 | 146 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 81281 | 1694 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 31252 | 708 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 11130 | 206 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 23057 | 484 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 95433 | 1970 | Shared UI (V63cs): menu model and settings, Wi-Fi manager logic, input, page changes, splash, frame dispatch; includes the files below. |
| `firmware/minespclone/device_ui_tft.h` | 36209 | 731 | ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD. |
| `firmware/minespclone/device_ui_oled.h` | 26551 | 508 | SSD1306 drawing (V63cs): menu canvas/panel/preview, special screens, menu screen, OLED-only gameplay. |
| `firmware/minespclone/device_log.h` | 35608 | 719 | Session-log recorder (V63cs): Log to Flash state, PX1 writer, sessions, trimming, options, LogReader, platformLogImpl. |
| `firmware/minespclone/device_player.h` | 7145 | 177 | Gameplay input to engineStepPhysics (V63cs). |
| `firmware/minespclone/device_px1_bench.h` | 17312 | 350 | Experimental > Benchmark PX1-K: every log option timed on the device, results in /logs/px1bench.txt (V63dk). |
| `firmware/minespclone/device_oled_2bit.h` | 2220 | 39 | Experimental > OLED Special Mode: grey-mode settings (saved/live) and declarations used by the menu (V63dz/V63ea). |
| `firmware/minespclone/device_oled_2bit_impl.h` | 61273 | 1113 | OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea). |
| `firmware/minespclone/oled_2bit_core.h` | 60491 | 880 | OLED grey core: I2C phase encoder for the SPI FIFO, N-plane stream, levels, demos, HUD, settings rows (V63ea, host-tested). |
| `firmware/minespclone/device_diagnostics.h` | 49882 | 1057 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/device_oled_menu.h` | 19999 | 465 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/device_ui_keyboard_renderer.h` | 6030 | 130 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/menu_console.h` | 10555 | 269 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/menu_database.h` | 7537 | 242 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 32884 | 310 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10338 | 305 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 64559 | 988 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 56971 | 884 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `desktop/native_platform.h` | 6451 | 163 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6483 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 2144 | 62 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 50492 | 621 | WASM adapter and lab/diagnostic exports used by the browser. |
| `web/simulator.html` | 135972 | 2921 | Browser simulator UI: viewport, controls, touch, console, scenes, settings. |
| `web/map.html` | 29865 | 1041 | Map / volumetric inspector page markup and styles. |
| `web/map.js` | 67002 | 1631 | Map / volumetric inspector logic (inside one IIFE). |
| `web/scene.js` | 17394 | 68 | SceneCodec: portable scene encode/decode, legacy import/export, archives. |
| `web/lab.js` | 8065 | 25 | createLab: wrapper around the WASM exports. |
| `web/ray_inspector.js` | 6214 | 27 | createRayInspector: ray plot panel. |
| `web/preview.js` | 2761 | 12 | Preview helper. |
| `web/status.html` | 590 | 15 | Opens the status board: redirects to doc.html?f=docs/DEVELOPMENT.md with a 60 s reload. |
| `web/doc.html` | 13513 | 207 | GitHub-style Markdown viewer for Pages (marked + GitHub CSS from CDN, built-in fallback renderer); ?f=path.md, ?refresh=seconds. |
| `web/index.html` | 354 | 12 | Web entry page. |
| `tests/cpp/streaming_failure_test.cpp` | 32074 | 590 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 17023 | 147 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 21379 | 317 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
| `tests/ui/run.sh` | 9416 | 113 | Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it). |
| `tests/ui/web_routes_test.cpp` | 3726 | 53 | Host test: real initWifiAndWebSocket() registers all routes behind one handler; methods, 404s, trailing slash. |
| `tests/cpp/route_table_test.cpp` | 1619 | 33 | Native test for the compact route table (route_table.h). |
| `tests/ui/golden/menu_snapshot_oled.txt` | 17249 | 192 | Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor. |
| `tests/cpp/oled_marquee_state_test.cpp` | 3334 | 62 | Native test for the OLED description split and marquee state machine (device_oled_menu.h). |
| `tests/ui/golden/menu_snapshot.txt` | 78031 | 716 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 9027 | 172 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 4736 | 85 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2388 | 46 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 5993 | 88 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 5622 | 84 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 11306 | 86 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 25730 | 355 | Main native engine regression suite. |
| `build-wasm.sh` | 2277 | 78 | Build the WASM simulator. |
| `run-webserver.bat` | 100 | 4 | Serve the web/ folder locally. |

Other files present (not described above): `firmware/minespclone/about_sprites.h`, `firmware/minespclone/device_log_convert.h`, `firmware/minespclone/device_mem_view.h`, `firmware/minespclone/device_oled_screens.h`, `firmware/minespclone/display_mode.h`, `firmware/minespclone/firmware_version.h`, `firmware/minespclone/flash_guard.h`, `firmware/minespclone/keyboard_layout.h`, `firmware/minespclone/log_filter.h`, `firmware/minespclone/menu_pages.h`, `firmware/minespclone/net_names.h`, `firmware/minespclone/platform_flash.h`, `firmware/minespclone/px1.h`, `firmware/minespclone/render_output.h`, `firmware/minespclone/route_table.h`, `firmware/minespclone/ssd1306_clean.h`, `firmware/minespclone/text_copy.h`, `firmware/minespclone/usb_host.h`, `firmware/minespclone/usb_ls.h`, `desktop/README.md`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/engine.wasm`, `web/volume_gl.js`, `tests/cpp/bayer42_test.cpp`, `tests/cpp/codec_test.cpp`, `tests/cpp/deferred_verify_test.cpp`, `tests/cpp/display_detect_test.cpp`, `tests/cpp/flash_full_test.cpp`, `tests/cpp/font_adapter_test.cpp`, `tests/cpp/gen_jobs_test.cpp`, `tests/cpp/heap_probe_test.cpp`, `tests/cpp/keyboard_layout_test.cpp`, `tests/cpp/menu_console_test.cpp`, `tests/cpp/menu_database_test.cpp`, `tests/cpp/menu_pages_test.cpp`, `tests/cpp/menu_tft_descriptors_test.cpp`, `tests/cpp/noise_test.cpp`, `tests/cpp/oled2_stream_test.cpp`, `tests/cpp/oled_async_stream_test.cpp`, `tests/cpp/oled_hexcmd_test.cpp`, `tests/cpp/oled_marquee_test.cpp`, `tests/cpp/oled_menu_test.cpp`, `tests/cpp/oled_phase_test.cpp`, `tests/cpp/oled_transport_test.cpp`, `tests/cpp/px1_codec_test.cpp`, `tests/cpp/save_map_test.cpp`, `tests/cpp/spawn_pool_retry_test.cpp`, `tests/files/mock.h`, `tests/files/px1_window_js_test.js`, `tests/ui/log_convert_test.cpp`, `tests/ui/log_filter_test.cpp`, `tests/ui/log_limit_test.cpp`, `tests/ui/menu_back_center_test.cpp`, `tests/ui/oled2_menu_test.cpp`, `tests/ui/oled_direct_test.cpp` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces.

### `firmware/minespclone/types.h` (202 lines)

EngineConfig:7, BenchRequest:30, SweepStats:32, BlockID:96, __attribute__:114, SubChunkResidency:127, ChunkColumn:134, chunkSubChunkResidency:143, chunkSetSubChunkResidency:148, chunkSubChunkIsResident:156, RayHit:164, PlayerState:171, SavedWorldMeta:186

### `firmware/minespclone/generator.h` (233 lines)

fieldSeed:9, riverDistance:17, coastInfluence:27, desertSuitability:32, climateAt:40, riverAvailability:51, carveRegionalRiver:60, terrainHeight:72, shoreType:121, terrainCave:143, generateTrees:154, generateSubchunk:193, applyWorldPreset:226

### `firmware/minespclone/world.h` (1680 lines)

worldNowMs:50, worldFreeHeap:56, StreamStats:68, PoolRecentEviction:98, worldPoolRecordPhysicsRequest:119, worldPoolSlotRecentlyRequestedByPhysics:127, worldPlayerProtectionBounds:139, worldSubChunkProtectsPlayer:158, worldPoolDiagResetWindow:173, worldPoolDiagReset:177, worldPoolDiagRecordLoad:184, worldPoolDiagRecordEviction:201, WorldStallKind:211, worldStallNote:216, worldStallReport:224, worldPoolDiagReport:234, poolTake:247, poolRelease:254, poolResetFree:260, subchunkGetVoxel:280, subchunkRebuildPyramid:286, subchunkSetVoxelRaw:308, getRingColumn:319, chunkFailByte:343, chunkFailSet:351, chunkFailClear:360, chunkFailDropColumn:366, chunkVictimBlock:372, chunkVictimExpire:377, chunkFailResetAll:382, worldLoadProbe:389, worldStreamStatsReport:399, worldPrintChunksStatus:427, worldCommandTokenEq:456, worldPrintCommandHelp:471, worldHandleConsoleCommand:494, rebuildRenderYBounds:573, worldGetVoxel:586, worldSubChunkResidency:607, worldSubChunkIsKnown:614, worldSetVoxel:621, WorldRegionLogEntry:674, worldRegionFileBytes:677, worldLogRegionAccess:682, worldLogSlotEvent:702, releaseWorldMemoryAfterSave:711, subchunkDistSq3D:730, unloadSubChunk:738, LoadResult:758, worldCommitGenerated:775, GenJobState:815, GenJob:816, GenStats:826, genJobFind:829, genQueueFull:836, genJobSubmit:842, genJobRunOne:858, worldGenJobsReset:878, worldGenStatsReport:890, worldGenCommit:897, loadSubChunkResult:932, loadSubChunkResultImpl:942, loadSingleSubChunk:1042, worldPreloadSpawnArea:1061, evictFarthestSubChunk:1174, worldHeapLowWarn:1233, streamRetryOneFailed:1249, update3DChunkStreamingImpl:1282, update3DChunkStreaming:1375, update3DChunkStreamingTick:1382, tryAllocatePoolBuffer:1395, resetPoolAndGrid:1412, worldRegrowPoolForSpawn:1521, worldPreloadSpawnWithRetry:1532, initNewWorld:1542, continueSavedWorld:1594, shiftWorldRingImpl:1642, shiftWorldRing:1673

### `firmware/minespclone/region.h` (479 lines)

regionstore:7, parseRegionPath:12, CacheEntry:32, CacheStats:33, resizeCache:45, RegionReadScratch:69, RegionScratchLock:73, CompactWorkspace:84, CompactWorkspaceLease:95, indexDirty:110, dirtyLookup:135, ScanSource:144, ScanStatus:147, ScanInfo:148, scanDetailedImpl:149, scanDetailed:170, snapshotMapStatuses:177, mapFileStatuses:193, mapRecordStatus:206, compact:214, appendFailName:219, append:224, compactColumnMaskFromTable:253, DirtyCountContext:341, countDirtyVisitor:342, NearestDirtyContext:346, nearestDirtyVisitor:347, nextDirtyNearest:355, DirtyRegionRef:362, regionDistanceSquared:363, dirtyRegionLess:369, dirtyRegionSiftDown:374, sortDirtyRegionRefs:382, DirtyRegionCollectContext:389, collectDirtyRegionVisitor:390, compactOneRegion:396, compactWorld:410

### `firmware/minespclone/storage.h` (723 lines)

getMetaFilePath:17, refreshSavedWorldFlag:21, PendingVerify:35, saveBytesChecksum:40, saveEnterFlashFull:64, saveFlashGate:75, saveLogFsUsage:92, saveOneDirtySubChunk:101, saveColumnIfDirty:205, verifyPendingSave:225, serviceDirtySaveQueue:261, SaveDiscoveryContext:291, saveDiscoveryVisitor:296, saveProgressDraw:306, saveProgressPaintChunkColumn:314, SaveMapBuildContext:319, saveMapBuildVisitor:320, saveProgressRefresh:351, saveMapPaintRegionRecords:371, saveCompactionProgress:381, saveShouldStopCompaction:422, writeSavedWorldMetaAtomic:427, saveFullWorldStateToFlash:464, saveFullWorldStateToFlashImpl:472, deleteSavedWorldSlot:659, readSavedWorldMetaCandidate:670, readSavedWorldMeta:684, readStoredSubchunk:715

### `firmware/minespclone/physics.h` (146 lines)

engineStepPhysics:3

### `firmware/minespclone/renderer.h` (1694 lines)

RenderProf:7, AtlasByteRow:18, AtlasTable:24, AtlasIndexSequence:30, AtlasMakeIndexSequence:32, atlasGrassGreen:36, atlasDirtBase:39, atlasIntegerSqrt:42, atlasWoodRing:46, atlasWoodTopPixel:50, atlasSidePixel:53, atlasTopPixel:69, renderSky:103, rgb565:111, initTexturesAndPalette:126, hddaEmptySize:165, CubeExit:177, cubeCount8:178, cubeExit8:186, cubeAdvance:204, hddaSkipCube:211, blendSkyFog:249, traceRaySpecialized:272, traceCrosshairRay:453, renderRowStart:485, renderStripsSpecialized:492, sweepOccupancy:577, sweepRange:590, reciprocalRefine:619, reciprocalNoDiv:626, sweepDelta:643, sweepShade:662, sweepAdvance:676, sweepChunkY:681, sweepColumn:702, renderVerticalSweep:910, PlaneLaneStorage:949, PlaneLaneView:959, planeLaneView:967, releasePlaneLanesSoA:982, preparePlaneLanesSoA:995, PlaneLane:1011, releasePlaneLanesAoS:1022, preparePlaneLanesAoS:1029, PlaneMask:1043, planeSelectAxis:1056, renderPlaneSweepSoA:1071, renderPlaneSweepAoS:1337, engineRenderViewport:1605

### `firmware/minespclone/device_platform.h` (708 lines)

platformHeapTraceP:31, MinespcloneSSD1306Panel:124, LGFX_SSD1306:129, displayI2cProbe:184, displayI2cRecover:209, displayFindOled:225, displayUsePins:232, displayDetect:239, platformOledMenuDrawPixel:275, platformOledMenuClear:284, platformOledDirectProbe:290, platformSsd1306Clean:308, platformBeginSsd1306Menu:317, platformPresentOledMenu:334, LGFX_ESP8266_ST7735:344, platformSaveUiBegin:392, platformSaveUiProgress:394, platformIoProbe:412, platformOpen:420, platformFileWrite:432, platformFileRead:438, platformFileSize:450, platformFileTruncate:456, platformFileSeek:469, platformFileFlush:475, platformFileClose:480, platformFinishWrite:485, platformExists:490, platformMkdir:496, platformRemoveDirectory:501, platformRemove:533, platformRename:539, platformNextDirty:545, platformVisitRegionFiles:568, platformMaxFreeBlock:592, platformHeapFragPct:599, platformIramUsed:612, platformIramTotal:621, platformDramStatic:628, platformHeapTotal:638, platformFlashChipSize:647, platformFreeStack:654, platformYield:665, platformSavePollCancel:674, platformPixels:700

### `firmware/minespclone/device_session.h` (206 lines)

AppState:4, BenchCamera:35, loadConfig:60, saveConfig:130, startWorldFromMenu:157, stopWorldFromMenu:180

### `firmware/minespclone/device_app.h` (484 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25, clearCameraInput:109, handleCameraCommand:114, appLoop:166

### `firmware/minespclone/device_ui.h` (1970 lines)

DeviceMenuItem:35, MemDiag:106, memDiagTrack:107, memDiagSample:112, menuOpenMemDiag:121, memDiagTick:129, tftNameLinkOk:136, tftStatusPageTick:142, menuStatusSync:153, menuContainsIgnoreCase:183, menuLogReadVisualRow:208, menuLogCountVisualRows:229, menuLogViewRows:255, menuLogScrollClamp:261, menuLogOpenSaved:269, menuLogFetchSavedWindow:281, menuAboutLogoSlice:438, menuAboutTitle:443, menuOpenAbout:446, menuSetItem:459, menuPageForState:469, menuStateForPage:493, menuTftItemIdForIndex:517, menuSetTftDescription:529, menuPx1Hint:538, menuPx1BenchHint:576, menuAssignTftDescriptions:601, menuItemCountForState:621, menuRowOfItem:627, menuLabelForRow:635, MenuInput:654, MenuSetting:655, menuWifiModePick:811, menuLogToggleCategory:884, menuLogConvert:910, menuLogPickStart:915, menuLogApplyLimit:933, menuEraseAndRestart:1019, menuSettingFor:1206, menuBuildItems:1218, menuLogSelectionHint:1251, menuTitleForState:1291, menuRenderDiagFinish:1318, wifiManagerStartScan:1336, wifiManagerPollScan:1356, wifiManagerBeginPassword:1389, wifiManagerConnectCandidate:1408, wifiKeyboardNavigate:1442, wifiKeyboardType:1448, wifiManagerKeyboardAction:1452, wifiManagerHandleInput:1509, drawSplashScreen:1554, wifiCaretBlinkTick:1607, renderMenuScreen:1625, menuEnterPage:1661, menuLeavePage:1676, menuRunDescriptorAction:1689, uiTrace:1700, menuRowRepeats:1735, handleMenuAction:1745, updateMenuInput:1854, renderFrame:1961

### `firmware/minespclone/device_ui_tft.h` (731 lines)

deviceUiDrawText:8, deviceUiDrawTextfP:16, saveUiColor:31, saveUiGeometry:38, saveUiDrawTextAndBar:50, platformSaveUiBegin:63, platformSaveUiProgress:76, platformSaveUiClearMap:83, platformSaveUiPaintRect:91, tftGrassBlock:108, menuAboutTitleTft:137, menuAboutSpriteTft:144, menuLogRenderSavedFile:152, menuDescriptionBasicColor:189, menuDescriptionIndexedColor:200, menuDescriptionApplySgr:212, menuTftDescriptionChar:234, menuTftNextWordWidth:241, menuRenderDescription:265, menuRenderConsole:347, wifiKeyboardTftText:406, wifiKeyboardTftTextWidth:409, renderWifiManagerTft:418, __attribute__:490, renderMenuScreenTft:604, renderServerStatsDisplay:689, renderLcdWorld:713

### `firmware/minespclone/device_ui_oled.h` (508 lines)

menuPlainDescription:15, oledMenuAnimationTick:50, ensureOledMenuCanvas:67, oledMenuAttachPanel:80, oledMenuReattach:95, oledMenuPresent:106, __attribute__:133, renderOledSpecialScreen:225, renderOledMenuScreen:312, greyDiffuseRow:328, oledGameplayPixelsImpl:345, oledGameplayPixels:387, OledGameTiming:395, oledGameTimingReport:397, renderOledWorld:424

### `firmware/minespclone/device_log.h` (719 lines)

LogPx1Table:27, logPx1TableName:31, LogPx1Writer:50, logPx1WriterBytesFor:58, logPx1WriterBytesOf:63, logPx1Choose:70, logPx1FormatBytes:90, logLimitMaxIndex:117, logLimitEffective:126, logLimitBytes:131, menuLogEnsureDirectory:141, menuLogWriteFile:149, menuLogPx1Drain:156, menuLogRecordWrite:167, menuLogRecordFlush:175, menuLogCloseRecorder:183, menuLogSessionId:203, menuLogStartSession:212, menuLogReleasePx1ForWorld:284, LogUsage:299, menuLogScanUsage:300, menuLogTrimTo:329, menuLogRefreshUsage:346, menuLogPersistRecordSetting:352, menuLogSetWs:363, menuLogSaveOptions:375, menuLogLoadOptions:387, menuLogLoadRecordSetting:416, menuLogSetRecording:441, LogTiming:463, menuLogAppend:466, menuLogRefreshFiles:506, menuLogRemoveSessions:559, LogReader:610, platformLogImpl_P:664, platformLogImpl:666

### `firmware/minespclone/device_player.h` (177 lines)

updatePlayer:7

### `firmware/minespclone/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20, Why:31, whyText:32, Phase:49, Result:51, State:58, Work:73, runConfig:78, runTableName:84, resultLine:90, syntheticLine:96, cleanup:112, finish:125, start:149, stepSource:173, openRun:208, timedWrite:237, encodeAndWrite:243, endRun:252, reportRun:265, stepRun:297, stepVerify:316, service:339

### `firmware/minespclone/device_oled_2bit_impl.h` (1113 lines)

oled2:34, spiAvailable:49, transportName:59, planesOf:63, drawPlanes:71, cyclesPerUs:78, nowCycles:85, spiLoad:96, spiPump:109, spiTimerIsr:119, spiWaitIdle:126, spiSendRaw:127, spiOpen:131, spiAsyncStop:146, spiClose:155, spiPrepare:166, spiAsyncStart:170, spiSendAll:179, spiWaitOne:203, spiQueue:208, spiRun:252, spiTask:272, i2cCommands:320, hudPages:330, buildStreams:340, sendSetup:393, hudChanged:421, heapPlaneBytes:431, heapDmaBytes:438, freeBuffers:448, panelAcks:461, sessionStart:475, sessionStop:565, sessionBegin:583, sessionEnd:589, holdUntil:598, present:607, updateRate:691, gameplayHeapReserve:707, settingsLoad:735, settingsSave:756, probeStop:774, probeStart:788, probeService:815, gameWorldEnd:848, gameWorldBegin:853, drawBodyText:894, gameBody:901, demoDrawInto:926, drawPrompt:950, demoStart:977, demoExit:991, demoApply:1001, labLogRow:1039, demoInput:1044, service:1088

### `firmware/minespclone/oled_2bit_core.h` (880 lines)

oled2:41, copyP:44, appendP:51, FlashText:57, pairOf:67, phasesFor:75, phaseTiming:79, PhaseWriter:103, phaseHold:132, tablesInit:137, expandByte:149, buildCommands:154, buildHead:167, buildDataHead:179, buildPageHeader:201, buildHeadCommands:211, buildTail:220, mirrorByteAt:229, planeByte:233, mirrorPlane:239, PlaneStream:259, ChunkPrefetch:376, levelOf:385, Planes:393, Demo:405, drawDemoBody:412, drawHud:453, Transport:484, WriteMode:507, Settings:508, i2cClockHz:537, MuxMode:546, muxHoldStep:551, settingsDefault:565, planeTimeStep:587, lowMuxCommands:609, startLineDelayUs:621, releasePage:630, parkwGapUs:636, parkwShowUs:643, startLineWaitUs:651, settingsClamp:657, setupCommands:677, ssd1306CommandLen:692, setupChunkLen:701, sessionCommands:710, refreshEstimateHz:716, showMaskFor:723, Row:729, rowVisible:732, rowStep:738, rowText:742, Change:827, rowRepeats:829, rowAdjust:835

### `firmware/minespclone/device_diagnostics.h` (1057 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269, checksumWords:304, stageNameP:317, stageName:429, storageOperationNameP:435, storageOperationName:456, storageContextNameP:462, storageContextName:487, storagePathHash:493, writeStorageOperationRecord:503, beginStorageOperation:512, endStorageOperation:537, readStorageOperationRecord:545, readBreadcrumb:554, readCrashRecord:562, readHeapSnapshotAt:573, readHeapSnapshot:581, readAdminPreHeapSnapshot:585, readAdminPostHeapSnapshot:589, readContStackSnapshot:593, contStackProbeIndex:600, recordContStackProbe:611, recordSplashHeapSnapshot:659, recordAdminHeapSnapshot:693, storeStage:721, stageForAppState:745, trackAppState:766, beginBoot:773, custom_crash_callback:888, setStorageContext:1016, setStage:1020, setStageQuiet:1021

### `firmware/minespclone/device_oled_menu.h` (465 lines)

pixel:41, OledMenuCanvas:42, OledMenuItem:51, oledMenuFontPixel:317, renderOledMenu:325, oledMarqueeOverflowPx:402, oledMarqueeScrollPx:406, OledMarqueeState:411, oledMarqueeReset:417, oledMarqueeTick:421, oledMenuSplitDescription:443

### `firmware/minespclone/menu_console.h` (269 lines)

MenuConsole:10

### `firmware/minespclone/menu_database.h` (242 lines)

MenuPageId:21, MenuItemId:45, MenuAction:166, MenuParamType:174, MenuActionParam:187, MenuDescriptor:194, menuDatabaseRead:205, menuDatabaseReadChar:216, menuDatabaseReadU16:224, menuDatabaseIdValid:239

### `firmware/minespclone/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48, font_resetClip:55, font_load:61, isPointerInFlash:86, __attribute__:93, font_drawfunc:103, font_draw:110, font_text:221, font_drawargs:231, font_string:252, font_motionargs:258, font_string_motion:281, font_width:295

### `firmware/minespclone/device_files.h` (988 lines)

filesPathOk:34, filesParam:49, filesNumParam:54, filesGate:67, filesJsonName:82, filesApiList:96, filesApiStat:156, filesApiRead:171, filesIsActiveLogUnder:211, filesIsDir:218, FilesOp:230, filesTreeSize:234, filesFirstChild:253, filesRemoveTree:269, filesCopyFile:279, filesCopyTree:298, filesServiceOps:323, filesReplyJson:351, filesApiOp:356, filesApiOpStatus:392, filesApiLogFlush:401, FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535, FilesUpload:558, filesUploadDrop:577, filesUploadBlock:583, filesUploadBody:601, filesApiUpload:651, filesApiDownload:676, px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974

### `firmware/minespclone/server.h` (884 lines)

netPortalApply:39, netPortalService:59, WsControlState:68, netPortalForeignHost:92, netPortalLanding:103, sendCmd:225, remoteLog:227, remoteRenderLog:228, remoteConsoleMaxWidth:233, setRemoteConsoleWidth:234, setRemoteConsoleOpen:235, endRemoteConsoleResize:239, sendRemoteKeyMask:250, selBlk:252, connectWS:257, press:354, release:355, addPreset:420, cameraCmd:432, restoreCamera:437, cameraResult:442, benchSelect:450, nextBench:451, runBench:460, stopBench:469, copyBench:470, benchResult:471, applyWifiConfig:477, pollWifiStatusAsync:539, AdminCommand:611, serviceAdmin:617, adminSeed:666, adminRoutes:670, MscRouter:686, onAsyncWsEvent:704, initWifiAndWebSocket:815, broadcastTelemetry:846

### `desktop/native_platform.h` (163 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:72, platformFileRead:75, platformFileSize:78, platformFileSeek:86, platformFileTruncate:91, platformFileClose:100, platformFinishWrite:104, platformMkdir:111, platformRemove:114, platformRename:117, platformRemoveDirectory:122, platformVisitRegionFiles:126, platformYield:143, platformBeginPixels:150, platformEndPixels:151, platformPixels:152, platformSaveUiBegin:157, platformSaveUiProgress:158, platformSaveUiClearMap:159, platformSaveUiPaintRect:160, platformSaveUiReset:161, saveConfig:162

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (621 lines)

std:36, PlatformFile:41, platformMkdir:51, platformVisitRegionFiles:58, platformSaveUiBegin:61, platformSaveUiProgress:62, platformSaveUiClearMap:63, platformSaveUiPaintRect:64, platformSaveUiReset:65, platformYield:68, BrowserSerialShim:74, sscanf:77, platformLog:99, platformBeginPixels:113, LabRayEvent:115, NativeRay:128, SweepTraceEvent:148, sweepTraceBegin:156, sweepTraceEvent:161, sweepTraceEnd:166, planeTraceRow:181, planeTraceEvent:186, saveConfig:196, labChunk:230, labStoredChunk:242, labAnalyzeRaw:248, labStorageTest:257, labTraceRay:274, labStepAnalog:294, labCommandRun:319, labLimits:328, labSweepTraceSlice:347, labPlaneTraceSlice:358, fog888:391, metricFor:401, heatColor:407, diagnosticShade:410, DiagnosticCube:416, representative:418, entryAxis:425, occupancyColor:432, hierarchyRGB:439, renderVisitRGB:446, wirePlane:459, wireColor:465, renderWireframe:475, faceWireEdge:489, normalMapColor:495, renderNormalMap:504, localNormalMapColor:513, renderLocalNormalMap:538, renderFaceWireframe:545, distanceSample:553, finishDistance:558, labDiagnostic:567, labNativeDiagnostic:605

### `web/simulator.html` (2921 lines)

createRayInspector:1470, dot:1474, sub:1476, syncTraceLabels:1481, clamp:1500, setAuto:1501, homePlot:1505, sizePlot:1506, movePan:1550, stopPan:1561, axis:1573, count:1574, pos:1575, line:1580, point:1589, screenDraw:1596, clip:1610, cube:1625, rebuild:1637, draw:1681, drawRay:1738, pixel:1796, selectPixel:1805, flush:1822, nearestRay:1868, toggleRayLock:1892, syncAxisTiles:1900, sceneKeys:1946, refreshScenes:1947, worldFiles:1954, replaceWorld:1955, bootstrapDefaultScene:1956, applySceneSnapshot:1957, captureScene:1961, sceneTask:1969, transportLab:1970, capturePortable:1971, copyScene:1972, importSceneData:1977, importScene:1984, saveNamedScene:1985, exportArchive:1990, loadNamedScene:1998, run:2057, commandPaths:2100, consoleStamp:2101, consoleAppendBatch:2104, consoleAppend:2114, consolePoll:2119, consoleRender:2135, consoleQueueRender:2173, consoleSuggestions:2182, full:2194, consoleExecute:2204, setConsoleOpen:2226, getConsoleMaxWidth:2245, checkConsoleWrap:2250, setConsoleWidth:2267, endConsoleDrag:2284, setConsoleStatusFlash:2312, consoleCopyEntries:2319, paintPalette:2395, syncBlock:2396, touchPlaying:2397, resetJoy:2398, resetTouch:2399, revealTouch:2400, joystickMove:2403, locked:2412, clearInput:2415, syncControls:2421, setPaused:2438, updateMetricLUT:2459, metricColor:2467, selectMetricPalette:2488, recolorMetric:2510, recolorVisitRGB:2557, refreshLive:2583, labelLimits:2645, syncLimits:2648, applyLiveLimits:2653, tick:2680, applyUiScale:2733, fitViewport:2758, syncRenderOptions:2767, applyRenderOptions:2772, rememberPreferences:2819, readPreferences:2824, restorePreferences:2825, saveWorkingState:2829

### `web/map.js` (1631 lines)

hasWorkingWorld:7, readWorkingWorldLegacy:16, writeWorkingWorldLegacy:46, bin:98, get:101, dims:119, loc:122, ramp:126, topMaterial:129, paint:144, encodingStats:165, surface:211, heightAt:242, drawSurface:246, distribution:282, row:310, inspect:327, bounds:360, selectionBounds:368, centerSelection:371, previewBounds:386, viewKey:389, buildAtlasRaster:392, buildRaster:436, draw:531, drawAtlas:590, atlasColor:620, requestDraw:658, zoom:664, settle:672, localPoint:680, showSelection:684, clearSelection:688, validPresetVersion:803, applySeed:806, voxelAt:860, fieldAt:867, fieldColor:870, isUnderground:876, drawVoxelChanges:879, drawUnderground:898, inspectVolume:933, renderVolume:990, renderCanvasVolume:1027, refreshSceneList:1161, syncSceneButtons:1173, invalidateSceneView:1186, compareChunks:1195, jumpToCamera:1216, attachScene:1227, detachScene:1258, drawSceneOverlay:1272, sceneTask:1327, transportLab:1341, currentScene:1344, compactCurrent:1378, loadSceneValue:1381, clampVolPan:1492

### `web/scene.js` (68 lines)

equal:10, b64:11, un64:12, code64:13, uncode64:14, memoryStorage:15, concat:16, transform:17, hash:18, recordHash:19, validateWorld:20, defaults:21, settings:22, readMeta:25, writeMeta:26, configure:27, validateRecord:28, snapshotKeys:29, dirtyKeys:30, validateCoord:31, validateRaw:32, sorted:33, fromLegacy:34, recordHeader:38, packRows:39, groupRows:47, unpack:48, xor:49, sparse:50, validateBounds:51, encode:52, binaryArchive:55, decode:56, toLegacy:62, namedKeys:63, downloadArchive:64, camera:65

### `web/lab.js` (25 lines)

createLab:2, mem:4, keys:6, chunkStats:21

### `web/ray_inspector.js` (27 lines)

createRayInspector:2, dot:4, axis:6, pos:7, line:11, point:12, screenDraw:13, clip:15, cube:16, rebuild:17, draw:18, pixel:23

### `web/doc.html` (207 lines)

normalizeDocPath:93, resolveRel:101, slugify:112, esc:117, inlineMd:118, fallbackRender:122, flushP:124, closeL:125, postProcess:146, load:169, start:196

### `tests/ui/ui_harness.cpp` (317 lines)

esc:29, StateInfo:34, resetWorld:49, dumpCfg:62, snapshotItems:69, oledSection:85, main:223

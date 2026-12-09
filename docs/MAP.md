# Code map

Generated 2026-12-10 07:03:27 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `5c3b40e6484f` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| Menus (TFT/OLED) | device_ui.h: menuBuildItems, renderMenuScreenTft, renderOledMenuScreen; menu_database.h for IDs |
| Menu log / console on device | device_ui.h: menuLog*, menuRenderConsole; menu_console.h |
| Wi-Fi setup | device_ui.h: wifiManager*; server.h: applyWifiConfig, initWifiAndWebSocket |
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
| `firmware/minespclone/world.h` | 71359 | 1483 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 27574 | 478 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 37107 | 718 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 6712 | 146 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 81281 | 1694 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 25806 | 589 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 9818 | 188 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 21264 | 458 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 142035 | 3104 | TFT/OLED menu rendering, menu log recorder, Wi-Fi manager UI, splash and save-progress drawing. |
| `firmware/minespclone/device_diagnostics.h` | 48705 | 1042 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/device_oled_menu.h` | 18929 | 451 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/device_ui_keyboard_renderer.h` | 6030 | 130 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/menu_console.h` | 10456 | 268 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/menu_database.h` | 6084 | 206 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 23255 | 237 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10113 | 303 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 63191 | 984 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 56896 | 883 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `desktop/native_platform.h` | 6451 | 163 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6483 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 2144 | 62 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 50492 | 621 | WASM adapter and lab/diagnostic exports used by the browser. |
| `web/status.html` | 590 | 15 | Opens the status board: redirects to doc.html?f=docs/DEVELOPMENT.md with a 60 s reload. |
| `web/doc.html` | 13513 | 207 | GitHub-style Markdown viewer for Pages (marked + GitHub CSS from CDN, built-in fallback renderer); ?f=path.md, ?refresh=seconds. |
| `tests/cpp/streaming_failure_test.cpp` | 32074 | 590 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 16413 | 143 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 20449 | 304 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
| `tests/ui/run.sh` | 4598 | 58 | Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it). |
| `tests/ui/web_routes_test.cpp` | 3726 | 53 | Host test: real initWifiAndWebSocket() registers all routes behind one handler; methods, 404s, trailing slash. |
| `tests/cpp/route_table_test.cpp` | 1619 | 33 | Native test for the compact route table (route_table.h). |
| `tests/ui/golden/menu_snapshot_oled.txt` | 13549 | 170 | Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor. |
| `tests/cpp/oled_marquee_state_test.cpp` | 3334 | 62 | Native test for the OLED description split and marquee state machine (device_oled_menu.h). |
| `tests/ui/golden/menu_snapshot.txt` | 58933 | 550 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 8673 | 167 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 4491 | 81 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2388 | 46 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 5643 | 85 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 4421 | 73 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 11306 | 86 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 25730 | 355 | Main native engine regression suite. |

Other files present (not described above): `firmware/minespclone/device_oled_screens.h`, `firmware/minespclone/display_mode.h`, `firmware/minespclone/firmware_version.h`, `firmware/minespclone/flash_guard.h`, `firmware/minespclone/keyboard_layout.h`, `firmware/minespclone/log_filter.h`, `firmware/minespclone/menu_pages.h`, `firmware/minespclone/net_names.h`, `firmware/minespclone/platform_flash.h`, `firmware/minespclone/px1.h`, `firmware/minespclone/render_output.h`, `firmware/minespclone/route_table.h`, `desktop/build-sdl.sh`, `desktop/build.sh`, `tests/cpp/codec_test.cpp`, `tests/cpp/deferred_verify_test.cpp`, `tests/cpp/display_detect_test.cpp`, `tests/cpp/flash_full_test.cpp`, `tests/cpp/font_adapter_test.cpp`, `tests/cpp/heap_probe_test.cpp`, `tests/cpp/keyboard_layout_test.cpp`, `tests/cpp/menu_console_test.cpp`, `tests/cpp/menu_database_test.cpp`, `tests/cpp/menu_pages_test.cpp`, `tests/cpp/menu_tft_descriptors_test.cpp`, `tests/cpp/noise_test.cpp`, `tests/cpp/oled_async_stream_test.cpp`, `tests/cpp/oled_hexcmd_test.cpp`, `tests/cpp/oled_marquee_test.cpp`, `tests/cpp/oled_menu_test.cpp`, `tests/cpp/oled_phase_test.cpp`, `tests/cpp/oled_transport_test.cpp`, `tests/cpp/px1_codec_test.cpp`, `tests/cpp/save_map_test.cpp`, `tests/cpp/spawn_pool_retry_test.cpp`, `tests/files/mock.h`, `tests/ui/log_filter_test.cpp`, `tests/ui/log_limit_test.cpp`, `tests/ui/oled_direct_test.cpp`, `tests/ui/wifi_menu_test.cpp`, `tests/ui/mock/DNSServer.h`, `tests/ui/mock/EEPROM.h`, `tests/ui/mock/ESP8266mDNS.h`, `tests/ui/mock/ESPAsyncTCP.h`, `tests/ui/mock/LittleFS.h`, `tests/ui/mock/Schedule.h`, `tests/ui/mock/coredecls.h`, `tests/ui/mock/pgmspace.h`, `tests/ui/mock/user_interface.h`, `tools/gen_code_map.py`, `tools/oled_gameplay_check.cpp`, `tools/oled_gameplay_check.sh`, `tools/oled_modes_sheet.py`, `tools/oled_screens_preview.cpp`, `tools/oled_screens_preview.sh`, `tools/output_modes_sheet.py`, `tools/ppm2png.py`, `tools/px1_bench.cpp`, `tools/px1_bench.sh`, `tools/px1_window_bench.cpp` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces.

### `firmware/minespclone/types.h` (202 lines)

EngineConfig:7, BenchRequest:30, SweepStats:32, BlockID:96, __attribute__:114, SubChunkResidency:127, ChunkColumn:134, chunkSubChunkResidency:143, chunkSetSubChunkResidency:148, chunkSubChunkIsResident:156, RayHit:164, PlayerState:171, SavedWorldMeta:186

### `firmware/minespclone/generator.h` (233 lines)

fieldSeed:9, riverDistance:17, coastInfluence:27, desertSuitability:32, climateAt:40, riverAvailability:51, carveRegionalRiver:60, terrainHeight:72, shoreType:121, terrainCave:143, generateTrees:154, generateSubchunk:193, applyWorldPreset:226

### `firmware/minespclone/world.h` (1483 lines)

worldNowMs:39, worldFreeHeap:45, StreamStats:57, PoolRecentEviction:87, worldPoolRecordPhysicsRequest:108, worldPoolSlotRecentlyRequestedByPhysics:116, worldPlayerProtectionBounds:128, worldSubChunkProtectsPlayer:147, worldPoolDiagResetWindow:162, worldPoolDiagReset:166, worldPoolDiagRecordLoad:173, worldPoolDiagRecordEviction:190, WorldStallKind:200, worldStallNote:205, worldStallReport:213, worldPoolDiagReport:223, poolTake:236, poolRelease:243, poolResetFree:249, subchunkGetVoxel:269, subchunkRebuildPyramid:275, subchunkSetVoxelRaw:297, getRingColumn:308, chunkFailByte:332, chunkFailSet:340, chunkFailClear:349, chunkFailDropColumn:355, chunkVictimBlock:361, chunkVictimExpire:366, chunkFailResetAll:371, worldLoadProbe:378, worldStreamStatsReport:388, worldPrintChunksStatus:413, worldCommandTokenEq:442, worldPrintCommandHelp:457, worldHandleConsoleCommand:480, rebuildRenderYBounds:559, worldGetVoxel:572, worldSubChunkResidency:593, worldSubChunkIsKnown:600, worldSetVoxel:607, WorldRegionLogEntry:660, worldRegionFileBytes:663, worldLogRegionAccess:668, worldLogSlotEvent:688, releaseWorldMemoryAfterSave:697, subchunkDistSq3D:716, unloadSubChunk:724, LoadResult:744, loadSubChunkResult:757, loadSubChunkResultImpl:767, loadSingleSubChunk:878, worldPreloadSpawnArea:893, evictFarthestSubChunk:1006, worldHeapLowWarn:1065, streamRetryOneFailed:1081, update3DChunkStreamingImpl:1114, update3DChunkStreaming:1204, tryAllocatePoolBuffer:1212, resetPoolAndGrid:1229, worldRegrowPoolForSpawn:1330, worldPreloadSpawnWithRetry:1340, initNewWorld:1350, continueSavedWorld:1397, shiftWorldRingImpl:1445, shiftWorldRing:1476

### `firmware/minespclone/region.h` (478 lines)

regionstore:6, parseRegionPath:11, CacheEntry:31, CacheStats:32, resizeCache:44, RegionReadScratch:68, RegionScratchLock:72, CompactWorkspace:83, CompactWorkspaceLease:94, indexDirty:109, dirtyLookup:134, ScanSource:143, ScanStatus:146, ScanInfo:147, scanDetailedImpl:148, scanDetailed:169, snapshotMapStatuses:176, mapFileStatuses:192, mapRecordStatus:205, compact:213, appendFailName:218, append:223, compactColumnMaskFromTable:252, DirtyCountContext:340, countDirtyVisitor:341, NearestDirtyContext:345, nearestDirtyVisitor:346, nextDirtyNearest:354, DirtyRegionRef:361, regionDistanceSquared:362, dirtyRegionLess:368, dirtyRegionSiftDown:373, sortDirtyRegionRefs:381, DirtyRegionCollectContext:388, collectDirtyRegionVisitor:389, compactOneRegion:395, compactWorld:409

### `firmware/minespclone/storage.h` (718 lines)

getMetaFilePath:17, refreshSavedWorldFlag:21, PendingVerify:35, saveBytesChecksum:40, saveEnterFlashFull:61, saveFlashGate:71, saveLogFsUsage:88, saveOneDirtySubChunk:97, saveColumnIfDirty:200, verifyPendingSave:220, serviceDirtySaveQueue:256, SaveDiscoveryContext:286, saveDiscoveryVisitor:291, saveProgressDraw:301, saveProgressPaintChunkColumn:309, SaveMapBuildContext:314, saveMapBuildVisitor:315, saveProgressRefresh:346, saveMapPaintRegionRecords:366, saveCompactionProgress:376, saveShouldStopCompaction:417, writeSavedWorldMetaAtomic:422, saveFullWorldStateToFlash:459, saveFullWorldStateToFlashImpl:467, deleteSavedWorldSlot:654, readSavedWorldMetaCandidate:665, readSavedWorldMeta:679, readStoredSubchunk:710

### `firmware/minespclone/physics.h` (146 lines)

engineStepPhysics:3

### `firmware/minespclone/renderer.h` (1694 lines)

RenderProf:7, AtlasByteRow:18, AtlasTable:24, AtlasIndexSequence:30, AtlasMakeIndexSequence:32, atlasGrassGreen:36, atlasDirtBase:39, atlasIntegerSqrt:42, atlasWoodRing:46, atlasWoodTopPixel:50, atlasSidePixel:53, atlasTopPixel:69, renderSky:103, rgb565:111, initTexturesAndPalette:126, hddaEmptySize:165, CubeExit:177, cubeCount8:178, cubeExit8:186, cubeAdvance:204, hddaSkipCube:211, blendSkyFog:249, traceRaySpecialized:272, traceCrosshairRay:453, renderRowStart:485, renderStripsSpecialized:492, sweepOccupancy:577, sweepRange:590, reciprocalRefine:619, reciprocalNoDiv:626, sweepDelta:643, sweepShade:662, sweepAdvance:676, sweepChunkY:681, sweepColumn:702, renderVerticalSweep:910, PlaneLaneStorage:949, PlaneLaneView:959, planeLaneView:967, releasePlaneLanesSoA:982, preparePlaneLanesSoA:995, PlaneLane:1011, releasePlaneLanesAoS:1022, preparePlaneLanesAoS:1029, PlaneMask:1043, planeSelectAxis:1056, renderPlaneSweepSoA:1071, renderPlaneSweepAoS:1337, engineRenderViewport:1605

### `firmware/minespclone/device_platform.h` (589 lines)

platformHeapTraceP:31, MinespcloneSSD1306Panel:120, LGFX_SSD1306:125, displayI2cProbe:176, displayFindOled:197, displayUsePins:204, displayDetect:211, platformOledMenuDrawPixel:239, platformOledMenuClear:248, platformOledDirectProbe:254, platformBeginSsd1306Menu:270, platformPresentOledMenu:285, LGFX_ESP8266_ST7735:295, platformSaveUiBegin:343, platformSaveUiProgress:345, platformIoProbe:363, platformOpen:371, platformFileWrite:383, platformFileRead:389, platformFileSize:401, platformFileTruncate:407, platformFileSeek:420, platformFileFlush:426, platformFileClose:431, platformFinishWrite:436, platformExists:441, platformMkdir:447, platformRemoveDirectory:452, platformRemove:484, platformRename:490, platformNextDirty:496, platformVisitRegionFiles:519, platformYield:546, platformSavePollCancel:555, platformPixels:581

### `firmware/minespclone/device_session.h` (188 lines)

AppState:4, BenchCamera:29, loadConfig:49, saveConfig:113, startWorldFromMenu:139, stopWorldFromMenu:162

### `firmware/minespclone/device_app.h` (458 lines)

appSetup:9, clearCameraInput:88, handleCameraCommand:93, appLoop:145

### `firmware/minespclone/device_ui.h` (3104 lines)

deviceUiDrawText:25, deviceUiDrawTextf:32, saveUiColor:42, saveUiGeometry:49, saveUiDrawTextAndBar:61, platformSaveUiBegin:74, platformSaveUiProgress:87, platformSaveUiClearMap:94, platformSaveUiPaintRect:102, DeviceMenuItem:124, LogPx1Writer:146, logLimitMaxIndex:169, logLimitEffective:178, logLimitBytes:183, menuStatusSync:232, menuContainsIgnoreCase:251, menuLogEnsureDirectory:275, menuLogWriteFile:283, menuLogPx1Drain:290, menuLogRecordWrite:296, menuLogRecordFlush:304, menuLogCloseRecorder:312, menuLogSessionId:327, menuLogStartSession:336, menuLogReleasePx1ForWorld:386, LogUsage:400, menuLogScanUsage:401, menuLogTrimTo:430, menuLogRefreshUsage:447, menuLogPersistRecordSetting:453, menuLogSetWs:464, menuLogSaveOptions:476, menuLogLoadOptions:488, menuLogLoadRecordSetting:509, menuLogSetRecording:534, LogTiming:556, menuLogAppend:559, menuLogRefreshFiles:599, menuLogRemoveSessions:652, LogReader:698, menuLogReadVisualRow:739, menuLogCountVisualRows:760, menuLogRenderSavedFile:785, menuLogViewRows:813, menuLogScrollClamp:819, menuLogOpenSaved:827, menuLogFetchSavedWindow:839, platformLogImpl_P:868, platformLogImpl:870, menuSetItem:923, menuPageForState:933, menuStateForPage:952, menuTftItemIdForIndex:971, menuAssignTftDescriptions:982, menuSetTftDescription:993, menuItemCountForState:998, menuRowOfItem:1004, menuLabelForRow:1012, MenuInput:1031, MenuSetting:1032, menuWifiModePick:1185, menuLogToggleCategory:1248, menuLogApplyLimit:1280, menuSettingFor:1387, menuBuildItems:1399, menuDescriptionBasicColor:1429, menuDescriptionIndexedColor:1440, menuDescriptionApplySgr:1452, menuTftDescriptionChar:1474, menuTftNextWordWidth:1481, menuRenderDescription:1505, menuRenderConsole:1587, menuLogSelectionHint:1631, menuTitleForState:1669, menuRenderDiagFinish:1685, wifiManagerStartScan:1702, wifiManagerPollScan:1722, wifiManagerBeginPassword:1754, wifiManagerConnectCandidate:1773, wifiKeyboardNavigate:1807, wifiKeyboardType:1813, wifiManagerKeyboardAction:1817, wifiManagerHandleInput:1874, wifiKeyboardTftText:1919, wifiKeyboardTftTextWidth:1922, renderWifiManagerTft:1931, renderMenuScreenTft:1998, menuPlainDescription:2188, oledMenuAnimationTick:2222, ensureOledMenuCanvas:2239, oledMenuAttachPanel:2251, oledMenuPresent:2270, drawSplashScreen:2292, renderOledSpecialScreen:2363, renderOledMenuScreen:2421, wifiCaretBlinkTick:2494, renderMenuScreen:2512, menuEnterPage:2545, menuLeavePage:2559, menuRunDescriptorAction:2571, uiTrace:2582, handleMenuAction:2610, updateMenuInput:2690, updatePlayer:2774, renderServerStatsDisplay:2930, renderLcdWorld:2954, oledGameplayPixelsImpl:2975, oledGameplayPixels:2994, OledGameTiming:3002, oledGameTimingReport:3004, renderOledWorld:3031, renderFrame:3097

### `firmware/minespclone/device_diagnostics.h` (1042 lines)

MinespcloneDiag:18, Stage:34, StorageOperation:144, StorageContext:163, Breadcrumb:184, CrashRecord:191, HeapSnapshot:210, ContStackSnapshot:221, StorageOperationRecord:232, ContStackProbeScope:268, checksumWords:299, stageNameP:308, stageName:420, storageOperationNameP:426, storageOperationName:447, storageContextNameP:453, storageContextName:476, storagePathHash:482, writeStorageOperationRecord:492, beginStorageOperation:501, endStorageOperation:526, readStorageOperationRecord:534, readBreadcrumb:543, readCrashRecord:551, readHeapSnapshotAt:562, readHeapSnapshot:570, readAdminPreHeapSnapshot:574, readAdminPostHeapSnapshot:578, readContStackSnapshot:582, contStackProbeIndex:589, recordContStackProbe:600, recordSplashHeapSnapshot:648, recordAdminHeapSnapshot:682, storeStage:710, stageForAppState:733, trackAppState:751, beginBoot:758, custom_crash_callback:873, setStorageContext:1001, setStage:1005, setStageQuiet:1006

### `firmware/minespclone/device_oled_menu.h` (451 lines)

pixel:41, OledMenuCanvas:42, OledMenuItem:51, oledMenuFontPixel:305, renderOledMenu:313, oledMarqueeOverflowPx:388, oledMarqueeScrollPx:392, OledMarqueeState:397, oledMarqueeReset:403, oledMarqueeTick:407, oledMenuSplitDescription:429

### `firmware/minespclone/menu_console.h` (268 lines)

MenuConsole:10

### `firmware/minespclone/menu_database.h` (206 lines)

MenuPageId:21, MenuItemId:40, MenuAction:130, MenuParamType:138, MenuActionParam:151, MenuDescriptor:158, menuDatabaseRead:169, menuDatabaseReadChar:180, menuDatabaseReadU16:188, menuDatabaseIdValid:203

### `firmware/minespclone/fonts.h` (303 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48, font_resetClip:55, font_load:61, isPointerInFlash:86, __attribute__:93, font_drawfunc:103, font_draw:108, font_text:219, font_drawargs:229, font_string:250, font_motionargs:256, font_string_motion:279, font_width:293

### `firmware/minespclone/device_files.h` (984 lines)

filesPathOk:34, filesParam:49, filesNumParam:54, filesGate:67, filesJsonName:82, filesApiList:96, filesApiStat:156, filesApiRead:171, filesIsActiveLogUnder:211, filesIsDir:218, FilesOp:230, filesTreeSize:234, filesFirstChild:253, filesRemoveTree:269, filesCopyFile:279, filesCopyTree:298, filesServiceOps:323, filesReplyJson:350, filesApiOp:355, filesApiOpStatus:391, filesApiLogFlush:400, FilesPx1Download:407, FilesDirIter:447, FilesBundle:465, filesApiBundle:534, FilesUpload:557, filesUploadDrop:574, filesUploadBlock:580, filesUploadBody:598, filesApiUpload:648, filesApiDownload:673, lruTouch:755, pairTouch:756, PX1Dec:757, bit:765, cnt:767, vlq:768, lz:770, px1Decode:780, px1Encode:783, insertTo:786, lenAt:787, find:788, shortOk:789, put:791, raw:793, lits:794, join:817, getJSON:819, listDir:821, getBytes:825, fetchTail:827, getFile:829, parseBundle:833, getFiles:838, walk:847, show:848, hexOpen:866, hexDraw:867, fnv:875, recHash:876, rec:877, inspectR55:881, inspectMeta:888, props:892, crcT:899, zipStore:901, save:908, collect:909, b64:916, fileOp:924, renameP:929, copyP:930, moveP:931, deleteP:932, download:935, uploadFile:938, viewStep:949, viewPoll:954, viewOpen:961, fileRoutes:970

### `firmware/minespclone/server.h` (883 lines)

netPortalApply:38, netPortalService:58, WsControlState:67, netPortalForeignHost:91, netPortalLanding:102, sendCmd:224, remoteLog:226, remoteRenderLog:227, remoteConsoleMaxWidth:232, setRemoteConsoleWidth:233, setRemoteConsoleOpen:234, endRemoteConsoleResize:238, sendRemoteKeyMask:249, selBlk:251, connectWS:256, press:353, release:354, addPreset:419, cameraCmd:431, restoreCamera:436, cameraResult:441, benchSelect:449, nextBench:450, runBench:459, stopBench:468, copyBench:469, benchResult:470, applyWifiConfig:476, pollWifiStatusAsync:538, AdminCommand:610, serviceAdmin:616, adminSeed:665, adminRoutes:669, MscRouter:685, onAsyncWsEvent:703, initWifiAndWebSocket:814, broadcastTelemetry:845

### `desktop/native_platform.h` (163 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:72, platformFileRead:75, platformFileSize:78, platformFileSeek:86, platformFileTruncate:91, platformFileClose:100, platformFinishWrite:104, platformMkdir:111, platformRemove:114, platformRename:117, platformRemoveDirectory:122, platformVisitRegionFiles:126, platformYield:143, platformBeginPixels:150, platformEndPixels:151, platformPixels:152, platformSaveUiBegin:157, platformSaveUiProgress:158, platformSaveUiClearMap:159, platformSaveUiPaintRect:160, platformSaveUiReset:161, saveConfig:162

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (621 lines)

std:36, PlatformFile:41, platformMkdir:51, platformVisitRegionFiles:58, platformSaveUiBegin:61, platformSaveUiProgress:62, platformSaveUiClearMap:63, platformSaveUiPaintRect:64, platformSaveUiReset:65, platformYield:68, BrowserSerialShim:74, sscanf:77, platformLog:99, platformBeginPixels:113, LabRayEvent:115, NativeRay:128, SweepTraceEvent:148, sweepTraceBegin:156, sweepTraceEvent:161, sweepTraceEnd:166, planeTraceRow:181, planeTraceEvent:186, saveConfig:196, labChunk:230, labStoredChunk:242, labAnalyzeRaw:248, labStorageTest:257, labTraceRay:274, labStepAnalog:294, labCommandRun:319, labLimits:328, labSweepTraceSlice:347, labPlaneTraceSlice:358, fog888:391, metricFor:401, heatColor:407, diagnosticShade:410, DiagnosticCube:416, representative:418, entryAxis:425, occupancyColor:432, hierarchyRGB:439, renderVisitRGB:446, wirePlane:459, wireColor:465, renderWireframe:475, faceWireEdge:489, normalMapColor:495, renderNormalMap:504, localNormalMapColor:513, renderLocalNormalMap:538, renderFaceWireframe:545, distanceSample:553, finishDistance:558, labDiagnostic:567, labNativeDiagnostic:605

### `web/doc.html` (207 lines)

normalizeDocPath:93, resolveRel:101, slugify:112, esc:117, inlineMd:118, fallbackRender:122, flushP:124, closeL:125, postProcess:146, load:169, start:196

### `tests/ui/ui_harness.cpp` (304 lines)

esc:29, StateInfo:34, resetWorld:46, dumpCfg:51, snapshotItems:58, oledSection:74, main:211

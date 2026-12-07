# Code map

Generated 2026-12-08 04:24:02 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `fefe08404ef9` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/types.h` | 6478 | 195 | Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta. |
| `firmware/minespclone/noise.h` | 1606 | 33 | Deterministic hashing and 2D/3D noise. |
| `firmware/minespclone/codec.h` | 4401 | 53 | R55 record framing and FNV-style checksum. |
| `firmware/minespclone/engine_state.h` | 3428 | 101 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/engine_config.h` | 1442 | 47 | Compile-time limits and defaults. |
| `firmware/minespclone/engine.h` | 465 | 23 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/generator.h` | 12065 | 233 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/world.h` | 65126 | 1393 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 24939 | 439 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 26604 | 547 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 5916 | 138 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 78284 | 1643 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 18650 | 462 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 6615 | 140 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 20400 | 447 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 95210 | 2279 | TFT/OLED menu rendering, menu log recorder, Wi-Fi manager UI, splash and save-progress drawing. |
| `firmware/minespclone/device_diagnostics.h` | 48633 | 1042 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/device_oled_menu.h` | 14483 | 360 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/device_ui_keyboard_renderer.h` | 4362 | 101 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/menu_console.h` | 10398 | 268 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/menu_database.h` | 4001 | 149 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 8833 | 89 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10113 | 303 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 21363 | 312 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 52241 | 799 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `desktop/native_platform.h` | 6451 | 163 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6483 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 2144 | 62 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 50492 | 621 | WASM adapter and lab/diagnostic exports used by the browser. |
| `web/status.html` | 590 | 15 | Opens the status board: redirects to doc.html?f=docs/DEVELOPMENT.md with a 60 s reload. |
| `web/doc.html` | 13513 | 207 | GitHub-style Markdown viewer for Pages (marked + GitHub CSS from CDN, built-in fallback renderer); ?f=path.md, ?refresh=seconds. |
| `tests/cpp/streaming_failure_test.cpp` | 30234 | 551 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 4378 | 40 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 11920 | 200 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
| `tests/ui/run.sh` | 1320 | 22 | Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it). |
| `tests/ui/web_routes_test.cpp` | 2940 | 48 | Host test: real initWifiAndWebSocket() registers all routes behind one handler; methods, 404s, trailing slash. |
| `tests/cpp/route_table_test.cpp` | 1619 | 33 | Native test for the compact route table (route_table.h). |
| `tests/ui/golden/menu_snapshot_oled.txt` | 6203 | 61 | Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor. |
| `tests/cpp/oled_marquee_state_test.cpp` | 3334 | 62 | Native test for the OLED description split and marquee state machine (device_oled_menu.h). |
| `tests/ui/golden/menu_snapshot.txt` | 34642 | 338 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 6866 | 137 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 4368 | 80 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2254 | 44 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 4704 | 75 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 2684 | 49 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 6281 | 50 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 25730 | 355 | Main native engine regression suite. |

Other files present (not described above): `firmware/minespclone/platform_flash.h`, `firmware/minespclone/route_table.h`, `desktop/build-sdl.sh`, `desktop/build.sh`, `tests/cpp/codec_test.cpp`, `tests/cpp/font_adapter_test.cpp`, `tests/cpp/heap_probe_test.cpp`, `tests/cpp/menu_console_test.cpp`, `tests/cpp/menu_database_test.cpp`, `tests/cpp/menu_tft_descriptors_test.cpp`, `tests/cpp/noise_test.cpp`, `tests/cpp/oled_marquee_test.cpp`, `tests/cpp/oled_menu_test.cpp`, `tests/cpp/oled_transport_test.cpp`, `tests/cpp/save_map_test.cpp`, `tests/files/mock.h`, `tests/ui/mock/EEPROM.h`, `tests/ui/mock/ESPAsyncTCP.h`, `tests/ui/mock/LittleFS.h`, `tests/ui/mock/Schedule.h`, `tests/ui/mock/coredecls.h`, `tests/ui/mock/pgmspace.h`, `tests/ui/mock/user_interface.h`, `tools/gen_code_map.py`, `tools/ppm2png.py`, `tools/ui_capture.cpp`, `tools/ui_capture.sh`, `docs/CHANGELOG.md`, `docs/DEVELOPMENT.md`, `docs/MAP.md`, `docs/ROADMAP.md`.

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces.

### `firmware/minespclone/types.h` (195 lines)

EngineConfig:7, BenchRequest:30, SweepStats:32, BlockID:87, __attribute__:105, SubChunkResidency:118, ChunkColumn:125, chunkSubChunkResidency:134, chunkSetSubChunkResidency:139, chunkSubChunkIsResident:147, RayHit:155, PlayerState:162, SavedWorldMeta:178

### `firmware/minespclone/generator.h` (233 lines)

fieldSeed:9, riverDistance:17, coastInfluence:27, desertSuitability:32, climateAt:40, riverAvailability:51, carveRegionalRiver:60, terrainHeight:72, shoreType:121, terrainCave:143, generateTrees:154, generateSubchunk:193, applyWorldPreset:226

### `firmware/minespclone/world.h` (1393 lines)

worldNowMs:27, worldFreeHeap:33, StreamStats:45, PoolRecentEviction:75, worldPoolRecordPhysicsRequest:96, worldPoolSlotRecentlyRequestedByPhysics:104, worldPlayerProtectionBounds:116, worldSubChunkProtectsPlayer:135, worldPoolDiagResetWindow:150, worldPoolDiagReset:154, worldPoolDiagRecordLoad:161, worldPoolDiagRecordEviction:178, worldPoolDiagReport:187, poolTake:199, poolRelease:206, poolResetFree:212, subchunkGetVoxel:232, subchunkRebuildPyramid:238, subchunkSetVoxelRaw:260, getRingColumn:271, chunkFailByte:295, chunkFailSet:303, chunkFailClear:312, chunkFailDropColumn:318, chunkVictimBlock:324, chunkVictimExpire:329, chunkFailResetAll:334, worldLoadProbe:341, worldStreamStatsReport:351, worldPrintChunksStatus:376, worldCommandTokenEq:405, worldPrintCommandHelp:420, worldHandleConsoleCommand:443, rebuildRenderYBounds:522, worldGetVoxel:535, worldSubChunkResidency:556, worldSubChunkIsKnown:563, worldSetVoxel:570, WorldRegionLogEntry:623, worldRegionFileBytes:626, worldLogRegionAccess:631, worldLogSlotEvent:651, releaseWorldMemoryAfterSave:660, subchunkDistSq3D:679, unloadSubChunk:687, LoadResult:707, loadSubChunkResult:720, loadSubChunkResultImpl:730, loadSingleSubChunk:841, worldPreloadSpawnArea:850, evictFarthestSubChunk:960, worldHeapLowWarn:1017, streamRetryOneFailed:1033, update3DChunkStreaming:1066, tryAllocatePoolBuffer:1150, resetPoolAndGrid:1167, initNewWorld:1266, continueSavedWorld:1313, shiftWorldRing:1361

### `firmware/minespclone/region.h` (439 lines)

regionstore:5, parseRegionPath:10, CacheEntry:30, CacheStats:31, resizeCache:43, RegionReadScratch:67, RegionScratchLock:71, CompactWorkspace:82, CompactWorkspaceLease:93, indexDirty:108, dirtyLookup:133, ScanSource:142, ScanStatus:145, ScanInfo:146, scanDetailedImpl:147, scanDetailed:168, snapshotMapStatuses:175, mapFileStatuses:191, mapRecordStatus:204, compact:208, append:210, compactColumnMaskFromTable:238, DirtyCountContext:321, countDirtyVisitor:322, NearestDirtyContext:326, nearestDirtyVisitor:327, nextDirtyNearest:335, DirtyRegionRef:342, regionDistanceSquared:343, dirtyRegionLess:349, dirtyRegionSiftDown:354, sortDirtyRegionRefs:362, DirtyRegionCollectContext:369, collectDirtyRegionVisitor:370, compactOneRegion:376, compactWorld:390

### `firmware/minespclone/storage.h` (547 lines)

getMetaFilePath:17, refreshSavedWorldFlag:21, saveOneDirtySubChunk:32, saveColumnIfDirty:109, serviceDirtySaveQueue:127, SaveDiscoveryContext:151, saveDiscoveryVisitor:156, saveProgressDraw:166, saveProgressPaintChunkColumn:174, SaveMapBuildContext:179, saveMapBuildVisitor:180, saveProgressRefresh:211, saveMapPaintRegionRecords:231, saveCompactionProgress:241, saveShouldStopCompaction:282, writeSavedWorldMetaAtomic:287, saveFullWorldStateToFlash:322, deleteSavedWorldSlot:483, readSavedWorldMetaCandidate:494, readSavedWorldMeta:508, readStoredSubchunk:539

### `firmware/minespclone/renderer.h` (1643 lines)

AtlasByteRow:6, AtlasTable:12, AtlasIndexSequence:18, AtlasMakeIndexSequence:20, atlasGrassGreen:24, atlasDirtBase:27, atlasIntegerSqrt:30, atlasWoodRing:34, atlasWoodTopPixel:38, atlasSidePixel:41, atlasTopPixel:57, rgb565:94, initTexturesAndPalette:109, hddaEmptySize:148, CubeExit:160, cubeCount8:161, cubeExit8:169, cubeAdvance:187, hddaSkipCube:194, blendSkyFog:232, traceRaySpecialized:255, traceCrosshairRay:431, renderStripsSpecialized:459, sweepOccupancy:533, sweepRange:546, reciprocalRefine:575, reciprocalNoDiv:582, sweepDelta:599, sweepShade:618, sweepAdvance:630, sweepChunkY:635, sweepColumn:656, renderVerticalSweep:859, PlaneLaneStorage:898, PlaneLaneView:908, planeLaneView:916, releasePlaneLanesSoA:931, preparePlaneLanesSoA:944, PlaneLane:960, releasePlaneLanesAoS:971, preparePlaneLanesAoS:978, PlaneMask:992, planeSelectAxis:1005, renderPlaneSweepSoA:1020, renderPlaneSweepAoS:1286, engineRenderViewport:1554

### `firmware/minespclone/device_platform.h` (462 lines)

platformHeapTraceP:32, MinespcloneSSD1306Panel:98, LGFX_SSD1306:103, platformOledMenuDrawPixel:144, platformOledMenuClear:153, platformBeginSsd1306Menu:157, platformPresentOledMenu:171, LGFX_ESP8266_ST7735:179, platformSaveUiBegin:227, platformSaveUiProgress:229, platformIoProbe:247, platformOpen:255, platformFileWrite:267, platformFileRead:273, platformFileSize:285, platformFileTruncate:291, platformFileSeek:304, platformFileFlush:310, platformFileClose:315, platformFinishWrite:320, platformExists:325, platformMkdir:331, platformRemoveDirectory:336, platformRemove:368, platformRename:374, platformNextDirty:380, platformVisitRegionFiles:403, platformYield:430, platformSavePollCancel:439

### `firmware/minespclone/device_session.h` (140 lines)

AppState:4, BenchCamera:24, loadConfig:44, saveConfig:85, startWorldFromMenu:98, stopWorldFromMenu:114

### `firmware/minespclone/device_app.h` (447 lines)

appSetup:9, clearCameraInput:85, handleCameraCommand:90, appLoop:142

### `firmware/minespclone/device_ui.h` (2279 lines)

deviceUiDrawText:21, deviceUiDrawTextf:28, saveUiColor:38, saveUiGeometry:45, saveUiDrawTextAndBar:57, platformSaveUiBegin:70, platformSaveUiProgress:82, platformSaveUiClearMap:88, platformSaveUiPaintRect:95, drawSplashScreen:112, DeviceMenuItem:142, menuStatusSync:190, menuContainsIgnoreCase:211, menuLogEnsureDirectory:233, menuLogCloseRecorder:239, menuLogSessionId:247, menuLogStartSession:255, menuLogPersistRecordSetting:295, menuLogLoadRecordSetting:306, menuLogSetRecording:318, menuLogAppend:334, menuLogRefreshFiles:341, menuLogRemoveSessions:394, menuLogReadVisualRow:440, menuLogCountVisualRows:461, menuLogRenderSavedFile:486, platformLogImpl_P:516, platformLogImpl:518, menuSetItem:565, menuTftItemIdForIndex:574, menuAssignTftDescriptions:622, menuSetTftDescription:633, menuItemCountForState:638, menuBuildItems:651, menuDescriptionBasicColor:742, menuDescriptionIndexedColor:753, menuDescriptionApplySgr:765, menuTftDescriptionChar:787, menuTftNextWordWidth:794, menuRenderDescription:818, menuRenderConsole:900, menuLogSelectionHint:944, menuTitleForState:982, menuRenderDiagFinish:993, wifiManagerStartScan:1010, wifiManagerPollScan:1030, wifiManagerBeginPassword:1062, wifiManagerConnectCandidate:1078, wifiManagerKeyboardAction:1108, wifiManagerHandleInput:1193, wifiKeyboardTftText:1252, wifiKeyboardTftTextWidth:1255, renderWifiManagerTft:1264, renderMenuScreenTft:1327, menuPlainDescription:1513, oledMenuAnimationTick:1547, ensureOledMenuCanvas:1570, renderOledMenuScreen:1589, renderMenuScreen:1682, handleMenuAction:1725, updateMenuInput:1993, updatePlayer:2077, renderServerStatsDisplay:2233, renderLcdWorld:2257, renderFrame:2273

### `firmware/minespclone/device_diagnostics.h` (1042 lines)

MinespcloneDiag:18, Stage:34, StorageOperation:144, StorageContext:163, Breadcrumb:184, CrashRecord:191, HeapSnapshot:210, ContStackSnapshot:221, StorageOperationRecord:232, ContStackProbeScope:268, checksumWords:299, stageNameP:308, stageName:420, storageOperationNameP:426, storageOperationName:447, storageContextNameP:453, storageContextName:476, storagePathHash:482, writeStorageOperationRecord:492, beginStorageOperation:501, endStorageOperation:526, readStorageOperationRecord:534, readBreadcrumb:543, readCrashRecord:551, readHeapSnapshotAt:562, readHeapSnapshot:570, readAdminPreHeapSnapshot:574, readAdminPostHeapSnapshot:578, readContStackSnapshot:582, contStackProbeIndex:589, recordContStackProbe:600, recordSplashHeapSnapshot:648, recordAdminHeapSnapshot:682, storeStage:710, stageForAppState:733, trackAppState:751, beginBoot:758, custom_crash_callback:873, setStorageContext:1001, setStage:1005, setStageQuiet:1006

### `firmware/minespclone/device_oled_menu.h` (360 lines)

pixel:41, OledMenuCanvas:42, OledMenuItem:51, oledMenuFontPixel:211, renderOledMenu:219, oledMarqueeOverflowPx:297, oledMarqueeScrollPx:301, OledMarqueeState:306, oledMarqueeReset:312, oledMarqueeTick:316, oledMenuSplitDescription:338

### `firmware/minespclone/menu_console.h` (268 lines)

MenuConsole:10

### `firmware/minespclone/fonts.h` (303 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48, font_resetClip:55, font_load:61, isPointerInFlash:86, __attribute__:93, font_drawfunc:103, font_draw:108, font_text:219, font_drawargs:229, font_string:250, font_motionargs:256, font_string_motion:279, font_width:293

### `firmware/minespclone/device_files.h` (312 lines)

filesPathOk:27, filesParam:42, filesNumParam:47, filesGate:60, filesJsonName:75, filesApiList:89, filesApiStat:146, filesApiRead:161, filesApiDownload:188, join:219, getJSON:221, listDir:223, getBytes:227, getFile:228, walk:229, show:230, hexOpen:244, hexDraw:245, fnv:253, recHash:254, rec:255, inspectR55:259, inspectMeta:266, props:270, crcT:277, zipStore:279, save:286, collect:287, b64:294, fileRoutes:303

### `firmware/minespclone/server.h` (799 lines)

WsControlState:21, sendCmd:150, remoteLog:152, remoteRenderLog:153, remoteConsoleMaxWidth:158, setRemoteConsoleWidth:159, setRemoteConsoleOpen:160, endRemoteConsoleResize:164, sendRemoteKeyMask:175, selBlk:177, connectWS:182, press:279, release:280, addPreset:345, cameraCmd:357, restoreCamera:362, cameraResult:367, benchSelect:375, nextBench:376, runBench:385, stopBench:394, copyBench:395, benchResult:396, applyWifiConfig:402, pollWifiStatusAsync:462, AdminCommand:533, serviceAdmin:539, adminSeed:588, adminRoutes:592, MscRouter:608, onAsyncWsEvent:619, initWifiAndWebSocket:730, broadcastTelemetry:761

### `desktop/native_platform.h` (163 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:72, platformFileRead:75, platformFileSize:78, platformFileSeek:86, platformFileTruncate:91, platformFileClose:100, platformFinishWrite:104, platformMkdir:111, platformRemove:114, platformRename:117, platformRemoveDirectory:122, platformVisitRegionFiles:126, platformYield:143, platformBeginPixels:150, platformEndPixels:151, platformPixels:152, platformSaveUiBegin:157, platformSaveUiProgress:158, platformSaveUiClearMap:159, platformSaveUiPaintRect:160, platformSaveUiReset:161, saveConfig:162

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (621 lines)

std:36, PlatformFile:41, platformMkdir:51, platformVisitRegionFiles:58, platformSaveUiBegin:61, platformSaveUiProgress:62, platformSaveUiClearMap:63, platformSaveUiPaintRect:64, platformSaveUiReset:65, platformYield:68, BrowserSerialShim:74, sscanf:77, platformLog:99, platformBeginPixels:113, LabRayEvent:115, NativeRay:128, SweepTraceEvent:148, sweepTraceBegin:156, sweepTraceEvent:161, sweepTraceEnd:166, planeTraceRow:181, planeTraceEvent:186, saveConfig:196, labChunk:230, labStoredChunk:242, labAnalyzeRaw:248, labStorageTest:257, labTraceRay:274, labStepAnalog:294, labCommandRun:319, labLimits:328, labSweepTraceSlice:347, labPlaneTraceSlice:358, fog888:391, metricFor:401, heatColor:407, diagnosticShade:410, DiagnosticCube:416, representative:418, entryAxis:425, occupancyColor:432, hierarchyRGB:439, renderVisitRGB:446, wirePlane:459, wireColor:465, renderWireframe:475, faceWireEdge:489, normalMapColor:495, renderNormalMap:504, localNormalMapColor:513, renderLocalNormalMap:538, renderFaceWireframe:545, distanceSample:553, finishDistance:558, labDiagnostic:567, labNativeDiagnostic:605

### `web/doc.html` (207 lines)

normalizeDocPath:93, resolveRel:101, slugify:112, esc:117, inlineMd:118, fallbackRender:122, flushP:124, closeL:125, postProcess:146, load:169, start:196

### `tests/ui/ui_harness.cpp` (200 lines)

esc:28, StateInfo:33, resetWorld:43, dumpCfg:48, snapshotItems:55, oledSection:71, main:107

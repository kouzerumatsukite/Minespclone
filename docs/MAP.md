# Code map

Generated 2026-12-08 02:25:01 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `4691ee43a86a` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/world.h` | 65062 | 1391 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 24895 | 438 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 26472 | 546 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 5916 | 138 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 78284 | 1643 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 17904 | 450 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 6579 | 139 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 20181 | 446 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 98307 | 2271 | TFT/OLED menu rendering, menu log recorder, Wi-Fi manager UI, splash and save-progress drawing. |
| `firmware/minespclone/device_diagnostics.h` | 45487 | 1022 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/device_oled_menu.h` | 10329 | 282 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/device_ui_keyboard_renderer.h` | 4362 | 101 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/menu_console.h` | 10366 | 278 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/menu_database.h` | 4001 | 149 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 8832 | 89 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10113 | 303 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 20560 | 296 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 51129 | 783 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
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
| `web/index.html` | 365 | 12 | Web entry page. |
| `tests/cpp/streaming_failure_test.cpp` | 30234 | 551 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 4123 | 38 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/files/page_test.js` | 6281 | 50 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 25730 | 355 | Main native engine regression suite. |
| `build-wasm.sh` | 2277 | 78 | Build the WASM simulator. |
| `run-webserver.bat` | 103 | 4 | Serve the web/ folder locally. |

Other files present (not described above): `desktop/README.md`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/engine.wasm`, `web/volume_gl.js`, `tests/cpp/codec_test.cpp`, `tests/cpp/font_adapter_test.cpp`, `tests/cpp/heap_probe_test.cpp`, `tests/cpp/menu_console_test.cpp`, `tests/cpp/menu_database_test.cpp`, `tests/cpp/menu_tft_descriptors_test.cpp`, `tests/cpp/noise_test.cpp`, `tests/cpp/oled_marquee_test.cpp`, `tests/cpp/oled_menu_test.cpp`, `tests/cpp/oled_transport_test.cpp`, `tests/cpp/save_map_test.cpp`, `tests/files/mock.h`, `tests/javascript/console_command_test.js`, `tests/javascript/cross_version_test.js`, `tests/javascript/diagnostic_rgb888_test.js`, `tests/javascript/distance_test.js`, `tests/javascript/dual_test.js`, `tests/javascript/dual_ui_test.js`, `tests/javascript/face_wireframe_test.js`, `tests/javascript/freefly_ceiling_test.js`, `tests/javascript/freefly_controls_test.js`, `tests/javascript/generation_test.js`, `tests/javascript/geography_test.js`, `tests/javascript/hierarchy_rgb_test.js`, `tests/javascript/limits_test.js`, `tests/javascript/map_stats_test.js`, `tests/javascript/map_test.js`, `tests/javascript/map_ui_test.js`, `tests/javascript/mixed_fast_test.js`, `tests/javascript/native_diagnostic_test.js`, `tests/javascript/native_plane_trace_test.js`, `tests/javascript/native_plane_ui_test.js`, `tests/javascript/native_sweep_trace_test.js`, `tests/javascript/native_sweep_ui_test.js`, `tests/javascript/normal_map_test.js`, `tests/javascript/playground_test.js`, `tests/javascript/ray_test.js`, `tests/javascript/ray_ui_test.js`, `tests/javascript/refinement_test.js`, `tests/javascript/rgb_controls_ui_test.js`, `tests/javascript/river_test.js`, `tests/javascript/scene_test.js`, `tests/javascript/terrain_test.js`, `tests/javascript/test.js`, `tests/javascript/test_adaptive_fog.js`, `tests/javascript/test_crosshair.js`, `tests/javascript/test_diagnostics.js`, `tests/javascript/test_fog.js`, `tests/javascript/test_hierarchy.js`, `tests/javascript/v60d_parity_test.js`, `tests/javascript/v60e_parity_test.js` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces.

### `firmware/minespclone/types.h` (195 lines)

EngineConfig:7, BenchRequest:30, SweepStats:32, BlockID:87, __attribute__:105, SubChunkResidency:118, ChunkColumn:125, chunkSubChunkResidency:134, chunkSetSubChunkResidency:139, chunkSubChunkIsResident:147, RayHit:155, PlayerState:162, SavedWorldMeta:178

### `firmware/minespclone/generator.h` (233 lines)

fieldSeed:9, riverDistance:17, coastInfluence:27, desertSuitability:32, climateAt:40, riverAvailability:51, carveRegionalRiver:60, terrainHeight:72, shoreType:121, terrainCave:143, generateTrees:154, generateSubchunk:193, applyWorldPreset:226

### `firmware/minespclone/world.h` (1391 lines)

worldNowMs:25, worldFreeHeap:31, StreamStats:43, PoolRecentEviction:73, worldPoolRecordPhysicsRequest:94, worldPoolSlotRecentlyRequestedByPhysics:102, worldPlayerProtectionBounds:114, worldSubChunkProtectsPlayer:133, worldPoolDiagResetWindow:148, worldPoolDiagReset:152, worldPoolDiagRecordLoad:159, worldPoolDiagRecordEviction:176, worldPoolDiagReport:185, poolTake:197, poolRelease:204, poolResetFree:210, subchunkGetVoxel:230, subchunkRebuildPyramid:236, subchunkSetVoxelRaw:258, getRingColumn:269, chunkFailByte:293, chunkFailSet:301, chunkFailClear:310, chunkFailDropColumn:316, chunkVictimBlock:322, chunkVictimExpire:327, chunkFailResetAll:332, worldLoadProbe:339, worldStreamStatsReport:349, worldPrintChunksStatus:374, worldCommandTokenEq:403, worldPrintCommandHelp:418, worldHandleConsoleCommand:441, rebuildRenderYBounds:520, worldGetVoxel:533, worldSubChunkResidency:554, worldSubChunkIsKnown:561, worldSetVoxel:568, WorldRegionLogEntry:621, worldRegionFileBytes:624, worldLogRegionAccess:629, worldLogSlotEvent:649, releaseWorldMemoryAfterSave:658, subchunkDistSq3D:677, unloadSubChunk:685, LoadResult:705, loadSubChunkResult:718, loadSubChunkResultImpl:728, loadSingleSubChunk:839, worldPreloadSpawnArea:848, evictFarthestSubChunk:958, worldHeapLowWarn:1015, streamRetryOneFailed:1031, update3DChunkStreaming:1064, tryAllocatePoolBuffer:1148, resetPoolAndGrid:1165, initNewWorld:1264, continueSavedWorld:1311, shiftWorldRing:1359

### `firmware/minespclone/region.h` (438 lines)

regionstore:4, parseRegionPath:9, CacheEntry:29, CacheStats:30, resizeCache:42, RegionReadScratch:66, RegionScratchLock:70, CompactWorkspace:81, CompactWorkspaceLease:92, indexDirty:107, dirtyLookup:132, ScanSource:141, ScanStatus:144, ScanInfo:145, scanDetailedImpl:146, scanDetailed:167, snapshotMapStatuses:174, mapFileStatuses:190, mapRecordStatus:203, compact:207, append:209, compactColumnMaskFromTable:237, DirtyCountContext:320, countDirtyVisitor:321, NearestDirtyContext:325, nearestDirtyVisitor:326, nextDirtyNearest:334, DirtyRegionRef:341, regionDistanceSquared:342, dirtyRegionLess:348, dirtyRegionSiftDown:353, sortDirtyRegionRefs:361, DirtyRegionCollectContext:368, collectDirtyRegionVisitor:369, compactOneRegion:375, compactWorld:389

### `firmware/minespclone/storage.h` (546 lines)

getMetaFilePath:16, refreshSavedWorldFlag:20, saveOneDirtySubChunk:31, saveColumnIfDirty:108, serviceDirtySaveQueue:126, SaveDiscoveryContext:150, saveDiscoveryVisitor:155, saveProgressDraw:165, saveProgressPaintChunkColumn:173, SaveMapBuildContext:178, saveMapBuildVisitor:179, saveProgressRefresh:210, saveMapPaintRegionRecords:230, saveCompactionProgress:240, saveShouldStopCompaction:281, writeSavedWorldMetaAtomic:286, saveFullWorldStateToFlash:321, deleteSavedWorldSlot:482, readSavedWorldMetaCandidate:493, readSavedWorldMeta:507, readStoredSubchunk:538

### `firmware/minespclone/renderer.h` (1643 lines)

AtlasByteRow:6, AtlasTable:12, AtlasIndexSequence:18, AtlasMakeIndexSequence:20, atlasGrassGreen:24, atlasDirtBase:27, atlasIntegerSqrt:30, atlasWoodRing:34, atlasWoodTopPixel:38, atlasSidePixel:41, atlasTopPixel:57, rgb565:94, initTexturesAndPalette:109, hddaEmptySize:148, CubeExit:160, cubeCount8:161, cubeExit8:169, cubeAdvance:187, hddaSkipCube:194, blendSkyFog:232, traceRaySpecialized:255, traceCrosshairRay:431, renderStripsSpecialized:459, sweepOccupancy:533, sweepRange:546, reciprocalRefine:575, reciprocalNoDiv:582, sweepDelta:599, sweepShade:618, sweepAdvance:630, sweepChunkY:635, sweepColumn:656, renderVerticalSweep:859, PlaneLaneStorage:898, PlaneLaneView:908, planeLaneView:916, releasePlaneLanesSoA:931, preparePlaneLanesSoA:944, PlaneLane:960, releasePlaneLanesAoS:971, preparePlaneLanesAoS:978, PlaneMask:992, planeSelectAxis:1005, renderPlaneSweepSoA:1020, renderPlaneSweepAoS:1286, engineRenderViewport:1554

### `firmware/minespclone/device_platform.h` (450 lines)

platformHeapTrace:31, MinespcloneSSD1306Panel:94, LGFX_SSD1306:99, platformOledMenuDrawPixel:140, platformOledMenuClear:149, platformBeginSsd1306Menu:153, platformPresentOledMenu:167, LGFX_ESP8266_ST7735:175, platformSaveUiBegin:223, platformSaveUiProgress:225, platformIoProbe:243, platformOpen:251, platformFileWrite:263, platformFileRead:269, platformFileSize:281, platformFileTruncate:287, platformFileSeek:300, platformFileFlush:306, platformFileClose:311, platformFinishWrite:316, platformExists:321, platformMkdir:327, platformRemoveDirectory:332, platformRemove:364, platformRename:370, platformNextDirty:376, platformVisitRegionFiles:399, platformYield:426, platformSavePollCancel:435

### `firmware/minespclone/device_session.h` (139 lines)

AppState:3, BenchCamera:23, loadConfig:43, saveConfig:84, startWorldFromMenu:97, stopWorldFromMenu:113

### `firmware/minespclone/device_app.h` (446 lines)

appSetup:8, clearCameraInput:84, handleCameraCommand:89, appLoop:141

### `firmware/minespclone/device_ui.h` (2271 lines)

deviceUiDrawText:20, deviceUiDrawTextf:27, saveUiColor:37, saveUiGeometry:44, saveUiDrawTextAndBar:56, platformSaveUiBegin:69, platformSaveUiProgress:81, platformSaveUiClearMap:87, platformSaveUiPaintRect:94, drawSplashScreen:111, DeviceMenuItem:141, menuStatusSync:190, menuContainsIgnoreCase:211, menuLogEnsureDirectory:233, menuLogCloseRecorder:239, menuLogSessionId:247, menuLogStartSession:255, menuLogPersistRecordSetting:295, menuLogLoadRecordSetting:306, menuLogSetRecording:318, menuLogAppend:334, menuLogRefreshFiles:341, menuLogRemoveSessions:394, menuLogReadVisualRow:440, menuLogCountVisualRows:461, menuLogRenderSavedFile:486, platformLogImpl:515, menuSetItem:555, menuTftItemIdForIndex:568, menuAssignTftDescriptions:616, menuSetTftDescription:627, menuItemCountForState:632, menuBuildItems:645, menuDescriptionBasicColor:736, menuDescriptionIndexedColor:747, menuDescriptionApplySgr:759, menuTftDescriptionChar:781, menuTftNextWordWidth:788, menuRenderDescription:812, menuRenderConsole:894, menuLogSelectionHint:938, menuTitleForState:976, menuRenderDiagFinish:987, wifiManagerStartScan:1004, wifiManagerPollScan:1024, wifiManagerBeginPassword:1056, wifiManagerConnectCandidate:1072, wifiManagerKeyboardAction:1102, wifiManagerHandleInput:1187, wifiKeyboardTftText:1246, wifiKeyboardTftTextWidth:1249, renderWifiManagerTft:1258, renderMenuScreenTft:1321, oledMenuAnimationTick:1515, ensureOledMenuCanvas:1559, renderOledMenuScreen:1578, renderMenuScreen:1674, handleMenuAction:1717, updateMenuInput:1985, updatePlayer:2069, renderServerStatsDisplay:2225, renderLcdWorld:2249, renderFrame:2265

### `firmware/minespclone/device_diagnostics.h` (1022 lines)

MinespcloneDiag:16, Stage:32, StorageOperation:142, StorageContext:161, Breadcrumb:182, CrashRecord:189, HeapSnapshot:208, ContStackSnapshot:219, StorageOperationRecord:230, ContStackProbeScope:266, checksumWords:297, stageName:306, storageOperationName:418, storageContextName:439, storagePathHash:462, writeStorageOperationRecord:472, beginStorageOperation:481, endStorageOperation:506, readStorageOperationRecord:514, readBreadcrumb:523, readCrashRecord:531, readHeapSnapshotAt:542, readHeapSnapshot:550, readAdminPreHeapSnapshot:554, readAdminPostHeapSnapshot:558, readContStackSnapshot:562, contStackProbeIndex:569, recordContStackProbe:580, recordSplashHeapSnapshot:628, recordAdminHeapSnapshot:662, storeStage:690, stageForAppState:713, trackAppState:731, beginBoot:738, custom_crash_callback:853, setStorageContext:981, setStage:985, setStageQuiet:986

### `firmware/minespclone/device_oled_menu.h` (282 lines)

pixel:41, OledMenuCanvas:42, OledMenuItem:51, oledMenuFontPixel:211, renderOledMenu:219

### `firmware/minespclone/menu_console.h` (278 lines)

MenuConsole:8

### `firmware/minespclone/fonts.h` (303 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48, font_resetClip:55, font_load:61, isPointerInFlash:86, __attribute__:93, font_drawfunc:103, font_draw:108, font_text:219, font_drawargs:229, font_string:250, font_motionargs:256, font_string_motion:279, font_width:293

### `firmware/minespclone/device_files.h` (296 lines)

filesPathOk:19, filesParam:34, filesNumParam:39, filesGate:52, filesJsonName:61, filesApiList:75, filesApiStat:132, filesApiRead:147, filesApiDownload:174, join:205, getJSON:207, listDir:209, getBytes:213, getFile:214, walk:215, show:216, hexOpen:230, hexDraw:231, fnv:239, recHash:240, rec:241, inspectR55:245, inspectMeta:252, props:256, crcT:263, zipStore:265, save:272, collect:273, b64:280, fileRoutes:289

### `firmware/minespclone/server.h` (783 lines)

WsControlState:19, sendCmd:148, remoteLog:150, remoteRenderLog:151, remoteConsoleMaxWidth:156, setRemoteConsoleWidth:157, setRemoteConsoleOpen:158, endRemoteConsoleResize:162, sendRemoteKeyMask:173, selBlk:175, connectWS:180, press:277, release:278, addPreset:343, cameraCmd:355, restoreCamera:360, cameraResult:365, benchSelect:373, nextBench:374, runBench:383, stopBench:392, copyBench:393, benchResult:394, applyWifiConfig:400, pollWifiStatusAsync:460, AdminCommand:531, serviceAdmin:537, adminSeed:586, adminRoutes:590, onAsyncWsEvent:604, initWifiAndWebSocket:715, broadcastTelemetry:745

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

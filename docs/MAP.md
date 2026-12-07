# Code map

Generated 2026-12-08 03:31:46 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `e89e4f42ea36` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| menu behaviour (pages, items, Select/adjust) | device_ui.h: menuBuildItems, menuTftItemIdForIndex, handleMenuAction; pinned by tests/ui/golden/menu_snapshot.txt |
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
| `firmware/minespclone/world.h` | 65307 | 1396 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 24895 | 438 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 26472 | 546 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 5916 | 138 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 78284 | 1643 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 18373 | 458 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 6579 | 139 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 20188 | 446 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 99371 | 2293 | TFT/OLED menu rendering, menu log recorder, Wi-Fi manager UI, splash and save-progress drawing. |
| `firmware/minespclone/device_diagnostics.h` | 46032 | 1032 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/device_oled_menu.h` | 10329 | 282 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/device_ui_keyboard_renderer.h` | 4362 | 101 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/menu_console.h` | 10366 | 278 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/menu_database.h` | 4001 | 149 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 8832 | 89 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10113 | 303 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 21203 | 310 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 51227 | 784 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `desktop/native_platform.h` | 6451 | 163 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6483 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 2144 | 62 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 50492 | 621 | WASM adapter and lab/diagnostic exports used by the browser. |
| `web/status.html` | 590 | 15 | Opens the status board: redirects to doc.html?f=docs/DEVELOPMENT.md with a 60 s reload. |
| `web/doc.html` | 13513 | 207 | GitHub-style Markdown viewer for Pages (marked + GitHub CSS from CDN, built-in fallback renderer); ?f=path.md, ?refresh=seconds. |
| `tests/cpp/streaming_failure_test.cpp` | 30234 | 551 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 4166 | 38 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 9547 | 154 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
| `tests/ui/run.sh` | 637 | 11 | Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it). |
| `tests/ui/golden/menu_snapshot.txt` | 34641 | 338 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 6866 | 137 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 4368 | 80 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2254 | 44 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 3810 | 63 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 2684 | 49 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 6281 | 50 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 25730 | 355 | Main native engine regression suite. |

Other files present (not described above): `desktop/build-sdl.sh`, `desktop/build.sh`, `tests/cpp/codec_test.cpp`, `tests/cpp/font_adapter_test.cpp`, `tests/cpp/heap_probe_test.cpp`, `tests/cpp/menu_console_test.cpp`, `tests/cpp/menu_database_test.cpp`, `tests/cpp/menu_tft_descriptors_test.cpp`, `tests/cpp/noise_test.cpp`, `tests/cpp/oled_marquee_test.cpp`, `tests/cpp/oled_menu_test.cpp`, `tests/cpp/oled_transport_test.cpp`, `tests/cpp/save_map_test.cpp`, `tests/files/mock.h`, `tests/ui/mock/EEPROM.h`, `tests/ui/mock/ESPAsyncTCP.h`, `tests/ui/mock/LittleFS.h`, `tests/ui/mock/Schedule.h`, `tests/ui/mock/coredecls.h`, `tests/ui/mock/pgmspace.h`, `tests/ui/mock/user_interface.h`, `tools/gen_code_map.py`, `tools/ppm2png.py`, `tools/ui_capture.cpp`, `tools/ui_capture.sh`, `docs/CHANGELOG.md`, `docs/DEVELOPMENT.md`, `docs/MAP.md`, `docs/ROADMAP.md`.

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces.

### `firmware/minespclone/types.h` (195 lines)

EngineConfig:7, BenchRequest:30, SweepStats:32, BlockID:87, __attribute__:105, SubChunkResidency:118, ChunkColumn:125, chunkSubChunkResidency:134, chunkSetSubChunkResidency:139, chunkSubChunkIsResident:147, RayHit:155, PlayerState:162, SavedWorldMeta:178

### `firmware/minespclone/generator.h` (233 lines)

fieldSeed:9, riverDistance:17, coastInfluence:27, desertSuitability:32, climateAt:40, riverAvailability:51, carveRegionalRiver:60, terrainHeight:72, shoreType:121, terrainCave:143, generateTrees:154, generateSubchunk:193, applyWorldPreset:226

### `firmware/minespclone/world.h` (1396 lines)

worldNowMs:30, worldFreeHeap:36, StreamStats:48, PoolRecentEviction:78, worldPoolRecordPhysicsRequest:99, worldPoolSlotRecentlyRequestedByPhysics:107, worldPlayerProtectionBounds:119, worldSubChunkProtectsPlayer:138, worldPoolDiagResetWindow:153, worldPoolDiagReset:157, worldPoolDiagRecordLoad:164, worldPoolDiagRecordEviction:181, worldPoolDiagReport:190, poolTake:202, poolRelease:209, poolResetFree:215, subchunkGetVoxel:235, subchunkRebuildPyramid:241, subchunkSetVoxelRaw:263, getRingColumn:274, chunkFailByte:298, chunkFailSet:306, chunkFailClear:315, chunkFailDropColumn:321, chunkVictimBlock:327, chunkVictimExpire:332, chunkFailResetAll:337, worldLoadProbe:344, worldStreamStatsReport:354, worldPrintChunksStatus:379, worldCommandTokenEq:408, worldPrintCommandHelp:423, worldHandleConsoleCommand:446, rebuildRenderYBounds:525, worldGetVoxel:538, worldSubChunkResidency:559, worldSubChunkIsKnown:566, worldSetVoxel:573, WorldRegionLogEntry:626, worldRegionFileBytes:629, worldLogRegionAccess:634, worldLogSlotEvent:654, releaseWorldMemoryAfterSave:663, subchunkDistSq3D:682, unloadSubChunk:690, LoadResult:710, loadSubChunkResult:723, loadSubChunkResultImpl:733, loadSingleSubChunk:844, worldPreloadSpawnArea:853, evictFarthestSubChunk:963, worldHeapLowWarn:1020, streamRetryOneFailed:1036, update3DChunkStreaming:1069, tryAllocatePoolBuffer:1153, resetPoolAndGrid:1170, initNewWorld:1269, continueSavedWorld:1316, shiftWorldRing:1364

### `firmware/minespclone/region.h` (438 lines)

regionstore:4, parseRegionPath:9, CacheEntry:29, CacheStats:30, resizeCache:42, RegionReadScratch:66, RegionScratchLock:70, CompactWorkspace:81, CompactWorkspaceLease:92, indexDirty:107, dirtyLookup:132, ScanSource:141, ScanStatus:144, ScanInfo:145, scanDetailedImpl:146, scanDetailed:167, snapshotMapStatuses:174, mapFileStatuses:190, mapRecordStatus:203, compact:207, append:209, compactColumnMaskFromTable:237, DirtyCountContext:320, countDirtyVisitor:321, NearestDirtyContext:325, nearestDirtyVisitor:326, nextDirtyNearest:334, DirtyRegionRef:341, regionDistanceSquared:342, dirtyRegionLess:348, dirtyRegionSiftDown:353, sortDirtyRegionRefs:361, DirtyRegionCollectContext:368, collectDirtyRegionVisitor:369, compactOneRegion:375, compactWorld:389

### `firmware/minespclone/storage.h` (546 lines)

getMetaFilePath:16, refreshSavedWorldFlag:20, saveOneDirtySubChunk:31, saveColumnIfDirty:108, serviceDirtySaveQueue:126, SaveDiscoveryContext:150, saveDiscoveryVisitor:155, saveProgressDraw:165, saveProgressPaintChunkColumn:173, SaveMapBuildContext:178, saveMapBuildVisitor:179, saveProgressRefresh:210, saveMapPaintRegionRecords:230, saveCompactionProgress:240, saveShouldStopCompaction:281, writeSavedWorldMetaAtomic:286, saveFullWorldStateToFlash:321, deleteSavedWorldSlot:482, readSavedWorldMetaCandidate:493, readSavedWorldMeta:507, readStoredSubchunk:538

### `firmware/minespclone/renderer.h` (1643 lines)

AtlasByteRow:6, AtlasTable:12, AtlasIndexSequence:18, AtlasMakeIndexSequence:20, atlasGrassGreen:24, atlasDirtBase:27, atlasIntegerSqrt:30, atlasWoodRing:34, atlasWoodTopPixel:38, atlasSidePixel:41, atlasTopPixel:57, rgb565:94, initTexturesAndPalette:109, hddaEmptySize:148, CubeExit:160, cubeCount8:161, cubeExit8:169, cubeAdvance:187, hddaSkipCube:194, blendSkyFog:232, traceRaySpecialized:255, traceCrosshairRay:431, renderStripsSpecialized:459, sweepOccupancy:533, sweepRange:546, reciprocalRefine:575, reciprocalNoDiv:582, sweepDelta:599, sweepShade:618, sweepAdvance:630, sweepChunkY:635, sweepColumn:656, renderVerticalSweep:859, PlaneLaneStorage:898, PlaneLaneView:908, planeLaneView:916, releasePlaneLanesSoA:931, preparePlaneLanesSoA:944, PlaneLane:960, releasePlaneLanesAoS:971, preparePlaneLanesAoS:978, PlaneMask:992, planeSelectAxis:1005, renderPlaneSweepSoA:1020, renderPlaneSweepAoS:1286, engineRenderViewport:1554

### `firmware/minespclone/device_platform.h` (458 lines)

platformHeapTrace:31, MinespcloneSSD1306Panel:94, LGFX_SSD1306:99, platformOledMenuDrawPixel:140, platformOledMenuClear:149, platformBeginSsd1306Menu:153, platformPresentOledMenu:167, LGFX_ESP8266_ST7735:175, platformSaveUiBegin:223, platformSaveUiProgress:225, platformIoProbe:243, platformOpen:251, platformFileWrite:263, platformFileRead:269, platformFileSize:281, platformFileTruncate:287, platformFileSeek:300, platformFileFlush:306, platformFileClose:311, platformFinishWrite:316, platformExists:321, platformMkdir:327, platformRemoveDirectory:332, platformRemove:364, platformRename:370, platformNextDirty:376, platformVisitRegionFiles:399, platformYield:426, platformSavePollCancel:435

### `firmware/minespclone/device_session.h` (139 lines)

AppState:3, BenchCamera:23, loadConfig:43, saveConfig:84, startWorldFromMenu:97, stopWorldFromMenu:113

### `firmware/minespclone/device_app.h` (446 lines)

appSetup:8, clearCameraInput:84, handleCameraCommand:89, appLoop:141

### `firmware/minespclone/device_ui.h` (2293 lines)

deviceUiDrawText:20, deviceUiDrawTextf:27, saveUiColor:37, saveUiGeometry:44, saveUiDrawTextAndBar:56, platformSaveUiBegin:69, platformSaveUiProgress:81, platformSaveUiClearMap:87, platformSaveUiPaintRect:94, drawSplashScreen:111, DeviceMenuItem:141, menuStatusSync:190, menuContainsIgnoreCase:211, menuLogEnsureDirectory:233, menuLogCloseRecorder:239, menuLogSessionId:247, menuLogStartSession:255, menuLogPersistRecordSetting:295, menuLogLoadRecordSetting:306, menuLogSetRecording:318, menuLogAppend:334, menuLogRefreshFiles:341, menuLogRemoveSessions:394, menuLogReadVisualRow:440, menuLogCountVisualRows:461, menuLogRenderSavedFile:486, platformLogImpl_P:516, platformLogImpl:518, menuSetItem:564, menuSetItemTft:577, menuTftItemIdForIndex:590, menuAssignTftDescriptions:638, menuSetTftDescription:649, menuItemCountForState:654, menuBuildItems:667, menuDescriptionBasicColor:758, menuDescriptionIndexedColor:769, menuDescriptionApplySgr:781, menuTftDescriptionChar:803, menuTftNextWordWidth:810, menuRenderDescription:834, menuRenderConsole:916, menuLogSelectionHint:960, menuTitleForState:998, menuRenderDiagFinish:1009, wifiManagerStartScan:1026, wifiManagerPollScan:1046, wifiManagerBeginPassword:1078, wifiManagerConnectCandidate:1094, wifiManagerKeyboardAction:1124, wifiManagerHandleInput:1209, wifiKeyboardTftText:1268, wifiKeyboardTftTextWidth:1271, renderWifiManagerTft:1280, renderMenuScreenTft:1343, oledMenuAnimationTick:1537, ensureOledMenuCanvas:1581, renderOledMenuScreen:1600, renderMenuScreen:1696, handleMenuAction:1739, updateMenuInput:2007, updatePlayer:2091, renderServerStatsDisplay:2247, renderLcdWorld:2271, renderFrame:2287

### `firmware/minespclone/device_diagnostics.h` (1032 lines)

MinespcloneDiag:26, Stage:42, StorageOperation:152, StorageContext:171, Breadcrumb:192, CrashRecord:199, HeapSnapshot:218, ContStackSnapshot:229, StorageOperationRecord:240, ContStackProbeScope:276, checksumWords:307, stageName:316, storageOperationName:428, storageContextName:449, storagePathHash:472, writeStorageOperationRecord:482, beginStorageOperation:491, endStorageOperation:516, readStorageOperationRecord:524, readBreadcrumb:533, readCrashRecord:541, readHeapSnapshotAt:552, readHeapSnapshot:560, readAdminPreHeapSnapshot:564, readAdminPostHeapSnapshot:568, readContStackSnapshot:572, contStackProbeIndex:579, recordContStackProbe:590, recordSplashHeapSnapshot:638, recordAdminHeapSnapshot:672, storeStage:700, stageForAppState:723, trackAppState:741, beginBoot:748, custom_crash_callback:863, setStorageContext:991, setStage:995, setStageQuiet:996

### `firmware/minespclone/device_oled_menu.h` (282 lines)

pixel:41, OledMenuCanvas:42, OledMenuItem:51, oledMenuFontPixel:211, renderOledMenu:219

### `firmware/minespclone/menu_console.h` (278 lines)

MenuConsole:8

### `firmware/minespclone/fonts.h` (303 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48, font_resetClip:55, font_load:61, isPointerInFlash:86, __attribute__:93, font_drawfunc:103, font_draw:108, font_text:219, font_drawargs:229, font_string:250, font_motionargs:256, font_string_motion:279, font_width:293

### `firmware/minespclone/device_files.h` (310 lines)

filesPathOk:25, filesParam:40, filesNumParam:45, filesGate:58, filesJsonName:73, filesApiList:87, filesApiStat:144, filesApiRead:159, filesApiDownload:186, join:217, getJSON:219, listDir:221, getBytes:225, getFile:226, walk:227, show:228, hexOpen:242, hexDraw:243, fnv:251, recHash:252, rec:253, inspectR55:257, inspectMeta:264, props:268, crcT:275, zipStore:277, save:284, collect:285, b64:292, fileRoutes:301

### `firmware/minespclone/server.h` (784 lines)

WsControlState:19, sendCmd:148, remoteLog:150, remoteRenderLog:151, remoteConsoleMaxWidth:156, setRemoteConsoleWidth:157, setRemoteConsoleOpen:158, endRemoteConsoleResize:162, sendRemoteKeyMask:173, selBlk:175, connectWS:180, press:277, release:278, addPreset:343, cameraCmd:355, restoreCamera:360, cameraResult:365, benchSelect:373, nextBench:374, runBench:383, stopBench:392, copyBench:393, benchResult:394, applyWifiConfig:400, pollWifiStatusAsync:460, AdminCommand:531, serviceAdmin:537, adminSeed:586, adminRoutes:590, onAsyncWsEvent:605, initWifiAndWebSocket:716, broadcastTelemetry:746

### `desktop/native_platform.h` (163 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:72, platformFileRead:75, platformFileSize:78, platformFileSeek:86, platformFileTruncate:91, platformFileClose:100, platformFinishWrite:104, platformMkdir:111, platformRemove:114, platformRename:117, platformRemoveDirectory:122, platformVisitRegionFiles:126, platformYield:143, platformBeginPixels:150, platformEndPixels:151, platformPixels:152, platformSaveUiBegin:157, platformSaveUiProgress:158, platformSaveUiClearMap:159, platformSaveUiPaintRect:160, platformSaveUiReset:161, saveConfig:162

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (621 lines)

std:36, PlatformFile:41, platformMkdir:51, platformVisitRegionFiles:58, platformSaveUiBegin:61, platformSaveUiProgress:62, platformSaveUiClearMap:63, platformSaveUiPaintRect:64, platformSaveUiReset:65, platformYield:68, BrowserSerialShim:74, sscanf:77, platformLog:99, platformBeginPixels:113, LabRayEvent:115, NativeRay:128, SweepTraceEvent:148, sweepTraceBegin:156, sweepTraceEvent:161, sweepTraceEnd:166, planeTraceRow:181, planeTraceEvent:186, saveConfig:196, labChunk:230, labStoredChunk:242, labAnalyzeRaw:248, labStorageTest:257, labTraceRay:274, labStepAnalog:294, labCommandRun:319, labLimits:328, labSweepTraceSlice:347, labPlaneTraceSlice:358, fog888:391, metricFor:401, heatColor:407, diagnosticShade:410, DiagnosticCube:416, representative:418, entryAxis:425, occupancyColor:432, hierarchyRGB:439, renderVisitRGB:446, wirePlane:459, wireColor:465, renderWireframe:475, faceWireEdge:489, normalMapColor:495, renderNormalMap:504, localNormalMapColor:513, renderLocalNormalMap:538, renderFaceWireframe:545, distanceSample:553, finishDistance:558, labDiagnostic:567, labNativeDiagnostic:605

### `web/doc.html` (207 lines)

normalizeDocPath:93, resolveRel:101, slugify:112, esc:117, inlineMd:118, fallbackRender:122, flushP:124, closeL:125, postProcess:146, load:169, start:196

### `tests/ui/ui_harness.cpp` (154 lines)

esc:28, StateInfo:33, resetWorld:43, dumpCfg:48, snapshotItems:55, main:68

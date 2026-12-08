# Code map

Generated 2026-12-08 16:23:38 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `eec5707c8c5d` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/types.h` | 7295 | 204 | Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta. |
| `firmware/minespclone/noise.h` | 1606 | 33 | Deterministic hashing and 2D/3D noise. |
| `firmware/minespclone/codec.h` | 4401 | 53 | R55 record framing and FNV-style checksum. |
| `firmware/minespclone/engine_state.h` | 3428 | 101 | Global engine state (world ring, pool, player, config instance). |
| `firmware/minespclone/engine_config.h` | 1442 | 47 | Compile-time limits and defaults. |
| `firmware/minespclone/engine.h` | 465 | 23 | Single-translation-unit include order for the engine core. |
| `firmware/minespclone/generator.h` | 12065 | 233 | Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset. |
| `firmware/minespclone/world.h` | 68326 | 1441 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
| `firmware/minespclone/region.h` | 24939 | 439 | R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses. |
| `firmware/minespclone/storage.h` | 30199 | 605 | Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks. |
| `firmware/minespclone/save_map.h` | 5632 | 125 | LCD save-progress map layout and diff helpers. |
| `firmware/minespclone/physics.h` | 5936 | 138 | Player physics step (movement, collision, jump, free-fly). |
| `firmware/minespclone/renderer.h` | 79173 | 1663 | Rendering: texture atlas, HDDA tracer, vertical sweep, plane sweep (SoA/AoS), engineRenderViewport. |
| `firmware/minespclone/device_platform.h` | 19091 | 470 | ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield. |
| `firmware/minespclone/device_session.h` | 8107 | 163 | App states, config load/save, start/stop world from menu. |
| `firmware/minespclone/device_app.h` | 20400 | 447 | appSetup / appLoop and camera command handling. |
| `firmware/minespclone/device_ui.h` | 107678 | 2532 | TFT/OLED menu rendering, menu log recorder, Wi-Fi manager UI, splash and save-progress drawing. |
| `firmware/minespclone/device_diagnostics.h` | 48633 | 1042 | RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing. |
| `firmware/minespclone/device_scheduler_diagnostics.h` | 1254 | 30 | Scheduler diagnostics hooks. |
| `firmware/minespclone/device_font.h` | 3199 | 78 | Device font adapter. |
| `firmware/minespclone/device_oled_menu.h` | 14242 | 357 | SSD1306 128x64 menu canvas and renderer. |
| `firmware/minespclone/device_oled_transport.h` | 943 | 21 | OLED framebuffer transport. |
| `firmware/minespclone/device_ui_keyboard_renderer.h` | 4362 | 101 | Shared on-screen keyboard renderer. |
| `firmware/minespclone/menu_console.h` | 10456 | 268 | Rolling menu console ring buffer with ANSI colors and history. |
| `firmware/minespclone/menu_database.h` | 4798 | 171 | Menu page/item IDs, actions, descriptors. |
| `firmware/minespclone/menu_tft_descriptions.h` | 15961 | 173 | Flash-resident TFT menu descriptions keyed by item ID. |
| `firmware/minespclone/fonts.h` | 10113 | 303 | Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/. |
| `firmware/minespclone/device_files.h` | 21363 | 312 | /files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h. |
| `firmware/minespclone/server.h` | 52472 | 803 | ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config. |
| `desktop/native_platform.h` | 6451 | 163 | Native (desktop) platform adapter: file ops, timing, pixels. |
| `desktop/native_sdl.cpp` | 6483 | 227 | SDL2 desktop frontend: window, input, presentation. |
| `desktop/native_smoke.cpp` | 2144 | 62 | Native smoke test of the engine adapter. |
| `engine/simulator.cpp` | 50492 | 621 | WASM adapter and lab/diagnostic exports used by the browser. |
| `web/status.html` | 590 | 15 | Opens the status board: redirects to doc.html?f=docs/DEVELOPMENT.md with a 60 s reload. |
| `web/doc.html` | 13513 | 207 | GitHub-style Markdown viewer for Pages (marked + GitHub CSS from CDN, built-in fallback renderer); ?f=path.md, ?refresh=seconds. |
| `tests/cpp/streaming_failure_test.cpp` | 32074 | 590 | Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm. |
| `tests/files/handlers_test.cpp` | 4378 | 40 | Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree. |
| `tests/ui/ui_harness.cpp` | 14591 | 233 | Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page. |
| `tests/ui/run.sh` | 1320 | 22 | Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it). |
| `tests/ui/web_routes_test.cpp` | 2940 | 48 | Host test: real initWifiAndWebSocket() registers all routes behind one handler; methods, 404s, trailing slash. |
| `tests/cpp/route_table_test.cpp` | 1619 | 33 | Native test for the compact route table (route_table.h). |
| `tests/ui/golden/menu_snapshot_oled.txt` | 8322 | 112 | Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor. |
| `tests/cpp/oled_marquee_state_test.cpp` | 3334 | 62 | Native test for the OLED description split and marquee state machine (device_oled_menu.h). |
| `tests/ui/golden/menu_snapshot.txt` | 39720 | 383 | Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it. |
| `tests/ui/mock/Arduino.h` | 6866 | 137 | Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap. |
| `tests/ui/mock/FS.h` | 4368 | 80 | Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it. |
| `tests/ui/mock/ESP8266WiFi.h` | 2254 | 44 | Mock WiFi and IPAddress. |
| `tests/ui/mock/ESPAsyncWebServer.h` | 4704 | 75 | Mock AsyncWebServer, AsyncWebSocket and request objects. |
| `tests/ui/mock/LovyanGFX.hpp` | 2684 | 49 | Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours. |
| `tests/files/page_test.js` | 6281 | 50 | Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import. |
| `tests/cpp/native_test.cpp` | 25730 | 355 | Main native engine regression suite. |

Other files present (not described above): `firmware/minespclone/device_oled_screens.h`, `firmware/minespclone/menu_pages.h`, `firmware/minespclone/platform_flash.h`, `firmware/minespclone/render_output.h`, `firmware/minespclone/route_table.h`, `desktop/build-sdl.sh`, `desktop/build.sh`, `tests/cpp/codec_test.cpp`, `tests/cpp/deferred_verify_test.cpp`, `tests/cpp/font_adapter_test.cpp`, `tests/cpp/heap_probe_test.cpp`, `tests/cpp/menu_console_test.cpp`, `tests/cpp/menu_database_test.cpp`, `tests/cpp/menu_pages_test.cpp`, `tests/cpp/menu_tft_descriptors_test.cpp`, `tests/cpp/noise_test.cpp`, `tests/cpp/oled_async_stream_test.cpp`, `tests/cpp/oled_hexcmd_test.cpp`, `tests/cpp/oled_marquee_test.cpp`, `tests/cpp/oled_menu_test.cpp`, `tests/cpp/oled_phase_test.cpp`, `tests/cpp/oled_transport_test.cpp`, `tests/cpp/save_map_test.cpp`, `tests/files/mock.h`, `tests/ui/mock/EEPROM.h`, `tests/ui/mock/ESPAsyncTCP.h`, `tests/ui/mock/LittleFS.h`, `tests/ui/mock/Schedule.h`, `tests/ui/mock/coredecls.h`, `tests/ui/mock/pgmspace.h`, `tests/ui/mock/user_interface.h`, `tools/gen_code_map.py`, `tools/oled_gameplay_check.cpp`, `tools/oled_gameplay_check.sh`, `tools/oled_modes_sheet.py`, `tools/oled_screens_preview.cpp`, `tools/oled_screens_preview.sh`, `tools/output_modes_sheet.py`, `tools/ppm2png.py`, `tools/ui_capture.cpp`, `tools/ui_capture.sh`, `docs/CHANGELOG.md`, `docs/DEVELOPMENT.md`, `docs/MAP.md`, `docs/ROADMAP.md`.

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces.

### `firmware/minespclone/types.h` (204 lines)

EngineConfig:7, BenchRequest:30, SweepStats:32, BlockID:96, __attribute__:114, SubChunkResidency:127, ChunkColumn:134, chunkSubChunkResidency:143, chunkSetSubChunkResidency:148, chunkSubChunkIsResident:156, RayHit:164, PlayerState:171, SavedWorldMeta:187

### `firmware/minespclone/generator.h` (233 lines)

fieldSeed:9, riverDistance:17, coastInfluence:27, desertSuitability:32, climateAt:40, riverAvailability:51, carveRegionalRiver:60, terrainHeight:72, shoreType:121, terrainCave:143, generateTrees:154, generateSubchunk:193, applyWorldPreset:226

### `firmware/minespclone/world.h` (1441 lines)

worldNowMs:31, worldFreeHeap:37, StreamStats:49, PoolRecentEviction:79, worldPoolRecordPhysicsRequest:100, worldPoolSlotRecentlyRequestedByPhysics:108, worldPlayerProtectionBounds:120, worldSubChunkProtectsPlayer:139, worldPoolDiagResetWindow:154, worldPoolDiagReset:158, worldPoolDiagRecordLoad:165, worldPoolDiagRecordEviction:182, WorldStallKind:192, worldStallNote:197, worldStallReport:205, worldPoolDiagReport:214, poolTake:227, poolRelease:234, poolResetFree:240, subchunkGetVoxel:260, subchunkRebuildPyramid:266, subchunkSetVoxelRaw:288, getRingColumn:299, chunkFailByte:323, chunkFailSet:331, chunkFailClear:340, chunkFailDropColumn:346, chunkVictimBlock:352, chunkVictimExpire:357, chunkFailResetAll:362, worldLoadProbe:369, worldStreamStatsReport:379, worldPrintChunksStatus:404, worldCommandTokenEq:433, worldPrintCommandHelp:448, worldHandleConsoleCommand:471, rebuildRenderYBounds:550, worldGetVoxel:563, worldSubChunkResidency:584, worldSubChunkIsKnown:591, worldSetVoxel:598, WorldRegionLogEntry:651, worldRegionFileBytes:654, worldLogRegionAccess:659, worldLogSlotEvent:679, releaseWorldMemoryAfterSave:688, subchunkDistSq3D:707, unloadSubChunk:715, LoadResult:735, loadSubChunkResult:748, loadSubChunkResultImpl:758, loadSingleSubChunk:869, worldPreloadSpawnArea:878, evictFarthestSubChunk:988, worldHeapLowWarn:1047, streamRetryOneFailed:1063, update3DChunkStreamingImpl:1096, update3DChunkStreaming:1184, tryAllocatePoolBuffer:1192, resetPoolAndGrid:1209, initNewWorld:1308, continueSavedWorld:1355, shiftWorldRingImpl:1403, shiftWorldRing:1434

### `firmware/minespclone/region.h` (439 lines)

regionstore:5, parseRegionPath:10, CacheEntry:30, CacheStats:31, resizeCache:43, RegionReadScratch:67, RegionScratchLock:71, CompactWorkspace:82, CompactWorkspaceLease:93, indexDirty:108, dirtyLookup:133, ScanSource:142, ScanStatus:145, ScanInfo:146, scanDetailedImpl:147, scanDetailed:168, snapshotMapStatuses:175, mapFileStatuses:191, mapRecordStatus:204, compact:208, append:210, compactColumnMaskFromTable:238, DirtyCountContext:321, countDirtyVisitor:322, NearestDirtyContext:326, nearestDirtyVisitor:327, nextDirtyNearest:335, DirtyRegionRef:342, regionDistanceSquared:343, dirtyRegionLess:349, dirtyRegionSiftDown:354, sortDirtyRegionRefs:362, DirtyRegionCollectContext:369, collectDirtyRegionVisitor:370, compactOneRegion:376, compactWorld:390

### `firmware/minespclone/storage.h` (605 lines)

getMetaFilePath:17, refreshSavedWorldFlag:21, PendingVerify:35, saveBytesChecksum:40, saveOneDirtySubChunk:45, saveColumnIfDirty:129, verifyPendingSave:149, serviceDirtySaveQueue:179, SaveDiscoveryContext:209, saveDiscoveryVisitor:214, saveProgressDraw:224, saveProgressPaintChunkColumn:232, SaveMapBuildContext:237, saveMapBuildVisitor:238, saveProgressRefresh:269, saveMapPaintRegionRecords:289, saveCompactionProgress:299, saveShouldStopCompaction:340, writeSavedWorldMetaAtomic:345, saveFullWorldStateToFlash:380, deleteSavedWorldSlot:541, readSavedWorldMetaCandidate:552, readSavedWorldMeta:566, readStoredSubchunk:597

### `firmware/minespclone/renderer.h` (1663 lines)

AtlasByteRow:6, AtlasTable:12, AtlasIndexSequence:18, AtlasMakeIndexSequence:20, atlasGrassGreen:24, atlasDirtBase:27, atlasIntegerSqrt:30, atlasWoodRing:34, atlasWoodTopPixel:38, atlasSidePixel:41, atlasTopPixel:57, renderSky:91, rgb565:99, initTexturesAndPalette:114, hddaEmptySize:153, CubeExit:165, cubeCount8:166, cubeExit8:174, cubeAdvance:192, hddaSkipCube:199, blendSkyFog:237, traceRaySpecialized:260, traceCrosshairRay:441, renderStripsSpecialized:469, sweepOccupancy:551, sweepRange:564, reciprocalRefine:593, reciprocalNoDiv:600, sweepDelta:617, sweepShade:636, sweepAdvance:650, sweepChunkY:655, sweepColumn:676, renderVerticalSweep:879, PlaneLaneStorage:918, PlaneLaneView:928, planeLaneView:936, releasePlaneLanesSoA:951, preparePlaneLanesSoA:964, PlaneLane:980, releasePlaneLanesAoS:991, preparePlaneLanesAoS:998, PlaneMask:1012, planeSelectAxis:1025, renderPlaneSweepSoA:1040, renderPlaneSweepAoS:1306, engineRenderViewport:1574

### `firmware/minespclone/device_platform.h` (470 lines)

platformHeapTraceP:32, MinespcloneSSD1306Panel:98, LGFX_SSD1306:103, platformOledMenuDrawPixel:144, platformOledMenuClear:153, platformBeginSsd1306Menu:157, platformPresentOledMenu:171, LGFX_ESP8266_ST7735:179, platformSaveUiBegin:227, platformSaveUiProgress:229, platformIoProbe:247, platformOpen:255, platformFileWrite:267, platformFileRead:273, platformFileSize:285, platformFileTruncate:291, platformFileSeek:304, platformFileFlush:310, platformFileClose:315, platformFinishWrite:320, platformExists:325, platformMkdir:331, platformRemoveDirectory:336, platformRemove:368, platformRename:374, platformNextDirty:380, platformVisitRegionFiles:403, platformYield:430, platformSavePollCancel:439, platformBeginPixels:462, platformEndPixels:463

### `firmware/minespclone/device_session.h` (163 lines)

AppState:4, BenchCamera:25, loadConfig:45, saveConfig:101, startWorldFromMenu:121, stopWorldFromMenu:137

### `firmware/minespclone/device_app.h` (447 lines)

appSetup:9, clearCameraInput:85, handleCameraCommand:90, appLoop:142

### `firmware/minespclone/device_ui.h` (2532 lines)

deviceUiDrawText:23, deviceUiDrawTextf:30, saveUiColor:40, saveUiGeometry:47, saveUiDrawTextAndBar:59, platformSaveUiBegin:72, platformSaveUiProgress:87, platformSaveUiClearMap:96, platformSaveUiPaintRect:106, drawSplashScreen:126, DeviceMenuItem:156, menuStatusSync:211, menuContainsIgnoreCase:232, menuLogEnsureDirectory:255, menuLogCloseRecorder:261, menuLogSessionId:269, menuLogStartSession:277, menuLogPersistRecordSetting:317, menuLogSetWs:328, menuLogLoadRecordSetting:340, menuLogSetRecording:357, menuLogAppend:378, menuLogRefreshFiles:391, menuLogRemoveSessions:444, menuLogReadVisualRow:490, menuLogCountVisualRows:511, menuLogRenderSavedFile:536, menuLogViewRows:564, menuLogScrollClamp:573, menuLogOpenSaved:581, menuLogFetchSavedWindow:593, platformLogImpl_P:622, platformLogImpl:624, menuSetItem:672, menuPageForState:682, menuStateForPage:697, menuTftItemIdForIndex:712, menuAssignTftDescriptions:723, menuSetTftDescription:734, menuItemCountForState:739, menuLabelForRow:747, MenuInput:764, MenuSetting:765, menuSettingFor:977, menuBuildItems:989, menuDescriptionBasicColor:1019, menuDescriptionIndexedColor:1030, menuDescriptionApplySgr:1042, menuTftDescriptionChar:1064, menuTftNextWordWidth:1071, menuRenderDescription:1095, menuRenderConsole:1177, menuLogSelectionHint:1221, menuTitleForState:1259, menuRenderDiagFinish:1271, wifiManagerStartScan:1288, wifiManagerPollScan:1308, wifiManagerBeginPassword:1340, wifiManagerConnectCandidate:1356, wifiManagerKeyboardAction:1387, wifiManagerHandleInput:1483, wifiKeyboardTftText:1549, wifiKeyboardTftTextWidth:1552, renderWifiManagerTft:1561, renderMenuScreenTft:1624, menuPlainDescription:1810, oledMenuAnimationTick:1844, ensureOledMenuCanvas:1861, oledMenuPresent:1881, renderOledSpecialScreen:1902, renderOledMenuScreen:1957, renderMenuScreen:2032, menuEnterPage:2077, menuLeavePage:2090, menuRunDescriptorAction:2102, handleMenuAction:2111, updateMenuInput:2183, updatePlayer:2267, renderServerStatsDisplay:2423, renderLcdWorld:2447, oledGameplayPixels:2466, renderOledWorld:2485, renderFrame:2522

### `firmware/minespclone/device_diagnostics.h` (1042 lines)

MinespcloneDiag:18, Stage:34, StorageOperation:144, StorageContext:163, Breadcrumb:184, CrashRecord:191, HeapSnapshot:210, ContStackSnapshot:221, StorageOperationRecord:232, ContStackProbeScope:268, checksumWords:299, stageNameP:308, stageName:420, storageOperationNameP:426, storageOperationName:447, storageContextNameP:453, storageContextName:476, storagePathHash:482, writeStorageOperationRecord:492, beginStorageOperation:501, endStorageOperation:526, readStorageOperationRecord:534, readBreadcrumb:543, readCrashRecord:551, readHeapSnapshotAt:562, readHeapSnapshot:570, readAdminPreHeapSnapshot:574, readAdminPostHeapSnapshot:578, readContStackSnapshot:582, contStackProbeIndex:589, recordContStackProbe:600, recordSplashHeapSnapshot:648, recordAdminHeapSnapshot:682, storeStage:710, stageForAppState:733, trackAppState:751, beginBoot:758, custom_crash_callback:873, setStorageContext:1001, setStage:1005, setStageQuiet:1006

### `firmware/minespclone/device_oled_menu.h` (357 lines)

pixel:41, OledMenuCanvas:42, OledMenuItem:51, oledMenuFontPixel:211, renderOledMenu:219, oledMarqueeOverflowPx:294, oledMarqueeScrollPx:298, OledMarqueeState:303, oledMarqueeReset:309, oledMarqueeTick:313, oledMenuSplitDescription:335

### `firmware/minespclone/menu_console.h` (268 lines)

MenuConsole:10

### `firmware/minespclone/fonts.h` (303 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48, font_resetClip:55, font_load:61, isPointerInFlash:86, __attribute__:93, font_drawfunc:103, font_draw:108, font_text:219, font_drawargs:229, font_string:250, font_motionargs:256, font_string_motion:279, font_width:293

### `firmware/minespclone/device_files.h` (312 lines)

filesPathOk:27, filesParam:42, filesNumParam:47, filesGate:60, filesJsonName:75, filesApiList:89, filesApiStat:146, filesApiRead:161, filesApiDownload:188, join:219, getJSON:221, listDir:223, getBytes:227, getFile:228, walk:229, show:230, hexOpen:244, hexDraw:245, fnv:253, recHash:254, rec:255, inspectR55:259, inspectMeta:266, props:270, crcT:277, zipStore:279, save:286, collect:287, b64:294, fileRoutes:303

### `firmware/minespclone/server.h` (803 lines)

WsControlState:21, sendCmd:151, remoteLog:153, remoteRenderLog:154, remoteConsoleMaxWidth:159, setRemoteConsoleWidth:160, setRemoteConsoleOpen:161, endRemoteConsoleResize:165, sendRemoteKeyMask:176, selBlk:178, connectWS:183, press:280, release:281, addPreset:346, cameraCmd:358, restoreCamera:363, cameraResult:368, benchSelect:376, nextBench:377, runBench:386, stopBench:395, copyBench:396, benchResult:397, applyWifiConfig:403, pollWifiStatusAsync:464, AdminCommand:537, serviceAdmin:543, adminSeed:592, adminRoutes:596, MscRouter:612, onAsyncWsEvent:623, initWifiAndWebSocket:734, broadcastTelemetry:765

### `desktop/native_platform.h` (163 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:72, platformFileRead:75, platformFileSize:78, platformFileSeek:86, platformFileTruncate:91, platformFileClose:100, platformFinishWrite:104, platformMkdir:111, platformRemove:114, platformRename:117, platformRemoveDirectory:122, platformVisitRegionFiles:126, platformYield:143, platformBeginPixels:150, platformEndPixels:151, platformPixels:152, platformSaveUiBegin:157, platformSaveUiProgress:158, platformSaveUiClearMap:159, platformSaveUiPaintRect:160, platformSaveUiReset:161, saveConfig:162

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (621 lines)

std:36, PlatformFile:41, platformMkdir:51, platformVisitRegionFiles:58, platformSaveUiBegin:61, platformSaveUiProgress:62, platformSaveUiClearMap:63, platformSaveUiPaintRect:64, platformSaveUiReset:65, platformYield:68, BrowserSerialShim:74, sscanf:77, platformLog:99, platformBeginPixels:113, LabRayEvent:115, NativeRay:128, SweepTraceEvent:148, sweepTraceBegin:156, sweepTraceEvent:161, sweepTraceEnd:166, planeTraceRow:181, planeTraceEvent:186, saveConfig:196, labChunk:230, labStoredChunk:242, labAnalyzeRaw:248, labStorageTest:257, labTraceRay:274, labStepAnalog:294, labCommandRun:319, labLimits:328, labSweepTraceSlice:347, labPlaneTraceSlice:358, fog888:391, metricFor:401, heatColor:407, diagnosticShade:410, DiagnosticCube:416, representative:418, entryAxis:425, occupancyColor:432, hierarchyRGB:439, renderVisitRGB:446, wirePlane:459, wireColor:465, renderWireframe:475, faceWireEdge:489, normalMapColor:495, renderNormalMap:504, localNormalMapColor:513, renderLocalNormalMap:538, renderFaceWireframe:545, distanceSample:553, finishDistance:558, labDiagnostic:567, labNativeDiagnostic:605

### `web/doc.html` (207 lines)

normalizeDocPath:93, resolveRel:101, slugify:112, esc:117, inlineMd:118, fallbackRender:122, flushP:124, closeL:125, postProcess:146, load:169, start:196

### `tests/ui/ui_harness.cpp` (233 lines)

esc:28, StateInfo:33, resetWorld:43, dumpCfg:48, snapshotItems:55, oledSection:71, main:140

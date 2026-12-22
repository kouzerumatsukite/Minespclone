# Code map

Generated 2026-12-22 19:52:09 WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `654f125054ce` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.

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
| `firmware/minespclone/world.h` | 128376 | 2529 | World core: ring window, subchunk pool, residency, chunk streaming, eviction, console commands, ring shift, spawn preload. |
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
| `tools/release_bump.py` | 9915 | 255 | Assigns version IDs to merged changelog fragments (docs/changes/*.md): CHANGELOG entry, version_history note, MINESPCLONE_VERSION, DEVELOPMENT.md header, VNEXT placeholder; --check / --dry-run. Run by .github/workflows/version-bump.yml. |
| `tests/cpp/release_bump_test.sh` | 4439 | 68 | Host test for tools/release_bump.py on a scratch copy (ID sequence, two fragments, version override, bad fragments). |
| `docs/changes/README.md` | 2631 | 54 | Changelog fragment format: PRs add docs/changes/<name>.md instead of bumping the version. |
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

Other files present (not described above): `firmware/minespclone/about_sprites.h`, `firmware/minespclone/device_log_convert.h`, `firmware/minespclone/device_mem_view.h`, `firmware/minespclone/device_oled_screens.h`, `firmware/minespclone/display_mode.h`, `firmware/minespclone/firmware_version.h`, `firmware/minespclone/flash_guard.h`, `firmware/minespclone/iram_tier2.ld`, `firmware/minespclone/iram_tier3.ld`, `firmware/minespclone/iram_tiers.h`, `firmware/minespclone/keyboard_layout.h`, `firmware/minespclone/log_filter.h`, `firmware/minespclone/menu_pages.h`, `firmware/minespclone/net_names.h`, `firmware/minespclone/platform_flash.h`, `firmware/minespclone/platformio.ini`, `firmware/minespclone/px1.h`, `firmware/minespclone/render_output.h`, `firmware/minespclone/renderer_hsweep.h`, `firmware/minespclone/residency.h`, `firmware/minespclone/route_table.h`, `firmware/minespclone/ssd1306_clean.h`, `firmware/minespclone/text_copy.h`, `firmware/minespclone/usb_host.h`, `firmware/minespclone/usb_ls.h`, `firmware/minespclone/view_distance.h`, `desktop/README.md`, `desktop/build-device-sdl.bat`, `desktop/build-device-sdl.sh`, `desktop/build-sdl.bat`, `desktop/build-sdl.sh`, `desktop/build.bat`, `desktop/build.sh`, `desktop/device_host.h`, `desktop/device_sdl.cpp`, `desktop/run_cmd_here.bat`, `web/CHANGELOG.md`, `web/STUB_LICENSE.md`, `web/chunk_inspector.js`, `web/doc.css`, `web/docs_index.json`, `web/emulator.css`, `web/emulator.html`, `web/flasher.html`, `web/home.html`, `web/map.css`, `web/remote.html`, `web/renderlab.css`, `web/renderlab.html`, `web/sim-nosdk.js`, `web/sim_main.cpp`, `web/simulator.css`, `web/theme.css`, `web/volume_gl.js`, `tests/cpp/bayer42_test.cpp`, `tests/cpp/codec_test.cpp`, `tests/cpp/deferred_verify_test.cpp`, `tests/cpp/display_detect_test.cpp`, `tests/cpp/flash_full_test.cpp`, `tests/cpp/font_adapter_test.cpp` ....

## Symbol index (files over 6000 bytes)

`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces.

### `firmware/minespclone/types.h` (281 lines)

EngineConfig:17, DeviceConfigV1:38, decodeDeviceConfig:47, encodeDeviceConfig:56, BenchRequest:71, SweepStats:73, BlockID:150, __attribute__:176, SubChunkResidency:198, ChunkColumn:205, chunkBinaryTag:214, chunkSetBinaryTag:218, chunkSubChunkResidency:222, chunkSetSubChunkResidency:227, chunkSubChunkIsResident:235, RayHit:243, PlayerState:250, SavedWorldMeta:265

### `firmware/minespclone/generator.h` (276 lines)

fieldSeed:9, riverDistance:17, coastInfluence:27, desertSuitability:32, climateAt:40, riverAvailability:51, carveRegionalRiver:60, terrainHeight:72, shoreType:121, terrainCave:143, generateTrees:154, cactusAllowed:192, cactusHeightAt:198, generateCacti:206, generateSubchunk:232, applyWorldPreset:269

### `firmware/minespclone/world.h` (2529 lines)

WorldPoolPlacement:55, worldPsramFreeBytes:59, worldPsramLargestBlock:66, worldNowMs:85, worldFreeHeap:91, StreamStats:103, PoolRecentEviction:138, worldPoolRecordPhysicsRequest:159, worldPoolSlotRecentlyRequestedByPhysics:167, worldPlayerProtectionBounds:179, worldSubChunkProtectsPlayer:198, worldPoolDiagResetWindow:213, worldPoolDiagReset:217, worldPoolDiagRecordLoad:224, worldPoolDiagRecordEviction:241, WorldStallKind:251, worldStallNote:256, worldStallReport:264, worldPoolDiagReport:275, poolTake:299, poolRelease:314, poolSplitSlots:320, poolHalfFree:327, poolHalfTake:333, poolHalfRelease:350, poolResetFree:361, poolHalfBytes:393, __attribute__:396, subchunkGetVoxel:409, subchunkSetVoxelRaw:414, subchunkRebuildPyramid:420, rawVoxelAt:424, subchunkRebuildPyramidRaw:430, subchunkUnpack:447, subchunkMatchesRaw:455, rawKinds:460, subchunkStore:474, poolReleaseSub:507, poolTakeFor:514, inlineSlabEncode:531, inlineSlabVoxel:534, inlineSlabMask:537, inlineSlabFind:540, chunkWriteInline:554, alignas:557, binaryStoreFrom:563, binaryStore:572, binaryVoxel:575, binaryVertical:578, chunkHalf:582, binaryHalf:585, chunkBinary:588, chunkFull:591, chunkVoxel:594, chunkYMask:599, chunkVertical:603, chunkCoarse:607, chunkExtended:616, chunkUnpack:619, chunkMatchesRaw:632, chunkBumpRevision:640, chunkWriteBinary:648, chunkTakeRecord:655, chunkReleaseRecord:670, chunkReplaceRecord:678, chunkFailByte:759, chunkFailSet:767, chunkFailClear:776, chunkFailDropColumn:782, chunkVictimBlock:788, chunkVictimExpire:793, chunkFailResetAll:798, worldLoadProbe:805, worldStreamStatsReport:815, worldPrintChunksStatus:843, worldCommandTokenEq:875, worldPrintCommandHelp:890, worldHandleConsoleCommand:913, rebuildRenderYBounds:1018, worldGetVoxel:1031, worldSubChunkResidency:1052, worldSubChunkIsKnown:1059, worldSetVoxel:1066, worldShiftLineLo:1117, worldShiftLineHi:1121, WorldRegionLogEntry:1129, worldRegionFileBytes:1132, worldLogRegionAccess:1137, worldLogSlotEvent:1157, releaseWorldMemoryAfterSave:1167, subchunkDistSq3D:1181, unloadSubChunk:1189, LoadResult:1209, worldCommitGenerated:1226, GenJobState:1264, GenJob:1265, GenStats:1275, genJobFind:1278, genQueueFull:1285, genJobSubmit:1291, genJobRunOne:1307, worldGenJobsReset:1327, worldGenStatsReport:1339, worldGenCommit:1346, loadSubChunkResult:1381, loadSubChunkResultImpl:1391, loadSingleSubChunk:1498, worldPreloadSpawnArea:1517, evictFarthestSubChunk:1631, worldHeapLowWarn:1692, streamRetryOneFailed:1708, StreamOrder:1750, resNearRadius:1758, streamOrderPrepare:1764, streamOrderClass:1807, evictForLoad:1847, update3DChunkStreamingImpl:1913, update3DChunkStreaming:2037, update3DChunkStreamingTick:2045, worldPoolWindowLimit:2060, worldInternalAllocate:2065, tryAllocatePoolBuffer:2072, worldWindowBytes:2095, worldAllocateWindow:2101, worldFreeWindow:2108, worldInstallWindow:2115, worldReleaseWindow:2128, WorldViewDistance:2138, worldApplyViewDistance:2145, WorldViewPlan:2170, worldPlanViewDistance:2176, worldAllocationFailed:2201, resetPoolAndGrid:2209, worldRegrowPoolForSpawn:2349, worldPreloadSpawnWithRetry:2361, initNewWorld:2371, continueSavedWorld:2423, shiftWorldRingImpl:2481, shiftWorldRing:2522

### `firmware/minespclone/region.h` (479 lines)

regionstore:7, parseRegionPath:12, CacheEntry:32, CacheStats:33, resizeCache:45, RegionReadScratch:69, RegionScratchLock:73, CompactWorkspace:84, CompactWorkspaceLease:95, indexDirty:110, dirtyLookup:135, ScanSource:144, ScanStatus:147, ScanInfo:148, scanDetailedImpl:149, scanDetailed:170, snapshotMapStatuses:177, mapFileStatuses:193, mapRecordStatus:206, compact:214, appendFailName:219, append:224, compactColumnMaskFromTable:253, DirtyCountContext:341, countDirtyVisitor:342, NearestDirtyContext:346, nearestDirtyVisitor:347, nextDirtyNearest:355, DirtyRegionRef:362, regionDistanceSquared:363, dirtyRegionLess:369, dirtyRegionSiftDown:374, sortDirtyRegionRefs:382, DirtyRegionCollectContext:389, collectDirtyRegionVisitor:390, compactOneRegion:396, compactWorld:410

### `firmware/minespclone/storage.h` (759 lines)

getMetaFilePath:17, refreshSavedWorldFlag:21, PendingVerify:35, saveBytesChecksum:40, saveEnterFlashFull:64, saveFlashGate:75, saveLogFsUsage:92, saveOneDirtySubChunk:101, saveColumnIfDirty:205, verifyPendingSave:225, saveQueueEdgeColumn:267, serviceDirtySaveQueue:289, SaveDiscoveryContext:329, saveDiscoveryVisitor:334, saveProgressDraw:344, saveProgressPaintChunkColumn:352, SaveMapBuildContext:357, saveMapBuildVisitor:358, saveProgressRefresh:389, saveMapPaintRegionRecords:409, saveCompactionProgress:419, saveShouldStopCompaction:460, writeSavedWorldMetaAtomic:465, saveFullWorldStateToFlash:502, saveFullWorldStateToFlashImpl:510, deleteSavedWorldSlot:695, readSavedWorldMetaCandidate:706, readSavedWorldMeta:720, readStoredSubchunk:751

### `firmware/minespclone/physics.h` (155 lines)

engineStepPhysics:3

### `firmware/minespclone/renderer.h` (2488 lines)

RenderProf:8, AtlasByteRow:19, AtlasTable:25, AtlasIndexSequence:31, AtlasMakeIndexSequence:33, atlasGrassGreen:37, atlasDirtBase:40, atlasIntegerSqrt:43, atlasWoodRing:47, atlasWoodTopPixel:51, atlasGlassPixel:59, atlasCactusSidePixel:65, atlasCactusTopPixel:68, atlasSidePixel:72, atlasTopPixel:90, texelCacheReset:153, texelCacheApply:158, __attribute__:179, renderSky:218, cloudCoarse:244, cloudFine:249, cloudMapRow:255, CloudMap:259, cloudRgb565:268, cloudChannel:271, cloudFadeEntry:274, CloudFade:278, cloudDriftStep:290, cloudFrameSetup:297, renderPixels:398, renderPixelsClose:402, rgb565:409, initTexturesAndPalette:432, hddaEmptySize:473, hddaChunkEmptySize:484, CubeExit:503, cubeCount8:504, cubeExit8:512, cubeAdvance:530, hddaSkipCube:537, blendSkyFog:599, traceRaySpecialized:656, traceCrosshairRay:853, renderRowStart:879, sweepOccupancy:977, reciprocalRefine:1018, reciprocalNoDiv:1025, sweepDelta:1042, sweepShadePal:1061, sweepShade:1071, sweepAdvance:1081, sweepChunkY:1086, sweepColumn:1106, renderVerticalSweep:1361, PlaneScopedCarry:1432, PlaneEdgeHistory:1517, planeEdgeRevision:1551, PlaneLaneStorage:1568, PlaneLaneView:1580, planeLaneView:1590, releasePlaneLanesSoA:1605, preparePlaneLanesSoA:1618, PlaneLane:1634, releasePlaneLanesAoS:1647, preparePlaneLanesAoS:1654, PlaneMask:1668, planeSelectAxis:1681, renderPlaneSweepSoA:1696, renderPlaneSweepAoS:2054, engineRenderViewport:2416

### `firmware/minespclone/device_platform.h` (742 lines)

platformHeapTraceP:31, MinespcloneSSD1306Panel:135, LGFX_SSD1306:140, displayI2cProbe:195, displayI2cRecover:220, displayFindOled:236, displayUsePins:243, displayReclaimOledPins:251, displayDetect:263, platformOledMenuDrawPixel:301, platformOledMenuClear:310, platformOledDirectProbe:316, platformSsd1306Clean:334, platformBeginSsd1306Menu:343, platformPresentOledMenu:360, LGFX_ESP8266_ST7735:370, platformSaveUiBegin:418, platformSaveUiProgress:420, platformIoProbe:438, platformOpen:446, platformFileWrite:458, platformFileRead:464, platformFileSize:476, platformFileTruncate:482, platformFileSeek:495, platformFileFlush:501, platformFileClose:506, platformFinishWrite:511, platformExists:516, platformMkdir:522, platformRemoveDirectory:527, platformRemove:559, platformRename:565, platformNextDirty:571, platformVisitRegionFiles:594, platformMaxFreeBlock:618, platformHeapFragPct:625, platformIramUsed:638, platformIramTotal:647, platformDramStatic:654, platformHeapTotal:664, platformFlashChipSize:673, platformFreeStack:680, platformYield:691, platformSavePollCancel:700, platformLcdPixels:724, platformPixels:734

### `firmware/minespclone/device_session.h` (399 lines)

AppState:4, BenchCamera:37, deviceSelectRenderer:66, deviceSetSweepWidth:71, deviceBenchWidthAllowed:76, deviceRenderViewport:80, viewDeviceResolution:101, viewApplyConfig:119, viewRequestedPool:128, viewRemotePoolAllowed:131, viewSetRemotePool:134, viewPrepareWorld:141, viewLogWorldAllocation:151, viewReadConfig:158, viewWriteConfig:179, loadConfig:192, saveConfig:308, startWorldFromMenu:344, stopWorldFromMenu:373

### `firmware/minespclone/device_app.h` (491 lines)

worldGenTask:13, worldGenWorkerStart:17, appSetup:25, clearCameraInput:116, handleCameraCommand:121, appLoop:173

### `firmware/minespclone/device_ui.h` (2366 lines)

DeviceMenuItem:35, MemDiag:106, memDiagTrack:107, memDiagSample:112, menuOpenMemDiag:121, memDiagTick:129, tftNameLinkOk:136, tftStatusPageTick:142, menuStatusSync:153, menuContainsIgnoreCase:183, menuLogReadVisualRow:208, menuLogCountVisualRows:229, menuLogViewRows:255, menuLogScrollClamp:261, menuLogOpenSaved:269, menuLogFetchSavedWindow:281, menuAboutLogoSlice:441, menuAboutTitle:446, menuOpenAbout:449, menuSetItem:462, menuPageForState:472, menuStateForPage:498, menuTftItemIdForIndex:524, menuSetTftDescription:542, menuPx1Hint:551, menuPx1BenchHint:589, menuPoolCapacity:614, menuPoolHint:629, menuViewHint:650, menuViewLocked:664, menuViewSave:671, menuWindowBaseFor:681, menuAssignTftDescriptions:687, menuItemCountForState:718, menuRowOfItem:725, menuLabelForRow:733, MenuInput:752, MenuSetting:753, menuResFeatureFlip:919, menuWifiModePick:989, menuLogToggleCategory:1062, menuLogConvert:1088, menuLogPickStart:1093, menuLogApplyLimit:1111, menuEraseAndRestart:1197, menuSettingFor:1420, menuBuildItems:1432, menuLogSelectionHint:1483, menuTitleForState:1531, menuRenderDiagFinish:1562, wifiManagerStartScan:1580, wifiManagerPollScan:1600, wifiManagerBeginPassword:1633, wifiManagerConnectCandidate:1652, wifiKeyboardNavigate:1686, wifiKeyboardType:1692, wifiManagerKeyboardAction:1696, wifiManagerHandleInput:1753, drawSplashScreen:1798, wifiCaretBlinkTick:1851, renderMenuScreen:1869, menuEnterPage:1905, menuLeavePage:1923, menuRunDescriptorAction:1941, uiTrace:1952, menuRowRepeats:1987, menuCursorRepeats:1998, menuO2SettingRow:2006, handleMenuAction:2033, activeSerialKeyMask:2148, dispatchSerialRemotePacket:2152, updateMenuInput:2215, renderFrame:2357

### `firmware/minespclone/device_ui_tft.h` (732 lines)

deviceUiDrawText:8, deviceUiDrawTextfP:16, saveUiColor:31, saveUiGeometry:38, saveUiDrawTextAndBar:50, platformSaveUiBegin:63, platformSaveUiProgress:76, platformSaveUiClearMap:83, platformSaveUiPaintRect:91, tftGrassBlock:108, menuAboutTitleTft:137, menuAboutSpriteTft:144, menuLogRenderSavedFile:152, menuDescriptionBasicColor:189, menuDescriptionIndexedColor:200, menuDescriptionApplySgr:212, menuTftDescriptionChar:234, menuTftNextWordWidth:241, menuRenderDescription:265, menuRenderConsole:347, wifiKeyboardTftText:406, wifiKeyboardTftTextWidth:409, renderWifiManagerTft:418, __attribute__:490, renderMenuScreenTft:605, renderServerStatsDisplay:690, renderLcdWorld:714

### `firmware/minespclone/device_ui_oled.h` (512 lines)

menuPlainDescription:15, oledMenuAnimationTick:50, ensureOledMenuCanvas:67, oledMenuAttachPanel:80, oledMenuReattach:95, oledMenuPresent:106, __attribute__:133, renderOledSpecialScreen:225, renderOledMenuScreen:316, greyDiffuseRow:332, oledGameplayPixelsImpl:349, oledGameplayPixels:391, OledGameTiming:399, oledGameTimingReport:401, renderOledWorld:428

### `firmware/minespclone/device_log.h` (719 lines)

LogPx1Table:27, logPx1TableName:31, LogPx1Writer:50, logPx1WriterBytesFor:58, logPx1WriterBytesOf:63, logPx1Choose:70, logPx1FormatBytes:90, logLimitMaxIndex:117, logLimitEffective:126, logLimitBytes:131, menuLogEnsureDirectory:141, menuLogWriteFile:149, menuLogPx1Drain:156, menuLogRecordWrite:167, menuLogRecordFlush:175, menuLogCloseRecorder:183, menuLogSessionId:203, menuLogStartSession:212, menuLogReleasePx1ForWorld:284, LogUsage:299, menuLogScanUsage:300, menuLogTrimTo:329, menuLogRefreshUsage:346, menuLogPersistRecordSetting:352, menuLogSetWs:363, menuLogSaveOptions:375, menuLogLoadOptions:387, menuLogLoadRecordSetting:416, menuLogSetRecording:441, LogTiming:463, menuLogAppend:466, menuLogRefreshFiles:506, menuLogRemoveSessions:559, LogReader:610, platformLogImpl_P:664, platformLogImpl:666

### `firmware/minespclone/device_player.h` (233 lines)

updatePlayer:7

### `firmware/minespclone/device_px1_bench.h` (350 lines)

px1bench:14, PathId:18, PathBuf:19, path:20, Why:31, whyText:32, Phase:49, Result:51, State:58, Work:73, runConfig:78, runTableName:84, resultLine:90, syntheticLine:96, cleanup:112, finish:125, start:149, stepSource:173, openRun:208, timedWrite:237, encodeAndWrite:243, endRun:252, reportRun:265, stepRun:297, stepVerify:316, service:339

### `firmware/minespclone/device_oled_2bit_impl.h` (1428 lines)

oled2:48, spiWiring:65, spiAvailable:73, transportForBoard:79, transportName:86, transportTag:90, planesOf:94, drawPlanes:102, cyclesPerUs:109, nowCycles:116, spiLoad:127, spiPump:140, spiTimerIsr:150, spiWaitIdle:157, spiSendRaw:158, spiOpen:162, spiAsyncStop:177, spiClose:186, spiPrepare:197, spiAsyncStart:201, spiSendAll:210, spiWaitOne:234, spiQueue:239, spiRun:283, spiTask:303, SlcItem:363, i2sFill:378, i2sIsr:394, i2sSetDividers:407, i2sDmaStart:415, i2sDmaStop:431, i2sProbeBit:438, i2sOpen:463, i2sWaitSent:516, i2sSendRaw:520, i2sAsyncStop:530, i2sClose:538, i2sPrepareStream:551, i2sAsyncStart:554, i2sSendAll:561, i2cCommands:590, hudPages:600, buildStreams:610, sendSetup:670, hudChanged:698, heapPlaneBytes:708, heapDmaBytes:715, freeBuffers:725, panelAcks:738, sessionStart:752, sessionStop:857, sessionBegin:875, sessionEnd:881, holdUntil:890, present:899, updateRate:983, gameplayHeapReserve:999, settingsLoad:1028, settingsSave:1062, probeStop:1081, probeStart:1095, probeService:1122, gameWorldEnd:1155, gameWorldBegin:1160, drawBodyText:1204, gameBody:1211, demoDrawInto:1236, drawPrompt:1260, demoStart:1287, demoExit:1301, demoApply:1311, labLogRow:1349, demoInput:1354, service:1403

### `firmware/minespclone/oled_2bit_core.h` (1232 lines)

oled2:41, copyP:44, appendP:51, FlashText:57, pairOf:67, phasesFor:75, phaseTiming:79, PhaseWriter:103, phaseHold:132, tablesInit:137, expandByte:149, buildCommands:154, buildHead:167, buildDataHead:179, buildPageHeader:201, buildHeadCommands:211, buildTail:220, mirrorByteAt:229, planeByte:233, mirrorPlane:239, PlaneStream:267, ChunkPrefetch:388, levelOf:397, Planes:405, Demo:417, drawDemoBody:424, drawHud:481, Transport:519, FastFamily:520, transportForFamily:526, transportFromBits:536, WriteMode:563, Settings:564, i2cClockHz:614, spiClockIndexFor:619, i2sSclHzFor:629, i2cClockTop:641, transportSclHz:646, MuxMode:662, muxHoldStep:670, settingsDefault:684, planeTimeStep:707, planeT10Of:724, planeTimeOwn:729, planeTimeStepOf:734, muxHighOf:741, muxHighCut:745, muxHighMixed:749, muxHighMax:753, muxHighMin:758, offsetAdjUsed:768, startAdjUsed:772, planeMapPerPlane:778, lowMuxCommands:799, lowStartLine:807, planeOffset:820, planeStartLine:824, lowRestoreCommands:833, planeMuxCommands:843, startLineDelayUs:860, releasePage:869, parkwGapUs:875, parkwShowUs:882, startLineWaitUs:891, settingsClamp:897, setupCommands:922, ssd1306CommandLen:939, setupChunkLen:948, sessionCommands:957, refreshEstimateHz:965, showMaskFor:974, Row:980, PageItem:991, rowOpenTarget:1000, rowVisible:1007, rowStep:1018, planeTimeText:1024, hzShort:1030, rowText:1037, Change:1154, rowRepeats:1156, rowAdjust:1162

### `firmware/minespclone/oled_2bit_i2s.h` (187 lines)

oled2:39, SlotMap:48, Words:55, Transcoder:74, pushStreamByte:121, slotOfPulse:134, probeLag:155, Dividers:164, dividersFor:166, idleFramesFor:179

### `firmware/minespclone/device_diagnostics.h` (1062 lines)

MinespcloneDiag:19, Stage:35, StorageOperation:145, StorageContext:164, Breadcrumb:185, CrashRecord:192, HeapSnapshot:211, ContStackSnapshot:222, StorageOperationRecord:233, ContStackProbeScope:269, checksumWords:304, stageNameP:317, stageName:429, storageOperationNameP:435, storageOperationName:456, storageContextNameP:462, storageContextName:487, storagePathHash:493, writeStorageOperationRecord:503, beginStorageOperation:512, endStorageOperation:537, readStorageOperationRecord:545, readBreadcrumb:554, readCrashRecord:562, readHeapSnapshotAt:573, readHeapSnapshot:581, readAdminPreHeapSnapshot:585, readAdminPostHeapSnapshot:589, readContStackSnapshot:593, contStackProbeIndex:600, recordContStackProbe:611, recordSplashHeapSnapshot:659, recordAdminHeapSnapshot:693, storeStage:721, stageForAppState:745, trackAppState:768, beginBoot:775, custom_crash_callback:892, setStorageContext:1021, setStage:1025, setStageQuiet:1026

### `firmware/minespclone/device_oled_menu.h` (465 lines)

pixel:41, OledMenuCanvas:42, OledMenuItem:51, oledMenuFontPixel:317, renderOledMenu:325, oledMarqueeOverflowPx:402, oledMarqueeScrollPx:406, OledMarqueeState:411, oledMarqueeReset:417, oledMarqueeTick:421, oledMenuSplitDescription:443

### `firmware/minespclone/menu_console.h` (269 lines)

MenuConsole:10

### `firmware/minespclone/menu_database.h` (267 lines)

MenuPageId:21, MenuItemId:47, MenuAction:191, MenuParamType:199, MenuActionParam:212, MenuDescriptor:219, menuDatabaseRead:230, menuDatabaseReadChar:241, menuDatabaseReadU16:249, menuDatabaseIdValid:264

### `firmware/minespclone/fonts.h` (305 lines)

font_1b8p:3, font_1b16p:4, font_1b32p:5, font_2b8p:6, font_2b16p:7, font_2b32p:8, font_setClip:48, font_resetClip:55, font_load:61, isPointerInFlash:86, __attribute__:93, font_drawfunc:103, font_draw:110, font_text:221, font_drawargs:231, font_string:252, font_motionargs:258, font_string_motion:281, font_width:295

### `firmware/minespclone/device_files.h` (988 lines)

filesPathOk:34, filesParam:49, filesNumParam:54, filesGate:67, filesJsonName:82, filesApiList:96, filesApiStat:156, filesApiRead:171, filesIsActiveLogUnder:211, filesIsDir:218, FilesOp:230, filesTreeSize:234, filesFirstChild:253, filesRemoveTree:269, filesCopyFile:279, filesCopyTree:298, filesServiceOps:323, filesReplyJson:351, filesApiOp:356, filesApiOpStatus:392, filesApiLogFlush:401, FilesPx1Download:408, FilesDirIter:448, FilesBundle:466, filesApiBundle:535, FilesUpload:558, filesUploadDrop:577, filesUploadBlock:583, filesUploadBody:601, filesApiUpload:651, filesApiDownload:676, px1Layout:760, lruTouch:761, pairTouch:762, PX1Dec:763, bit:771, cnt:773, vlq:774, lz:776, px1Decode:786, px1Encode:789, insertTo:792, lenAt:793, find:794, usable:795, put:797, raw:799, lits:800, join:821, getJSON:823, listDir:825, getBytes:829, fetchTail:831, getFile:833, parseBundle:837, getFiles:842, walk:851, show:852, hexOpen:870, hexDraw:871, fnv:879, recHash:880, rec:881, inspectR55:885, inspectMeta:892, props:896, crcT:903, zipStore:905, save:912, collect:913, b64:920, fileOp:928, renameP:933, copyP:934, moveP:935, deleteP:936, download:939, uploadFile:942, viewStep:953, viewPoll:958, viewOpen:965, fileRoutes:974

### `firmware/minespclone/server.h` (927 lines)

netPortalApply:39, netPortalService:59, WsControlState:68, netPortalForeignHost:92, netPortalLanding:103, sendSerialRaw:244, sendCmd:245, updateConsoleStatus:246, disconnectSerial:252, connectSerial:260, remoteLog:286, remoteRenderLog:287, remoteConsoleMaxWidth:293, setRemoteConsoleWidth:294, setRemoteConsoleOpen:295, endRemoteConsoleResize:299, pushKeys:310, sendRemoteKeyMask:311, selBlk:313, connectWS:318, resetJoy:404, joystickMove:405, bindHold:409, bindTap:412, addPreset:458, cameraCmd:473, restoreCamera:478, cameraResult:483, benchSelect:491, nextBench:492, runBench:501, stopBench:510, copyBench:511, benchResult:512, applyWifiConfig:518, pollWifiStatusAsync:580, AdminCommand:652, serviceAdmin:658, adminSeed:707, adminRoutes:711, MscRouter:727, onAsyncWsEvent:745, initWifiAndWebSocket:858, broadcastTelemetry:889

### `platforms/nosdk32/nosdk32_boot.c` (729 lines)

read_ccount:126, nosdk_cycles:145, nosdk_micros:152, nosdk_millis:157, nosdk_delay_us:162, nosdk_delay_ms:167, nosdk_yield:171, nosdk_uart_putc:176, nosdk_uart_write:185, nosdk_uart_available:189, nosdk_uart_read:197, nosdk_pin_mode:207, nosdk_digital_write:223, nosdk_digital_read:238, nosdk32_vspi_wait:250, nosdk32_vspi_init:256, nosdk32_vspi_write_bytes:289, nosdk32_vspi_write_byte:315, nosdk_flash_read:320, nosdk_flash_write:329, nosdk_flash_erase_sector:338, nosdk_restart:347, reg_set_field:361, nosdk32_xtal_mhz:365, nosdk32_cpu_mhz_from_regs:372, nosdk32_set_cpu_pll:387, nosdk32_clock_init:446, nosdk32_partitions_init:478, heap_init:524, malloc:534, free:555, calloc:569, realloc:576, nosdk_heap_total:588, nosdk_free_heap:592, nosdk_max_free_block:598, call_start_cpu0:605, nosdk_flash_write_sector:653, _reent:662, pthread_setcancelstate:668, _write_r:680, _read_r:690, _close_r:695, _lseek_r:700, _fstat_r:705, _getpid_r:714, _kill_r:719, _exit:724

### `platforms/nosdk32/shim/Arduino.h` (380 lines)

__FlashStringHelper:40, snprintf_P:54, vTaskDelay:91, vTaskDelete:92, timer0_write:127, nosdk_ccount:135, nosdk_cycles64:148, delayMicroseconds:156, delay:161, yield:164, optimistic_yield:165, String:173, Print:270, Stream:310, NosdkSerial:318, NosdkESP:338

### `desktop/native_platform.h` (163 lines)

millis:33, micros:38, NativeSerial:44, nativePath:52, PlatformFile:58, platformOpen:63, platformFileWrite:72, platformFileRead:75, platformFileSize:78, platformFileSeek:86, platformFileTruncate:91, platformFileClose:100, platformFinishWrite:104, platformMkdir:111, platformRemove:114, platformRename:117, platformRemoveDirectory:122, platformVisitRegionFiles:126, platformYield:143, platformBeginPixels:150, platformEndPixels:151, platformPixels:152, platformSaveUiBegin:157, platformSaveUiProgress:158, platformSaveUiClearMap:159, platformSaveUiPaintRect:160, platformSaveUiReset:161, saveConfig:162

### `desktop/native_sdl.cpp` (227 lines)

presentFramebuffer:29, resizeEventWatcher:45, main:61

### `engine/simulator.cpp` (807 lines)

malloc:41, free:47, std:51, PlatformFile:56, platformMkdir:66, platformVisitRegionFiles:73, platformSaveUiBegin:76, platformSaveUiProgress:77, platformSaveUiClearMap:78, platformSaveUiPaintRect:79, platformSaveUiReset:80, platformYield:83, BrowserSerialShim:89, sscanf:92, platformLog:114, platformBeginPixels:128, LabRayEvent:130, NativeRay:144, SweepTraceEvent:164, sweepTraceBegin:174, sweepTraceEvent:179, sweepTraceEnd:184, planeTraceRow:199, planeTraceEvent:204, browserGuardAllocate:224, browserWindowAllocate:230, browserWindowFree:235, saveConfig:238, labChunk:272, labStoredChunk:284, labAnalyzeRaw:290, labStorageTest:299, labTraceRay:316, labStepAnalog:335, labCommandRun:364, labLimits:373, ChunkInspectRam:403, chunkInspectCell:413, labChunkVoxels:435, labChunkInspect:442, labPlaneCache:478, labResFeatures:490, labSweepTraceSlice:500, labPlaneTraceSlice:511, fog888:544, metricFor:554, heatColor:561, diagnosticShade:564, DiagnosticCube:571, representative:573, entryAxis:580, occupancyColor:587, hierarchyRGB:594, renderVisitRGB:601, wirePlane:614, wireColor:620, renderWireframe:630, faceWireEdge:644, normalMapColor:650, renderNormalMap:659, localNormalMapColor:668, renderLocalNormalMap:693, renderFaceWireframe:700, distanceSample:708, finishDistance:713, labDiagnostic:722, renderHSweepCacheRate:766, labNativeDiagnostic:789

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

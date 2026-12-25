# Code map tree

Generated 2026-12-25 09:13:36 WITA (UTC+08:00) by `tools/symbol_deps.py tree`. Source fingerprint: `573ea2ff28b8` (hash of the indexed files). [MAP.md](MAP.md) points into this file: `(T812)` after a symbol there means line 812 here.

One line per function and global variable, grouped by the file that defines it, in source order. Built from Clang's AST, so overloads, statics and shadowed locals are told apart. Configurations:

- `device` [device]: tools/ui_capture.sh: the whole device app (menus, UI, session, engine) on the host Arduino mock; 1836 function bodies, 25394 edges, 84 indirect and 41 template-dependent calls left unresolved, 271 `#if` ranges not taken.
- `wasm` [lab]: scripts/build-wasm.sh: Render Lab engine.wasm (freestanding clang); 740 function bodies, 10432 edges, 70 indirect and 46 template-dependent calls left unresolved, 126 `#if` ranges not taken.
- `nosdk8266` [esp8266]: platforms/nosdk8266/build-nosdk.sh: the bare-metal ESP8266 firmware, read with the host target; 2004 function bodies, 26312 edges, 81 indirect and 44 template-dependent calls left unresolved, 275 `#if` ranges not taken; 4 statements the host target cannot parse (firmware/minespclone/src/oled/grey_i2s.h:78, firmware/minespclone/src/oled/grey_i2s.h:79, platforms/nosdk8266/shim/Arduino.h:216, platforms/nosdk8266/shim/Arduino.h:217).

Line format: `name` :line, then **calls** (direct), **reads** / **writes** (globals), **takes address** (function pointers or globals passed by pointer), **indirect** (calls through a pointer, not followed), **template calls** (member calls inside a template that Clang resolves only per instantiation) and **called by**. For a global: **read by**, **written by**, **address taken by**. A tag such as [lab] lists the configurations a symbol exists in, when not all of them; code behind `#if` branches that no configuration takes (ESP32, the Arduino cores) is not here, and the file heading counts those branches. Locals, parameters, struct fields and macros are left out; `python3 tools/symbol_deps.py query` shows them. Lists longer than 24 names are cut; the query command gives the rest. Test harness and mock files (tests/, tools/) appear only as callers.

## `engine/simulator.cpp`

- `memset` :17 [lab] — **called by** 43: binaryStoreFrom, chunkFailResetAll, chunkUnpack, finishDistance, hsInvalidateAll, labChunkInspect, labDiagnostic, labNativeDiagnostic, labPlaneCache, labPlaneTraceSlice, labRender, labStorageTest, labSweepTraceSlice, labTraceRay, poolResetFree, regionstore::compact, regionstore::decode, regionstore::indexDirty, regionstore::mapFileStatuses, regionstore::resizeCache, regionstore::segment::makePayload, regionstore::segment::prepareAppend, regionstore::segment::restorePayload, regionstore::snapshotMapStatuses, ... (query for all)
- `memcpy` :18 [lab] — **called by** fromBits, labChunkInspect, labDiagnostic, labNativeDiagnostic, platformPixels, regionstore::nearestDirtyVisitor, subchunkStore
- `memcmp` :19 [lab] — **called by** regionstore::segment::magicPrefix, saveOneDirtySubChunk
- `strncpy` :20 [lab] — **called by** labCommandRun, platformFlashCopy, regionstore::indexDirty, setDefaultConfig, worldHandleConsoleCommand
- `strlen` :21 [lab] — **called by** regionstore::nearestDirtyVisitor, regionstore::nextDirtyNearest
- `strcmp` :22 [lab] — **called by** platformStrcmpP, regionstore::nearestDirtyVisitor, regionstore::parseRegionPath, update3DChunkStreamingImpl, worldPoolRecordPhysicsRequest
- `strcpy` :23 [lab] — **called by** regionstore::nextDirtyNearest
- `strrchr` :24 [lab] — **called by** regionstore::parseRegionPath
- `strtol` :25 [lab] — **called by** regionstore::parseRegionPath
- `floorf` :27 [lab] — **calls** __builtin_floorf · **called by** continueSavedWorld, engineStepPhysics, initNewWorld, labLimits, labStepAnalog, roundf, saveQueueEdgeColumn, streamOrderPrepare, update3DChunkStreamingImpl, worldPlayerProtectionBounds, worldPreloadSpawnArea
- `sqrtf` :28 [lab] — **calls** __builtin_sqrtf · **called by** distanceSample, engineStepPhysics, hypotf, labDiagnostic, labNativeDiagnostic, streamOrderPrepare, wireColor, wireDepth
- `hypotf` :29 [lab] — **calls** sqrtf · **called by** engineStepPhysics
- `roundf` :30 [lab] — **calls** floorf
- `abs` :31 [lab] — **called by** finishDistance, generateTrees, labDiagnostic, labNativeDiagnostic, renderFaceWireframe, renderHorizontalSweep, renderLocalNormalMap, renderNormalMap, renderPlaneSweepAoS, renderPlaneSweepSoA, renderVerticalSweep, renderVisitRGB, renderWireframe, riverDistance, shoreType, terrainCave, terrainHeight
- `arena` :33 (global) [lab] — **read by** free, malloc, platformFreeHeap
- `used` :34 (global) [lab] — **read by** labChunkInspect, malloc, platformFreeHeap · **written by** free, malloc
- `small_arena` :35 (global) [lab] — **read by** free, malloc
- `small_used` :36 (global) [lab] — **read by** labChunkInspect, malloc · **written by** free, malloc
- `malloc` :41 [lab] — **reads** arena, small_arena, small_used, used · **writes** small_used, used · **called by** edgeBegin, operator new[], regionstore::CompactWorkspaceLease::CompactWorkspaceLease, regionstore::compactWorld, texelCacheApply, worldInternalAllocate
- `free` :47 [lab] — **reads** arena, small_arena · **writes** small_used, used · **called by** edgeRelease, fsRelease, regionstore::CompactWorkspaceLease::~CompactWorkspaceLease, regionstore::compactWorld, releaseWorldMemoryAfterSave, resetPoolAndGrid, texelCacheApply, tryAllocatePoolBuffer, worldRegrowPoolForSpawn
- `operator new[]` :52 [esp8266,lab] — **calls** malloc
- `snprintf` :55 [lab] — **calls** __builtin_va_end, __builtin_va_start · **takes address** snprintf::(lambda at /home/runner/work/Minespclone/Minespclone/engine/simulator.cpp:55:131)::operator() · **called by** finishTallMetaRecovery, getMetaFilePath, readSavedWorldMeta, regionstore::compactOneRegion, regionstore::path, regionstore::worldDir, saveCompactionProgress, saveFullWorldStateToFlashImpl, saveMapBuildVisitor, saveProgressRefresh, writeSavedWorldMetaAtomic
- `PlatformFile::close` :56 [lab] — **calls** hostClose · **called by** platformFileClose
- `PlatformFile::operator bool` :56 [lab] — **called by** inspectSavedWorldMeta, regionstore::append, regionstore::compact, regionstore::dirtyLookup, regionstore::indexDirty, regionstore::segment::OpenRead::~OpenRead, regionstore::segment::checkpoint, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `PlatformFile::read` :56 [lab] — **calls** hostRead · **called by** platformFileRead
- `PlatformFile::seek` :56 [lab] — **calls** PlatformFile::size · **called by** platformFileSeek
- `PlatformFile::size` :56 [lab] — **calls** hostSize · **called by** PlatformFile::seek, platformFileSize, platformOpen
- `PlatformFile::truncate` :56 [lab] — **calls** hostTruncate · **called by** platformFileTruncate
- `PlatformFile::write` :56 [lab] — **calls** hostWrite · **called by** platformFileWrite
- `platformOpen` :57 [lab] — **calls** PlatformFile::PlatformFile, PlatformFile::size, hostOpen · **called by** inspectSavedWorldMeta, regionstore::append, regionstore::compact, regionstore::dirtyLookup, regionstore::indexDirty, regionstore::segment::OpenRead::OpenRead, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `platformFileRead` :58 [lab] — **calls** PlatformFile::read · **called by** inspectSavedWorldMeta, regionstore::indexDirty, regionstore::readRecord, regionstore::segment::checkpoint, regionstore::segment::tail, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, writeSavedWorldMetaAtomic
- `platformFileWrite` :59 [lab] — **calls** PlatformFile::write · **called by** regionstore::append, regionstore::compact, regionstore::segment::prepareAppend, regionstore::segment::writeCheckpoint, writeSavedWorldMetaAtomic
- `platformFileSize` :60 [lab] — **calls** PlatformFile::size · **called by** inspectSavedWorldMeta, regionstore::append, regionstore::indexDirty, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `platformFileSeek` :61 [lab] — **calls** PlatformFile::seek · **called by** regionstore::dirtyLookup, regionstore::segment::checkpoint, regionstore::snapshotLookup, regionstore::snapshotMapStatuses
- `platformFileTruncate` :62 [lab] — **calls** PlatformFile::truncate · **called by** regionstore::append
- `platformFileClose` :63 [lab] — **calls** PlatformFile::close · **called by** inspectSavedWorldMeta, regionstore::append, regionstore::dirtyLookup, regionstore::indexDirty, regionstore::segment::OpenRead::~OpenRead, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `platformFinishWrite` :64 [lab] — **calls** hostClose · **called by** regionstore::append, regionstore::compact, writeSavedWorldMetaAtomic
- `platformExists` :65 [lab] — **calls** hostExists · **called by** deleteSavedWorldSlot, finishTallMetaRecovery, inspectSavedWorldMeta, readSavedWorldMeta, refreshSavedWorldFlag, regionstore::baseLookup, regionstore::compact, regionstore::indexDirty, regionstore::mapFileStatuses, regionstore::scanDetailedImpl, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `platformMkdir` :66 [lab] — **called by** saveFullWorldStateToFlashImpl, saveOneDirtySubChunk
- `platformRemoveDirectory` :67 [lab] — **calls** hostRemove · **called by** deleteSavedWorldSlot
- `platformRemove` :68 [lab] — **calls** hostExists, hostRemove · **called by** readSavedWorldMeta, regionstore::compact, writeSavedWorldMetaAtomic
- `platformRename` :69 [lab] — **calls** hostRename · **called by** finishTallMetaRecovery, readSavedWorldMeta, regionstore::compact, writeSavedWorldMetaAtomic
- `platformNextDirty` :70 [lab] — **calls** hostNextDirty
- `platformVisitRegionFiles` :73 [lab] — **calls** hostRegionFileAt · **indirect** via platformVisitRegionFiles::visit · **called by** regionstore::compactWorld, regionstore::dirtyRegionCount, regionstore::nextDirtyNearest, saveFullWorldStateToFlashImpl, saveProgressRefresh
- `platformSaveUiBegin` :76 [lab] — **called by** saveFullWorldStateToFlashImpl
- `platformSaveUiProgress` :77 [lab] — **called by** saveCompactionProgress, saveFullWorldStateToFlashImpl, saveProgressDraw, saveProgressRefresh
- `platformSaveUiClearMap` :78 [lab] — **called by** saveProgressRefresh
- `platformSaveUiPaintRect` :79 [lab] — **called by** saveProgressPaintChunkColumn
- `platformSaveUiReset` :80 [lab] — **called by** saveFullWorldStateToFlashImpl
- `platformFreeHeap` :81 [lab] — **reads** arena, used · **called by** evictFarthestSubChunk, regionstore::compactWorld, resetPoolAndGrid, worldFreeHeap, worldPrintChunksStatus, worldStallNote
- `platformMicros` :82 [lab] — **calls** hostMicros · **called by** evictFarthestSubChunk, evictForLoad, flashguard::probe, labAnalyzeRaw, labChunk, loadSubChunkResultImpl, regionstore::scanDetailed, renderPlaneSweepAoS, renderPlaneSweepSoA, saveOneDirtySubChunk, shiftWorldRing, update3DChunkStreaming, update3DChunkStreamingImpl, verifyPendingSave, worldCommitGenerated
- `platformYield` :83 [lab] — **called by** generateSubchunk, generateTrees, regionstore::append, regionstore::compact, regionstore::compactOneRegion, regionstore::indexDirty, regionstore::segment::tail, regionstore::snapshotMapStatuses, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep, saveCompactionProgress, saveFullWorldStateToFlashImpl, saveMapBuildVisitor, saveOneDirtySubChunk, sweepColumn, update3DChunkStreamingImpl, worldPreloadSpawnArea, writeSavedWorldMetaAtomic
- `millis` :86 [lab] — **calls** hostMicros · **called by** saveEnterFlashFull, saveFlashGate, saveOneDirtySubChunk, worldHandleConsoleCommand, worldNowMs
- `fabsf` :87 [lab] — **calls** __builtin_fabsf · **called by** worldPlayerProtectionBounds
- `isfinite` :88 [lab] — **calls** __builtin_isfinite · **called by** worldHandleConsoleCommand
- `BrowserSerialShim::printf` :89 [lab] — **called by** resReport, worldPoolDiagReport, worldStallNote, worldStallReport
- `Serial` :90 (global) [lab] — **read by** resReport, worldPoolDiagReport, worldStallNote, worldStallReport
- `sscanf` :92 [lab] — **calls** __builtin_va_end, __builtin_va_start · **called by** worldHandleConsoleCommand
- `platformSavePollCancel` :107 [lab] — **called by** saveCompactionProgress, saveFullWorldStateToFlashImpl, saveMapBuildVisitor, saveShouldStopCompaction
- `platformReadByte` :108 [lab] — **called by** labNativeDiagnostic, labTexture, outputModeName, styleBlockColor, texelCacheSlow, texelRead
- `platformReadWord` :109 [lab] — **called by** cloudCell, cloudShade, cloudSkyRow, reciprocalNoDiv
- `labConsoleLog` :110 (global) [lab] — **read by** labConsoleRead, labLogChar · **written by** labConsoleClear, labLogChar
- `labConsoleLogLen` :111 (global) [lab] — **read by** labLogChar · **written by** labConsoleClear, labLogChar
- `labLogChar` :112 [lab] — **reads** labConsoleLog, labConsoleLogLen · **writes** labConsoleLog, labConsoleLogLen · **called by** labLogText, platformLog
- `labLogText` :113 [lab] — **calls** labLogChar · **called by** platformLog
- `platformLog` :114 [lab] — **calls** __builtin_va_end, __builtin_va_start, labLogChar, labLogText · **called by** 26: continueSavedWorld, evictFarthestSubChunk, evictForLoad, initNewWorld, loadSubChunkResultImpl, readSavedWorldMeta, releaseWorldMemoryAfterSave, resGuardSyncFor, resetPoolAndGrid, saveEnterFlashFull, saveFlashGate, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, texelCacheApply, verifyPendingSave, worldCommitGenerated, worldHandleConsoleCommand, worldHeapLowWarn, worldLogRegionAccess, worldLogSlotEvent, worldPreloadSpawnArea, worldPreloadSpawnWithRetry, worldPrintChunksStatus, worldPrintCommandHelp, ... (query for all)
- `framebuffer` :127 (global) [lab] — **read by** labNativeDiagnostic, labPixels, labRender, platformPixels
- `platformBeginPixels` :128 [lab] — **called by** renderPixels
- `platformEndPixels` :128 [lab] — **called by** renderPixelsClose
- `platformPixels` :129 [lab] — **calls** memcpy · **reads** framebuffer · **called by** renderPixels
- `rayEvents` :132 (global) [lab] — **read by** labDiagnostic, labRayEvent, labRayEvents, occupancyColor
- `rayCapture` :133 (global) [lab] — **read by** labCount, labRayEvent, renderPlaneSweepAoS, renderPlaneSweepSoA, traceRaySpecialized · **written by** labTraceRay
- `rayCount` :133 (global) [lab] — **read by** labDiagnostic, labRayEvent, labTraceRay, occupancyColor · **written by** labRayEvent, labTraceRay
- `labRayEvent` :134 [lab] — **calls** LabRayEvent::operator= · **reads** rayCapture, rayCount, rayEvents · **writes** rayCount · **takes address** LabRayEvent::operator= · **called by** traceRaySpecialized
- `rayHitAxis` :135 (global) [lab] — **read by** labDiagnostic, occupancyColor, traceRaySpecialized · **written by** labTraceRay
- `rayStepsUsed` :135 (global) [lab] — **read by** labTraceRay, metricValue, traceRaySpecialized · **written by** labTraceRay
- `rayCounters` :139 (global) [lab] — **read by** labCount, labDiagnostic, labRayCounters, labTraceRay, metricValue · **written by** labCount
- `rayTexturePal` :140 (global) [lab] — **read by** labDiagnostic, traceRaySpecialized
- `nativeRays` :145 (global) [lab] — **read by** labCount, labDiagnostic, labNativeDiagnostic, labNativeHit, labPlaneTraceSlice, labSweepTraceCounters, labSweepTraceSlice, labSweepTraceSteps, labSweepWord, renderFaceWireframe, renderHSweepCacheRate, renderHorizontalSweep, renderLocalNormalMap, renderNormalMap, renderPlaneSweepAoS, renderPlaneSweepSoA, renderWireframe, sweepColumn, wireDepth · **written by** labCount, sweepColumn
- `nativeActive` :146 (global) [lab] — **read by** labCount, labNativeHit, labSweepPending, labSweepWord, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderVerticalSweep, sweepColumn, traceRaySpecialized · **written by** labNativeDiagnostic, labPlaneTraceSlice, labSweepTraceSlice
- `nativeColumn` :146 (global) [lab] — **read by** labSweepWord, renderVerticalSweep, sweepColumn, sweepTraceBegin, sweepTraceEnd, sweepTraceEvent, sweepTraceSlot, sweepTraceWord
- `nativeIndex` :146 (global) [lab] — **read by** labCount, planeTraceDepth, planeTraceEvent, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA
- `labCount` :147 [lab] — **reads** nativeActive, nativeIndex, nativeRays, rayCapture, rayCounters · **writes** nativeRays, rayCounters · **called by** hddaChunkEmptySize, hddaEmptySize, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, traceRaySpecialized
- `labSweepWord` :153 [lab] — **calls** __builtin_ctz · **reads** nativeActive, nativeColumn, nativeRays · **called by** labSweepPending, sweepColumn
- `labSweepPending` :154 [lab] — **calls** labSweepWord · **reads** nativeActive · **called by** sweepColumn
- `labNativeHit` :158 [lab] — **reads** nativeActive, nativeRays · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn
- `sweepTrace` :165 (global) [lab] — **read by** labSweepTraceEvents, planeTraceEvent, sweepTraceEvent
- `sweepTraceDepth` :166 (global) [lab] — **read by** labPlaneTraceSlice, labSweepTraceDepth, labSweepTraceSlice · **written by** planeTraceDepth, sweepTraceEnd
- `sweepTraceInfo` :166 (global) [lab] — **read by** labPlaneTraceSlice, labSweepTraceInfo, labSweepTraceSlice, planeTraceRow, sweepTraceBegin · **written by** labPlaneTraceSlice, labSweepTraceSlice
- `sweepTraceN` :166 (global) [lab] — **read by** labPlaneTraceSlice, labSweepTraceCount, labSweepTraceSlice, planeTraceEvent, sweepTraceEvent · **written by** planeTraceEvent, sweepTraceEvent
- `sweepTraceOverflow` :166 (global) [lab] — **read by** labPlaneTraceSlice, labSweepTraceOverflow, labSweepTraceSlice · **written by** planeTraceEvent, sweepTraceEvent
- `diagnosticPixels` :167 (global) [lab] — **read by** labDiagnostic, labNativeDiagnostic, renderWireframe · **written by** finishDistance, labDiagnostic, labNativeDiagnostic, planeTraceEvent, renderFaceWireframe, renderHSweepCacheRate, renderLocalNormalMap, renderNormalMap, renderVisitRGB, renderWireframe, sweepTraceWord
- `wireCapture` :168 (global) [lab] — **read by** planeTraceEvent, sweepTraceWord · **written by** labNativeDiagnostic
- `voxelKey` :171 [lab] — **called by** labDiagnostic, planeTraceEvent, sweepTraceWord
- `sweepTraceAxis` :172 (global) [lab] — **read by** renderVerticalSweep, sweepTraceBegin, sweepTraceEnd, sweepTraceEndWord, sweepTraceEvent, sweepTraceSlot, sweepTraceWord · **written by** labSweepTraceSlice
- `sweepTraceIndex` :172 (global) [lab] — **read by** renderVerticalSweep, sweepTraceBegin, sweepTraceEnd, sweepTraceEvent, sweepTraceSlot · **written by** labSweepTraceSlice
- `sweepTraceSlot` :173 [lab] — **reads** nativeColumn, sweepTraceAxis, sweepTraceIndex · **called by** sweepTraceBegin, sweepTraceEnd, sweepTraceEvent
- `sweepTraceBegin` :174 [lab] — **calls** sweepTraceSlot · **reads** nativeColumn, sweepTraceAxis, sweepTraceIndex, sweepTraceInfo · **called by** sweepColumn
- `sweepTraceEvent` :179 [lab] — **calls** SweepTraceEvent::operator=, sweepTraceSlot · **reads** nativeColumn, sweepTrace, sweepTraceAxis, sweepTraceIndex, sweepTraceN · **writes** sweepTraceN, sweepTraceOverflow · **takes address** SweepTraceEvent::operator= · **called by** sweepColumn, sweepTraceWord
- `sweepTraceEnd` :184 [lab] — **calls** sweepTraceSlot · **reads** nativeColumn, sweepTraceAxis, sweepTraceIndex · **writes** sweepTraceDepth · **called by** sweepColumn, sweepTraceEndWord
- `sweepTraceWord` :192 [lab] — **calls** __builtin_ctz, sweepTraceEvent, voxelKey · **reads** nativeColumn, sweepTraceAxis, wireCapture · **writes** diagnosticPixels · **called by** sweepColumn
- `sweepTraceEndWord` :193 [lab] — **calls** sweepTraceEnd · **reads** sweepTraceAxis · **called by** sweepColumn
- `planeTraceAxis` :197 (global) [lab] — **read by** planeTraceDepth, planeTraceEvent, planeTraceRow, planeTraceSlot · **written by** labPlaneTraceSlice
- `planeTraceIndex` :197 (global) [lab] — **read by** planeTraceRow, planeTraceSlot · **written by** labPlaneTraceSlice
- `planeTraceSlot` :198 [lab] — **reads** planeTraceAxis, planeTraceIndex · **called by** planeTraceDepth, planeTraceEvent, planeTraceRow
- `planeTraceRow` :199 [lab] — **calls** planeTraceSlot · **reads** planeTraceAxis, planeTraceIndex, sweepTraceInfo · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `planeTraceEvent` :204 [lab] — **calls** SweepTraceEvent::operator=, planeTraceSlot, voxelKey · **reads** nativeIndex, planeTraceAxis, sweepTrace, sweepTraceN, wireCapture · **writes** diagnosticPixels, sweepTraceN, sweepTraceOverflow · **takes address** SweepTraceEvent::operator= · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `planeTraceDepth` :209 [lab] — **calls** planeTraceSlot · **reads** nativeIndex, planeTraceAxis · **writes** sweepTraceDepth · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `window_arena` :218 (global) [lab] — **read by** browserWindowAllocate, browserWindowFree
- `guard_arena` :222 (global) [lab] — **read by** browserGuardAllocate, browserGuardFree
- `guard_used` :223 (global) [lab] — **read by** browserGuardAllocate · **written by** browserGuardAllocate, browserGuardFree
- `browserGuardAllocate` :224 [lab] — **reads** guard_arena, guard_used · **writes** guard_used · **called by** resGuardAllocate
- `browserGuardFree` :228 [lab] — **reads** guard_arena · **writes** guard_used · **called by** resGuardFree
- `window_used` :229 (global) [lab] — **read by** browserWindowAllocate · **written by** browserWindowAllocate, browserWindowFree
- `browserWindowAllocate` :230 [lab] — **reads** window_arena, window_used · **writes** window_used · **called by** worldAllocateWindow
- `browserWindowFree` :235 [lab] — **reads** window_arena · **writes** window_used · **called by** worldFreeWindow
- `fromBits` :239 [lab] — **calls** memcpy
- `labSpaceWasDown` :241 (global) [lab] — **read by** labStepAnalog · **written by** labInit, labScene, labStepAnalog
- `labHaveSpacePress` :242 (global) [lab] — **read by** labStepAnalog · **written by** labInit, labScene, labStepAnalog
- `labLastSpacePressMs` :243 (global) [lab] — **read by** labStepAnalog · **written by** labInit, labScene, labStepAnalog
- `labInit` :244 [lab] — **calls** initTexturesAndPalette, setDefaultConfig · **writes** fs_ready, generatorVersion, labHaveSpacePress, labLastSpacePressMs, labSpaceWasDown
- `nextPreset` :245 (global) [lab] — **read by** labScene · **written by** labPreset
- `nextHeight` :246 (global) [lab] — **read by** labScene · **written by** labSetWorldHeight
- `labActiveWorldHeight` :247 [lab] — **reads** active_world_h
- `labSetWorldHeight` :248 [lab] — **calls** validWorldHeight · **writes** nextHeight
- `nextSeed` :249 (global) [lab] — **read by** labScene · **written by** labSeed
- `nextGenerator` :250 (global) [lab] — **read by** labScene · **written by** labSeed
- `labSeed` :251 [lab] — **writes** nextGenerator, nextSeed
- `labWorldSeed` :252 [lab] — **reads** worldSeed
- `labGenerator` :253 [lab] — **reads** generatorVersion
- `labActivePreset` :254 [lab] — **reads** cfg
- `labScene` :255 [lab] — **calls** applyWorldPreset, continueSavedWorld, initNewWorld, validPresetVersion, worldWindowBytes · **reads** cfg, nextGenerator, nextHeight, nextPreset, nextSeed · **writes** cfg, generatorVersion, labHaveSpacePress, labLastSpacePressMs, labSpaceWasDown, worldSeed
- `labPlayerMode` :256 [lab] — **reads** player
- `labSetPlayerMode` :257 [lab] — **reads** player · **writes** player
- `labPreset` :258 [lab] — **writes** nextPreset
- `labRender` :259 [lab] — **calls** engineRenderViewport, memset, preparePlaneLanes, validPlaneWidth · **reads** cfg, cubeHistogram, framebuffer, prof · **writes** bench_active, bench_warmup, lcd_interlace_phase, plane_width, renderer_mode, vertical_sweep · **takes address** prof · **called by** labNativeDiagnostic
- `labPixels` :260 [lab] — **reads** framebuffer
- `labProfile` :261 [lab] — **takes address** prof
- `labHistogram` :262 [lab] — **takes address** cubeHistogram
- `mapPreset` :265 (global) [lab] — **read by** applyMapPreset, labChunk · **written by** labMapPreset
- `mapGround` :266 (global) [lab] — **read by** applyMapPreset · **written by** labMapConfig, labMapPreset
- `mapWater` :266 (global) [lab] — **read by** applyMapPreset · **written by** labMapConfig, labMapPreset
- `mapHeight` :267 (global) [lab] — **read by** applyMapPreset, labChunk, labStoredChunk, labVolumeField · **written by** labMapHeight
- `labMapHeight` :268 [lab] — **calls** validWorldHeight · **writes** mapHeight
- `applyMapPreset` :269 [lab] — **calls** applyWorldPreset · **reads** mapGround, mapHeight, mapPreset, mapWater · **writes** cfg · **called by** labChunk, labMapField, labVolumeField
- `mapSeed` :270 (global) [lab] — **read by** labChunk, labMapField, labRiverDistance, labVolumeField · **written by** labMapSeed
- `mapGenerator` :271 (global) [lab] — **read by** labChunk, labMapField, labRiverDistance, labVolumeField · **written by** labMapSeed
- `labMapSeed` :272 [lab] — **writes** mapGenerator, mapSeed
- `labMapPreset` :273 [lab] — **writes** mapGround, mapPreset, mapWater
- `labMapConfig` :274 [lab] — **writes** mapGround, mapWater
- `mapStats` :275 (global) [lab] — **read by** labAnalyzeRaw, labChunk · **written by** labAnalyzeRaw, labChunk
- `mapEncoded` :276 (global) [lab] — **read by** labAnalyzeRaw, labChunk, labChunkEncoded
- `mapRaw` :276 (global) [lab] — **read by** labAnalyzeRaw, labChunk, labChunkPixels, labStoredChunk
- `labChunk` :277 [lab] — **calls** EngineConfig::EngineConfig, EngineConfig::operator=, applyMapPreset, generateSubchunk, platformMicros, subchunkGetVoxel, subchunkSetVoxelRaw, validPresetVersion, voxelcodec::decode, voxelcodec::encode, voxelcodec::get · **reads** cfg, generatorVersion, mapEncoded, mapGenerator, mapHeight, mapPreset, mapRaw, mapSeed, mapStats, worldSeed · **writes** generatorVersion, mapStats, worldSeed · **takes address** EngineConfig::operator=
- `labChunkEncoded` :285 [lab] — **reads** mapEncoded
- `labChunkPixels` :286 [lab] — **reads** mapRaw
- `labStoredChunk` :289 [lab] — **calls** regionstore::Record::Record, regionstore::decode, regionstore::key, regionstore::latest, regionstore::path, regionstore::variant · **reads** mapHeight, mapRaw
- `labAnalyzeRaw` :295 [lab] — **calls** platformMicros, voxelcodec::decode, voxelcodec::encode, voxelcodec::get · **reads** mapEncoded, mapRaw, mapStats · **writes** mapStats
- `labStorageTest` :304 [lab] — **calls** memset, regionstore::append, regionstore::compact, regionstore::scan
- `labMapField` :311 [lab] — **calls** EngineConfig::EngineConfig, EngineConfig::operator=, applyMapPreset, beachSuitability, climateAt, coastInfluence, continentalness, desertSuitability, fieldSeed, generatorWaterLevel, moisture, noise2, riverAvailability, riverDistance, ruggedness, shoreType, temperature, terrainHeight, treeDensity · **reads** cfg, generatorVersion, mapGenerator, mapSeed, worldSeed · **writes** generatorVersion, worldSeed · **takes address** EngineConfig::operator=
- `labVolumeField` :312 [lab] — **calls** EngineConfig::EngineConfig, EngineConfig::operator=, applyMapPreset, fieldSeed, noise3, noiseCell, terrainCave, terrainHeight, terrainLavaChamber, terrainLavaMaterial · **reads** cfg, generatorVersion, mapGenerator, mapHeight, mapSeed, worldSeed · **writes** generatorVersion, worldSeed · **takes address** EngineConfig::operator= · **indirect** via terrainLavaChamber ( noiseCell ( x , 8 ) * 8 , noiseCell ( z
- `labRiverDistance` :313 [lab] — **calls** riverDistance · **reads** generatorVersion, mapGenerator, mapSeed, worldSeed · **writes** generatorVersion, worldSeed
- `rayInfo` :316 (global) [lab] — **read by** entryAxis, labDiagnostic, labRayInfo, occupancyColor · **written by** labTraceRay
- `diagnosticBatch` :317 (global) [lab] — **read by** labTraceRay · **written by** labDiagnostic
- `labRayInfo` :318 [lab] — **reads** rayInfo
- `labRayCounters` :319 [lab] — **reads** rayCounters
- `labRayEvents` :320 [lab] — **reads** rayEvents
- `labTraceRay` :321 [lab] — **calls** cloudFrameSetup, cloudRayT, cloudsActive, cosf, memset, rayAxisDelta, rayAxisStart, rebuildRenderYBounds, sinf, traceRaySpecialized · **reads** cfg, diagnosticBatch, player, rayCount, rayCounters, rayStepsUsed, renderer_mode, subchunk_pool · **writes** cloud_row_t, rayCapture, rayCount, rayHitAxis, rayInfo, rayStepsUsed, renderer_mode · **called by** labDiagnostic
- `labStepAnalog` :340 [lab] — **calls** engineStepPhysics, floorf, hostMicros · **reads** labHaveSpacePress, labLastSpacePressMs, labSpaceWasDown, player, subchunk_pool · **writes** labHaveSpacePress, labLastSpacePressMs, labSpaceWasDown, player, vertical_sweep · **called by** labStep
- `labStep` :364 [lab] — **calls** labStepAnalog
- `labCommandInput` :365 (global) [lab] — **read by** labCommandBuffer, labCommandRun
- `labCommandBuffer` :366 [lab] — **reads** labCommandInput
- `labCommandPathCount` :367 [lab] — no calls or globals
- `labCommandPath` :368 [lab] — no calls or globals
- `labCommandRun` :369 [lab] — **calls** strncpy, worldHandleConsoleCommand · **reads** labCommandInput, subchunk_pool
- `labConsoleRead` :373 [lab] — **reads** labConsoleLog
- `labConsoleClear` :374 [lab] — **writes** labConsoleLog, labConsoleLogLen
- `labBlock` :375 [lab] — **reads** player · **writes** player
- `labLimits` :378 [lab] — **calls** floorf, resetPoolAndGrid, saveFullWorldStateToFlash, update3DChunkStreaming, worldWindowBytes · **reads** active_cols_xz, active_pool_slots, active_sub_y, active_world_h, browserPoolSlots, player, stream_offset_x, stream_offset_z, subchunk_pool · **writes** browserPoolSlots, cfg, player, ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z
- `labLimitInfo` :393 [lab] — **calls** poolFreeCount · **reads** active_cols_xz, active_pool_slots, browserPoolSlots, cfg
- `chunkInspectHeader` :404 (global) [lab] — **read by** labChunkInspect
- `chunkInspectRam` :414 (global) [lab] — **read by** labChunkInspect · **address taken by** labChunkInspectRam
- `labChunkInspectRam` :415 [lab] — **takes address** chunkInspectRam
- `labChunkInspectRamWords` :416 [lab] — no calls or globals
- `chunkInspectCells` :417 (global) [lab] — **read by** labChunkInspectCells · **written by** labChunkInspect
- `chunkInspectCell` :418 [lab] — **calls** chunkBinaryTag, chunkDirty, chunkExtended, chunkFailByte, chunkInline, chunkLocal, chunkNonempty, chunkSubChunkResidency, getRingColumn, resFirstUnknownAt · **called by** labChunkInspect
- `labChunkInspectCells` :436 [lab] — **reads** chunkInspectCells
- `chunkInspectVoxels` :439 (global) [lab] — **read by** labChunkVoxels · **written by** labChunkVoxels
- `labChunkVoxels` :440 [lab] — **calls** chunkNonempty, chunkSubChunkResidency, chunkVoxel, getRingColumn · **reads** active_cols_xz, active_sub_y, chunkInspectVoxels, subchunk_pool · **writes** chunkInspectVoxels
- `labChunkInspect` :447 [lab] — **calls** ChunkInspectRam::operator=, chunkInspectCell, memcpy, memset, poolFreeCount, poolFreeHalves, poolSplitSlots, worldWindowBytes · **reads** active_cols_xz, active_pool_slots, active_sub_y, active_world_h, allocated_pool_capacity, chunkInspectHeader, chunkInspectRam, player, pool_halves_used, res_guard_bytes, small_used, stream_offset_x, stream_offset_z, subchunk_pool, used, world_chunks_frozen, world_fail_count, world_window_capacity · **writes** chunkInspectCells · **takes address** ChunkInspectRam::operator=
- `labRenderOptions` :479 [lab] — **writes** cfg
- `labRenderOption` :480 [lab] — **reads** cfg
- `labHSweepCache` :482 [lab] — **calls** hsSetHostCacheMode · **reads** hsHostCacheMode
- `labPlaneCache` :483 [lab] — **calls** memset · **reads** planeEdgeHistory, planeHostCacheMode · **writes** planeHostCacheMode
- `labSkyNight` :492 [lab] — **calls** setSkyNight · **reads** sky_night_mode
- `labSkyClouds` :493 [lab] — **reads** sky_cloud_mode · **writes** sky_cloud_mode
- `labResFeatures` :496 [lab] — **reads** res_features, stream_order_view, unknown_fog, world_binary_pool_enabled, world_inline_pool_enabled · **writes** res_features, stream_order_view, unknown_fog, world_binary_pool_enabled, world_inline_pool_enabled
- `labSaveScene` :504 [lab] — **calls** saveFullWorldStateToFlash · **reads** subchunk_pool
- `labSweepTraceSlice` :506 [lab] — **calls** cosf, memset, renderVerticalSweep, sinf, validPlaneWidth · **reads** active_world_h, cfg, nativeRays, plane_width, player, subchunk_pool, sweepTraceDepth, sweepTraceInfo, sweepTraceN, sweepTraceOverflow · **writes** cfg, nativeActive, plane_width, sweepTraceAxis, sweepTraceIndex, sweepTraceInfo
- `labPlaneTraceSlice` :517 [lab] — **calls** engineRenderViewport, memset, preparePlaneLanes, validPlaneWidth · **reads** active_world_h, cfg, lcd_interlace_phase, nativeRays, plane_width, renderer_mode, subchunk_pool, sweepTraceDepth, sweepTraceInfo, sweepTraceN, sweepTraceOverflow, vertical_sweep · **writes** cfg, lcd_interlace_phase, nativeActive, planeTraceAxis, planeTraceIndex, plane_width, renderer_mode, sweepTraceInfo, vertical_sweep
- `labSweepTraceInfo` :529 [lab] — **reads** sweepTraceInfo
- `labSweepTraceEvents` :530 [lab] — **reads** sweepTrace
- `labSweepTraceCount` :531 [lab] — **reads** sweepTraceN
- `labSweepTraceDepth` :532 [lab] — **reads** sweepTraceDepth
- `labSweepTraceOverflow` :533 [lab] — **reads** sweepTraceOverflow
- `labSweepTraceCounters` :534 [lab] — **reads** nativeRays
- `labSweepTraceSteps` :535 [lab] — **reads** nativeRays
- `labTexture` :538 [lab] — **calls** AtlasTable::ptr, platformReadByte, rgb565 · **reads** base_rgb
- `metricPixels` :540 (global) [lab] — **read by** finishDistance, labDiagnostic, labMetricPixels, labNativeDiagnostic · **written by** labDiagnostic, labNativeDiagnostic, renderHSweepCacheRate
- `visitRGBCounts` :541 (global) [lab] — **read by** labDiagnostic, labNativeDiagnostic, renderVisitRGB · **written by** renderHSweepCacheRate · **address taken by** labVisitRGBCounts
- `labVisitRGBCounts` :542 [lab] — **takes address** visitRGBCounts
- `rgba` :544 [lab] — **called by** diagnosticShade, finishDistance, fog888, heatColor, hierarchyRGB, labDiagnostic, labNativeDiagnostic, localNormalMapColor, normalMapColor, palette888, renderHSweepCacheRate, renderVisitRGB, sky888, wireColor
- `red8` :545 [lab] — **called by** fog888, hierarchyRGB
- `green8` :546 [lab] — **called by** fog888, hierarchyRGB
- `blue8` :547 [lab] — **called by** fog888, hierarchyRGB
- `palette888` :548 [lab] — **calls** rgba · **reads** base_rgb · **called by** diagnosticFlatTexture, sky888
- `sky888` :549 [lab] — **calls** nightSkyColor, palette888, rgba · **reads** sky_night_mode · **called by** fog888, labDiagnostic, labNativeDiagnostic
- `fog888` :550 [lab] — **calls** blue8, green8, red8, rgba, sky888 · **reads** cfg · **called by** diagnosticFlatTexture, diagnosticShade
- `metricHistogram` :556 (global) [lab] — **read by** finishDistance, labDiagnostic, labMetricHistogram, labNativeDiagnostic, renderHSweepCacheRate, renderVisitRGB · **written by** finishDistance, labDiagnostic, labNativeDiagnostic, renderHSweepCacheRate
- `metricSummary` :556 (global) [lab] — **read by** labDiagnostic, labMetricSummary, labNativeDiagnostic, renderVisitRGB · **written by** finishDistance, labDiagnostic, labNativeDiagnostic, renderHSweepCacheRate, renderVisitRGB
- `labMetricPixels` :557 [lab] — **reads** metricPixels
- `labMetricSummary` :558 [lab] — **reads** metricSummary
- `labMetricHistogram` :559 [lab] — **reads** metricHistogram
- `metricFor` :560 [lab] — **called by** labNativeDiagnostic, metricValue
- `metricValue` :562 [lab] — **calls** metricFor · **reads** rayCounters, rayStepsUsed · **called by** labDiagnostic
- `heatColor` :567 [lab] — **calls** rgba · **called by** finishDistance, labDiagnostic, labNativeDiagnostic
- `diagnosticShade` :570 [lab] — **calls** fog888, rgba · **reads** cfg · **called by** labDiagnostic, labNativeDiagnostic, occupancyColor
- `diagnosticFlatTexture` :575 [lab] — **calls** fog888, palette888 · **reads** cfg · **called by** labDiagnostic, labNativeDiagnostic
- `diagnosticCache` :578 (global) [lab] — **read by** labDiagnostic, representative
- `representative` :579 [lab] — **calls** worldGetVoxel · **reads** active_world_d, active_world_h, active_world_w, diagnosticCache · **called by** occupancyColor
- `entryAxis` :586 [lab] — **reads** rayInfo · **called by** occupancyColor
- `occupancyColor` :593 [lab] — **calls** diagnosticShade, entryAxis, representative · **reads** rayCount, rayEvents, rayHitAxis, rayInfo · **called by** hierarchyRGB, labDiagnostic
- `hierarchyRGB` :600 [lab] — **calls** blue8, green8, occupancyColor, red8, rgba · **called by** labDiagnostic
- `renderVisitRGB` :607 [lab] — **calls** abs, memset, rgba · **reads** cfg, metricHistogram, metricSummary, visitRGBCounts · **writes** diagnosticPixels, metricSummary · **called by** labDiagnostic, labNativeDiagnostic
- `wirePlane` :620 [lab] — **called by** renderWireframe
- `wireColor` :626 [lab] — **calls** rgba, sqrtf · **reads** cfg · **called by** renderFaceWireframe, renderWireframe
- `wireDepth` :635 [lab] — **calls** sqrtf · **reads** nativeRays · **called by** renderWireframe
- `renderWireframe` :636 [lab] — **calls** abs, wireColor, wireDepth, wirePlane · **reads** cfg, diagnosticPixels, nativeRays · **writes** diagnosticPixels · **called by** labDiagnostic, labNativeDiagnostic
- `faceWireEdge` :650 [lab] — **called by** renderFaceWireframe
- `normalMapColor` :656 [lab] — **calls** rgba · **called by** renderNormalMap
- `renderNormalMap` :665 [lab] — **calls** abs, normalMapColor · **reads** cfg, nativeRays · **writes** diagnosticPixels · **called by** labDiagnostic, labNativeDiagnostic
- `localNormalMapColor` :674 [lab] — **calls** __builtin_fabsf, cosf, rgba, sinf · **reads** player · **called by** renderLocalNormalMap
- `renderLocalNormalMap` :699 [lab] — **calls** abs, localNormalMapColor · **reads** cfg, nativeRays · **writes** diagnosticPixels · **called by** labDiagnostic, labNativeDiagnostic
- `renderFaceWireframe` :706 [lab] — **calls** abs, faceWireEdge, wireColor · **reads** cfg, nativeRays · **writes** diagnosticPixels · **called by** labDiagnostic, labNativeDiagnostic
- `distanceSample` :714 [lab] — **calls** sqrtf · **called by** labDiagnostic, labNativeDiagnostic
- `finishDistance` :719 [lab] — **calls** abs, heatColor, memset, rgba · **reads** cfg, metricHistogram, metricPixels · **writes** diagnosticPixels, metricHistogram, metricSummary · **called by** labDiagnostic, labNativeDiagnostic
- `labDiagnostic` :728 [lab] — **calls** 26: NativeRay::operator=, abs, diagnosticFlatTexture, diagnosticShade, distanceSample, finishDistance, heatColor, hierarchyRGB, labTraceRay, memcpy, memset, metricValue, occupancyColor, rebuildRenderYBounds, renderFaceWireframe, renderLocalNormalMap, renderNormalMap, renderVisitRGB, renderWireframe, resFrameBegin, resFrameEnd, rgba, sky888, sqrtf, ... (query for all) · **reads** cfg, diagnosticCache, diagnosticPixels, metricHistogram, metricPixels, metricSummary, nativeRays, rayCount, rayCounters, rayEvents, rayHitAxis, rayInfo, rayTexturePal, renderer_mode, visitRGBCounts · **writes** diagnosticBatch, diagnosticPixels, metricHistogram, metricPixels, metricSummary, renderer_mode · **takes address** NativeRay::operator= · **called by** labNativeDiagnostic
- `renderHSweepCacheRate` :772 [lab] — **calls** rgba · **reads** metricHistogram, nativeRays · **writes** diagnosticPixels, metricHistogram, metricPixels, metricSummary, visitRGBCounts · **called by** labNativeDiagnostic
- `labNativeDiagnostic` :795 [lab] — **calls** AtlasTable::ptr, abs, diagnosticFlatTexture, diagnosticShade, distanceSample, finishDistance, heatColor, labDiagnostic, labRender, memcpy, memset, metricFor, platformReadByte, renderFaceWireframe, renderHSweepCacheRate, renderLocalNormalMap, renderNormalMap, renderVisitRGB, renderWireframe, rgba, sky888, skyColor, sqrtf, validPlaneWidth · **reads** cfg, diagnosticPixels, framebuffer, metricHistogram, metricPixels, metricSummary, nativeRays, visitRGBCounts · **writes** diagnosticPixels, metricHistogram, metricPixels, metricSummary, nativeActive, wireCapture

## `firmware/minespclone/src/app/device_app.h` · 6 `#if` ranges not taken

- `splash_start_ms` :7 (global) [device,esp8266] — **read by** appLoop · **written by** appSetup
- `appSetup` :25 [device,esp8266] — **calls** 35: MinespcloneDiag::beginBoot, MinespcloneDiag::setStage, MockEsp::getFreeHeap, MockLittleFS::begin, MockSerial::begin, NosdkESP::getFreeHeap, NosdkLittleFS::begin, NosdkSerial::begin, delay, displayDetect, displayHasOled, displayHasTft, displayOledOnly, displayReclaimOledPins, drawSplashScreen, initTexturesAndPalette, initWifiAndWebSocket, lgfx::LGFX_Device::fillScreen, lgfx::LGFX_Device::init, lgfx::LGFX_Device::setRotation, lgfx::LGFX_Device::setSwapBytes, lgfx::v1::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::init, lgfx::v1::LGFX_Device::setRotation, ... (query for all) · **reads** ESP, LittleFS, Serial, lcd, usb_host_enabled, ws_ctrl · **writes** app_state, fs_ready, output_on_oled, splash_start_ms, usb_host_enabled · **called by** setup
- `cameraFloatBits` :114 [device,esp8266] — **called by** handleCameraCommand
- `cameraBitsFloat` :115 [device,esp8266] — **called by** handleCameraCommand
- `clearCameraInput` :116 [device,esp8266] — **calls** millis · **writes** player, ws_ctrl · **called by** handleCameraCommand
- `handleCameraCommand` :121 [device,esp8266] — **calls** AsyncWebSocket::textAll, BenchCamera::BenchCamera, RayHit::operator=, String::String, cameraBitsFloat, cameraFloatBits, chunkColumnDirty, clearCameraInput, getRingColumn, releasePlaneLanes, resetPoolAndGrid, snprintf_P, update3DChunkStreaming · **reads** active_cols_xz, active_sub_y, active_world_d, active_world_h, active_world_w, app_state, bench_active, bench_hold, camera_command, camera_request, cfg, generatorVersion, player, stream_offset_x, stream_offset_z, worldSeed, ws_server · **writes** camera_command, camera_hold, lcd_interlace_phase, player, ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z · **takes address** RayHit::operator= · **called by** appLoop
- `appLoop` :173 [device,esp8266] — **calls** 57: AsyncWebSocket::cleanupClients, AsyncWebSocket::textAll, BenchRequest::BenchRequest, MinespcloneDiag::recordAdminHeapSnapshot, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::recordSplashHeapSnapshot, MinespcloneDiag::setContStackProbeActive, MinespcloneDiag::setStage, MinespcloneDiag::setStageQuiet, MinespcloneDiag::stageForAppState, MinespcloneDiag::trackAppState, MockEsp::getFreeContStack, MockEsp::getFreeHeap, MockEsp::resetFreeContStack, MockSerial::available, MockSerial::printf_P, MockSerial::read, NosdkESP::getFreeContStack, NosdkESP::getFreeHeap, NosdkESP::resetFreeContStack, NosdkSerial::available, NosdkSerial::read, Print::printf_P, broadcastTelemetry, ... (query for all) · **reads** 31: ESP, Serial, app_state, bench_active, bench_begin, bench_cancel, bench_duration, bench_frames, bench_hold, bench_hold_since, bench_id, bench_render_failed, bench_render_us, bench_request, bench_requested, bench_warmup, camera_hold, cfg, files_log_flush_req, menu_console_dirty, menu_dirty, menu_status_dirty, plane_width, renderer_mode, ... (query for all) · **writes** app_state, bench_active, bench_begin, bench_cancel, bench_duration, bench_frames, bench_hold, bench_hold_since, bench_id, bench_render_failed, bench_render_us, bench_requested, bench_warmup, camera_hold, files_log_flush_req, lcd_interlace_phase, menu_cursor, menu_dirty, menu_sync_req, requested_renderer, requested_stats_toggle, requested_sweep_width, sweep_diagnostics, ws_ctrl · **called by** loop

## `firmware/minespclone/src/app/device_diagnostics.h`

- `MinespcloneDiag::contStackProbeScratch` :260 (global) [device,esp8266] — **read by** MinespcloneDiag::recordContStackProbe
- `MinespcloneDiag::contStackProbeActive` :264 (global) [device,esp8266] — **read by** MinespcloneDiag::ContStackProbeScope::ContStackProbeScope · **written by** MinespcloneDiag::ContStackProbeScope::ContStackProbeScope, MinespcloneDiag::ContStackProbeScope::~ContStackProbeScope, MinespcloneDiag::setContStackProbeActive
- `MinespcloneDiag::setContStackProbeActive` :267 [device,esp8266] — **writes** MinespcloneDiag::contStackProbeActive · **called by** appLoop
- `MinespcloneDiag::ContStackProbeScope::ContStackProbeScope` :273 [device,esp8266] — **calls** MinespcloneDiag::getCurrentStage, MinespcloneDiag::setStageQuiet · **reads** MinespcloneDiag::contStackProbeActive · **writes** MinespcloneDiag::contStackProbeActive · **called by** regionstore::compact, regionstore::compactOneRegion, regionstore::compactWorld, saveFullWorldStateToFlashImpl, stopWorldFromMenu
- `MinespcloneDiag::ContStackProbeScope::~ContStackProbeScope` :279 [device,esp8266] — **writes** MinespcloneDiag::contStackProbeActive
- `MinespcloneDiag::ContStackProbeScope::measuresStack` :285 [device,esp8266] — **called by** regionstore::compact, regionstore::compactOneRegion, regionstore::compactWorld, saveFullWorldStateToFlashImpl, stopWorldFromMenu
- `MinespcloneDiag::ContStackProbeScope::complete` :286 [device,esp8266] — **calls** MinespcloneDiag::setStageQuiet · **called by** regionstore::compact, regionstore::compactOneRegion, regionstore::compactWorld, saveFullWorldStateToFlashImpl, stopWorldFromMenu
- `MinespcloneDiag::boot_id` :289 (global) [device,esp8266] — **read by** MinespcloneDiag::beginBoot, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::recordAdminHeapSnapshot, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::recordSplashHeapSnapshot, MinespcloneDiag::storeStage, custom_crash_callback · **written by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::current_stage` :290 (global) [device,esp8266] — **read by** MinespcloneDiag::getCurrentStage, MinespcloneDiag::storeStage, custom_crash_callback · **written by** MinespcloneDiag::beginBoot, MinespcloneDiag::storeStage
- `MinespcloneDiag::last_logged_stage` :294 (global) [device,esp8266] — **read by** MinespcloneDiag::storeStage · **written by** MinespcloneDiag::storeStage
- `MinespcloneDiag::storage_context` :295 (global) [device,esp8266] — **read by** MinespcloneDiag::beginStorageOperation, MinespcloneDiag::getStorageContext · **written by** MinespcloneDiag::setStorageContext
- `MinespcloneDiag::storage_sequence` :296 (global) [device,esp8266] — **read by** MinespcloneDiag::beginStorageOperation · **written by** MinespcloneDiag::beginStorageOperation
- `MinespcloneDiag::active_storage_record` :297 (global) [device,esp8266] — **read by** MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MinespcloneDiag::writeStorageOperationRecord · **written by** MinespcloneDiag::endStorageOperation, MinespcloneDiag::writeStorageOperationRecord · **address taken by** MinespcloneDiag::writeStorageOperationRecord
- `MinespcloneDiag::checksumWords` :304 [device,esp8266] — **called by** MinespcloneDiag::readBreadcrumb, MinespcloneDiag::readContStackSnapshot, MinespcloneDiag::readCrashRecord, MinespcloneDiag::readHeapSnapshotAt, MinespcloneDiag::readStorageOperationRecord, MinespcloneDiag::recordAdminHeapSnapshot, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::recordSplashHeapSnapshot, MinespcloneDiag::storeStage, MinespcloneDiag::writeStorageOperationRecord, custom_crash_callback
- `MinespcloneDiag::stageNameP` :317 [device,esp8266] — **called by** MinespcloneDiag::stageName
- `MinespcloneDiag::stageName` :429 [device,esp8266] — **calls** MinespcloneDiag::stageNameP, platformFlashCopy · **called by** MinespcloneDiag::beginBoot, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::storeStage
- `MinespcloneDiag::storageOperationNameP` :435 [device,esp8266] — **called by** MinespcloneDiag::storageOperationName
- `MinespcloneDiag::storageOperationName` :456 [device,esp8266] — **calls** MinespcloneDiag::storageOperationNameP, platformFlashCopy · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::storageContextNameP` :462 [device,esp8266] — **called by** MinespcloneDiag::storageContextName
- `MinespcloneDiag::storageContextName` :487 [device,esp8266] — **calls** MinespcloneDiag::storageContextNameP, platformFlashCopy · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::storagePathHash` :493 [device,esp8266] — **called by** MinespcloneDiag::beginStorageOperation
- `MinespcloneDiag::setStorageContext` :500 — **writes** MinespcloneDiag::storage_context · **called by** regionstore::append, regionstore::compact, saveFullWorldStateToFlashImpl, writeSavedWorldMetaAtomic
- `MinespcloneDiag::getStorageContext` :501 — **reads** MinespcloneDiag::storage_context
- `MinespcloneDiag::writeStorageOperationRecord` :503 [device,esp8266] — **calls** MinespcloneDiag::checksumWords, MockEsp::rtcUserMemoryWrite, NosdkESP::rtcUserMemoryWrite · **reads** ESP, MinespcloneDiag::active_storage_record · **writes** MinespcloneDiag::active_storage_record · **takes address** MinespcloneDiag::active_storage_record · **called by** MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation
- `MinespcloneDiag::beginStorageOperation` :512 — **calls** MinespcloneDiag::StorageOperationRecord::operator=, MinespcloneDiag::storagePathHash, MinespcloneDiag::writeStorageOperationRecord, micros, millis · **reads** MinespcloneDiag::active_storage_record, MinespcloneDiag::boot_id, MinespcloneDiag::storage_context, MinespcloneDiag::storage_sequence · **writes** MinespcloneDiag::storage_sequence · **takes address** MinespcloneDiag::StorageOperationRecord::operator= · **called by** platformExists, platformFileClose, platformFileFlush, platformFileRead, platformFileSeek, platformFileSize, platformFileTruncate, platformFileWrite, platformMkdir, platformNextDirty, platformOpen, platformRemove, platformRemoveDirectory, platformRename, platformVisitRegionFiles
- `MinespcloneDiag::endStorageOperation` :537 — **calls** MinespcloneDiag::writeStorageOperationRecord, micros · **reads** MinespcloneDiag::active_storage_record · **writes** MinespcloneDiag::active_storage_record · **called by** platformExists, platformFileClose, platformFileFlush, platformFileRead, platformFileSeek, platformFileSize, platformFileTruncate, platformFileWrite, platformMkdir, platformNextDirty, platformOpen, platformRemove, platformRemoveDirectory, platformRename, platformVisitRegionFiles
- `MinespcloneDiag::readStorageOperationRecord` :545 [device,esp8266] — **calls** MinespcloneDiag::checksumWords, MockEsp::rtcUserMemoryRead, NosdkESP::rtcUserMemoryRead · **reads** ESP · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::readBreadcrumb` :554 [device,esp8266] — **calls** MinespcloneDiag::checksumWords, MockEsp::rtcUserMemoryRead, NosdkESP::rtcUserMemoryRead · **reads** ESP · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::readCrashRecord` :562 [device,esp8266] — **calls** MinespcloneDiag::checksumWords, MockEsp::rtcUserMemoryRead, NosdkESP::rtcUserMemoryRead · **reads** ESP · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::readHeapSnapshotAt` :573 [device,esp8266] — **calls** MinespcloneDiag::checksumWords, MockEsp::rtcUserMemoryRead, NosdkESP::rtcUserMemoryRead · **reads** ESP · **called by** MinespcloneDiag::readAdminPostHeapSnapshot, MinespcloneDiag::readAdminPreHeapSnapshot, MinespcloneDiag::readHeapSnapshot
- `MinespcloneDiag::readHeapSnapshot` :581 [device,esp8266] — **calls** MinespcloneDiag::readHeapSnapshotAt · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::readAdminPreHeapSnapshot` :585 [device,esp8266] — **calls** MinespcloneDiag::readHeapSnapshotAt · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::readAdminPostHeapSnapshot` :589 [device,esp8266] — **calls** MinespcloneDiag::readHeapSnapshotAt · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::readContStackSnapshot` :593 [device,esp8266] — **calls** MinespcloneDiag::checksumWords, MockEsp::rtcUserMemoryRead, NosdkESP::rtcUserMemoryRead · **reads** ESP · **called by** MinespcloneDiag::beginBoot
- `MinespcloneDiag::contStackProbeIndex` :600 [device,esp8266] — **called by** MinespcloneDiag::recordContStackProbe
- `MinespcloneDiag::recordContStackProbe` :611 — **calls** MinespcloneDiag::checksumWords, MinespcloneDiag::contStackProbeIndex, MinespcloneDiag::stageName, MockEsp::rtcUserMemoryWrite, MockSerial::printf_P, NosdkESP::rtcUserMemoryWrite, Print::printf_P, logAllowed, millis · **reads** ESP, MinespcloneDiag::boot_id, MinespcloneDiag::contStackProbeScratch, Serial · **called by** appLoop, loop_end, regionstore::compact, regionstore::compactOneRegion, regionstore::compactWorld, saveFullWorldStateToFlashImpl, stopWorldFromMenu
- `MinespcloneDiag::recordSplashHeapSnapshot` :659 — **calls** MinespcloneDiag::HeapSnapshot::HeapSnapshot, MinespcloneDiag::checksumWords, MockEsp::getFreeHeap, MockEsp::getMaxFreeBlockSize, MockEsp::rtcUserMemoryWrite, NosdkESP::getFreeHeap, NosdkESP::getMaxFreeBlockSize, NosdkESP::rtcUserMemoryWrite, millis · **reads** ESP, MinespcloneDiag::boot_id · **called by** appLoop
- `MinespcloneDiag::recordAdminHeapSnapshot` :693 — **calls** MinespcloneDiag::HeapSnapshot::HeapSnapshot, MinespcloneDiag::checksumWords, MockEsp::getFreeHeap, MockEsp::getMaxFreeBlockSize, MockEsp::rtcUserMemoryWrite, NosdkESP::getFreeHeap, NosdkESP::getMaxFreeBlockSize, NosdkESP::rtcUserMemoryWrite, millis · **reads** ESP, MinespcloneDiag::boot_id · **called by** appLoop, serviceAdmin
- `MinespcloneDiag::storeStage` :721 [device,esp8266] — **calls** MinespcloneDiag::Breadcrumb::Breadcrumb, MinespcloneDiag::checksumWords, MinespcloneDiag::stageName, MockEsp::rtcUserMemoryWrite, MockSerial::printf_P, NosdkESP::rtcUserMemoryWrite, Print::printf_P, logAllowed · **reads** ESP, MinespcloneDiag::boot_id, MinespcloneDiag::current_stage, MinespcloneDiag::last_logged_stage, Serial · **writes** MinespcloneDiag::current_stage, MinespcloneDiag::last_logged_stage · **called by** MinespcloneDiag::setStage, MinespcloneDiag::setStageQuiet
- `MinespcloneDiag::setStage` :741 — **calls** MinespcloneDiag::storeStage · **called by** MinespcloneDiag::beginBoot, MinespcloneDiag::trackAppState, appLoop, appSetup, applyWifiConfig, initWifiAndWebSocket
- `MinespcloneDiag::setStageQuiet` :742 — **calls** MinespcloneDiag::storeStage · **called by** MinespcloneDiag::ContStackProbeScope::ContStackProbeScope, MinespcloneDiag::ContStackProbeScope::complete, appLoop, engineRenderViewport, loop_end, menuRenderDiagFinish, menuTftHeader, renderMenuPageTft, renderMenuScreenTft, serviceAdmin
- `MinespcloneDiag::getCurrentStage` :743 — **reads** MinespcloneDiag::current_stage · **called by** MinespcloneDiag::ContStackProbeScope::ContStackProbeScope
- `MinespcloneDiag::stageForAppState` :745 — **called by** MinespcloneDiag::trackAppState, appLoop
- `MinespcloneDiag::trackAppState` :768 — **calls** MinespcloneDiag::setStage, MinespcloneDiag::stageForAppState · **called by** appLoop
- `MinespcloneDiag::beginBoot` :775 — **calls** 32: MinespcloneDiag::Breadcrumb::Breadcrumb, MinespcloneDiag::ContStackSnapshot::ContStackSnapshot, MinespcloneDiag::CrashRecord::CrashRecord, MinespcloneDiag::HeapSnapshot::HeapSnapshot, MinespcloneDiag::StorageOperationRecord::StorageOperationRecord, MinespcloneDiag::readAdminPostHeapSnapshot, MinespcloneDiag::readAdminPreHeapSnapshot, MinespcloneDiag::readBreadcrumb, MinespcloneDiag::readContStackSnapshot, MinespcloneDiag::readCrashRecord, MinespcloneDiag::readHeapSnapshot, MinespcloneDiag::readStorageOperationRecord, MinespcloneDiag::setStage, MinespcloneDiag::stageName, MinespcloneDiag::storageContextName, MinespcloneDiag::storageOperationName, MockEsp::getCpuFreqMHz, MockEsp::getFlashChipSpeed, MockEsp::getResetInfo, MockEsp::getResetReason, MockSerial::printf_P, MockSerial::println, NosdkESP::getCpuFreqMHz, NosdkESP::getFlashChipSpeed, ... (query for all) · **reads** ESP, MinespcloneDiag::boot_id, Serial · **writes** MinespcloneDiag::boot_id, MinespcloneDiag::current_stage · **called by** appSetup
- `custom_crash_callback` :892 [device,esp8266] — **calls** MinespcloneDiag::CrashRecord::CrashRecord, MinespcloneDiag::checksumWords, MockEsp::rtcUserMemoryWrite, NosdkESP::rtcUserMemoryWrite · **reads** ESP, MinespcloneDiag::boot_id, MinespcloneDiag::current_stage

## `firmware/minespclone/src/app/device_platform.h` · 30 `#if` ranges not taken

- `platformHeapTraceP` :31 [device,esp8266] — **calls** MockEsp::getFreeHeap, MockEsp::getMaxFreeBlockSize, MockSerial::printf_P, NosdkESP::getFreeHeap, NosdkESP::getMaxFreeBlockSize, Print::printf_P, logAllowed, platformFlashCopy · **reads** ESP, Serial · **called by** appSetup, applyWifiConfig, initWifiAndWebSocket, loadConfig, netPortalApply
- `MinespcloneSSD1306Panel::framebuffer` :137 [device,esp8266] — **called by** LGFX_SSD1306::framebuffer
- `LGFX_SSD1306::configure` :145 [device,esp8266] — **calls** lgfx::Bus_I2C::config, lgfx::Panel_SSD1306::setBus, lgfx::v1::Bus_I2C::config, lgfx::v1::panel::Panel_SSD1306::setBus · **called by** platformBeginSsd1306Menu
- `LGFX_SSD1306::LGFX_SSD1306` :152 [device,esp8266] — **calls** lgfx::Bus_I2C::config, lgfx::LGFX_Device::setPanel, lgfx::Panel_SSD1306::config, lgfx::Panel_SSD1306::setBus, lgfx::v1::Bus_I2C::config, lgfx::v1::LGFX_Device::setPanel, lgfx::v1::panel::Panel_SSD1306::config, lgfx::v1::panel::Panel_SSD1306::setBus
- `LGFX_SSD1306::framebuffer` :181 [device,esp8266] — **calls** MinespcloneSSD1306Panel::framebuffer · **called by** oledMenuAttachPanel, oledMenuReattach, platformOledDirectProbe
- `LGFX_SSD1306::setI2cHz` :184 [device,esp8266] — **calls** lgfx::Bus_I2C::config, lgfx::v1::Bus_I2C::config · **called by** oled2::sessionStart, oled2::sessionStop
- `oled` :187 (global) [device,esp8266] — **read by** oled2::i2cCommands, oled2::present, oled2::sessionStart, oled2::sessionStop, oledMenuAttachPanel, oledMenuReattach, platformBeginSsd1306Menu, platformOledDirectProbe, platformPresentOledMenu, platformSsd1306Clean · **address taken by** oledMenuAttachPanel
- `oled_ready` :188 (global) [device,esp8266] — **read by** drawSplashScreen, oled2::sessionStart, platformBeginSsd1306Menu, platformPresentOledMenu, renderMenuScreen, wifiCaretBlinkTick · **written by** platformBeginSsd1306Menu
- `display_probe_hook` :194 (global) [device,esp8266] — **read by** displayI2cProbe, displayI2cRecover
- `displayI2cProbe` :195 [device,esp8266] — **calls** delayMicroseconds, digitalRead, digitalWrite, pinMode · **reads** display_probe_hook · **takes address** displayI2cProbe::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/device_platform.h:198:18)::operator(), displayI2cProbe::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/device_platform.h:199:14)::operator(), displayI2cProbe::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/device_platform.h:200:20)::operator() · **indirect** via display_probe_hook · **called by** displayFindOled, oled2::panelAcks
- `displayI2cRecover` :220 [device,esp8266] — **calls** delayMicroseconds, digitalRead, digitalWrite, pinMode · **reads** display_probe_hook · **takes address** displayI2cRecover::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/device_platform.h:224:18)::operator(), displayI2cRecover::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/device_platform.h:225:14)::operator() · **called by** oled2::panelAcks, platformBeginSsd1306Menu
- `displayFindOled` :236 [device,esp8266] — **calls** displayI2cProbe · **writes** display_oled_addr, display_oled_scl, display_oled_sda · **called by** displayDetect
- `displayUsePins` :243 [device,esp8266] — **writes** display_oled_addr, display_oled_scl, display_oled_sda, display_wiring
- `displayReclaimOledPins` :251 [device,esp8266] — **calls** displayHasOled, displayHasTft, pinMode · **reads** display_oled_scl, display_oled_sda · **called by** appSetup
- `displayRestoreSerialRx` :263 [device,esp8266] — **called by** displayDetect
- `displayDetect` :271 [device,esp8266] — **calls** MockSerial::printf_P, Print::printf_P, digitalWrite, displayFindOled, displayModeName, displayOled2BitCapable, displayOledI2sCapable, displayRestoreSerialRx, logAllowed, pinMode, snprintf_P · **reads** Serial, display_oled_addr, display_oled_scl, display_oled_sda, display_wiring · **writes** display_mode, display_wiring · **called by** appSetup
- `platformOledMenuDrawPixel` :310 [device,esp8266] — **calls** lgfx::LGFX_Device::drawPixel, lgfx::v1::LGFX_Device::drawPixel
- `platformOledMenuClear` :319 [device,esp8266] — **calls** lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::fillScreen
- `platformOledDirectProbe` :325 [device,esp8266] — **calls** LGFX_SSD1306::framebuffer, lgfx::LGFX_Device::drawPixel, lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::drawPixel, lgfx::v1::LGFX_Device::fillScreen · **reads** oled · **called by** oledMenuAttachPanel
- `platformSsd1306Clean` :343 [device,esp8266] — **calls** lgfx::LGFX_Device::endWrite, lgfx::LGFX_Device::getBrightness, lgfx::LGFX_Device::setBrightness, lgfx::LGFX_Device::startWrite, lgfx::LGFX_Device::writeCommand, lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::getBrightness, lgfx::v1::LGFX_Device::setBrightness, lgfx::v1::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::writeCommand, memcpy_P · **reads** oled · **called by** platformBeginSsd1306Menu
- `platformBeginSsd1306Menu` :352 [device,esp8266] — **calls** LGFX_SSD1306::configure, MockSerial::println, Print::println, displayI2cRecover, lgfx::LGFX_Device::display, lgfx::LGFX_Device::fillScreen, lgfx::LGFX_Device::init, lgfx::LGFX_Device::setAutoDisplay, lgfx::LGFX_Device::setRotation, lgfx::v1::LGFX_Device::display, lgfx::v1::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::init, lgfx::v1::LGFX_Device::setAutoDisplay, lgfx::v1::LGFX_Device::setRotation, platformSsd1306Clean · **reads** Serial, display_oled_addr, display_oled_scl, display_oled_sda, oled, oled_ready · **writes** oled_ready · **called by** oledMenuAttachPanel, oledMenuReattach
- `platformPresentOledMenu` :369 [device,esp8266] — **calls** lgfx::LGFX_Device::display, lgfx::v1::LGFX_Device::display · **reads** oled, oled_ready · **called by** oledMenuPresent
- `LGFX_ESP8266_ST7735::LGFX_ESP8266_ST7735` :384 [device,esp8266] — **calls** lgfx::Bus_SPI::config, lgfx::LGFX_Device::setPanel, lgfx::Panel_ST7735S::config, lgfx::Panel_ST7735S::setBus, lgfx::v1::Bus_SPI::config, lgfx::v1::LGFX_Device::setPanel, lgfx::v1::panel::Panel_ST7735::config, lgfx::v1::panel::Panel_ST7735::setBus
- `lcd` :423 (global) [device,esp8266] — **read by** 34: appSetup, convStackTft, drawSplashScreen, maNwStart, main, memViewDrawBodyTft, memViewDrawMenuTft, menuAboutSpriteTft, menuFontBeginTft, menuFontEndTft, menuFontPixelTft, menuLogRenderSavedFile, menuRenderConsole, menuTftHeader, platformBeginPixels, platformEndPixels, platformLcdPixels, platformSaveUiBegin, platformSaveUiClearMap, platformSaveUiPaintRect, renderLcdWorld, renderMenuPageTft, renderMenuScreenTft, renderServerStatsDisplay, ... (query for all)
- `platformOpen` :455 [device,esp8266] — **calls** File::File, File::operator bool, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MockLittleFS::open, NosdkLittleFS::open · **reads** LittleFS · **called by** inspectSavedWorldMeta, regionstore::append, regionstore::compact, regionstore::dirtyLookup, regionstore::indexDirty, regionstore::segment::OpenRead::OpenRead, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `platformFileWrite` :467 [device,esp8266] — **calls** File::write, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation · **called by** regionstore::append, regionstore::compact, regionstore::segment::prepareAppend, regionstore::segment::writeCheckpoint, writeSavedWorldMetaAtomic
- `platformFileRead` :473 [device,esp8266] — **calls** File::read, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation · **called by** inspectSavedWorldMeta, regionstore::indexDirty, regionstore::readRecord, regionstore::segment::checkpoint, regionstore::segment::tail, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, writeSavedWorldMetaAtomic
- `platformFileSize` :485 [device,esp8266] — **calls** File::size, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation · **called by** inspectSavedWorldMeta, regionstore::append, regionstore::indexDirty, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `platformFileTruncate` :491 [device,esp8266] — **calls** File::truncate, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation · **called by** regionstore::append
- `platformFileSeek` :504 [device,esp8266] — **calls** File::seek, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation · **called by** regionstore::dirtyLookup, regionstore::segment::checkpoint, regionstore::snapshotLookup, regionstore::snapshotMapStatuses
- `platformFileFlush` :510 [device,esp8266] — **calls** File::flush, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation · **called by** platformFinishWrite
- `platformFileClose` :515 [device,esp8266] — **calls** File::close, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation · **called by** inspectSavedWorldMeta, platformFinishWrite, regionstore::append, regionstore::dirtyLookup, regionstore::indexDirty, regionstore::segment::OpenRead::~OpenRead, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `platformFinishWrite` :520 [device,esp8266] — **calls** platformFileClose, platformFileFlush · **called by** regionstore::append, regionstore::compact, writeSavedWorldMetaAtomic
- `platformExists` :525 [device,esp8266] — **calls** MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MockLittleFS::exists, NosdkLittleFS::exists · **reads** LittleFS · **called by** deleteSavedWorldSlot, finishTallMetaRecovery, inspectSavedWorldMeta, readSavedWorldMeta, refreshSavedWorldFlag, regionstore::baseLookup, regionstore::compact, regionstore::indexDirty, regionstore::mapFileStatuses, regionstore::scanDetailedImpl, regionstore::snapshotLookup, regionstore::snapshotMapStatuses, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, startWorldFromMenu, worldRegionFileBytes, writeSavedWorldMetaAtomic
- `platformMkdir` :531 [device,esp8266] — **calls** MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MockLittleFS::mkdir, NosdkLittleFS::mkdir · **reads** LittleFS · **called by** saveFullWorldStateToFlashImpl, saveOneDirtySubChunk
- `platformRemoveDirectory` :536 [device,esp8266] — **calls** Dir::fileName, Dir::next, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MockLittleFS::openDir, MockLittleFS::remove, MockLittleFS::rmdir, NosdkLittleFS::openDir, NosdkLittleFS::remove, NosdkLittleFS::rmdir, String::String, String::c_str, String::operator const char *, String::operator+ · **reads** LittleFS · **takes address** String::operator+ · **called by** deleteSavedWorldSlot
- `platformRemove` :568 [device,esp8266] — **calls** MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MockLittleFS::remove, NosdkLittleFS::remove · **reads** LittleFS · **called by** readSavedWorldMeta, regionstore::compact, writeSavedWorldMetaAtomic
- `platformRename` :574 [device,esp8266] — **calls** MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MockLittleFS::rename, NosdkLittleFS::rename · **reads** LittleFS · **called by** finishTallMetaRecovery, readSavedWorldMeta, regionstore::compact, writeSavedWorldMetaAtomic
- `platformNextDirty` :580 [device,esp8266] — **calls** Dir::fileName, Dir::next, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MockLittleFS::openDir, NosdkLittleFS::openDir, String::String, String::c_str, String::endsWith, String::length, String::operator+, String::operator+=, String::operator=, String::remove, String::startsWith · **reads** LittleFS · **takes address** String::operator+, String::operator+=, String::operator=
- `platformVisitRegionFiles` :603 [device,esp8266] — **calls** Dir::fileName, Dir::next, MinespcloneDiag::beginStorageOperation, MinespcloneDiag::endStorageOperation, MockLittleFS::openDir, NosdkLittleFS::openDir, String::String, String::c_str, String::endsWith, String::lastIndexOf, String::operator+, String::startsWith, String::substring, platformYield · **reads** LittleFS · **takes address** String::operator+ · **indirect** via platformVisitRegionFiles::visit · **called by** regionstore::compactWorld, regionstore::dirtyRegionCount, regionstore::nextDirtyNearest, saveFullWorldStateToFlashImpl, saveProgressRefresh
- `platformFreeHeap` :625 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap · **reads** ESP · **called by** evictFarthestSubChunk, logconv::choosePx1, memDiagSample, memDiagTrack, menuLogSelectionHint, menuLogStartSession, menuPoolCapacity, menuPoolHint, menuPx1Hint, px1bench::openRun, px1bench::stepSource, regionstore::compactWorld, resetPoolAndGrid, worldFreeHeap, worldPrintChunksStatus, worldStallNote
- `platformMaxFreeBlock` :627 [device,esp8266] — **calls** MockEsp::getMaxFreeBlockSize, NosdkESP::getMaxFreeBlockSize · **reads** ESP · **called by** memDiagSample, viewDeviceResolution
- `platformHeapFragPct` :634 [device,esp8266] — **calls** MockEsp::getHeapFragmentation, NosdkESP::getHeapFragmentation · **reads** ESP · **called by** memDiagSample
- `_data_start` :645 (global) [esp8266] — **read by** platformDramStatic
- `_heap_start` :645 (global) [esp8266] — **read by** platformDramStatic, platformHeapTotal
- `_text_end` :645 (global) [esp8266] — **read by** platformIramUsed
- `_text_start` :645 (global) [esp8266] — **read by** platformIramUsed
- `platformIramUsed` :647 [device,esp8266] — **reads** _text_end, _text_start · **called by** memViewBuild
- `platformIramTotal` :656 [device,esp8266] — **called by** memViewBuild
- `platformDramStatic` :663 [device,esp8266] — **reads** _data_start, _heap_start · **called by** memViewBuild
- `platformDramTotal` :672 [device,esp8266] — **called by** memViewBuild
- `platformHeapTotal` :673 [device,esp8266] — **reads** _heap_start · **called by** memViewBuild
- `platformFlashChipSize` :682 [device,esp8266] — **calls** MockEsp::getFlashChipRealSize, NosdkESP::getFlashChipRealSize · **reads** ESP · **called by** memViewBuild
- `platformFreeStack` :689 [device,esp8266] — **calls** MockEsp::getFreeContStack, NosdkESP::getFreeContStack · **reads** ESP · **called by** memDiagSample
- `platformMicros` :696 [device,esp8266] — **calls** micros · **called by** evictFarthestSubChunk, evictForLoad, flashguard::probe, loadSubChunkResultImpl, logconv::service, menuLogPx1Drain, px1bench::encodeAndWrite, px1bench::endRun, px1bench::service, px1bench::stepRun, px1bench::stepSource, px1bench::stepVerify, px1bench::timedWrite, regionstore::scanDetailed, renderOledWorld, saveOneDirtySubChunk, shiftWorldRing, update3DChunkStreaming, update3DChunkStreamingImpl, verifyPendingSave, worldCommitGenerated
- `platformYield` :700 [device,esp8266] — **calls** esp_yield · **called by** 29: appLoop, filesCopyFile, filesRemoveTree, generateSubchunk, generateTrees, menuFontEndTft, platformVisitRegionFiles, px1bench::stepRun, px1bench::stepSource, px1bench::stepVerify, regionstore::append, regionstore::compact, regionstore::compactOneRegion, regionstore::indexDirty, regionstore::segment::tail, regionstore::snapshotMapStatuses, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep, saveCompactionProgress, saveFullWorldStateToFlashImpl, saveMapBuildVisitor, ... (query for all)
- `platformSavePollCancel` :709 [device,esp8266] — **calls** MockSerial::available, MockSerial::read, NosdkSerial::available, NosdkSerial::read · **reads** Serial · **called by** saveCompactionProgress, saveFullWorldStateToFlashImpl, saveMapBuildVisitor, saveShouldStopCompaction
- `platformReadByte` :717 [device,esp8266] — **calls** pgm_read_byte · **called by** deviceOledScreens::ditherPixelMode, deviceOledScreens::greyThreshold, outputModeName, styleBlockColor, texelCacheSlow, texelRead
- `platformReadWord` :718 [device,esp8266] — **calls** pgm_read_dword · **called by** cloudCell, cloudShade, cloudSkyRow, reciprocalNoDiv
- `platformLcdPixels` :733 [device,esp8266] — **calls** lgfx::LGFX_Device::setWindow, lgfx::LGFX_Device::writePixels, lgfx::v1::LGFX_Device::setWindow, lgfx::v1::LGFX_Device::writePixels · **reads** lcd · **called by** platformPixels
- `platformBeginPixels` :741 [device,esp8266] — **calls** lgfx::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::startWrite · **reads** lcd, output_on_oled · **called by** renderPixels
- `platformEndPixels` :742 [device,esp8266] — **calls** lgfx::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::endWrite · **reads** lcd, output_on_oled · **called by** renderPixelsClose
- `platformPixels` :743 [device,esp8266] — **calls** oledGameplayPixels, platformLcdPixels · **reads** output_on_oled · **called by** renderPixels

## `firmware/minespclone/src/app/device_scheduler_diagnostics.h`

- `loop_end` :10 [device,esp8266] — **calls** MinespcloneDiag::recordContStackProbe, MinespcloneDiag::setStageQuiet, MockEsp::getFreeContStack, MockEsp::resetFreeContStack, NosdkESP::getFreeContStack, NosdkESP::resetFreeContStack, run_scheduled_functions, run_scheduled_recurrent_functions · **reads** ESP

## `firmware/minespclone/src/app/device_session.h`

- `camera_request` :38 (global) [device,esp8266] — **read by** handleCameraCommand, onAsyncWsEvent
- `camera_command` :39 (global) [device,esp8266] — **read by** handleCameraCommand · **written by** handleCameraCommand, onAsyncWsEvent
- `camera_hold` :40 (global) [device,esp8266] — **read by** appLoop, dispatchSerialRemotePacket, onAsyncWsEvent, updatePlayer · **written by** appLoop, handleCameraCommand, stopWorldFromMenu
- `app_state` :41 (global) [device,esp8266] — **read by** appLoop, filesWorldRunning, handleCameraCommand, handleMenuAction, menuAssignTftDescriptions, menuBuildItems, menuItemCountForState, menuLeavePage, menuLogSelectionHint, menuTftItemIdForIndex, menuTitleForState, px1bench::service, renderMenuScreenTft, renderOledMenuPage, renderOledSpecialScreen, serviceAdmin, startWorldFromMenu, stopWorldFromMenu, uiTrace, wifiCaretBlinkTick, wifiManagerPollScan · **written by** appLoop, appSetup, maNwStart, main, menuEnterPage, menuLeavePage, startWorldFromMenu, stopWorldFromMenu, updateMenuInput
- `menu_cursor` :42 (global) [device,esp8266] — **read by** handleMenuAction, menuAssignTftDescriptions, menuBuildItems, menuCursorRepeats, menuEnterPage, menuLogSelectionHint, menuO2SettingRow, menuRunDescriptorAction, menuWindowBaseFor, renderMenuPageTft, renderOledMenuPage · **written by** appLoop, handleMenuAction, maEraseCancel, main, menuBuildItems, menuEnterPage, menuEraseAsk, menuLeavePage, menuO2SettingRow, renderMenuPageTft, renderOledMenuPage, stopWorldFromMenu, updateMenuInput, wifiManagerHandleInput
- `menu_dirty` :43 (global) [device,esp8266] — **read by** appLoop, renderMemDiagTft, renderMenuScreen, renderMenuScreenTft, wifiCaretBlinkTick · **written by** 40: appLoop, applyWifiConfig, handleMenuAction, logconv::dismiss, logconv::finish, main, memViewInput, menuEnterPage, menuLeavePage, menuLogOpenSaved, menuOpenAbout, menuOpenMemDiag, menuRedraw, menuStatusSync, oled2::demoExit, oled2::probeStop, oled2::sessionEnd, oledMenuAnimationTick, onAsyncWsEvent, platformLogImpl_P, pollWifiStatusAsync, px1bench::finish, px1bench::reportRun, px1bench::start, ... (query for all)
- `menu_sync_req` :44 (global) [device,esp8266] — **written by** appLoop, applyWifiConfig, handleMenuAction, maNwStart, memViewInput, menuEnterPage, menuLeavePage, menuLogOpenSaved, menuOpenAbout, menuOpenMemDiag, menuRedraw, pollWifiStatusAsync, serviceAdmin, startWorldFromMenu, stopWorldFromMenu, updateMenuInput, wifiManagerBeginPassword, wifiManagerConnectCandidate, wifiManagerHandleInput, wifiManagerKeyboardAction, wifiManagerPollScan, wifiManagerStartScan
- `wifi_ui_page` :47 (global) [device,esp8266] — **read by** handleMenuAction, renderMenuScreenTft, renderOledSpecialScreen, renderOledWifiPage, renderWifiManagerTft, uiTrace, updateMenuInput, wifiCaretBlinkTick, wifiManagerHandleInput, wifiManagerPollScan · **written by** main, menuEnterPage, pollWifiStatusAsync, updateMenuInput, wifiManagerBeginPassword, wifiManagerConnectCandidate, wifiManagerHandleInput, wifiManagerKeyboardAction, wifiManagerStartScan
- `wifi_candidate_ssid` :48 (global) [device,esp8266] — **read by** pollWifiStatusAsync, renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiManagerBeginPassword, wifiManagerConnectCandidate
- `wifi_password_input` :49 (global) [device,esp8266] — **read by** pollWifiStatusAsync, renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiKeyboardType, wifiManagerConnectCandidate, wifiManagerKeyboardAction · **written by** pollWifiStatusAsync, updateMenuInput, wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_candidate_pending` :50 (global) [device,esp8266] — **read by** pollWifiStatusAsync · **written by** pollWifiStatusAsync, wifiManagerConnectCandidate
- `wifi_manager_connect_state` :51 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft · **written by** pollWifiStatusAsync, wifiManagerBeginPassword, wifiManagerConnectCandidate
- `usb_host_enabled` :57 (global) [device,esp8266] — **read by** appSetup, maExUsbHost, saveConfig · **written by** appSetup, loadConfig, maExUsbHost
- `demo_mode` :59 (global) [device,esp8266] — **read by** maExDemoMode, mvExDemoMode, saveConfig, updatePlayer · **written by** loadConfig, maExDemoMode
- `saved_sweep_width` :63 (global) [device,esp8266] — **read by** deviceSelectRenderer, loadConfig, saveConfig · **written by** loadConfig, maRnPacket
- `requested_sweep_width` :64 (global) [device,esp8266] — **read by** appLoop · **written by** appLoop, dispatchSerialRemotePacket, onAsyncWsEvent
- `deviceRendererAllowed` :65 [device,esp8266] — **called by** appLoop, dispatchSerialRemotePacket, onAsyncWsEvent
- `deviceSelectRenderer` :66 [device,esp8266] — **reads** saved_sweep_width, vertical_sweep · **writes** plane_width, renderer_mode, vertical_sweep · **called by** appLoop, loadConfig, maRnRenderer
- `deviceSetSweepWidth` :71 [device,esp8266] — **calls** validPlaneWidth · **reads** vertical_sweep · **writes** plane_width · **called by** appLoop
- `deviceBenchWidthAllowed` :76 [device,esp8266] — **calls** validPlaneWidth · **called by** onAsyncWsEvent
- `deviceRenderViewport` :80 [device,esp8266] — **calls** engineRenderViewport · **reads** render_style, renderer_mode, vertical_sweep · **writes** renderer_mode, vertical_sweep · **called by** oled2::gameBody, renderLcdWorld, renderOledWorld
- `view_selection` :99 (global) [device,esp8266] — **read by** loadConfig, maEnOrder, maEnPool, maNwSize, maRnSteps, maView, menuResFeatureFlip, menuViewHint, menuViewLocked, mvEnPool, mvNwSize, mvRnSteps, mvView, viewDeviceResolution, viewLogWorldAllocation, viewReadConfig, viewRemotePoolAllowed, viewRequestedPool, viewSetRemotePool, viewWriteConfig · **written by** maEnOrder, maEnPool, maNwSize, maRnSteps, menuResFeatureFlip, viewSetRemotePool
- `viewDeviceResolution` :101 [device,esp8266] — **calls** ViewCapabilities::ViewCapabilities, ViewResolution::ViewResolution, ViewValues::ViewValues, activeMaxColsXZ, activeMaxPoolSlots, platformMaxFreeBlock, viewNamedValues, viewResolve, worldFreeHeap, worldPlanViewDistance · **reads** view_selection, world_pool_display_reserve_hook · **indirect** via world_pool_display_reserve_hook · **called by** maView, menuAssignTftDescriptions, menuViewHint, mvEnPool, mvNwSize, mvRnSteps, viewApplyConfig, viewLogWorldAllocation, viewPrepareWorld
- `viewApplyConfig` :119 [device,esp8266] — **calls** viewDeviceResolution · **reads** res_features · **writes** cfg, res_features, stream_order_view · **called by** loadConfig, maNwHeight, menuViewSave, viewPrepareWorld, viewSetRemotePool
- `viewRequestedPool` :128 [device,esp8266] — **reads** view_selection · **called by** serviceAdmin
- `viewRemotePoolAllowed` :131 [device,esp8266] — **reads** view_selection · **called by** serviceAdmin
- `viewSetRemotePool` :134 [device,esp8266] — **calls** viewApplyConfig · **reads** view_selection · **writes** view_selection · **called by** serviceAdmin
- `viewPrepareWorld` :141 [device,esp8266] — **calls** activeMaxPoolSlots, viewApplyConfig, viewDeviceResolution, worldApplyViewDistance · **called by** maNwStart, startWorldFromMenu
- `viewLogWorldAllocation` :151 [device,esp8266] — **calls** platformLogImpl_P, viewDeviceResolution, viewPresetName · **reads** active_cols_xz, active_pool_slots, allocated_pool_capacity, cfg, view_selection · **called by** maNwStart, startWorldFromMenu
- `viewReadConfig` :158 [device,esp8266] — **calls** MockEeprom::read, NosdkEEPROM::read, ViewSelection::operator= · **reads** EEPROM, cfg, res_features, stream_order_view, view_selection · **takes address** ViewSelection::operator= · **called by** loadConfig
- `viewWriteConfig` :179 [device,esp8266] — **calls** MockEeprom::write, NosdkEEPROM::write, ViewValues::ViewValues · **reads** EEPROM, view_selection · **called by** loadConfig, saveConfig
- `loadConfig` :192 [device,esp8266] — **calls** 27: MockEeprom::begin, MockEeprom::commit, MockEeprom::get, MockEeprom::put, MockEeprom::read, MockEeprom::write, NosdkEEPROM::begin, NosdkEEPROM::commit, NosdkEEPROM::get, NosdkEEPROM::put, NosdkEEPROM::read, NosdkEEPROM::write, ViewSelection::operator=, decodeDeviceConfig, deviceSelectRenderer, encodeDeviceConfig, outputModeFromV1, outputModeSelectForDisplay, platformHeapTraceP, readSavedWorldMeta, regionstore::resizeCache, setDefaultConfig, validPlaneWidth, viewApplyConfig, ... (query for all) · **reads** EEPROM, cfg, output_on_oled, res_features, saved_sweep_width, view_selection · **writes** cfg, demo_mode, net_portal_enabled, oled_brightness, oled_invert, output_mode, output_mode_saved_oled, output_mode_saved_tft, res_features, saved_sweep_width, sky_cloud_mode, sky_night_mode, stream_budget_index, stream_order_view, stream_retry_per_tick, stream_steps_per_tick, texel_cache_ways, unknown_fog, usb_host_enabled · **takes address** ViewSelection::operator= · **called by** appSetup
- `saveConfig` :312 — **calls** MockEeprom::commit, MockEeprom::put, MockEeprom::write, NosdkEEPROM::commit, NosdkEEPROM::put, NosdkEEPROM::write, encodeDeviceConfig, regionstore::configuredCache, viewWriteConfig · **reads** EEPROM, cfg, demo_mode, net_portal_enabled, oled_brightness, oled_invert, output_mode, output_mode_saved_oled, output_mode_saved_tft, output_on_oled, renderer_mode, res_features, saved_sweep_width, sky_cloud_mode, sky_night_mode, stream_budget_index, stream_order_view, stream_retry_per_tick, stream_steps_per_tick, texel_cache_ways, unknown_fog, usb_host_enabled · **writes** cfg, output_mode_saved_oled, output_mode_saved_tft · **called by** 30: continueSavedWorld, maDpBright, maDpInterlace, maDpInvert, maDpOutput, maDpSkyTime, maEnBudget, maEnCache, maEnRetry, maEnSteps, maExDemoMode, maExUsbHost, maNwStart, maPlayMode, maPlaySlot, maRnClouds, maRnCross, maRnFog, maRnFov, maRnPacket, maRnRenderer, maRnTexCache, maRnUnknown, maWfPortal, ... (query for all)
- `startWorldFromMenu` :348 [device,esp8266] — **calls** continueSavedWorld, displayHasTft, flashguard::freeBytes, flashguard::probe, flashguard::savesAllowed, initNewWorld, lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::fillScreen, millis, newWorldGeneratorVersion, platformExists, platformLogImpl_P, readSavedWorldMeta, refreshSavedWorldFlag, regionstore::worldDir, saveEnterFlashFull, viewLogWorldAllocation, viewPrepareWorld · **reads** active_pool_slots, app_state, cfg, flashguard::state, fs_ready, lcd, saved_world_exists, subchunk_pool · **writes** app_state, cfg, generatorVersion, menu_sync_req, player, save_flash_full, ws_ctrl · **called by** maPlayContinue, serviceAdmin
- `stopWorldFromMenu` :382 [device,esp8266] — **calls** MinespcloneDiag::ContStackProbeScope::ContStackProbeScope, MinespcloneDiag::ContStackProbeScope::complete, MinespcloneDiag::ContStackProbeScope::measuresStack, MinespcloneDiag::recordContStackProbe, MockEsp::getFreeContStack, MockEsp::resetFreeContStack, NosdkESP::getFreeContStack, NosdkESP::resetFreeContStack, continueSavedWorld, platformLogImpl_P, releaseWorldMemoryAfterSave, saveFullWorldStateToFlash · **reads** ESP, app_state, subchunk_pool · **writes** app_state, bench_active, bench_hold, bench_requested, camera_hold, menu_cursor, menu_dirty, menu_sync_req, ws_ctrl · **called by** dispatchSerialRemotePacket, serviceAdmin, updatePlayer

## `firmware/minespclone/src/core/codec.h`

- `voxelcodec::touch` :6 — **called by** voxelcodec::decode, voxelcodec::encode
- `voxelcodec::get` :7 — **called by** labAnalyzeRaw, labChunk, voxelcodec::encode
- `voxelcodec::put` :8 — **called by** voxelcodec::decode
- `voxelcodec::encode` :10 — **calls** voxelcodec::get, voxelcodec::touch · **indirect** via voxelcodec::encode::yieldFn · **called by** labAnalyzeRaw, labChunk, regionstore::encodeRecord
- `voxelcodec::decode` :27 — **calls** voxelcodec::put, voxelcodec::touch · **indirect** via voxelcodec::decode::yieldFn · **called by** labAnalyzeRaw, labChunk, regionstore::decode
- `regionstore::checksum` :45 — **indirect** via regionstore::checksum::yieldFn · **called by** regionstore::encodeRecord, regionstore::indexDirty, regionstore::readRecord, regionstore::segment::tail
- `regionstore::read32` :46 — **called by** regionstore::compact, regionstore::compactColumnMaskFromTable, regionstore::indexDirty, regionstore::readRecord, regionstore::segment::checkpoint, regionstore::segment::restorePayload, regionstore::segment::tail, regionstore::snapshotLookup, regionstore::snapshotMapStatuses
- `regionstore::put32` :47 — **called by** regionstore::compact, regionstore::encodeRecord, regionstore::segment::makePayload, regionstore::segment::writeCheckpoint
- `regionstore::readRecordLength` :49 — **called by** regionstore::indexDirty, regionstore::readRecord, regionstore::segment::tail
- `regionstore::validRecordHeader` :50 — **called by** regionstore::indexDirty, regionstore::readRecord, regionstore::segment::tail
- `regionstore::encodeRecord` :51 — **calls** regionstore::checksum, regionstore::put32, voxelcodec::encode · **called by** regionstore::append

## `firmware/minespclone/src/core/engine_config.h` · 1 `#if` ranges not taken

- `getBlockName` :4 — **called by** broadcastTelemetry, renderOledWorld
- `setDefaultConfig` :25 — **calls** applyWorldPreset, strncpy · **reads** cfg · **writes** cfg, generatorVersion, worldSeed · **called by** labInit, loadConfig, main

## `firmware/minespclone/src/core/engine_state.h` · 1 `#if` ranges not taken

- `cfg` :3 (global) — **read by** 120: appLoop, applyWifiConfig, applyWorldPreset, blendSkyFog, cactusAllowed, climateAt, continueSavedWorld, diagnosticFlatTexture, diagnosticShade, engineRenderViewport, finishDistance, finishTallMetaRecovery, fog888, generateCacti, generateSubchunk, generatorScale, generatorWaterLevel, generatorWorldHeight, handleCameraCommand, initNewWorld, inspectSavedWorldMeta, labActivePreset, labChunk, labDiagnostic, ... (query for all) · **written by** 31: applyMapPreset, applyWorldPreset, continueSavedWorld, initNewWorld, labLimits, labPlaneTraceSlice, labRenderOptions, labScene, labSweepTraceSlice, loadConfig, maDpInterlace, maNwGround, maNwHeight, maNwWater, maPlayMode, maPlaySlot, maRnCross, maRnFog, maRnFov, menuEnterPage, menuWifiModePick, oled2::gameBody, oled2::gameWorldBegin, pollWifiStatusAsync, ... (query for all)
- `browserPoolSlots` :5 (global) [lab] — **read by** labLimitInfo, labLimits, resetPoolAndGrid · **written by** labLimits
- `worldSeed` :7 (global) — **read by** continueSavedWorld, fieldSeed, handleCameraCommand, labChunk, labMapField, labRiverDistance, labVolumeField, labWorldSeed, maNwSeed, mvNwSeed, resSummaryKeyAt, saveFullWorldStateToFlashImpl, serviceAdmin · **written by** continueSavedWorld, labChunk, labMapField, labRiverDistance, labScene, labVolumeField, maNwSeed, main, serviceAdmin, setDefaultConfig
- `generatorVersion` :8 (global) — **read by** climateAt, continueSavedWorld, fieldSeed, generateSubchunk, generatorScale, generatorWorldHeight, handleCameraCommand, initNewWorld, labChunk, labGenerator, labMapField, labRiverDistance, labVolumeField, oled2::gameWorldBegin, resComputeColumnSummary, resSummaryKeyAt, riverAvailability, saveFullWorldStateToFlashImpl, serviceAdmin, shoreType, terrainHeight, terrainLavaChamber, treeAllowed, worldPreloadSpawnArea · **written by** continueSavedWorld, labChunk, labInit, labMapField, labRiverDistance, labScene, labVolumeField, maNwStart, serviceAdmin, setDefaultConfig, startWorldFromMenu
- `renderer_mode` :11 (global) — **read by** appLoop, broadcastTelemetry, deviceRenderViewport, engineRenderViewport, labDiagnostic, labPlaneTraceSlice, labTraceRay, maRnPacket, maRnRenderer, main, menuItemCountForState, menuTftItemIdForIndex, mlRnSteps, mvRnRenderer, oled2::gameWorldBegin, preparePlaneLanes, rebuildRenderYBounds, renderStripsSpecialized, rendererName, saveConfig, traceCrosshairRay, traceRaySpecialized · **written by** deviceRenderViewport, deviceSelectRenderer, labDiagnostic, labPlaneTraceSlice, labRender, labTraceRay, main
- `requested_renderer` :12 (global) — **read by** appLoop · **written by** appLoop, dispatchSerialRemotePacket, onAsyncWsEvent
- `requested_stats_toggle` :13 (global) — **read by** appLoop, dispatchSerialRemotePacket, onAsyncWsEvent · **written by** appLoop, dispatchSerialRemotePacket, onAsyncWsEvent
- `sweep_diagnostics` :14 (global) — **read by** appLoop, broadcastTelemetry, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn, traceRaySpecialized · **written by** appLoop
- `plane_width` :15 (global) — **read by** appLoop, broadcastTelemetry, engineRenderViewport, labPlaneTraceSlice, labSweepTraceSlice, maRnPacket, main, mvRnPacket, oled2::gameWorldBegin, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn · **written by** deviceSelectRenderer, deviceSetSweepWidth, labPlaneTraceSlice, labRender, labSweepTraceSlice, maRnPacket, main
- `render_yhi` :16 (global) — **read by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, traceRaySpecialized · **written by** rebuildRenderYBounds
- `render_ylo` :16 (global) — **read by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, traceRaySpecialized · **written by** rebuildRenderYBounds
- `validPlaneWidth` :17 — **called by** deviceBenchWidthAllowed, deviceSetSweepWidth, dispatchSerialRemotePacket, labNativeDiagnostic, labPlaneTraceSlice, labRender, labSweepTraceSlice, loadConfig, onAsyncWsEvent, preparePlaneLanesAoS, preparePlaneLanesSoA
- `bench_request` :32 (global) — **read by** appLoop, onAsyncWsEvent
- `bench_cancel` :33 (global) — **read by** appLoop · **written by** appLoop, onAsyncWsEvent
- `bench_requested` :33 (global) — **read by** appLoop · **written by** appLoop, onAsyncWsEvent, stopWorldFromMenu
- `bench_active` :34 (global) — **read by** appLoop, handleCameraCommand, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, serviceAdmin, traceRaySpecialized · **written by** appLoop, labRender, stopWorldFromMenu
- `bench_hold` :34 (global) — **read by** appLoop, handleCameraCommand, onAsyncWsEvent · **written by** appLoop, stopWorldFromMenu
- `bench_render_failed` :34 (global) — **read by** appLoop · **written by** appLoop, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA
- `bench_hold_since` :35 (global) — **read by** appLoop · **written by** appLoop
- `bench_begin` :36 (global) — **read by** appLoop · **written by** appLoop
- `bench_frames` :36 (global) — **read by** appLoop · **written by** appLoop
- `bench_render_us` :36 (global) — **read by** appLoop · **written by** appLoop
- `bench_duration` :37 (global) — **read by** appLoop · **written by** appLoop
- `bench_id` :37 (global) — **read by** appLoop · **written by** appLoop
- `bench_warmup` :38 (global) — **read by** appLoop, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, traceRaySpecialized · **written by** appLoop, labRender
- `prof` :55 (global) [lab] — **read by** labRender, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, traceRaySpecialized · **written by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, traceRaySpecialized · **address taken by** labProfile, labRender
- `cubeHistogram` :56 (global) [lab] — **read by** labRender, renderPlaneSweepAoS, renderPlaneSweepSoA · **written by** renderPlaneSweepAoS, renderPlaneSweepSoA · **address taken by** labHistogram
- `sweep_stats` :62 (global) — **read by** broadcastTelemetry, renderFrame, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn, traceRaySpecialized · **written by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn, traceRaySpecialized
- `rendererName` :63 — **reads** renderer_mode
- `vertical_sweep` :72 (global) — **read by** deviceRenderViewport, deviceSelectRenderer, deviceSetSweepWidth, engineRenderViewport, engineStepPhysics, labPlaneTraceSlice, oledGameplayPixelsImpl · **written by** deviceRenderViewport, deviceSelectRenderer, labPlaneTraceSlice, labRender, labStepAnalog
- `fs_ready` :73 (global) — **read by** deleteSavedWorldSlot, initNewWorld, loadSubChunkResultImpl, logconv::start, menuEraseAndRestart, menuLogEnsureDirectory, menuLogLoadOptions, menuLogLoadRecordSetting, menuLogScanUsage, menuLogSelectionHint, oled2::settingsLoad, oled2::settingsSave, px1bench::start, readSavedWorldMeta, refreshSavedWorldFlag, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, serviceDirtySaveQueue, startWorldFromMenu, verifyPendingSave, worldLogRegionAccess · **written by** appSetup, labInit
- `saved_world_exists` :74 (global) — **read by** menuEnterPage, menuLogSelectionHint, mlPlayContinue, startWorldFromMenu · **written by** deleteSavedWorldSlot, refreshSavedWorldFlag, saveFullWorldStateToFlashImpl
- `lcd_interlace_phase` :75 (global) — **read by** engineRenderViewport, labPlaneTraceSlice, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderVerticalSweep · **written by** appLoop, engineRenderViewport, handleCameraCommand, labPlaneTraceSlice, labRender, maDpOutput, maRnPacket, maRnRenderer
- `player` :87 (global) — **read by** 31: broadcastTelemetry, continueSavedWorld, engineRenderViewport, engineStepPhysics, handleCameraCommand, initNewWorld, labBlock, labChunkInspect, labLimits, labPlayerMode, labSetPlayerMode, labStepAnalog, labSweepTraceSlice, labTraceRay, localNormalMapColor, oled2::gameWorldBegin, oled2::gameWorldEnd, renderLcdWorld, renderOledWorld, renderServerStatsDisplay, resFrameEnd, resReset, saveFullWorldStateToFlashImpl, saveQueueEdgeColumn, ... (query for all) · **written by** clearCameraInput, continueSavedWorld, dispatchSerialRemotePacket, engineStepPhysics, handleCameraCommand, initNewWorld, labBlock, labLimits, labSetPlayerMode, labStepAnalog, maExDemoMode, maNwStart, oled2::gameBody, oled2::gameWorldBegin, onAsyncWsEvent, startWorldFromMenu, updatePlayer, worldHandleConsoleCommand · **address taken by** engineStepPhysics

## `firmware/minespclone/src/core/flash_guard.h`

- `flashguard::state` :36 (global) — **read by** flashguard::freeBytes, flashguard::noteWritten, flashguard::probe, logLimitMaxIndex, maFlashFree, memViewBuild, menuLogLoadRecordSetting, mvFlashFree, saveEnterFlashFull, startWorldFromMenu · **written by** flashguard::noteWritten, flashguard::probe
- `flashguard::testUsage` :38 (global) — **read by** flashguard::readUsage
- `flashguard::readUsage` :40 — **calls** FSInfo::FSInfo, MockLittleFS::info, NosdkLittleFS::info · **reads** LittleFS, flashguard::testUsage · **indirect** via flashguard::testUsage · **called by** flashguard::probe
- `flashguard::probe` :55 — **calls** flashguard::readUsage, platformMicros · **reads** flashguard::state · **writes** flashguard::state · **called by** filesApiUpload, filesServiceOps, filesUploadBody, flashguard::noteWritten, maFlashFree, menuLogAppend, menuLogLoadRecordSetting, menuLogRefreshUsage, menuLogTrimTo, regionstore::compact, saveFlashGate, saveFullWorldStateToFlash, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, startWorldFromMenu
- `flashguard::freeBytes` :65 — **reads** flashguard::state · **called by** filesServiceOps, filesUploadBody, flashguard::logsAllowed, flashguard::savesAllowed, logconv::service, maFlashFree, memViewBuild, menuLogAppend, menuLogLoadRecordSetting, mvFlashFree, px1bench::start, regionstore::compact, saveEnterFlashFull, saveFlashGate, saveFullWorldStateToFlashImpl, startWorldFromMenu
- `flashguard::noteWritten` :71 — **calls** flashguard::probe · **reads** flashguard::state · **writes** flashguard::state · **called by** filesCopyFile, filesUploadBlock, logconv::outWrite, menuLogWriteFile, saveOneDirtySubChunk
- `flashguard::logsAllowed` :75 — **calls** flashguard::freeBytes · **called by** menuLogAppend
- `flashguard::savesAllowed` :76 — **calls** flashguard::freeBytes · **called by** saveFlashGate, saveOneDirtySubChunk, startWorldFromMenu

## `firmware/minespclone/src/core/log_filter.h`

- `log_enabled` :24 (global) — **read by** logAllowed, maLgEnabled, menuLogSaveOptions, mvLgEnabled · **written by** maLgEnabled, menuLogLoadOptions
- `log_category_mask` :25 (global) — **read by** logAllowed, menuLogSaveOptions, menuLogToggleCategory, mvLcChunk, mvLcDebug, mvLcFps, mvLcOled, mvLcOther, mvLcPool, mvLcSlot · **written by** menuLogLoadOptions, menuLogToggleCategory
- `logReadChar` :35 — **calls** pgm_read_byte · **called by** logCategoryOf, logIsAlarm
- `logLower` :42 — **called by** logCategoryOf, logIsAlarm
- `logCategoryOf` :45 — **calls** logLower, logReadChar · **called by** logAllowed
- `logIsAlarm` :77 — **calls** logLower, logReadChar · **called by** logAllowed
- `logAllowed` :99 — **calls** logCategoryOf, logIsAlarm · **reads** log_category_mask, log_enabled · **called by** MinespcloneDiag::beginBoot, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::storeStage, appLoop, displayDetect, menuEraseAndRestart, menuLogAppend, menuLogCloseRecorder, menuLogStartSession, menuLogTrimTo, menuRenderDiagFinish, oledGameTimingReport, platformHeapTraceP, platformLogImpl_P, px1bench::reportRun, px1bench::start, resReport, worldPoolDiagReport, worldStallNote, worldStallReport

## `firmware/minespclone/src/core/noise.h`

- `deriveSeed` :6 — **called by** fieldSeed, maNwSeed
- `hash2dMix` :11 — **called by** hash2d
- `hash2d` :14 — **calls** hash2dMix · **called by** atlasCactusSidePixel, atlasCactusTopPixel, atlasDirtBase, atlasGrassGreen, atlasLavaPixel, atlasSidePixel, cactusHeightAt, cloudLattice, generateCacti, generateSubchunk, generateTrees, noise2, resComputeColumnSummary, terrainLavaChamber
- `noiseCell` :20 — **called by** generateCacti, generateSubchunk, generateTrees, labVolumeField, noise2, noise3, resComputeColumnSummary, terrainLavaChamber
- `noiseLerp` :21 — **called by** carveRegionalRiver, noise2, noise3, terrainHeight
- `noiseFade` :22 — **called by** carveRegionalRiver, coastInfluence, noise2, noise3, riverAvailability, terrainHeight
- `noise2` :23 — **calls** hash2d, noiseCell, noiseFade, noiseLerp · **takes address** noise2::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/core/noise.h:26:10)::operator() · **called by** beachSuitability, carveRegionalRiver, continentalness, desertSuitability, generateCacti, labMapField, moisture, noise3, riverAvailability, riverDistance, ruggedness, temperature, terrainCave, terrainHeight, treeDensity
- `noise3` :29 — **calls** noise2, noiseCell, noiseFade, noiseLerp · **called by** labVolumeField, terrainCave

## `firmware/minespclone/src/core/platform_flash.h`

- `platformStrcmpP` :34 — **calls** strcmp, strcmp_P · **called by** MscRouteTable::find
- `platformFlashCopy` :36 — **calls** strncpy, strncpy_P · **called by** 67: FilesUpload::fail, MemRowList::next, MinespcloneDiag::stageName, MinespcloneDiag::storageContextName, MinespcloneDiag::storageOperationName, deviceOledScreens::renderConnect, deviceOledScreens::renderKeyboard, deviceOledScreens::renderScan, deviceOledScreens::renderSplash, drawSplashScreen, filesServiceOps, logconv::dropTmp, logconv::tmpPath, memViewBuild, memViewDrawMenuTft, memViewPrintPage, memViewTitle, menuBuildItems, menuLogRenderSavedFile, menuLogStartSession, menuRenderDiagFinish, menuResFeatureVal, menuTitleForState, mlEraseConfirm, ... (query for all)

## `firmware/minespclone/src/core/text_copy.h`

- `textCopy` :9 — **called by** MinespcloneDiag::beginBoot, applyWifiConfig, regionstore::nearestDirtyVisitor, textAppend
- `textAppend` :17 — **calls** textCopy · **called by** deviceOledScreens::renderScan

## `firmware/minespclone/src/core/types.h` · 4 `#if` ranges not taken

- `decodeDeviceConfig` :47 — **called by** loadConfig
- `encodeDeviceConfig` :56 — **calls** DeviceConfigV1::DeviceConfigV1 · **called by** loadConfig, saveConfig
- `activeMaxColsXZ` :108 — **called by** viewDeviceResolution
- `activeMaxPoolSlots` :109 — **called by** maEnPool, menuPoolCapacity, resetPoolAndGrid, viewDeviceResolution, viewPrepareWorld, worldApplyViewDistance, worldPlanViewDistance
- `validWorldHeight` :116 — **called by** applyWorldPreset, initNewWorld, labMapHeight, labSetWorldHeight, resetPoolAndGrid, worldHeightBanks
- `worldHeightBanks` :117 — **calls** validWorldHeight · **called by** resetPoolAndGrid, worldInstallWindow, worldPlanViewDistance, worldWindowBytes
- `chunkBank` :223 — **called by** chunkBinaryTag, chunkDirty, chunkNonempty, chunkSetBinaryTag, chunkSetDirty, chunkSetNonempty, chunkSetSubChunkResidency, chunkSubChunkResidency
- `chunkLocal` :224 — **called by** chunkBinaryTag, chunkDirty, chunkFailClear, chunkFailSet, chunkFailed, chunkInspectCell, chunkNonempty, chunkSetBinaryTag, chunkSetDirty, chunkSetNonempty, chunkSetSubChunkResidency, chunkSlot, chunkSubChunkResidency
- `chunkSlot` :225 — **calls** chunkLocal · **template calls** 3 unresolved · **called by** 28: chunkCoarse, chunkFull, chunkHalf, chunkMatchesRaw, chunkReleaseRecord, chunkReplaceRecord, chunkTakeRecord, chunkUnpack, chunkVertical, chunkVoxel, chunkWriteBinary, chunkWriteInline, chunkYMask, evictFarthestSubChunk, evictForLoad, hddaChunkEmptySize, hsBuildTile, hsEdgeIdentity, hsReuseEdge, loadSubChunkResultImpl, planeEdgeRevision, renderPlaneSweepAoS, renderPlaneSweepSoA, resTouchColumn, ... (query for all)
- `chunkNonempty` :226 — **calls** chunkBank, chunkLocal · **called by** chunkInspectCell, evictFarthestSubChunk, evictForLoad, hsBuildTile, hsEdgeIdentity, labChunkVoxels, planeEdgeRevision, rebuildRenderYBounds, renderPlaneSweepAoS, renderPlaneSweepSoA, saveOneDirtySubChunk, traceRaySpecialized, unloadSubChunk, verifyPendingSave, worldGetVoxel, worldSetVoxel
- `chunkSetNonempty` :227 — **calls** chunkBank, chunkLocal · **called by** loadSubChunkResultImpl, unloadSubChunk, worldCommitGenerated, worldSetVoxel
- `chunkDirty` :234 — **calls** chunkBank, chunkLocal · **called by** chunkInspectCell, dirtyBatchEdited, saveClearDirty, saveOneDirtySubChunk, serviceDirtySaveQueue, verifyPendingSave
- `chunkSetDirty` :235 — **calls** chunkBank, chunkLocal · **called by** saveClearDirty, worldSetVoxel
- `chunkBinaryTag` :239 — **calls** chunkBank, chunkLocal · **called by** chunkCoarse, chunkExtended, chunkHalf, chunkInline, chunkInspectCell, chunkMatchesRaw, chunkReleaseRecord, chunkReplaceRecord, chunkUnpack, chunkVertical, chunkVoxel, chunkYMask, hddaChunkEmptySize, hsBuildTile, hsEdgeIdentity, planeEdgeRevision, worldPrintChunksStatus
- `chunkInline` :242 — **calls** chunkBinaryTag · **called by** chunkCoarse, chunkInspectCell, chunkMatchesRaw, chunkReleaseRecord, chunkUnpack, chunkVertical, chunkVoxel, chunkYMask, evictFarthestSubChunk, evictForLoad, hddaChunkEmptySize, hsBuildTile, hsEdgeIdentity, loadSubChunkResultImpl, planeEdgeRevision, renderPlaneSweepAoS, renderPlaneSweepSoA, resTouchColumn, traceRaySpecialized, unloadSubChunk, worldCommitGenerated, worldPrintChunksStatus, worldSetVoxel
- `chunkSetBinaryTag` :243 — **calls** chunkBank, chunkLocal · **called by** chunkReleaseRecord, chunkReplaceRecord, chunkTakeRecord, chunkWriteBinary, chunkWriteInline, loadSubChunkResultImpl, worldCommitGenerated
- `chunkSubChunkResidency` :247 — **calls** chunkBank, chunkLocal · **called by** chunkInspectCell, chunkSubChunkIsResident, labChunkVoxels, loadSubChunkResultImpl, resColumnUnknown, update3DChunkStreamingImpl, worldGetVoxel, worldPrintChunksStatus, worldSubChunkResidency
- `chunkSetSubChunkResidency` :251 — **calls** chunkBank, chunkLocal · **called by** loadSubChunkResultImpl, unloadSubChunk, worldCommitGenerated, worldSetVoxel
- `chunkSubChunkIsResident` :259 — **calls** chunkSubChunkResidency · **called by** worldPreloadSpawnArea, worldSetVoxel, worldSubChunkIsKnown

## `firmware/minespclone/src/core/view_distance.h`

- `viewPresetName` :29 — **called by** menuViewHint, viewLogWorldAllocation
- `viewNamedValues` :39 — **called by** viewDeviceResolution, viewFreshSelection, viewResolve
- `viewFreshSelection` :49 — **calls** viewNamedValues · **called by** loadConfig
- `viewResolve` :52 — **calls** ViewResolution::ViewResolution, ViewValues::ViewValues, ViewValues::operator=, viewNamedValues · **takes address** ViewValues::operator= · **indirect** via selection . preset == VIEW_CUSTOM && selection . has_custom , viewNamedValues ( selection . preset ) · **called by** viewDeviceResolution
- `viewSelect` :71 — **calls** ViewValues::operator= · **takes address** ViewValues::operator= · **called by** maView
- `viewNextSteps` :79 — **called by** maRnSteps

## `firmware/minespclone/src/log/device_log.h` · 6 `#if` ranges not taken

- `menu_log_record_enabled` :6 (global) [device,esp8266] — **read by** maLgRecord, maLgTable, maLgWindow, menuLogAppend, menuLogLoadRecordSetting, menuLogRemoveSessions, menuLogSetRecording, mvLgRecord, px1bench::start · **written by** menuEraseAndRestart, menuLogLoadRecordSetting, menuLogReleasePx1ForWorld, menuLogSetRecording, px1bench::finish, px1bench::start
- `menu_log_ws_enabled` :7 (global) [device,esp8266] — **read by** maLgWs, mvLgWs, platformLogImpl_P · **written by** menuLogLoadRecordSetting, menuLogSetWs
- `menu_log_record_file` :8 (global) [device,esp8266] — **read by** menuLogAppend, menuLogCloseRecorder, menuLogRecordFlush, menuLogStartSession, menuLogWriteFile
- `log_px1_window_index` :22 (global) [device,esp8266] — **read by** logPx1WindowSetting · **written by** maLgWindow, menuLogLoadOptions
- `logPx1TableName` :31 [device,esp8266] — **calls** snprintf_P · **called by** menuLogCloseRecorder, menuLogStartSession, menuPx1Hint, px1bench::runTableName
- `log_px1_table_index` :40 (global) [device,esp8266] — **read by** logPx1TableSetting · **written by** maLgTable, menuLogLoadOptions
- `logPx1WindowSetting` :55 [device,esp8266] — **reads** log_px1_window_index · **called by** logPx1Choose, logPx1Off, maLgWindow, memViewBuild, menuLogSaveOptions, menuLogStartSession, menuPx1Hint, mvLgWindow
- `logPx1Off` :56 [device,esp8266] — **calls** logPx1WindowSetting · **called by** menuLogStartSession, menuPx1Hint
- `logPx1TableSetting` :57 [device,esp8266] — **reads** log_px1_table_index · **called by** logPx1Choose, maLgTable, menuLogSaveOptions, menuLogStartSession, menuPx1Hint, mvLgTable
- `logPx1WriterBytesFor` :58 [device,esp8266] — **calls** px1::EncoderCore::storageBytes · **called by** logPx1Choose, logconv::choosePx1, logconv::start, menuLogStartSession, menuPx1Hint, px1bench::openRun
- `logPx1WriterBytesOf` :63 [device,esp8266] — **calls** px1::EncoderCore::storageBytes · **called by** memViewBuild, menuLogReleasePx1ForWorld, menuLogStartSession, menuPx1Hint
- `logPx1AutoBudget` :66 [device,esp8266] — **called by** logPx1Choose, menuPx1Hint
- `logPx1Choose` :70 [device,esp8266] — **calls** logPx1AutoBudget, logPx1TableSetting, logPx1WindowSetting, logPx1WriterBytesFor · **called by** menuLogStartSession, menuPx1Hint
- `logPx1FormatBytes` :90 [device,esp8266] — **calls** snprintf_P · **called by** menuPx1Hint
- `log_px1` :95 (global) [device,esp8266] — **read by** memViewBuild, menuLogCloseRecorder, menuLogPx1Drain, menuLogRecordWrite, menuLogReleasePx1ForWorld, menuLogStartSession, menuPx1Hint · **written by** menuLogCloseRecorder, menuLogPx1Drain, menuLogStartSession
- `log_px1_suppressed` :98 (global) [device,esp8266] — **read by** maLgTable, maLgWindow, menuLogStartSession · **written by** menuLogReleasePx1ForWorld, menuLogSetRecording
- `log_flush_index` :102 (global) [device,esp8266] — **read by** maLgRecord, menuLogAppend, menuLogSaveOptions, mvLgRecord · **written by** maLgRecord, menuLogLoadOptions
- `log_limit_index` :110 (global) [device,esp8266] — **read by** maLgLimit, maLgTrimConfirm, menuLogAppend, menuLogLoadRecordSetting, menuLogSaveOptions, menuLogStartSession, mvLgLimit · **written by** menuLogApplyLimit, menuLogLoadOptions
- `log_limit_pending` :111 (global) [device,esp8266] — **read by** maLgTrimConfirm · **written by** maLgLimit, maLgTrimCancel, maLgTrimConfirm
- `menu_log_other_bytes` :112 (global) [device,esp8266] — **read by** menuLogAppend · **written by** menuLogRefreshUsage, menuLogTrimTo
- `menu_log_usage_bytes` :113 (global) [device,esp8266] — **read by** maLgLimit, maLgTrimConfirm, memViewBuild, mvLgUsage · **written by** menuLogRefreshUsage, menuLogTrimTo
- `menu_log_reserve_paused` :114 (global) [device,esp8266] — **read by** menuLogAppend · **written by** menuLogAppend
- `menu_log_reserve_probe_ms` :115 (global) [device,esp8266] — **read by** menuLogAppend · **written by** menuLogAppend
- `logLimitMaxIndex` :117 [device,esp8266] — **reads** flashguard::state · **called by** logLimitEffective, maLgLimit, menuLogLoadRecordSetting
- `logLimitEffective` :126 [device,esp8266] — **calls** logLimitMaxIndex · **called by** logLimitBytes, maLgLimit, mvLgLimit
- `logLimitBytes` :131 [device,esp8266] — **calls** logLimitEffective · **called by** maLgLimit, maLgTrimConfirm, menuLogAppend, menuLogApplyLimit, menuLogLoadRecordSetting, menuLogStartSession
- `MENU_LOG_DIR` :136 (global) [device,esp8266] — **read by** logconv::scan, menuLogEnsureDirectory, menuLogRefreshFiles, menuLogRemoveSessions, menuLogScanUsage, menuLogStartSession
- `MENU_LOG_SETTING_PATH` :137 (global) [device,esp8266] — **read by** menuEraseAndRestart, menuLogLoadRecordSetting, menuLogPersistRecordSetting
- `MENU_LOG_WS_SETTING_PATH` :138 (global) [device,esp8266] — **read by** menuEraseAndRestart, menuLogLoadRecordSetting, menuLogSetWs
- `MENU_LOG_OPTS_PATH` :139 (global) [device,esp8266] — **read by** menuEraseAndRestart, menuLogLoadOptions, menuLogSaveOptions
- `menuLogEnsureDirectory` :141 [device,esp8266] — **calls** MockLittleFS::exists, MockLittleFS::mkdir, NosdkLittleFS::exists, NosdkLittleFS::mkdir · **reads** LittleFS, MENU_LOG_DIR, fs_ready · **called by** logconv::start, menuLogLoadRecordSetting, menuLogPersistRecordSetting, menuLogRefreshFiles, menuLogRemoveSessions, menuLogSaveOptions, menuLogSetWs, menuLogStartSession
- `menu_log_session_bytes` :147 (global) [device,esp8266] — **read by** menuLogAppend, menuLogScanUsage, menuLogWriteFile · **written by** menuLogStartSession, menuLogWriteFile
- `menuLogWriteFile` :149 [device,esp8266] — **calls** File::operator bool, File::write, flashguard::noteWritten · **reads** menu_log_record_file, menu_log_session_bytes · **writes** menu_log_session_bytes · **called by** menuLogPx1Drain, menuLogRecordWrite, menuLogStartSession
- `menuLogPx1Drain` :156 [device,esp8266] — **calls** menuLogWriteFile, platformMicros, px1::EncoderCore::encodeBlock · **reads** log_px1 · **writes** log_px1 · **called by** menuLogRecordFlush, menuLogRecordWrite
- `menuLogRecordWrite` :167 [device,esp8266] — **calls** menuLogPx1Drain, menuLogWriteFile, px1::EncoderCore::append, px1::EncoderCore::space · **reads** log_px1 · **called by** menuLogAppend, menuLogStartSession
- `menuLogRecordFlush` :175 [device,esp8266] — **calls** File::flush, File::operator bool, menuLogPx1Drain · **reads** menu_log_record_file · **called by** appLoop, maOtReset, menuLogAppend, menuLogCloseRecorder, menuLogStartSession
- `menuLogCloseRecorder` :183 [device,esp8266] — **calls** File::close, File::operator bool, MockSerial::printf_P, Print::printf_P, logAllowed, logPx1TableName, menuLogRecordFlush · **reads** Serial, log_px1, menu_log_record_file · **writes** log_px1, menu_log_record_path · **called by** menuEraseAndRestart, menuLogRemoveSessions, menuLogSetRecording, menuLogStartSession, px1bench::start
- `menuLogSessionId` :203 [device,esp8266] — **calls** String::c_str, String::endsWith, String::startsWith · **called by** handleMenuAction, logconv::scan, menuLogRefreshFiles, menuLogRemoveSessions, menuLogScanUsage, menuLogStartSession
- `menuLogStartSession` :212 [device,esp8266] — **calls** 32: Dir::fileName, Dir::next, File::operator bool, File::operator=, MockLittleFS::open, MockLittleFS::openDir, MockSerial::printf_P, NosdkLittleFS::open, NosdkLittleFS::openDir, Print::printf_P, logAllowed, logLimitBytes, logPx1Choose, logPx1Off, logPx1TableName, logPx1TableSetting, logPx1WindowSetting, logPx1WriterBytesFor, logPx1WriterBytesOf, menuLogCloseRecorder, menuLogEnsureDirectory, menuLogRecordFlush, menuLogRecordWrite, menuLogSessionId, ... (query for all) · **reads** LittleFS, MENU_LOG_DIR, Serial, log_limit_index, log_px1, log_px1_suppressed, menu_log_record_file, menu_log_record_path · **writes** log_px1, menu_log_record_path, menu_log_session_bytes · **takes address** File::operator= · **called by** maLgTable, maLgWindow, menuLogAppend, menuLogLoadRecordSetting, menuLogReleasePx1ForWorld, menuLogRemoveSessions, menuLogSetRecording, px1bench::finish
- `menuLogReleasePx1ForWorld` :284 [device,esp8266] — **calls** logPx1WriterBytesOf, menuLogStartSession, platformLogImpl_P · **reads** log_px1, menu_log_record_path · **writes** log_px1_suppressed, menu_log_record_enabled
- `menuLogScanUsage` :300 [device,esp8266] — **calls** Dir::fileName, Dir::fileSize, Dir::next, MockLittleFS::exists, MockLittleFS::openDir, NosdkLittleFS::exists, NosdkLittleFS::openDir, String::c_str, menuLogSessionId, snprintf_P · **reads** LittleFS, MENU_LOG_DIR, fs_ready, menu_log_record_path, menu_log_session_bytes · **takes address** menuLogScanUsage::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/../log/device_log.h:305:16)::operator() · **called by** menuLogRefreshUsage, menuLogTrimTo
- `menuLogTrimTo` :329 [device,esp8266] — **calls** LogUsage::LogUsage, MockLittleFS::remove, MockSerial::printf_P, NosdkLittleFS::remove, Print::printf_P, flashguard::probe, logAllowed, menuLogScanUsage · **reads** LittleFS, Serial · **writes** menu_log_other_bytes, menu_log_usage_bytes · **called by** maLgTrimConfirm, menuLogAppend, menuLogStartSession
- `menuLogRefreshUsage` :346 [device,esp8266] — **calls** LogUsage::LogUsage, flashguard::probe, menuLogScanUsage · **writes** menu_log_other_bytes, menu_log_usage_bytes · **called by** logconv::finish, maLgLimit, maLgUsage, maLgWipeConfirm, menuEnterPage
- `menuLogPersistRecordSetting` :352 [device,esp8266] — **calls** File::close, File::flush, File::operator bool, File::write, MockLittleFS::open, NosdkLittleFS::open, menuLogEnsureDirectory · **reads** LittleFS, MENU_LOG_SETTING_PATH · **called by** menuLogSetRecording
- `menuLogSetWs` :363 [device,esp8266] — **calls** File::close, File::flush, File::operator bool, File::write, MockLittleFS::open, NosdkLittleFS::open, menuLogEnsureDirectory · **reads** LittleFS, MENU_LOG_WS_SETTING_PATH · **writes** menu_log_ws_enabled · **called by** maLgWs
- `menuLogSaveOptions` :375 [device,esp8266] — **calls** File::close, File::flush, File::operator bool, File::write, MockLittleFS::open, NosdkLittleFS::open, logPx1TableSetting, logPx1WindowSetting, menuLogEnsureDirectory · **reads** LittleFS, MENU_LOG_OPTS_PATH, log_category_mask, log_enabled, log_flush_index, log_limit_index · **called by** maLgEnabled, maLgRecord, maLgTable, maLgWindow, menuLogApplyLimit, menuLogToggleCategory
- `menuLogLoadOptions` :387 [device,esp8266] — **calls** File::close, File::operator bool, File::read, MockLittleFS::exists, MockLittleFS::open, NosdkLittleFS::exists, NosdkLittleFS::open · **reads** LittleFS, MENU_LOG_OPTS_PATH, fs_ready · **writes** log_category_mask, log_enabled, log_flush_index, log_limit_index, log_px1_table_index, log_px1_window_index · **called by** menuLogLoadRecordSetting
- `menuLogLoadRecordSetting` :416 [device,esp8266] — **calls** File::close, File::operator bool, File::read, MockLittleFS::exists, MockLittleFS::open, NosdkLittleFS::exists, NosdkLittleFS::open, flashguard::freeBytes, flashguard::probe, logLimitBytes, logLimitMaxIndex, menuLogEnsureDirectory, menuLogLoadOptions, menuLogStartSession, platformLogImpl_P · **reads** LittleFS, MENU_LOG_SETTING_PATH, MENU_LOG_WS_SETTING_PATH, flashguard::state, fs_ready, log_limit_index, menu_log_record_enabled · **writes** menu_log_record_enabled, menu_log_ws_enabled · **called by** appSetup
- `menuLogSetRecording` :441 [device,esp8266] — **calls** menuLogCloseRecorder, menuLogPersistRecordSetting, menuLogStartSession · **reads** menu_log_record_enabled · **writes** log_px1_suppressed, menu_log_record_enabled · **called by** maLgRecord
- `log_timing` :464 (global) [device,esp8266] — **read by** menuLogAppend, oledGameTimingReport, platformLogImpl_P · **written by** menuLogAppend, platformLogImpl_P
- `menu_log_last_flush_ms` :465 (global) [device,esp8266] — **read by** menuLogAppend · **written by** menuLogAppend
- `menuLogAppend` :466 [device,esp8266] — **calls** File::operator bool, MockSerial::printf_P, Print::printf_P, flashguard::freeBytes, flashguard::logsAllowed, flashguard::probe, logAllowed, logLimitBytes, menuContainsIgnoreCase, menuLogRecordFlush, menuLogRecordWrite, menuLogStartSession, menuLogTrimTo, millis · **reads** Serial, log_flush_index, log_limit_index, log_timing, menu_log_last_flush_ms, menu_log_other_bytes, menu_log_record_enabled, menu_log_record_file, menu_log_reserve_paused, menu_log_reserve_probe_ms, menu_log_session_bytes · **writes** log_timing, menu_log_last_flush_ms, menu_log_reserve_paused, menu_log_reserve_probe_ms · **called by** platformLogImpl_P
- `menuLogRefreshFiles` :506 [device,esp8266] — **calls** Dir::fileName, Dir::next, MockLittleFS::openDir, NosdkLittleFS::openDir, String::c_str, menuLogEnsureDirectory, menuLogSessionId, snprintf_P · **reads** LittleFS, MENU_LOG_DIR, menu_log_file_count, menu_log_files · **writes** menu_log_file_count · **called by** logconv::finish, main, menuEnterPage, menuLogRemoveSessions, px1bench::start
- `menuLogRemoveSessions` :559 [device,esp8266] — **calls** Dir::fileName, Dir::next, MockLittleFS::openDir, MockLittleFS::remove, NosdkLittleFS::openDir, NosdkLittleFS::remove, String::c_str, menuLogCloseRecorder, menuLogEnsureDirectory, menuLogRefreshFiles, menuLogSessionId, menuLogStartSession, snprintf_P · **reads** LittleFS, MENU_LOG_DIR, menu_log_record_enabled · **called by** maLgWipeConfirm, menuEraseAndRestart
- `log_virtual_text` :607 (global) [device,esp8266] — **read by** LogReader::open
- `LogReader::rd` :617 [device,esp8266] — **calls** File::read
- `LogReader::open` :622 [device,esp8266] — **calls** File::close, File::operator bool, File::operator=, LogReader::restart, MockLittleFS::open, NosdkLittleFS::open · **reads** LittleFS, log_virtual_text · **takes address** File::operator= · **indirect** via log_virtual_text · **called by** logconv::openNext, logconv::service, menuLogFetchSavedWindow, menuLogOpenSaved, menuLogRenderSavedFile, menuOpenAbout, px1bench::stepSource, px1bench::stepVerify
- `LogReader::restart` :639 [device,esp8266] — **calls** File::seek, px1::Decoder::begin · **takes address** LogReader::rd · **called by** LogReader::open, LogReader::seek
- `LogReader::fetch` :644 [device,esp8266] — **calls** File::read, menuDatabaseReadChar, px1::Decoder::get · **called by** LogReader::peek, LogReader::read
- `LogReader::read` :652 [device,esp8266] — **calls** LogReader::fetch · **called by** logconv::service, menuLogCountVisualRows, menuLogReadVisualRow, px1bench::stepSource, px1bench::stepVerify
- `LogReader::peek` :653 [device,esp8266] — **calls** LogReader::fetch · **called by** LogReader::available, menuLogCountVisualRows, menuLogReadVisualRow
- `LogReader::available` :654 [device,esp8266] — **calls** LogReader::peek · **called by** menuLogCountVisualRows, menuLogReadVisualRow
- `LogReader::seek` :655 [device,esp8266] — **calls** LogReader::restart · **called by** menuLogCountVisualRows
- `LogReader::close` :656 [device,esp8266] — **calls** File::close, File::operator bool · **called by** LogReader::~LogReader, logconv::freeWork, logconv::openNext, logconv::service, menuLogFetchSavedWindow, menuLogOpenSaved, menuLogRenderSavedFile, menuOpenAbout, px1bench::cleanup, px1bench::stepSource, px1bench::stepVerify
- `LogReader::operator bool` :657 [device,esp8266] — **calls** File::operator bool · **called by** menuLogCountVisualRows, menuLogFetchSavedWindow, menuLogOpenSaved, menuLogRenderSavedFile, menuOpenAbout
- `LogReader::~LogReader` :658 [device,esp8266] — **calls** LogReader::close
- `platformLogImpl_P` :664 [device,esp8266] — **calls** AsyncWebSocket::count, AsyncWebSocket::textAll, MenuConsole::print, MockSerial::print, Print::print, __builtin_va_end, __builtin_va_start, logAllowed, menuContainsIgnoreCase, menuLogAppend, micros, strcpy_P, vsnprintf_P · **reads** Serial, log_timing, menu_console, menu_log_ws_enabled, menu_show_log, ws_server · **writes** log_timing, menu_console_dirty, menu_dirty · **takes address** platformLogImpl_P::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/../log/device_log.h:696:18)::operator() · **called by** 99: appSetup, applyWifiConfig, continueSavedWorld, dispatchSerialRemotePacket, evictFarthestSubChunk, evictForLoad, filesApiUpload, filesServiceOps, handleMenuAction, initNewWorld, loadSubChunkResultImpl, logconv::commit, logconv::finish, logconv::openNext, logconv::start, maEnBudget, maEnRetry, maEnSteps, maFlashFree, maLgEnabled, maLgRecord, maLgTable, maLgTrimCancel, maLgTrimConfirm, ... (query for all)

## `firmware/minespclone/src/log/device_log_convert.h` · 1 `#if` ranges not taken

- `logconv::st` :33 (global) [device,esp8266] — **read by** convAll, convFile, convOpNameP, convStackOled, convStackTft, logconv::commit, logconv::finish, logconv::openNext, logconv::outWrite, logconv::running, logconv::scan, logconv::service, logconv::srcPos, logconv::srcPx1, logconv::start, logconv::tmpPath, logconv::visible, renderLogConvOled, renderLogConvTft · **written by** logconv::commit, logconv::dismiss, logconv::finish, logconv::openNext, logconv::outWrite, logconv::service, logconv::start · **address taken by** logconv::start
- `logconv::wk` :43 (global) [device,esp8266] — **read by** logconv::emitText, logconv::freeWork, logconv::hashText, logconv::openNext, logconv::outWrite, logconv::service, logconv::srcPos, logconv::start · **written by** logconv::freeWork, logconv::hashText, logconv::openNext, logconv::service, logconv::start
- `logconv::running` :45 [device,esp8266] — **reads** logconv::st · **called by** convAll, handleMenuAction, logconv::cancel, logconv::dismiss, logconv::emitText, logconv::service, logconv::start, renderLogConvOled, renderLogConvTft
- `logconv::visible` :46 [device,esp8266] — **reads** logconv::st · **called by** handleMenuAction, logConvVisible, renderMenuScreenTft, renderOledSpecialScreen
- `logconv::srcPx1` :47 [device,esp8266] — **reads** logconv::st · **called by** logconv::commit, logconv::openNext, logconv::start, renderLogConvTft
- `logconv::path` :49 [device,esp8266] — **calls** snprintf_P · **called by** logconv::commit, logconv::isOpenSession, logconv::openNext
- `logconv::tmpPath` :52 [device,esp8266] — **calls** platformFlashCopy · **reads** logconv::st · **called by** logconv::commit, logconv::openNext, logconv::service
- `logconv::isOpenSession` :53 [device,esp8266] — **calls** logconv::path · **reads** menu_log_record_path · **called by** logconv::scan
- `logconv::scan` :59 [device,esp8266] — **calls** Dir::fileName, Dir::fileSize, Dir::next, MockLittleFS::openDir, NosdkLittleFS::openDir, String::endsWith, logconv::isOpenSession, menuLogSessionId · **reads** LittleFS, MENU_LOG_DIR, logconv::st · **takes address** logconv::scan::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/../log/device_log_convert.h:61:16)::operator() · **called by** logconv::openNext, logconv::start
- `logconv::choosePx1` :89 [device,esp8266] — **calls** logPx1WriterBytesFor, platformFreeHeap · **called by** logconv::start
- `logconv::freeWork` :103 [device,esp8266] — **calls** File::close, File::operator bool, LogReader::close · **reads** logconv::wk · **writes** logconv::wk · **called by** logconv::finish
- `logconv::dropTmp` :110 [device,esp8266] — **calls** MockLittleFS::exists, MockLittleFS::remove, NosdkLittleFS::exists, NosdkLittleFS::remove, platformFlashCopy · **reads** LittleFS · **called by** logconv::finish, logconv::service, logconv::start
- `logconv::finish` :116 [device,esp8266] — **calls** logconv::dropTmp, logconv::freeWork, menuLogRefreshFiles, menuLogRefreshUsage, platformLogImpl_P · **reads** logconv::st · **writes** logconv::st, menu_dirty · **called by** logconv::cancel, logconv::commit, logconv::openNext, logconv::outWrite, logconv::service, logconv::start
- `logconv::start` :128 [device,esp8266] — **calls** logPx1WriterBytesFor, logconv::State::operator=, logconv::Work::Work, logconv::choosePx1, logconv::dropTmp, logconv::finish, logconv::running, logconv::scan, logconv::srcPx1, menuLogEnsureDirectory, platformLogImpl_P · **reads** fs_ready, logconv::st, logconv::wk · **writes** logconv::st, logconv::wk · **takes address** logconv::State::operator=, logconv::st · **called by** handleMenuAction, menuLogConvert
- `logconv::cancel` :147 [device,esp8266] — **calls** logconv::finish, logconv::running · **called by** handleMenuAction
- `logconv::dismiss` :148 [device,esp8266] — **calls** logconv::running · **writes** logconv::st, menu_dirty · **called by** handleMenuAction
- `logconv::outWrite` :150 [device,esp8266] — **calls** File::write, flashguard::noteWritten, logconv::finish · **reads** logconv::st, logconv::wk · **writes** logconv::st · **called by** logconv::emitText, logconv::openNext, logconv::service
- `logconv::hashText` :155 [device,esp8266] — **reads** logconv::wk · **writes** logconv::wk · **called by** logconv::emitText
- `logconv::emitText` :160 [device,esp8266] — **calls** logconv::hashText, logconv::outWrite, logconv::running, px1::EncoderCore::append, px1::EncoderCore::encodeBlock, px1::EncoderCore::space · **reads** logconv::wk · **called by** logconv::service
- `logconv::openNext` :170 [device,esp8266] — **calls** File::operator bool, File::operator=, LogReader::close, LogReader::open, MockLittleFS::open, NosdkLittleFS::open, logconv::finish, logconv::outWrite, logconv::path, logconv::scan, logconv::srcPx1, logconv::tmpPath, platformLogImpl_P, px1::EncoderCore::attach, px1::EncoderCore::reset, px1::fileHeader · **reads** LittleFS, logconv::st, logconv::wk · **writes** logconv::st, logconv::wk · **takes address** File::operator= · **called by** logconv::service
- `logconv::srcPos` :194 [device,esp8266] — **calls** File::operator bool, File::position · **reads** logconv::st, logconv::wk · **called by** logconv::service
- `logconv::commit` :202 [device,esp8266] — **calls** MockLittleFS::remove, MockLittleFS::rename, NosdkLittleFS::remove, NosdkLittleFS::rename, logconv::finish, logconv::path, logconv::srcPx1, logconv::tmpPath, platformLogImpl_P · **reads** LittleFS, logconv::st · **writes** logconv::st · **called by** logconv::service
- `logconv::service` :215 [device,esp8266] — **calls** File::close, File::read, LogReader::close, LogReader::open, LogReader::read, flashguard::freeBytes, logconv::commit, logconv::dropTmp, logconv::emitText, logconv::finish, logconv::openNext, logconv::outWrite, logconv::running, logconv::srcPos, logconv::tmpPath, platformMicros, px1::EncoderCore::encodeBlock · **reads** logconv::st, logconv::wk · **writes** logconv::st, logconv::wk · **called by** appLoop
- `logconv::whyText` :256 [device,esp8266] — **calls** snprintf_P · **called by** renderLogConvOled, renderLogConvTft

## `firmware/minespclone/src/log/device_px1_bench.h`

- `px1bench::PathBuf::operator const char *` :19 [device,esp8266] — **called by** px1bench::cleanup, px1bench::finish, px1bench::openRun, px1bench::reportRun, px1bench::resultLine, px1bench::start, px1bench::stepVerify
- `px1bench::path` :20 [device,esp8266] — **calls** px1bench::PathBuf::PathBuf, snprintf_P · **called by** px1bench::cleanup, px1bench::finish, px1bench::openRun, px1bench::reportRun, px1bench::resultLine, px1bench::start, px1bench::stepVerify
- `px1bench::whyText` :32 [device,esp8266] — **calls** snprintf_P · **called by** menuPx1BenchHint, px1bench::finish
- `px1bench::st` :71 (global) [device,esp8266] — **read by** menuAssignTftDescriptions, menuPx1BenchHint, mvExPx1Bench, px1bench::encodeAndWrite, px1bench::endRun, px1bench::finish, px1bench::freeWriter, px1bench::openRun, px1bench::reportRun, px1bench::running, px1bench::service, px1bench::start, px1bench::stepRun, px1bench::stepSource, px1bench::stepVerify, px1bench::syntheticLine, px1bench::timedWrite · **written by** px1bench::cleanup, px1bench::encodeAndWrite, px1bench::endRun, px1bench::finish, px1bench::freeWriter, px1bench::openRun, px1bench::reportRun, px1bench::start, px1bench::stepRun, px1bench::stepSource, px1bench::stepVerify, px1bench::syntheticLine, px1bench::timedWrite
- `px1bench::wk` :74 (global) [device,esp8266] — **read by** px1bench::cleanup, px1bench::endRun, px1bench::openRun, px1bench::service, px1bench::start, px1bench::stepRun, px1bench::stepSource, px1bench::stepVerify, px1bench::timedWrite · **written by** px1bench::cleanup, px1bench::start, px1bench::stepSource
- `px1bench::running` :76 [device,esp8266] — **reads** px1bench::st · **called by** maExPx1Bench, px1bench::service, px1bench::start, px1bench::stop
- `px1bench::runConfig` :78 [device,esp8266] — **called by** menuPx1BenchHint, px1bench::openRun, px1bench::reportRun, px1bench::runTableName
- `px1bench::runTableName` :84 [device,esp8266] — **calls** logPx1TableName, px1bench::runConfig, snprintf_P · **called by** menuPx1BenchHint, px1bench::reportRun
- `px1bench::resultLine` :90 [device,esp8266] — **calls** File::close, File::operator bool, File::write, MockLittleFS::open, NosdkLittleFS::open, px1bench::PathBuf::operator const char *, px1bench::path · **reads** LittleFS · **called by** px1bench::reportRun, px1bench::stepSource
- `px1bench::syntheticLine` :96 [device,esp8266] — **calls** snprintf_P · **reads** px1bench::st · **writes** px1bench::st · **called by** px1bench::stepSource
- `px1bench::freeWriter` :111 [device,esp8266] — **reads** px1bench::st · **writes** px1bench::st · **called by** px1bench::cleanup, px1bench::endRun
- `px1bench::cleanup` :112 [device,esp8266] — **calls** File::close, File::operator bool, LogReader::close, MockLittleFS::remove, NosdkLittleFS::remove, px1bench::PathBuf::operator const char *, px1bench::freeWriter, px1bench::path · **reads** LittleFS, px1bench::wk · **writes** px1bench::st, px1bench::wk · **called by** px1bench::finish
- `px1bench::finish` :125 [device,esp8266] — **calls** File::close, File::operator bool, File::read, MockLittleFS::open, NosdkLittleFS::open, menuLogStartSession, millis, platformLogImpl_P, px1bench::PathBuf::operator const char *, px1bench::cleanup, px1bench::path, px1bench::whyText · **reads** LittleFS, px1bench::st · **writes** menu_dirty, menu_log_record_enabled, px1bench::st · **called by** px1bench::reportRun, px1bench::service, px1bench::start, px1bench::stepRun, px1bench::stop
- `px1bench::start` :149 [device,esp8266] — **calls** File::operator bool, File::operator=, MockLittleFS::open, MockLittleFS::remove, MockSerial::printf_P, NosdkLittleFS::open, NosdkLittleFS::remove, Print::printf_P, flashguard::freeBytes, logAllowed, menuLogCloseRecorder, menuLogRefreshFiles, millis, px1bench::PathBuf::operator const char *, px1bench::State::operator=, px1bench::Work::Work, px1bench::finish, px1bench::path, px1bench::running · **reads** LittleFS, Serial, fs_ready, menu_log_record_enabled, px1bench::st, px1bench::wk · **writes** menu_dirty, menu_log_record_enabled, px1bench::st, px1bench::wk · **takes address** File::operator=, px1bench::State::operator= · **called by** maExPx1Bench
- `px1bench::stop` :170 [device,esp8266] — **calls** px1bench::finish, px1bench::running · **called by** maExPx1Bench, px1bench::service
- `px1bench::stepSource` :173 [device,esp8266] — **calls** File::close, File::write, LogReader::close, LogReader::open, LogReader::read, MockEsp::getCpuFreqMHz, NosdkESP::getCpuFreqMHz, platformFreeHeap, platformMicros, platformYield, px1bench::Result::operator=, px1bench::resultLine, px1bench::syntheticLine, snprintf_P · **reads** ESP, menu_log_file_count, menu_log_files, px1bench::st, px1bench::wk · **writes** menu_dirty, px1bench::st, px1bench::wk · **takes address** px1bench::Result::operator= · **called by** px1bench::service
- `px1bench::openRun` :208 [device,esp8266] — **calls** File::close, File::operator bool, File::operator=, File::write, MockLittleFS::open, NosdkLittleFS::open, logPx1WriterBytesFor, platformFreeHeap, px1::EncoderCore::attach, px1::EncoderCore::reset, px1::fileHeader, px1bench::PathBuf::operator const char *, px1bench::Result::operator=, px1bench::path, px1bench::runConfig · **reads** LittleFS, px1bench::st, px1bench::wk · **writes** px1bench::st · **takes address** File::operator=, px1bench::Result::operator= · **called by** px1bench::stepRun
- `px1bench::timedWrite` :237 [device,esp8266] — **calls** File::write, platformMicros · **reads** px1bench::st, px1bench::wk · **writes** px1bench::st · **called by** px1bench::encodeAndWrite, px1bench::stepRun
- `px1bench::encodeAndWrite` :243 [device,esp8266] — **calls** platformMicros, px1::EncoderCore::encodeBlock, px1bench::timedWrite · **reads** px1bench::st · **writes** px1bench::st · **called by** px1bench::endRun, px1bench::stepRun
- `px1bench::endRun` :252 [device,esp8266] — **calls** File::close, File::flush, platformMicros, px1bench::encodeAndWrite, px1bench::freeWriter · **reads** px1bench::st, px1bench::wk · **writes** px1bench::st · **called by** px1bench::stepRun
- `px1bench::reportRun` :265 [device,esp8266] — **calls** MockLittleFS::remove, MockSerial::printf_P, NosdkLittleFS::remove, Print::printf_P, logAllowed, px1bench::PathBuf::operator const char *, px1bench::finish, px1bench::path, px1bench::resultLine, px1bench::runConfig, px1bench::runTableName, snprintf_P · **reads** LittleFS, Serial, px1bench::st · **writes** menu_dirty, px1bench::st · **called by** px1bench::stepRun, px1bench::stepVerify
- `px1bench::stepRun` :297 [device,esp8266] — **calls** File::operator bool, File::read, platformMicros, platformYield, px1::EncoderCore::append, px1::EncoderCore::space, px1bench::encodeAndWrite, px1bench::endRun, px1bench::finish, px1bench::openRun, px1bench::reportRun, px1bench::timedWrite · **reads** px1bench::st, px1bench::wk · **writes** px1bench::st · **called by** px1bench::service
- `px1bench::stepVerify` :316 [device,esp8266] — **calls** File::close, File::operator=, File::read, LogReader::close, LogReader::open, LogReader::read, MockLittleFS::open, NosdkLittleFS::open, platformMicros, platformYield, px1bench::PathBuf::operator const char *, px1bench::path, px1bench::reportRun · **reads** LittleFS, px1bench::st, px1bench::wk · **writes** px1bench::st · **takes address** File::operator= · **called by** px1bench::service
- `px1bench::service` :339 [device,esp8266] — **calls** platformMicros, px1bench::finish, px1bench::running, px1bench::stepRun, px1bench::stepSource, px1bench::stepVerify, px1bench::stop · **reads** app_state, px1bench::st, px1bench::wk · **called by** appLoop

## `firmware/minespclone/src/log/px1.h` · 1 `#if` ranges not taken

- `px1::windowLog2` :51 [device,esp8266] — **called by** px1::fileHeader
- `px1::fileHeader` :53 [device,esp8266] — **calls** px1::windowLog2 · **called by** logconv::openNext, menuLogStartSession, px1bench::openRun
- `px1::Layout::forWindow` :84 [device,esp8266] — **calls** px1::Layout::Layout · **called by** px1::Decoder::begin, px1::EncoderCore::attach
- `px1::Layout::shortMaxDist` :89 [device,esp8266] — **called by** px1::EncoderCore::shortOk, px1::EncoderCore::usableLen
- `px1::Layout::shortMaxLen` :90 [device,esp8266] — **called by** px1::EncoderCore::shortOk, px1::EncoderCore::usableLen
- `px1::Lru::reset` :97 [device,esp8266] — **called by** px1::Decoder::begin, px1::EncoderCore::reset
- `px1::Lru::find` :99 [device,esp8266] — **called by** px1::EncoderCore::emitLiterals, px1::Lru::touch
- `px1::Lru::touch` :110 [device,esp8266] — **calls** px1::Lru::find · **called by** px1::Decoder::emit, px1::EncoderCore::emitLiterals, px1::EncoderCore::encodeBlock
- `px1::PairList::d` :123 [device,esp8266] — **called by** px1::Decoder::startOp, px1::EncoderCore::encodeBlock
- `px1::PairList::l` :124 [device,esp8266] — **called by** px1::Decoder::startOp, px1::EncoderCore::encodeBlock
- `px1::PairList::reset` :125 [device,esp8266] — **called by** px1::Decoder::begin, px1::EncoderCore::reset
- `px1::PairList::touch` :126 [device,esp8266] — **called by** px1::Decoder::startLz, px1::EncoderCore::encodeBlock
- `px1::countBits` :137 [device,esp8266] — **called by** px1::EncoderCore::emitLiterals, px1::EncoderCore::encodeBlock, px1::EncoderCore::longCost
- `px1::vlqGroups` :138 [device,esp8266] — **called by** px1::BitWriter::vlq, px1::EncoderCore::longCost
- `px1::BitWriter::begin` :142 [device,esp8266] — **called by** px1::EncoderCore::encodeBlock
- `px1::BitWriter::put` :143 [device,esp8266] — **called by** px1::BitWriter::align, px1::BitWriter::count, px1::BitWriter::vlq, px1::EncoderCore::emitLiterals, px1::EncoderCore::emitRaw, px1::EncoderCore::encodeBlock
- `px1::BitWriter::align` :150 [device,esp8266] — **calls** px1::BitWriter::put · **called by** px1::EncoderCore::encodeBlock
- `px1::BitWriter::count` :151 [device,esp8266] — **calls** px1::BitWriter::put · **called by** px1::EncoderCore::emitLiterals, px1::EncoderCore::emitRaw, px1::EncoderCore::encodeBlock
- `px1::BitWriter::vlq` :157 [device,esp8266] — **calls** px1::BitWriter::put, px1::vlqGroups · **called by** px1::EncoderCore::encodeBlock
- `px1::EncoderCore::tableBytes` :184 [device,esp8266] — **called by** px1::EncoderCore::attach, px1::EncoderCore::reset, px1::EncoderCore::storageBytes
- `px1::EncoderCore::storageBytes` :186 [device,esp8266] — **calls** px1::EncoderCore::tableBytes · **called by** logPx1WriterBytesFor, logPx1WriterBytesOf
- `px1::EncoderCore::attach` :189 [device,esp8266] — **calls** px1::EncoderCore::tableBytes, px1::Layout::forWindow, px1::Layout::operator= · **takes address** px1::Layout::operator= · **called by** logconv::openNext, menuLogStartSession, px1::Encoder::reset, px1bench::openRun
- `px1::EncoderCore::reset` :194 [device,esp8266] — **calls** px1::EncoderCore::tableBytes, px1::Lru::reset, px1::PairList::reset · **called by** logconv::openNext, menuLogStartSession, px1::Encoder::reset, px1bench::openRun
- `px1::EncoderCore::space` :198 [device,esp8266] — **called by** FilesBundle::fill, FilesPx1Download::fill, logconv::emitText, menuLogRecordWrite, px1::EncoderCore::append, px1bench::stepRun
- `px1::EncoderCore::append` :199 [device,esp8266] — **calls** px1::EncoderCore::space · **called by** logconv::emitText, menuLogRecordWrite, px1bench::stepRun
- `px1::EncoderCore::setFor` :203 [device,esp8266] — **called by** px1::EncoderCore::findMatch, px1::EncoderCore::insertUpTo
- `px1::EncoderCore::insertUpTo` :207 [device,esp8266] — **calls** px1::EncoderCore::setFor · **called by** px1::EncoderCore::encodeBlock
- `px1::EncoderCore::lenAt` :217 [device,esp8266] — **called by** px1::EncoderCore::encodeBlock, px1::EncoderCore::findMatch
- `px1::EncoderCore::scanWords` :224 [device,esp8266] — **calls** __builtin_assume_aligned · **takes address** px1::EncoderCore::scanWords::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/../net/../log/px1.h:231:18)::operator() · **called by** px1::EncoderCore::findMatch
- `px1::EncoderCore::findMatch` :255 [device,esp8266] — **calls** px1::EncoderCore::lenAt, px1::EncoderCore::scanWords, px1::EncoderCore::setFor · **called by** px1::EncoderCore::encodeBlock
- `px1::EncoderCore::shortOk` :280 [device,esp8266] — **calls** px1::Layout::shortMaxDist, px1::Layout::shortMaxLen · **called by** px1::EncoderCore::encodeBlock, px1::EncoderCore::lzCost
- `px1::EncoderCore::longCost` :282 [device,esp8266] — **calls** px1::countBits, px1::vlqGroups · **called by** px1::EncoderCore::encodeBlock, px1::EncoderCore::lzCost
- `px1::EncoderCore::usableLen` :285 [device,esp8266] — **calls** px1::Layout::shortMaxDist, px1::Layout::shortMaxLen · **called by** px1::EncoderCore::encodeBlock
- `px1::EncoderCore::lzCost` :290 [device,esp8266] — **calls** px1::EncoderCore::longCost, px1::EncoderCore::shortOk · **called by** px1::EncoderCore::lzGain
- `px1::EncoderCore::lzGain` :294 [device,esp8266] — **calls** px1::EncoderCore::lzCost · **called by** px1::EncoderCore::encodeBlock
- `px1::EncoderCore::emitRaw` :295 [device,esp8266] — **calls** px1::BitWriter::count, px1::BitWriter::put · **called by** px1::EncoderCore::emitLiterals, px1::EncoderCore::encodeBlock
- `px1::EncoderCore::emitLiterals` :301 [device,esp8266] — **calls** px1::BitWriter::count, px1::BitWriter::put, px1::EncoderCore::emitRaw, px1::Lru::Lru, px1::Lru::find, px1::Lru::touch, px1::countBits · **called by** px1::EncoderCore::encodeBlock
- `px1::EncoderCore::encodeBlock` :317 [device,esp8266] — **calls** px1::BitWriter::BitWriter, px1::BitWriter::align, px1::BitWriter::begin, px1::BitWriter::count, px1::BitWriter::put, px1::BitWriter::vlq, px1::EncoderCore::emitLiterals, px1::EncoderCore::emitRaw, px1::EncoderCore::findMatch, px1::EncoderCore::insertUpTo, px1::EncoderCore::lenAt, px1::EncoderCore::longCost, px1::EncoderCore::lzGain, px1::EncoderCore::shortOk, px1::EncoderCore::usableLen, px1::Lru::Lru, px1::Lru::operator=, px1::Lru::touch, px1::PairList::PairList, px1::PairList::d, px1::PairList::l, px1::PairList::operator=, px1::PairList::touch, px1::countBits · **takes address** px1::Lru::operator=, px1::PairList::operator= · **called by** FilesBundle::fill, FilesPx1Download::fill, logconv::emitText, logconv::service, menuLogPx1Drain, px1bench::encodeAndWrite
- `px1::Encoder::reset` :413 [device,esp8266] — **calls** px1::EncoderCore::attach, px1::EncoderCore::reset · **called by** filesApiBundle, filesApiDownload
- `px1::Decoder::begin` :435 [device,esp8266] — **calls** px1::Layout::forWindow, px1::Layout::operator=, px1::Lru::reset, px1::PairList::reset · **takes address** px1::Layout::operator= · **indirect** via px1::Decoder::rd · **called by** LogReader::restart, filesUploadBody
- `px1::Decoder::readBit` :446 [device,esp8266] — **indirect** via px1::Decoder::rd · **called by** px1::Decoder::bits, px1::Decoder::readCount, px1::Decoder::readVlq
- `px1::Decoder::bits` :454 [device,esp8266] — **calls** px1::Decoder::readBit · **called by** px1::Decoder::get, px1::Decoder::readCount, px1::Decoder::readVlq, px1::Decoder::startOp
- `px1::Decoder::readCount` :455 [device,esp8266] — **calls** px1::Decoder::bits, px1::Decoder::readBit · **called by** px1::Decoder::startOp
- `px1::Decoder::readVlq` :456 [device,esp8266] — **calls** px1::Decoder::bits, px1::Decoder::readBit · **called by** px1::Decoder::startOp
- `px1::Decoder::emit` :457 [device,esp8266] — **calls** px1::Lru::touch · **called by** px1::Decoder::get
- `px1::Decoder::nextBlock` :461 [device,esp8266] — **indirect** via px1::Decoder::rd · **called by** px1::Decoder::get
- `px1::Decoder::startLz` :471 [device,esp8266] — **calls** px1::PairList::touch · **called by** px1::Decoder::startOp
- `px1::Decoder::startOp` :475 [device,esp8266] — **calls** px1::Decoder::bits, px1::Decoder::readCount, px1::Decoder::readVlq, px1::Decoder::startLz, px1::PairList::d, px1::PairList::l · **called by** px1::Decoder::get
- `px1::Decoder::get` :509 [device,esp8266] — **calls** px1::Decoder::bits, px1::Decoder::emit, px1::Decoder::nextBlock, px1::Decoder::startOp · **called by** LogReader::fetch, filesUploadBlock

## `firmware/minespclone/src/net/device_files.h` · 8 `#if` ranges not taken

- `files_active_log` :22 (global) [device,esp8266] — **read by** filesApiList, filesIsActiveLogUnder
- `filesPathOk` :34 [device,esp8266] — **calls** String::length, String::operator[] · **takes address** String::operator[] · **called by** filesApiOp, filesGate, filesUploadBody
- `filesParam` :49 [device,esp8266] — **calls** AsyncWebParameter::value, AsyncWebServerRequest::getParam, AsyncWebServerRequest::hasParam, Param::value, String::operator= · **takes address** String::operator= · **called by** filesApiDownload, filesApiOp, filesGate, filesUploadBody
- `filesNumParam` :54 [device,esp8266] — **calls** AsyncWebParameter::value, AsyncWebServerRequest::getParam, AsyncWebServerRequest::hasParam, Param::value, String::String, String::length, String::operator[] · **takes address** String::operator[] · **called by** filesApiBundle, filesApiDownload, filesApiList, filesApiRead, filesUploadBody
- `filesGate` :67 [device,esp8266] — **calls** AsyncWebServerRequest::send, AsyncWebServerRequest::send_P, MockEsp::getFreeHeap, NosdkESP::getFreeHeap, String::String, String::endsWith, String::length, String::operator=, String::remove, adminAuth, filesParam, filesPathOk, snprintf_P · **reads** ESP · **takes address** String::operator= · **called by** filesApiBundle, filesApiDownload, filesApiList, filesApiOp, filesApiRead, filesApiStat
- `filesJsonName` :82 [device,esp8266] — **calls** AsyncResponseStream::print, Print::print · **called by** filesApiList
- `filesApiList` :96 [device,esp8266] — **calls** 30: AsyncResponseStream::addHeader, AsyncResponseStream::print, AsyncResponseStream::printf_P, AsyncWebServerRequest::beginResponseStream, AsyncWebServerRequest::send, AsyncWebServerRequest::send_P, AsyncWebServerResponse::addHeader, Dir::fileName, Dir::fileSize, Dir::isDirectory, Dir::next, FSInfo::FSInfo, MockEsp::getFreeHeap, MockLittleFS::exists, MockLittleFS::info, MockLittleFS::openDir, NosdkESP::getFreeHeap, NosdkLittleFS::exists, NosdkLittleFS::info, NosdkLittleFS::openDir, Print::print, Print::printf_P, String::String, String::c_str, ... (query for all) · **reads** ESP, LittleFS, files_active_log · **takes address** String::operator!=, filesApiList::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/../net/device_files.h:128:15)::operator() · **indirect** via files_active_log
- `filesApiStat` :156 [device,esp8266] — **calls** AsyncWebServerRequest::beginResponse, AsyncWebServerRequest::send, AsyncWebServerRequest::send_P, AsyncWebServerResponse::addHeader, File::close, File::isDirectory, File::operator bool, File::size, MockLittleFS::open, NosdkLittleFS::open, String::String, filesGate, snprintf_P · **reads** LittleFS
- `filesApiRead` :171 [device,esp8266] — **calls** AsyncResponseStream::addHeader, AsyncResponseStream::write, AsyncWebServerRequest::beginResponseStream, AsyncWebServerRequest::send, AsyncWebServerRequest::send_P, AsyncWebServerResponse::addHeader, File::close, File::isDirectory, File::operator bool, File::read, File::seek, File::size, MockLittleFS::open, NosdkLittleFS::open, String::String, String::operator const char *, filesGate, filesNumParam · **reads** LittleFS
- `filesWorldRunning` :209 [device,esp8266] — **reads** app_state · **called by** filesApiList, filesApiOp, filesServiceOps, filesUploadBody
- `files_log_flush_req` :210 (global) [device,esp8266] — **read by** appLoop · **written by** appLoop, filesApiLogFlush
- `filesIsActiveLogUnder` :211 [device,esp8266] — **calls** String::c_str, String::length, String::operator== · **reads** files_active_log · **takes address** String::operator== · **indirect** via files_active_log · **called by** filesApiOp, filesUploadBody
- `filesIsDir` :218 [device,esp8266] — **calls** File::close, File::isDirectory, File::operator bool, MockLittleFS::open, NosdkLittleFS::open, String::operator== · **reads** LittleFS · **takes address** String::operator== · **called by** filesApiOp, filesCopyTree, filesRemoveTree, filesTreeSize, filesUploadBody
- `filesParent` :225 [device,esp8266] — **calls** String::String, String::lastIndexOf, String::substring · **called by** filesApiOp, filesUploadBody
- `files_op` :231 (global) [device,esp8266] — **read by** filesApiOp, filesApiOpStatus, filesServiceOps · **written by** filesApiOp, filesServiceOps
- `filesTreeSize` :234 [device,esp8266] — **calls** Dir::fileName, Dir::fileSize, Dir::isDirectory, Dir::next, File::close, File::operator bool, File::size, MockLittleFS::open, MockLittleFS::openDir, NosdkLittleFS::open, NosdkLittleFS::openDir, String::operator+, String::operator==, filesIsDir, filesTreeSize, operator+ · **reads** LittleFS · **takes address** String::operator+, String::operator==, operator+ · **called by** filesServiceOps, filesTreeSize
- `filesFirstChild` :253 [device,esp8266] — **calls** Dir::fileName, Dir::next, MockLittleFS::openDir, NosdkLittleFS::openDir, String::operator= · **reads** LittleFS · **takes address** String::operator= · **called by** filesRemoveTree
- `filesRemoveTree` :269 [device,esp8266] — **calls** MockLittleFS::exists, MockLittleFS::remove, MockLittleFS::rmdir, NosdkLittleFS::exists, NosdkLittleFS::remove, NosdkLittleFS::rmdir, String::String, String::operator const char *, String::operator+, filesFirstChild, filesIsDir, filesRemoveTree, platformYield · **reads** LittleFS · **takes address** String::operator+ · **called by** filesRemoveTree, filesServiceOps
- `filesCopyFile` :279 [device,esp8266] — **calls** File::close, File::operator bool, File::read, File::size, File::write, MockLittleFS::open, MockLittleFS::remove, NosdkLittleFS::open, NosdkLittleFS::remove, String::operator const char *, flashguard::noteWritten, platformYield · **reads** LittleFS · **called by** filesCopyTree
- `filesCopyTree` :298 [device,esp8266] — **calls** Dir::fileName, Dir::next, MockLittleFS::mkdir, MockLittleFS::openDir, NosdkLittleFS::mkdir, NosdkLittleFS::openDir, String::String, String::operator const char *, String::operator+, String::operator=, filesCopyFile, filesCopyTree, filesIsDir · **reads** LittleFS · **takes address** String::operator+, String::operator= · **called by** filesCopyTree, filesServiceOps
- `filesServiceOps` :323 [device,esp8266] — **calls** MockLittleFS::mkdir, MockLittleFS::rename, NosdkLittleFS::mkdir, NosdkLittleFS::rename, String::String, String::c_str, String::operator const char *, filesCopyTree, filesRemoveTree, filesTreeSize, filesWorldRunning, flashguard::freeBytes, flashguard::probe, platformFlashCopy, platformLogImpl_P, snprintf_P · **reads** LittleFS, files_op · **writes** files_op · **called by** appLoop
- `filesReplyJson` :351 [device,esp8266] — **calls** AsyncWebServerRequest::beginResponse, AsyncWebServerRequest::send, AsyncWebServerResponse::addHeader, String::String · **called by** filesApiOp, filesApiOpStatus, filesApiUpload
- `filesApiOp` :356 [device,esp8266] — **calls** AsyncWebServerRequest::send_P, MockLittleFS::exists, NosdkLittleFS::exists, String::String, String::c_str, String::endsWith, String::length, String::operator const char *, String::operator==, String::operator[], String::remove, filesGate, filesIsActiveLogUnder, filesIsDir, filesParam, filesParent, filesPathOk, filesReplyJson, filesWorldRunning, snprintf_P · **reads** LittleFS, files_op · **writes** files_op · **takes address** String::operator==, String::operator[]
- `filesApiOpStatus` :392 [device,esp8266] — **calls** adminAuth, filesReplyJson, snprintf_P · **reads** files_op
- `filesApiLogFlush` :401 [device,esp8266] — **calls** AsyncWebServerRequest::send, adminAuth · **writes** files_log_flush_req
- `FilesPx1Download::fill` :417 [device,esp8266] — **calls** File::read, px1::EncoderCore::encodeBlock, px1::EncoderCore::space · **called by** filesApiDownload
- `FilesDirIter::open` :459 [device,esp8266] — **calls** Dir::operator=, MockLittleFS::exists, MockLittleFS::openDir, NosdkLittleFS::exists, NosdkLittleFS::openDir, String::operator const char *, String::operator!= · **reads** LittleFS · **takes address** Dir::operator=, String::operator!= · **called by** filesApiBundle
- `FilesDirIter::next` :460 [device,esp8266] — **calls** Dir::fileName, Dir::fileSize, Dir::isDirectory, Dir::next, String::operator= · **takes address** String::operator= · **called by** FilesBundle::advance
- `FilesBundle::endRecord` :477 [device,esp8266] — **called by** FilesBundle::advance
- `FilesBundle::advance` :482 [device,esp8266] — **calls** File::operator bool, File::operator=, FilesBundle::endRecord, FilesDirIter::next, MockLittleFS::open, NosdkLittleFS::open, String::String, String::c_str, String::length, String::operator+, String::operator==, operator+ · **reads** LittleFS · **takes address** File::operator=, String::operator+, String::operator==, operator+ · **called by** FilesBundle::produce
- `FilesBundle::produce` :503 [device,esp8266] — **calls** File::close, File::read, FilesBundle::advance · **called by** FilesBundle::fill
- `FilesBundle::fill` :519 [device,esp8266] — **calls** FilesBundle::produce, px1::EncoderCore::encodeBlock, px1::EncoderCore::space · **called by** filesApiBundle
- `filesApiBundle` :535 [device,esp8266] — **calls** AsyncWebServerRequest::beginChunkedResponse, AsyncWebServerRequest::send, AsyncWebServerRequest::send_P, AsyncWebServerResponse::addHeader, FilesBundle::FilesBundle, FilesBundle::fill, FilesDirIter::open, MockEsp::getFreeHeap, NosdkESP::getFreeHeap, String::String, String::operator=, filesGate, filesNumParam, px1::Encoder::reset, std::shared_ptr::operator->, std::shared_ptr::shared_ptr<T> · **reads** ESP · **takes address** String::operator=, std::shared_ptr::operator->
- `FilesUpload::rd` :571 [device,esp8266] — no calls or globals
- `FilesUpload::fail` :573 [device,esp8266] — **calls** platformFlashCopy · **called by** filesApiUpload, filesUploadBlock, filesUploadBody
- `files_upload` :575 (global) [device,esp8266] — **read by** filesApiUpload, filesUploadBody, filesUploadDrop · **written by** filesApiUpload, filesUploadBody, filesUploadDrop
- `files_upload_last_ms` :576 (global) [device,esp8266] — **read by** filesUploadBody · **written by** filesUploadBody
- `filesUploadDrop` :577 [device,esp8266] — **calls** File::close, File::operator bool, MockLittleFS::remove, NosdkLittleFS::remove · **reads** LittleFS, files_upload · **writes** files_upload · **called by** filesUploadBody
- `filesUploadBlock` :583 [device,esp8266] — **calls** File::write, FilesUpload::fail, flashguard::noteWritten, px1::Decoder::get · **called by** filesUploadBody
- `filesUploadBody` :601 [device,esp8266] — **calls** 27: AsyncWebServerRequest::hasParam, File::operator bool, File::operator=, FilesUpload::FilesUpload, FilesUpload::fail, MockLittleFS::exists, MockLittleFS::open, NosdkLittleFS::exists, NosdkLittleFS::open, String::String, String::operator const char *, String::operator=, String::operator==, adminAuth, filesIsActiveLogUnder, filesIsDir, filesNumParam, filesParam, filesParent, filesPathOk, filesUploadBlock, filesUploadDrop, filesWorldRunning, flashguard::freeBytes, ... (query for all) · **reads** LittleFS, files_upload, files_upload_last_ms · **writes** files_upload, files_upload_last_ms · **takes address** File::operator=, FilesUpload::rd, String::operator=, String::operator== · **called by** MscRouter::handleBody
- `filesApiUpload` :651 [device,esp8266] — **calls** AsyncWebServerRequest::send, AsyncWebServerRequest::send_P, File::close, File::operator bool, FilesUpload::fail, MockLittleFS::exists, MockLittleFS::remove, MockLittleFS::rename, NosdkLittleFS::exists, NosdkLittleFS::remove, NosdkLittleFS::rename, String::String, String::c_str, String::operator const char *, adminAuth, filesReplyJson, flashguard::probe, platformLogImpl_P, snprintf_P · **reads** LittleFS, files_upload · **writes** files_upload
- `filesApiDownload` :676 [device,esp8266] — **calls** 30: AsyncWebServerRequest::beginChunkedResponse, AsyncWebServerRequest::beginResponse, AsyncWebServerRequest::send, AsyncWebServerRequest::send_P, AsyncWebServerResponse::addHeader, File::close, File::isDirectory, File::operator bool, File::operator=, File::read, File::seek, File::size, FilesPx1Download::FilesPx1Download, FilesPx1Download::fill, MockEsp::getFreeHeap, MockLittleFS::open, NosdkESP::getFreeHeap, NosdkLittleFS::open, String::String, String::endsWith, String::operator const char *, String::operator!=, filesApiDownload::Tail::Tail, filesGate, ... (query for all) · **reads** ESP, LittleFS · **takes address** File::operator=, String::operator!=, std::shared_ptr::operator->
- `fileRoutes` :974 [device,esp8266] — **calls** AsyncWebServerRequest::send_P, adminAuth, fileRoutes::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/../net/device_files.h:986:3)::operator void (*)(AsyncWebServerRequest *), mscRoute · **takes address** filesApiBundle, filesApiDownload, filesApiList, filesApiLogFlush, filesApiOp, filesApiOpStatus, filesApiRead, filesApiStat, filesApiUpload · **called by** initWifiAndWebSocket

## `firmware/minespclone/src/net/route_table.h`

- `MscRouteTable::add` :26 [device,esp8266] — **called by** mscRoute
- `MscRouteTable::find` :33 [device,esp8266] — **calls** platformStrcmpP · **called by** MscRouter::canHandle, MscRouter::handleRequest
- `msc_routes` :46 (global) [device,esp8266] — **read by** MscRouter::canHandle, MscRouter::handleRequest, mscRoute
- `mscRoute` :47 [device,esp8266] — **calls** MscRouteTable::add · **reads** msc_routes · **called by** adminRoutes, fileRoutes, initWifiAndWebSocket

## `firmware/minespclone/src/net/server.h` · 4 `#if` ranges not taken

- `DEFAULT_STA_SSID` :21 (global) [device,esp8266] — unused here
- `DEFAULT_STA_PASS` :22 (global) [device,esp8266] — unused here
- `AP_SSID` :23 (global) [device,esp8266] — **read by** applyWifiConfig, pollWifiStatusAsync, wifiManagerConnectCandidate, wifiManagerStartScan
- `AP_PASS` :24 (global) [device,esp8266] — **read by** applyWifiConfig, pollWifiStatusAsync, wifiManagerConnectCandidate, wifiManagerStartScan
- `http_server` :26 (global) [device,esp8266] — **read by** initWifiAndWebSocket
- `NET_HOSTNAME` :35 (global) [device,esp8266] — **read by** netPortalApply, netPortalLanding
- `net_portal_enabled` :36 (global) [device,esp8266] — **read by** maWfPortal, mvWfPortal, netPortalApply, saveConfig · **written by** loadConfig, maWfPortal
- `net_dns` :37 (global) [device,esp8266] — **read by** netPortalApply, netPortalService
- `net_dns_running` :38 (global) [device,esp8266] — **read by** netPortalApply, netPortalForeignHost, netPortalService, tftNameLinkOk · **written by** netPortalApply
- `net_mdns_running` :38 (global) [device,esp8266] — **read by** netPortalApply, netPortalService, tftNameLinkOk · **written by** netPortalApply
- `netPortalApply` :39 [device,esp8266] — **calls** DNSServer::setErrorReplyCode, DNSServer::start, DNSServer::stop, MockMDNS::addService, MockMDNS::begin, MockMDNS::end, MockWiFi::getMode, MockWiFi::softAPIP, NosdkMDNS::addService, NosdkMDNS::begin, NosdkMDNS::end, NosdkWiFi::getMode, NosdkWiFi::softAPIP, String::String, platformHeapTraceP, platformLogImpl_P · **reads** MDNS, NET_HOSTNAME, WiFi, net_dns, net_dns_running, net_mdns_running, net_portal_enabled · **writes** net_dns_running, net_mdns_running · **called by** applyWifiConfig, maWfPortal, pollWifiStatusAsync
- `netPortalService` :59 [device,esp8266] — **calls** DNSServer::processNextRequest, MockMDNS::update, NosdkMDNS::update · **reads** MDNS, net_dns, net_dns_running, net_mdns_running · **called by** appLoop
- `ws_server` :66 (global) [device,esp8266] — **read by** appLoop, broadcastTelemetry, handleCameraCommand, initWifiAndWebSocket, platformLogImpl_P · **address taken by** initWifiAndWebSocket
- `ws_console_capture` :67 (global) [device,esp8266] — **written by** updatePlayer
- `ws_ctrl` :85 (global) [device,esp8266] — **read by** appLoop, appSetup, applyWifiConfig, broadcastTelemetry, dispatchSerialRemotePacket, menuLogSelectionHint, menuRenderConsole, menuStatusSync, netPortalForeignHost, netPortalLanding, onAsyncWsEvent, pollWifiStatusAsync, renderLcdWorld, renderOledMenuPage, renderOledWorld, renderServerStatsDisplay, serviceAdmin, tftNameLinkOk, updateMenuInput, updatePlayer, wifiManagerConnectCandidate · **written by** appLoop, applyWifiConfig, clearCameraInput, dispatchSerialRemotePacket, onAsyncWsEvent, pollWifiStatusAsync, startWorldFromMenu, stopWorldFromMenu, updatePlayer, wifiManagerConnectCandidate
- `netPortalForeignHost` :92 [device,esp8266] — **calls** AsyncWebServerRequest::host, String::c_str, snprintf_P · **reads** net_dns_running, ws_ctrl · **called by** MscRouter::canHandle, MscRouter::handleRequest
- `netPortalLanding` :103 [device,esp8266] — **calls** AsyncWebServerRequest::beginResponse, AsyncWebServerRequest::send, AsyncWebServerResponse::addHeader, String::String, snprintf_P · **reads** NET_HOSTNAME, ws_ctrl · **called by** MscRouter::handleRequest
- `applyWifiConfig` :518 [device,esp8266] — **calls** IPAddress::operator[], MinespcloneDiag::setStage, MockWiFi::begin, MockWiFi::disconnect, MockWiFi::mode, MockWiFi::persistent, MockWiFi::setSleepMode, MockWiFi::softAP, MockWiFi::softAPIP, NosdkWiFi::begin, NosdkWiFi::disconnect, NosdkWiFi::mode, NosdkWiFi::persistent, NosdkWiFi::setSleepMode, NosdkWiFi::softAP, NosdkWiFi::softAPIP, millis, netPortalApply, platformHeapTraceP, platformLogImpl_P, snprintf_P, textCopy · **reads** AP_PASS, AP_SSID, WiFi, cfg, ws_ctrl · **writes** menu_dirty, menu_sync_req, ws_ctrl · **takes address** IPAddress::operator[] · **called by** initWifiAndWebSocket, maWfReconnect, menuWifiModePick, pollWifiStatusAsync, serviceAdmin, updateMenuInput, wifiManagerHandleInput
- `pollWifiStatusAsync` :580 [device,esp8266] — **calls** IPAddress::operator[], MockWiFi::localIP, MockWiFi::mode, MockWiFi::softAP, MockWiFi::softAPIP, MockWiFi::status, NosdkWiFi::localIP, NosdkWiFi::mode, NosdkWiFi::softAP, NosdkWiFi::softAPIP, NosdkWiFi::status, applyWifiConfig, millis, netPortalApply, platformLogImpl_P, saveConfig, snprintf_P · **reads** AP_PASS, AP_SSID, WiFi, cfg, wifi_candidate_pending, wifi_candidate_ssid, wifi_password_input, ws_ctrl · **writes** cfg, menu_dirty, menu_sync_req, wifi_candidate_pending, wifi_manager_connect_state, wifi_password_input, wifi_ui_page, ws_ctrl · **takes address** IPAddress::operator[] · **called by** appLoop
- `adminPending` :653 (global) [device,esp8266] — **read by** queueAdmin, serviceAdmin
- `adminBusy` :654 (global) [device,esp8266] — **read by** queueAdmin · **written by** serviceAdmin
- `adminStatus` :655 (global) [device,esp8266] — **read by** adminRoutes, serviceAdmin
- `adminResult` :656 (global) [device,esp8266] — **read by** serviceAdmin · **written by** serviceAdmin
- `queueAdmin` :657 [device,esp8266] — **calls** AdminCommand::operator= · **reads** adminBusy, adminPending · **takes address** AdminCommand::operator= · **called by** adminRoutes, onAsyncWsEvent, updatePlayer
- `serviceAdmin` :658 [device,esp8266] — **calls** AdminCommand::operator=, MinespcloneDiag::recordAdminHeapSnapshot, MinespcloneDiag::setStageQuiet, MockEsp::getFreeHeap, NosdkESP::getFreeHeap, applyWifiConfig, applyWorldPreset, millis, newWorldGeneratorVersion, regionstore::cacheBytes, regionstore::configuredCache, regionstore::resizeCache, saveConfig, saveFullWorldStateToFlash, snprintf_P, startWorldFromMenu, stopWorldFromMenu, viewRemotePoolAllowed, viewRequestedPool, viewSetRemotePool · **reads** ESP, adminPending, adminResult, adminStatus, app_state, bench_active, cfg, generatorVersion, worldSeed, ws_ctrl · **writes** adminBusy, adminResult, cfg, generatorVersion, menu_dirty, menu_sync_req, worldSeed · **takes address** AdminCommand::operator= · **called by** appLoop
- `adminAuth` :704 [device,esp8266] — **calls** AsyncWebServerRequest::authenticate, AsyncWebServerRequest::requestAuthentication · **called by** adminRoutes, fileRoutes, filesApiLogFlush, filesApiOpStatus, filesApiUpload, filesGate, filesUploadBody, initWifiAndWebSocket
- `adminNumber` :706 [device,esp8266] — **calls** AsyncWebParameter::value, AsyncWebServerRequest::getParam, AsyncWebServerRequest::hasParam, Param::value, String::String, String::length, String::operator[] · **takes address** String::operator[] · **called by** adminRoutes
- `adminSeed` :707 [device,esp8266] — **calls** AsyncWebParameter::value, AsyncWebServerRequest::getParam, AsyncWebServerRequest::hasParam, Param::value, String::String, String::length, String::operator[] · **takes address** String::operator[] · **called by** adminRoutes
- `adminRoutes` :711 [device,esp8266] — **calls** AsyncWebParameter::value, AsyncWebServerRequest::beginResponse, AsyncWebServerRequest::getParam, AsyncWebServerRequest::hasHeader, AsyncWebServerRequest::hasParam, AsyncWebServerRequest::send, AsyncWebServerRequest::send_P, AsyncWebServerResponse::addHeader, Param::value, String::String, String::c_str, String::length, String::operator==, adminAuth, adminNumber, adminRoutes::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/../net/server.h:712:2)::operator void (*)(AsyncWebServerRequest *), adminRoutes::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/../net/server.h:713:2)::operator void (*)(AsyncWebServerRequest *), adminRoutes::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/../net/server.h:724:2)::operator void (*)(AsyncWebServerRequest *), adminSeed, mscRoute, queueAdmin · **reads** adminStatus · **takes address** String::operator== · **called by** initWifiAndWebSocket
- `MscRouter::canHandle` :729 [device,esp8266] — **calls** AsyncWebServerRequest::method, AsyncWebServerRequest::url, MscRouteTable::find, String::c_str, netPortalForeignHost · **reads** msc_routes
- `MscRouter::handleRequest` :732 [device,esp8266] — **calls** AsyncWebServerRequest::method, AsyncWebServerRequest::send, AsyncWebServerRequest::url, MscRouteTable::find, String::c_str, netPortalForeignHost, netPortalLanding · **reads** msc_routes · **indirect** via MscRouter::handleRequest::fn
- `MscRouter::isRequestHandlerTrivial` :737 [device,esp8266] — no calls or globals
- `MscRouter::handleBody` :739 [device,esp8266] — **calls** AsyncWebServerRequest::url, String::c_str, filesUploadBody
- `msc_router` :743 (global) [device,esp8266] — **address taken by** initWifiAndWebSocket
- `onAsyncWsEvent` :745 [device,esp8266] — **calls** AsyncWebSocket::count, AsyncWebSocketClient::text, BenchCamera::operator=, BenchRequest::operator=, String::String, deviceBenchWidthAllowed, deviceRendererAllowed, millis, queueAdmin, validPlaneWidth · **reads** bench_hold, bench_request, camera_hold, camera_request, requested_stats_toggle, ws_ctrl · **writes** bench_cancel, bench_requested, camera_command, menu_dirty, player, requested_renderer, requested_stats_toggle, requested_sweep_width, ws_ctrl · **takes address** BenchCamera::operator=, BenchRequest::operator=
- `initWifiAndWebSocket` :858 [device,esp8266] — **calls** AsyncWebServer::addHandler, AsyncWebServer::begin, AsyncWebServerRequest::send_P, AsyncWebSocket::onEvent, AsyncWebSocket::setAuthentication, MinespcloneDiag::setStage, adminAuth, adminRoutes, applyWifiConfig, fileRoutes, initWifiAndWebSocket::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/../net/server.h:872:3)::operator void (*)(AsyncWebServerRequest *), initWifiAndWebSocket::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/app/../net/server.h:877:3)::operator void (*)(AsyncWebServerRequest *), mscRoute, platformHeapTraceP · **reads** http_server, ws_server · **takes address** msc_router, onAsyncWsEvent, ws_server · **called by** appSetup
- `broadcastTelemetry` :889 [device,esp8266] — **calls** AsyncWebSocket::availableForWriteAll, AsyncWebSocket::textAll, MockEsp::getFreeHeap, NosdkESP::getFreeHeap, getBlockName, millis, poolFreeCount, regionstore::cacheBytes, snprintf_P · **reads** ESP, active_pool_slots, plane_width, player, regionstore::cacheStats, renderer_mode, stream_offset_x, stream_offset_z, sweep_diagnostics, sweep_stats, ws_ctrl, ws_server · **called by** appLoop

## `firmware/minespclone/src/oled/device_oled_2bit.h`

- `oled2::gameplay` :15 (global) [device,esp8266] — **read by** maO2Gameplay, mvO2Gameplay, oled2::gameplayHeapReserve, oled2::settingsSave, renderOledWorld · **written by** maO2Gameplay, oled2::settingsLoad
- `oled2::gameplay_failed` :16 (global) [device,esp8266] — **read by** mvO2Gameplay, renderOledWorld · **written by** maO2Gameplay, oled2::gameplayHeapReserve, renderOledWorld
- `oled2::saved` :17 (global) [device,esp8266] — **read by** maO2Apply, maO2Gameplay, menuEnterPage, menuLeavePage, mvO2Gameplay, oled2::demoExit, oled2::demoStart, oled2::gameplayHeapReserve, oled2::settingsLoad, oled2::settingsSave, renderOledWorld · **address taken by** oled2::liveChanged
- `oled2::live` :18 (global) [device,esp8266] — **read by** maO2Apply, menuBuildItems, menuEnterPage, menuLeavePage, menuO2SettingRow, oled2::demoApply, oled2::demoDrawInto, oled2::demoExit, oled2::demoInput, oled2::demoStart, oled2::drawPrompt, oled2::gameBody, oled2::labLogRow, oled2::menuIndexOfRow, oled2::menuRowAt, oled2::menuRowCount, oled2::service, oled2::settingsLoad · **written by** oled2::demoApply · **address taken by** oled2::liveChanged
- `oled2::menu_page` :46 (global) [device,esp8266] — **read by** menuItemCountForState, menuO2SettingRow, menuTftItemIdForIndex, menuTitleForState, oled2::menuIndexOfRow, oled2::menuRowAt, oled2::menuRowCount · **written by** menuEnterPage, menuLeavePage, menuO2SettingRow
- `oled2::menuRowCount` :47 [device,esp8266] — **calls** oled2::rowVisible · **reads** oled2::live, oled2::menu_page · **called by** menuItemCountForState, menuTftItemIdForIndex
- `oled2::menuRowAt` :52 [device,esp8266] — **calls** oled2::rowVisible · **reads** oled2::live, oled2::menu_page · **called by** menuBuildItems, menuCursorRepeats, menuO2SettingRow
- `oled2::menuIndexOfRow` :57 [device,esp8266] — **calls** oled2::rowVisible · **reads** oled2::live, oled2::menu_page · **called by** menuO2SettingRow
- `oled2::liveChanged` :66 [device,esp8266] — **takes address** oled2::live, oled2::saved · **called by** maO2Apply, menuLeavePage, mvO2Apply, mvO2SetBack

## `firmware/minespclone/src/oled/device_oled_menu.h` · 2 `#if` ranges not taken

- `pixel` :41 [device,esp8266] — no calls or globals
- `oledMenuFontCanvas` :43 (global) [device,esp8266] — **read by** oledMenuFontPixel · **written by** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall
- `oledMenuFontOn` :44 (global) [device,esp8266] — **read by** oledMenuFontPixel · **written by** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall
- `OledMenuCanvas::OledMenuCanvas` :71 [device,esp8266] — no calls or globals
- `OledMenuCanvas::OledMenuCanvas` :73 [device,esp8266] — no calls or globals
- `OledMenuCanvas::bind` :75 [device,esp8266] — **calls** OledMenuCanvas::bindDirect · **called by** ensureOledMenuCanvas
- `OledMenuCanvas::bindDirect` :78 [device,esp8266] — **calls** OledMenuCanvas::bindPages · **called by** OledMenuCanvas::bind, oled2::sessionStart, oledMenuAttachPanel, oledMenuReattach
- `OledMenuCanvas::bindPages` :80 [device,esp8266] — **called by** OledMenuCanvas::bindDirect, oled2::sessionStart
- `OledMenuCanvas::bindPixelSink` :88 [device,esp8266] — **called by** oledMenuAttachPanel
- `OledMenuCanvas::hasTarget` :97 [device,esp8266] — **called by** ensureOledMenuCanvas, renderOledMenu
- `OledMenuCanvas::pageIn` :98 [device,esp8266] — **called by** OledMenuCanvas::pageOr, OledMenuCanvas::pixel, OledMenuCanvas::setPixel
- `OledMenuCanvas::pageRow` :99 [device,esp8266] — **called by** OledMenuCanvas::fillRect, OledMenuCanvas::pageOr, OledMenuCanvas::pixel, OledMenuCanvas::setPixel
- `OledMenuCanvas::bytes` :100 [device,esp8266] — **called by** OledMenuCanvas::clear
- `OledMenuCanvas::clear` :102 [device,esp8266] — **calls** OledMenuCanvas::bytes · **indirect** via OledMenuCanvas::clearFn · **called by** deviceOledScreens::renderConnect, deviceOledScreens::renderGameplay, deviceOledScreens::renderKeyboard, deviceOledScreens::renderLogWindow, deviceOledScreens::renderScan, deviceOledScreens::renderSplash, oled2::Planes::clear, oled2::drawPrompt, oled2::probeStart, oled2::sessionStart, renderLogConvOled, renderOledMemDiag, renderOledMenu, renderOledWorld
- `OledMenuCanvas::pixel` :107 [device,esp8266] — **calls** OledMenuCanvas::pageIn, OledMenuCanvas::pageRow
- `OledMenuCanvas::setPixel` :114 [device,esp8266] — **calls** OledMenuCanvas::pageIn, OledMenuCanvas::pageRow · **indirect** via OledMenuCanvas::drawPixelFn · **called by** OledMenuCanvas::fillRect, convStackOled, deviceOledScreens::ditherView, deviceOledScreens::fsDiffuseRow, deviceOledScreens::lockIcon, deviceOledScreens::renderSplash, deviceOledScreens::rssiBars, deviceOledScreens::splashBlockScaled, oled2::Planes::set, oled2::Planes::white, oled2::drawHud, oledGameplayPixelsImpl, oledMenuFontPixel
- `OledMenuCanvas::fillRect` :129 [device,esp8266] — **calls** OledMenuCanvas::pageRow, OledMenuCanvas::setPixel · **called by** OledMenuCanvas::hline, convStackOled, deviceOledScreens::gameCrosshair, deviceOledScreens::gameHud, deviceOledScreens::keyCell, deviceOledScreens::lockIcon, deviceOledScreens::renderKeyboard, deviceOledScreens::renderLogWindow, deviceOledScreens::renderScan, deviceOledScreens::rssiBars, oled2::drawPrompt, renderOledAboutWindow, renderOledMemDiag, renderOledMenu
- `OledMenuCanvas::hline` :156 [device,esp8266] — **calls** OledMenuCanvas::fillRect · **called by** deviceOledScreens::lockIcon, deviceOledScreens::renderKeyboard, deviceOledScreens::titleBand, renderOledMemDiag, renderOledMenu
- `OledMenuCanvas::rev8` :165 [device,esp8266] — **called by** OledMenuCanvas::blitGlyph
- `OledMenuCanvas::canBlit` :170 [device,esp8266] — **reads** font_bitdepth, font_bytesize, font_xstrip · **called by** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall
- `OledMenuCanvas::pageOr` :171 [device,esp8266] — **calls** OledMenuCanvas::pageIn, OledMenuCanvas::pageRow · **called by** OledMenuCanvas::blitGlyph
- `OledMenuCanvas::blitGlyph` :177 [device,esp8266] — **calls** OledMenuCanvas::pageOr, OledMenuCanvas::rev8, fontReadWord · **reads** font_clipMaxX, font_clipMinX · **takes address** font_current · **called by** OledMenuCanvas::blitString, OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig
- `OledMenuCanvas::blitString` :206 [device,esp8266] — **calls** OledMenuCanvas::blitGlyph, isPointerInFlash · **reads** font_clipMaxX · **called by** OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall
- `OledMenuCanvas::drawText` :218 [device,esp8266] — **calls** OledMenuCanvas::blitGlyph, OledMenuCanvas::canBlit, font_draw, font_drawfunc, font_load, font_resetClip, font_setClip · **writes** oledMenuFontCanvas, oledMenuFontOn · **takes address** oledMenuFontPixel · **called by** deviceOledScreens::keyCell, deviceOledScreens::renderConnect, deviceOledScreens::renderScan, deviceOledScreens::renderSplash, deviceOledScreens::titleBand, renderOledMenu
- `OledMenuCanvas::drawTextBig` :235 [device,esp8266] — **calls** OledMenuCanvas::blitGlyph, OledMenuCanvas::canBlit, font_draw, font_drawfunc, font_load, font_resetClip, font_setClip · **writes** oledMenuFontCanvas, oledMenuFontOn · **takes address** font_kouzuNx8, oledMenuFontPixel · **called by** deviceOledScreens::renderSplash, deviceOledScreens::titleBand, renderOledAboutWindow, renderOledMenu
- `OledMenuCanvas::drawTextClipped` :253 [device,esp8266] — **calls** OledMenuCanvas::blitString, OledMenuCanvas::canBlit, font_drawfunc, font_load, font_resetClip, font_setClip, font_text · **writes** oledMenuFontCanvas, oledMenuFontOn · **takes address** oledMenuFontPixel · **called by** deviceOledScreens::renderKeyboard, deviceOledScreens::renderLogWindow, deviceOledScreens::renderScan, oled2::drawPrompt, renderLogConvOled, renderOledMemDiag, renderOledMenu
- `OledMenuCanvas::drawTextClippedSmall` :265 [device,esp8266] — **calls** OledMenuCanvas::blitString, OledMenuCanvas::canBlit, font_drawfunc, font_load, font_resetClip, font_setClip, font_text · **writes** oledMenuFontCanvas, oledMenuFontOn · **takes address** font_kouzuNx6, oledMenuFontPixel · **called by** deviceOledScreens::gameHud, deviceOledScreens::renderConnect, deviceOledScreens::renderScan, deviceOledScreens::renderSplash, oled2::drawBodyText, oled2::drawHud, oled2::drawPrompt, oled2::probeStart, renderOledMenu, renderOledWorld
- `OledMenuCanvas::drawTextMarqueeSmall` :279 [device,esp8266] — **calls** OledMenuCanvas::blitString, OledMenuCanvas::canBlit, font_drawfunc, font_load, font_resetClip, font_setClip, font_text · **writes** oledMenuFontCanvas, oledMenuFontOn · **takes address** font_kouzuNx6, oledMenuFontPixel · **called by** renderOledMenu
- `OledMenuCanvas::textWidthSmall` :291 [device,esp8266] — **calls** font_load, font_width · **takes address** font_kouzuNx6 · **called by** deviceOledScreens::gameHud, deviceOledScreens::renderSplash, oled2::demoDrawInto, oled2::drawHud, oledMenuSplitDescription, renderOledMenuPage
- `OledMenuCanvas::textWidthBig` :297 [device,esp8266] — **calls** font_load, font_width · **takes address** font_kouzuNx8 · **called by** renderOledAboutWindow
- `OledMenuCanvas::textWidth` :302 [device,esp8266] — **calls** font_load, font_width · **called by** deviceOledScreens::keyCell, deviceOledScreens::renderKeyboard, deviceOledScreens::renderSplash, deviceOledScreens::titleBand, oled2::drawPrompt, renderLogConvOled, renderOledMemDiag, renderOledMenu
- `oledMenuFontPixel` :317 [device,esp8266] — **calls** OledMenuCanvas::setPixel · **reads** oledMenuFontCanvas, oledMenuFontOn
- `renderOledMenu` :325 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall, OledMenuCanvas::fillRect, OledMenuCanvas::hasTarget, OledMenuCanvas::hline, OledMenuCanvas::textWidth · **called by** renderOledMenuPage
- `oledMarqueeOverflowPx` :402 [device,esp8266] — **called by** oledMarqueeScrollPx, renderOledMenuPage
- `oledMarqueeScrollPx` :406 [device,esp8266] — **calls** oledMarqueeOverflowPx · **called by** renderOledMenuPage
- `oledMarqueeReset` :417 [device,esp8266] — **called by** renderOledMenuPage
- `oledMarqueeTick` :421 [device,esp8266] — **called by** oledMenuAnimationTick
- `oledMenuSplitDescription` :443 [device,esp8266] — **calls** OledMenuCanvas::textWidthSmall

## `firmware/minespclone/src/oled/device_oled_screens.h`

- `deviceOledScreens::oled_txt` :14 (global) [device,esp8266] — **read by** deviceOledScreens::renderConnect, deviceOledScreens::renderKeyboard, deviceOledScreens::renderScan, deviceOledScreens::renderSplash
- `deviceOledScreens::titleBand` :20 [device,esp8266] — **calls** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::hline, OledMenuCanvas::textWidth · **called by** deviceOledScreens::renderConnect, deviceOledScreens::renderKeyboard, deviceOledScreens::renderLogWindow, deviceOledScreens::renderScan, oled2::drawPrompt, oled2::probeStart, renderLogConvOled, renderOledMemDiag, renderOledWorld
- `deviceOledScreens::rssiBars` :30 [device,esp8266] — **calls** OledMenuCanvas::fillRect, OledMenuCanvas::setPixel · **called by** deviceOledScreens::renderScan
- `deviceOledScreens::lockIcon` :39 [device,esp8266] — **calls** OledMenuCanvas::fillRect, OledMenuCanvas::hline, OledMenuCanvas::setPixel · **called by** deviceOledScreens::renderScan
- `deviceOledScreens::renderScan` :56 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawText, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::fillRect, deviceOledScreens::lockIcon, deviceOledScreens::rssiBars, deviceOledScreens::titleBand, platformFlashCopy, snprintf_P, textAppend · **reads** deviceOledScreens::oled_txt · **called by** renderOledWifiPage
- `deviceOledScreens::keyCell` :109 [device,esp8266] — **calls** OledMenuCanvas::drawText, OledMenuCanvas::fillRect, OledMenuCanvas::textWidth · **called by** deviceOledScreens::renderKeyboard
- `deviceOledScreens::renderKeyboard` :115 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawTextClipped, OledMenuCanvas::fillRect, OledMenuCanvas::hline, OledMenuCanvas::textWidth, deviceOledScreens::keyCell, deviceOledScreens::titleBand, kb::charOf, kb::drawIcon, kb::find, kb::hasIcon, kb::keyAt, kb::page, kb::present, kb::shiftIcon, kb::windowStart, platformFlashCopy · **reads** deviceOledScreens::oled_txt · **called by** renderOledWifiPage
- `deviceOledScreens::renderConnect` :165 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawText, OledMenuCanvas::drawTextClippedSmall, deviceOledScreens::titleBand, platformFlashCopy · **reads** deviceOledScreens::oled_txt · **called by** renderOledWifiPage
- `deviceOledScreens::renderLogWindow` :186 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawTextClipped, OledMenuCanvas::fillRect, deviceOledScreens::titleBand, snprintf_P · **called by** renderOledAboutWindow, renderOledLiveLog, renderOledSavedLog
- `deviceOledScreens::luma565` :206 [device,esp8266] — **called by** deviceOledScreens::ditherPixelMode, deviceOledScreens::ditherTone, deviceOledScreens::greyLevelMode
- `deviceOledScreens::bayerValue` :230 [device,esp8266] — **called by** deviceOledScreens::ditherPixelMode, deviceOledScreens::greyThreshold
- `deviceOledScreens::bayer42Value` :251 [device,esp8266] — **called by** deviceOledScreens::ditherPixelMode, deviceOledScreens::greyThreshold
- `deviceOledScreens::ditherPixelMode` :258 [device,esp8266] — **calls** deviceOledScreens::bayer42Value, deviceOledScreens::bayerValue, deviceOledScreens::luma565, platformReadByte · **called by** deviceOledScreens::ditherPixel565, oledGameplayPixelsImpl
- `deviceOledScreens::greyThreshold` :280 [device,esp8266] — **calls** deviceOledScreens::bayer42Value, deviceOledScreens::bayerValue, platformReadByte · **called by** deviceOledScreens::greyLevelMode
- `deviceOledScreens::greyLevelMode` :290 [device,esp8266] — **calls** deviceOledScreens::greyThreshold, deviceOledScreens::luma565 · **called by** oledGameplayPixelsImpl
- `deviceOledScreens::ditherTone` :301 [device,esp8266] — **calls** deviceOledScreens::luma565 · **called by** deviceOledScreens::fsDiffuseRow, greyDiffuseRow
- `deviceOledScreens::fsDiffuseRow` :308 [device,esp8266] — **calls** OledMenuCanvas::setPixel, deviceOledScreens::ditherTone · **called by** oledGameplayPixelsImpl
- `deviceOledScreens::ditherPixel565` :324 [device,esp8266] — **calls** deviceOledScreens::ditherPixelMode · **called by** deviceOledScreens::ditherView
- `deviceOledScreens::gameCropTop` :327 [device,esp8266] — **called by** deviceOledScreens::renderGameplay, oled2::gameBody, oledGameplayPixelsImpl, renderOledWorld
- `deviceOledScreens::ditherView` :328 [device,esp8266] — **calls** OledMenuCanvas::setPixel, deviceOledScreens::ditherPixel565 · **called by** deviceOledScreens::renderGameplay
- `deviceOledScreens::gameCrosshair` :336 [device,esp8266] — **calls** OledMenuCanvas::fillRect · **called by** deviceOledScreens::renderGameplay, renderOledWorld
- `deviceOledScreens::gameHud` :360 [device,esp8266] — **calls** OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::fillRect, OledMenuCanvas::textWidthSmall, snprintf_P · **called by** deviceOledScreens::renderGameplay, renderOledWorld
- `deviceOledScreens::renderGameplay` :379 [device,esp8266] — **calls** OledMenuCanvas::clear, deviceOledScreens::ditherView, deviceOledScreens::gameCropTop, deviceOledScreens::gameCrosshair, deviceOledScreens::gameHud
- `deviceOledScreens::splashBit` :395 [device,esp8266] — **called by** deviceOledScreens::splashBlockScaled
- `deviceOledScreens::splashBlockScaled` :403 [device,esp8266] — **calls** OledMenuCanvas::setPixel, deviceOledScreens::splashBit · **called by** deviceOledScreens::splashBlock, renderOledAboutWindow
- `deviceOledScreens::splashBlock` :418 [device,esp8266] — **calls** deviceOledScreens::splashBlockScaled · **called by** deviceOledScreens::renderSplash
- `deviceOledScreens::renderSplash` :419 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::setPixel, OledMenuCanvas::textWidth, OledMenuCanvas::textWidthSmall, deviceOledScreens::splashBlock, platformFlashCopy, snprintf_P · **reads** deviceOledScreens::oled_txt · **called by** drawSplashScreen

## `firmware/minespclone/src/oled/grey_demo.h`

- `oled2::probe` :7 (global) [device,esp8266] — **read by** oled2::probeActive, oled2::probeService, oled2::probeStop · **written by** oled2::probeStart, oled2::probeStop
- `oled2::probe_last` :8 (global) [device,esp8266] — **read by** oled2::probeService · **written by** oled2::probeService, oled2::probeStart
- `oled2::probe_rounds` :8 (global) [device,esp8266] — **read by** oled2::probeService, oled2::probeStop · **written by** oled2::probeService, oled2::probeStart
- `oled2::probe_t0` :8 (global) [device,esp8266] — **read by** oled2::probeService · **written by** oled2::probeStart
- `oled2::probeActive` :9 [device,esp8266] — **reads** oled2::probe · **called by** handleMenuAction, renderMenuScreen
- `oled2::probeAvailable` :10 [device,esp8266] — **calls** oled2::spiWiring · **called by** mvO2Probe
- `oled2::probeStop` :11 [device,esp8266] — **calls** NosdkSPI::end, oled2::spiWaitIdle, oledMenuReattach, platformLogImpl_P · **reads** SPI, oled2::probe, oled2::probe_rounds · **writes** menu_dirty, oled2::probe · **called by** handleMenuAction, oled2::probeService
- `oled2::probeStart` :25 [device,esp8266] — **calls** NosdkSPI::begin, NosdkSPI::setBitOrder, NosdkSPI::setDataMode, NosdkSPI::setFrequency, OledMenuCanvas::clear, OledMenuCanvas::drawTextClippedSmall, deviceOledScreens::titleBand, micros, millis, oled2::FlashText::FlashText, oled2::FlashText::c, oled2::sessionEnd, oled2::spiWiring, oledMenuPresent, platformLogImpl_P · **reads** SPI, oled2::active, oled_menu_canvas · **writes** oled2::probe, oled2::probe_last, oled2::probe_rounds, oled2::probe_t0 · **called by** maO2Probe
- `oled2::probeService` :52 [device,esp8266] — **calls** delayMicroseconds, micros, millis, oled2::probeStop, oled2::spiSendRaw · **reads** oled2::probe, oled2::probe_last, oled2::probe_rounds, oled2::probe_t0 · **writes** oled2::probe_last, oled2::probe_rounds · **called by** oled2::service
- `oled2::demo_row` :66 (global) [device,esp8266] — **read by** oled2::demoDrawInto, oled2::demoInput, oled2::labLogRow · **written by** oled2::demoInput, oled2::demoStart
- `oled2::dialog` :67 (global) [device,esp8266] — **read by** oled2::demoInput · **written by** oled2::demoExit, oled2::demoInput, oled2::demoStart
- `oled2::dialog_sel` :68 (global) [device,esp8266] — **read by** oled2::demoInput, oled2::drawPrompt · **written by** oled2::demoInput, oled2::demoStart
- `oled2::demo_dirty` :69 (global) [device,esp8266] — **read by** oled2::service · **written by** oled2::demoApply, oled2::demoInput, oled2::demoStart, oled2::service
- `oled2::demo_frame` :70 (global) [device,esp8266] — **read by** oled2::demoDrawInto, oled2::gameBody, oled2::service · **written by** oled2::demoStart, oled2::service
- `oled2::demo_last_cycle` :70 (global) [device,esp8266] — **read by** oled2::service · **written by** oled2::service
- `oled2::demo_before` :71 (global) [device,esp8266] — **read by** oled2::demoInput, oled2::demoStart
- `oled2::game_pool_owned` :77 (global) [device,esp8266] — **read by** oled2::gameWorldEnd · **written by** oled2::gameWorldBegin, oled2::gameWorldEnd
- `oled2::game_world` :77 (global) [device,esp8266] — **read by** oled2::gameBody · **written by** oled2::gameWorldBegin, oled2::gameWorldEnd
- `oled2::game_failed_demo` :78 (global) [device,esp8266] — **read by** oled2::gameBody · **written by** oled2::demoDrawInto, oled2::gameBody
- `oled2::game_last_demo` :78 (global) [device,esp8266] — **read by** oled2::demoDrawInto · **written by** oled2::demoDrawInto, oled2::demoStart
- `oled2::game_world_demo` :78 (global) [device,esp8266] — **read by** oled2::gameBody · **written by** oled2::gameWorldBegin, oled2::gameWorldEnd
- `oled2::game_yaw0` :79 (global) [device,esp8266] — **read by** oled2::gameBody, oled2::gameWorldBegin · **written by** oled2::gameWorldBegin
- `oled2::game_renders` :80 (global) [device,esp8266] — **read by** oled2::gameBody · **written by** oled2::gameBody
- `oled2::game_rng` :81 (global) [device,esp8266] — **read by** oled2::gameRand, oled2::gameWorldBegin · **written by** oled2::gameRand, oled2::gameWorldBegin
- `oled2::game_saved_player` :82 (global) [device,esp8266] — **read by** oled2::gameWorldBegin, oled2::gameWorldEnd
- `oled2::gameRand` :83 [device,esp8266] — **reads** oled2::game_rng · **writes** oled2::game_rng · **called by** oled2::gameWorldBegin
- `oled2::gameWorldEnd` :85 [device,esp8266] — **calls** PlayerState::operator=, releaseWorldMemoryAfterSave · **reads** oled2::game_pool_owned, oled2::game_saved_player, player · **writes** oled2::game_pool_owned, oled2::game_world, oled2::game_world_demo, world_ignore_stored_regions · **takes address** PlayerState::operator= · **called by** oled2::demoDrawInto, oled2::demoExit, oled2::gameWorldBegin
- `oled2::gameWorldBegin` :90 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, PlayerState::operator=, generatorWaterLevel, micros, oled2::gameRand, oled2::gameWorldEnd, platformLogImpl_P, preparePlaneLanes, resetPoolAndGrid, terrainHeight, worldGetVoxel, worldPreloadSpawnArea · **reads** ESP, active_pool_slots, active_world_d, active_world_h, active_world_w, cfg, generatorVersion, oled2::game_rng, oled2::game_saved_player, oled2::game_yaw0, plane_width, player, renderer_mode, subchunk_pool, world_requested_pool_slots · **writes** cfg, oled2::game_clear, oled2::game_pool_owned, oled2::game_rng, oled2::game_world, oled2::game_world_demo, oled2::game_yaw0, player, ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z, world_chunks_frozen, world_ignore_stored_regions, world_requested_pool_slots · **takes address** PlayerState::operator= · **called by** oled2::gameBody
- `oled2::drawBodyText` :134 [device,esp8266] — **calls** OledMenuCanvas::drawTextClippedSmall, oled2::clearRows · **called by** oled2::gameBody
- `oled2::gameBody` :141 [device,esp8266] — **calls** deviceOledScreens::gameCropTop, deviceRenderViewport, oled2::FlashText::FlashText, oled2::FlashText::c, oled2::clearRows, oled2::drawBodyText, oled2::gameWorldBegin · **reads** cfg, oled2::demo_frame, oled2::game_clear, oled2::game_failed_demo, oled2::game_renders, oled2::game_world, oled2::game_world_demo, oled2::game_yaw0, oled2::live, oled2::shot_valid, render_row_lo · **writes** cfg, oled2::draw_override, oled2::game_clear, oled2::game_failed_demo, oled2::game_renders, oled2::shot_valid, player, render_row_hi, render_row_lo · **called by** oled2::demoDrawInto
- `oled2::demoDrawInto` :166 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, OledMenuCanvas::textWidthSmall, oled2::demoIsGame, oled2::drawDemoBody, oled2::drawHud, oled2::gameBody, oled2::gameWorldEnd, oled2::planesOf, oled2::rowText, oled2::spiAvailable, oled2::transportTag, snprintf_P · **reads** ESP, oled2::cur, oled2::demo_frame, oled2::demo_row, oled2::frame_rate, oled2::game_last_demo, oled2::live, oled2::plane_rate · **writes** oled2::game_failed_demo, oled2::game_last_demo, oled2::shot_valid · **called by** oled2::demoDrawAllSets, oled2::service
- `oled2::drawSet` :186 [device,esp8266] — **reads** oled2::nsets, oled2::stream · **called by** oled2::service
- `oled2::drawPrompt` :190 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::fillRect, OledMenuCanvas::textWidth, deviceOledScreens::titleBand, oled2::FlashText::FlashText, oled2::FlashText::c, oled2::copyP, oled2::transportName, oledMenuPresent, snprintf_P · **reads** oled2::dialog_sel, oled2::live, oled_menu_canvas · **called by** oled2::demoInput
- `oled2::demoDrawAllSets` :214 [device,esp8266] — **calls** oled2::demoDrawInto · **reads** oled2::nsets · **called by** oled2::demoApply, oled2::demoInput, oled2::demoStart
- `oled2::demoStart` :217 [device,esp8266] — **calls** oled2::Settings::operator=, oled2::demoDrawAllSets, oled2::labLogRow, oled2::present, oled2::sessionBegin, oled2::sessionEnd, oled2::settingsLoad · **reads** oled2::active, oled2::demo, oled2::demo_before, oled2::live, oled2::saved · **writes** oled2::demo_dirty, oled2::demo_frame, oled2::demo_row, oled2::dialog, oled2::dialog_sel, oled2::game_last_demo · **takes address** oled2::Settings::operator= · **called by** maO2Demo
- `oled2::demoExit` :231 [device,esp8266] — **calls** oled2::Settings::operator=, oled2::gameWorldEnd, oled2::sessionStop, oled2::settingsSave, platformLogImpl_P · **reads** oled2::active, oled2::live, oled2::saved · **writes** menu_dirty, oled2::demo, oled2::dialog · **takes address** oled2::Settings::operator= · **called by** oled2::demoInput
- `oled2::demoApply` :241 [device,esp8266] — **calls** oled2::FlashText::FlashText, oled2::FlashText::c, oled2::Settings::Settings, oled2::Settings::operator=, oled2::buildStreams, oled2::demoDrawAllSets, oled2::fastAsyncRunning, oled2::fastAsyncStop, oled2::present, oled2::sendSetup, oled2::sessionStart, oled2::sessionStop, oled2::transportAsync, platformLogImpl_P · **reads** oled2::cur, oled2::live · **writes** oled2::cur, oled2::demo_dirty, oled2::live · **takes address** oled2::Settings::operator= · **called by** oled2::demoInput
- `oled2::labLogRow` :279 [device,esp8266] — **calls** oled2::rowText, oled2::spiAvailable, platformLogImpl_P · **reads** oled2::demo_row, oled2::live · **called by** oled2::demoInput, oled2::demoStart
- `oled2::demoInput` :284 [device,esp8266] — **calls** oled2::FlashText::FlashText, oled2::FlashText::c, oled2::Settings::operator=, oled2::copyP, oled2::demoApply, oled2::demoDrawAllSets, oled2::demoExit, oled2::drawPrompt, oled2::labLogRow, oled2::present, oled2::rowAdjust, oled2::rowOpenTarget, oled2::rowPage, oled2::rowRepeats, oled2::rowStep, oled2::rowText, oled2::rowVisible, oled2::sessionStart, oled2::sessionStop, oled2::spiAvailable, platformLogImpl_P · **reads** oled2::demo, oled2::demo_before, oled2::demo_row, oled2::dialog, oled2::dialog_sel, oled2::live · **writes** oled2::demo_dirty, oled2::demo_row, oled2::dialog, oled2::dialog_sel · **takes address** oled2::Settings::operator= · **called by** handleMenuAction
- `oled2::service` :333 [device,esp8266] — **calls** millis, oled2::demoDrawInto, oled2::demoMoves, oled2::drawSet, oled2::present, oled2::probeService, oled2::transportAsync, oled2::updateRate · **reads** oled2::active, oled2::cur, oled2::demo, oled2::demo_dirty, oled2::demo_frame, oled2::demo_last_cycle, oled2::frame_rate, oled2::frames_drawn, oled2::live, oled2::nsets, oled2::stream · **writes** oled2::demo_dirty, oled2::demo_frame, oled2::demo_last_cycle, oled2::frames_drawn · **called by** appLoop

## `firmware/minespclone/src/oled/grey_i2s.h`

- `oled2::i2s_item` :22 (global) [esp8266] — **read by** oled2::i2sClose, oled2::i2sIsr, oled2::i2sOpen, oled2::i2sRingBytes · **written by** oled2::i2sClose, oled2::i2sDmaStart, oled2::i2sIsr, oled2::i2sOpen · **address taken by** oled2::i2sOpen
- `oled2::i2s_buf` :23 (global) [esp8266] — **read by** oled2::i2sClose, oled2::i2sIsr, oled2::i2sOpen · **written by** oled2::i2sClose, oled2::i2sFillAll, oled2::i2sOpen
- `oled2::i2s_tc` :24 (global) [esp8266] — **read by** oled2::i2sFill, oled2::i2sOpen · **written by** oled2::i2sOpen
- `oled2::i2s_map` :25 (global) [esp8266] — **read by** oled2::i2sOpen
- `oled2::i2s_src` :26 (global) [esp8266] — **read by** oled2::i2sClose, oled2::i2sFill, oled2::i2sOpen, oled2::i2sSendRaw · **written by** oled2::i2sClose, oled2::i2sOpen
- `oled2::i2s_src_i` :26 (global) [esp8266] — **read by** oled2::i2sFill, oled2::i2sSendRaw · **written by** oled2::i2sFill, oled2::i2sOpen, oled2::i2sPrepareStream, oled2::i2sSendRaw
- `oled2::i2s_src_n` :26 (global) [esp8266] — **read by** oled2::i2sFill, oled2::i2sSendRaw · **written by** oled2::i2sFill, oled2::i2sOpen, oled2::i2sPrepareStream, oled2::i2sSendRaw
- `oled2::i2s_drained` :27 (global) [esp8266] — **read by** oled2::i2sSendAll · **written by** oled2::i2sFill, oled2::i2sOpen, oled2::i2sPrepareStream
- `oled2::i2s_feed` :27 (global) [esp8266] — **read by** oled2::i2sFill · **written by** oled2::i2sAsyncStart, oled2::i2sAsyncStop, oled2::i2sClose, oled2::i2sFill, oled2::i2sOpen, oled2::i2sSendAll
- `oled2::i2s_open_` :27 (global) [esp8266] — **read by** oled2::i2sClose · **written by** oled2::i2sClose, oled2::i2sOpen
- `oled2::i2s_fill_idx` :28 (global) [esp8266] — **read by** oled2::i2sIsr · **written by** oled2::i2sIsr, oled2::i2sOpen
- `oled2::i2s_buf_cycles` :29 (global) [esp8266] — **written by** oled2::i2sOpen
- `oled2::i2s_tail_t` :29 (global) [esp8266] — **read by** oled2::i2sFill, oled2::i2sWaitSent · **written by** oled2::i2sFill, oled2::i2sOpen
- `oled2::i2s_word_cycles` :29 (global) [esp8266] — **read by** oled2::i2sFill, oled2::i2sOpen · **written by** oled2::i2sOpen
- `oled2::i2s_div` :30 (global) [esp8266] — **read by** oled2::i2sOpen
- `oled2::i2sFill` :32 [esp8266] — **calls** oled2::PlaneStream::next, oled2::i2s::Transcoder::avail, oled2::i2s::Transcoder::flushPending, oled2::i2s::Transcoder::idleWord, oled2::i2s::Transcoder::pop, oled2::i2s::pushStreamByte · **reads** oled2::i2s_feed, oled2::i2s_src, oled2::i2s_src_i, oled2::i2s_src_n, oled2::i2s_tail_t, oled2::i2s_tc, oled2::i2s_word_cycles, oled2::sda_high_bit, oled2::stream · **writes** oled2::i2s_async_running, oled2::i2s_drained, oled2::i2s_feed, oled2::i2s_src_i, oled2::i2s_src_n, oled2::i2s_tail_t · **called by** oled2::i2sIsr, oled2::i2sOpen
- `oled2::i2sIsr` :48 [esp8266] — **calls** oled2::i2sFill · **reads** oled2::i2s_buf, oled2::i2s_fill_idx, oled2::i2s_item · **writes** oled2::i2s_fill_idx, oled2::i2s_item
- `oled2::i2sSetDividers` :61 [esp8266] — **called by** oled2::i2sOpen
- `oled2::i2sDmaStart` :69 [esp8266] — **calls** oled2_isr_attach, oled2_isr_mask, oled2_isr_unmask · **writes** oled2::i2s_item · **takes address** oled2::i2sIsr · **called by** oled2::i2sOpen, oled2::i2sProbeBit
- `oled2::i2sDmaStop` :85 [esp8266] — **calls** oled2_isr_mask · **called by** oled2::i2sClose, oled2::i2sProbeBit
- `oled2::i2sFillAll` :90 [esp8266] — **writes** oled2::i2s_buf · **called by** oled2::i2sProbeBit
- `oled2::i2sProbeBit` :92 [esp8266] — **calls** NosdkESP::getCpuFreqMHz, NosdkESP::getCycleCount, delayMicroseconds, oled2::i2s::slotOfPulse, oled2::i2sDmaStart, oled2::i2sDmaStop, oled2::i2sFillAll · **reads** ESP · **called by** oled2::i2sOpen
- `oled2::i2sWaitSent` :170 [esp8266] — **calls** NosdkESP::getCycleCount, yield · **reads** ESP, oled2::i2s_tail_t · **called by** oled2::i2sAsyncStop, oled2::i2sSendAll, oled2::i2sSendRaw
- `oled2::i2sPrepareStream` :205 [esp8266] — **writes** oled2::i2s_drained, oled2::i2s_src_i, oled2::i2s_src_n · **called by** oled2::i2sAsyncStart, oled2::i2sSendAll
- `oled2::i2s_async_running` :225 (global) [device,esp8266] — **read by** oled2::fastAsyncRunning, oled2::i2sAsyncStart, oled2::i2sAsyncStop · **written by** oled2::i2sAsyncStart, oled2::i2sAsyncStop, oled2::i2sFill, oled2::i2sOpen
- `oled2::i2sOpen` :226 [device,esp8266] — **calls** NosdkESP::getCpuFreqMHz, NosdkESP::getCycleCount, nosdk_pin_function, oled2::i2cClockHz, oled2::i2s::Dividers::operator=, oled2::i2s::SlotMap::setDefault, oled2::i2s::Transcoder::reset, oled2::i2s::Words::build, oled2::i2s::dividersFor, oled2::i2s::idleFramesFor, oled2::i2s::probeLag, oled2::i2sDmaStart, oled2::i2sFill, oled2::i2sProbeBit, oled2::i2sSetDividers, oled2_i2c_write_mask, platformLogImpl_P · **reads** ESP, oled2::cur, oled2::i2s_buf, oled2::i2s_div, oled2::i2s_item, oled2::i2s_map, oled2::i2s_src, oled2::i2s_tc, oled2::i2s_word_cycles · **writes** oled2::i2s_async_running, oled2::i2s_buf, oled2::i2s_buf_cycles, oled2::i2s_drained, oled2::i2s_feed, oled2::i2s_fill_idx, oled2::i2s_item, oled2::i2s_open_, oled2::i2s_src, oled2::i2s_src_i, oled2::i2s_src_n, oled2::i2s_tail_t, oled2::i2s_tc, oled2::i2s_word_cycles · **takes address** oled2::i2s::Dividers::operator=, oled2::i2s_item · **called by** oled2::fastOpen
- `oled2::i2sClose` :227 [device,esp8266] — **calls** oled2::i2sAsyncStop, oled2::i2sDmaStop, pinMode, platformLogImpl_P · **reads** oled2::i2s_buf, oled2::i2s_item, oled2::i2s_open_, oled2::i2s_src · **writes** oled2::i2s_buf, oled2::i2s_feed, oled2::i2s_item, oled2::i2s_open_, oled2::i2s_src · **called by** oled2::fastClose
- `oled2::i2sAsyncStop` :228 [device,esp8266] — **calls** millis, oled2::PlaneStream::requestStop, oled2::i2sWaitSent, yield · **reads** oled2::i2s_async_running, oled2::stream · **writes** oled2::i2s_async_running, oled2::i2s_feed · **called by** oled2::fastAsyncStop, oled2::i2sClose
- `oled2::i2sAsyncStart` :229 [device,esp8266] — **calls** oled2::PlaneStream::begin, oled2::i2sPrepareStream · **reads** oled2::i2s_async_running, oled2::stream · **writes** oled2::i2s_async_running, oled2::i2s_feed · **called by** oled2::fastAsyncStart
- `oled2::i2sSendAll` :230 [device,esp8266] — **calls** oled2::PlaneStream::begin, oled2::i2sPrepareStream, oled2::i2sWaitSent, yield · **reads** oled2::i2s_drained, oled2::stream · **writes** oled2::i2s_feed · **called by** oled2::fastSendAll
- `oled2::i2sSendRaw` :231 [device,esp8266] — **calls** oled2::i2sWaitSent, yield · **reads** oled2::i2s_src, oled2::i2s_src_i, oled2::i2s_src_n · **writes** oled2::i2s_src_i, oled2::i2s_src_n · **called by** oled2::fastSendRaw
- `oled2::i2sRingBytes` :232 [device,esp8266] — **reads** oled2::i2s_item · **called by** oled2::heapDmaBytes

## `firmware/minespclone/src/oled/grey_rows.h`

- `oled2::pageRow` :19 [device,esp8266] — **called by** oled2::rowMuxHigh, oled2::rowOpenTarget
- `oled2::rowMuxHigh` :20 [device,esp8266] — **calls** oled2::pageRow
- `oled2::rowPage` :21 [device,esp8266] — **called by** menuO2SettingRow, oled2::demoInput, oled2::rowAdjust, oled2::rowOpenTarget, oled2::rowRepeats, oled2::rowStep, oled2::rowText, oled2::rowVisible
- `oled2::rowPageItem` :22 [device,esp8266] — **called by** oled2::rowAdjust, oled2::rowOpenTarget, oled2::rowRepeats, oled2::rowText
- `oled2::rowOpensPage` :23 [device,esp8266] — **called by** oled2::rowOpenTarget
- `oled2::rowOpenTarget` :26 [device,esp8266] — **calls** oled2::pageRow, oled2::rowOpensPage, oled2::rowPage, oled2::rowPageItem · **called by** menuO2SettingRow, oled2::demoInput
- `oled2::rowVisible` :33 [device,esp8266] — **calls** oled2::muxLowUsed, oled2::rowPage · **called by** oled2::demoInput, oled2::menuIndexOfRow, oled2::menuRowAt, oled2::menuRowCount, oled2::rowStep
- `oled2::rowStep` :44 [device,esp8266] — **calls** oled2::rowPage, oled2::rowVisible · **called by** menuO2SettingRow, oled2::demoInput
- `oled2::planeTimeText` :50 [device,esp8266] — **calls** oled2::copyP, snprintf_P · **called by** oled2::rowText
- `oled2::hzShort` :56 [device,esp8266] — **calls** snprintf_P · **called by** oled2::rowText
- `oled2::rowText` :63 [device,esp8266] — **calls** 27: oled2::adjSigned, oled2::appendP, oled2::baseStartLine, oled2::copyP, oled2::hzShort, oled2::i2cClockHz, oled2::muxHighCmd, oled2::muxHighMin, oled2::muxHighMixed, oled2::muxHighOf, oled2::muxLowUsed, oled2::planeOffset, oled2::planeStartLine, oled2::planeTimeOwn, oled2::planeTimeText, oled2::refreshEstimateHz, oled2::releasePage, oled2::rowPage, oled2::rowPageItem, oled2::showMaskFor, oled2::spiClockHz, oled2::startLineWaitUs, oled2::transportAsync, oled2::transportForFamily, ... (query for all) · **called by** menuBuildItems, menuO2SettingRow, oled2::demoDrawInto, oled2::demoInput, oled2::labLogRow
- `oled2::rowRepeats` :182 [device,esp8266] — **calls** oled2::rowPage, oled2::rowPageItem · **called by** menuCursorRepeats, oled2::demoInput
- `oled2::contrastStep` :187 [device,esp8266] — **called by** oled2::rowAdjust
- `oled2::rowAdjust` :188 [device,esp8266] — **calls** oled2::Settings::operator=, oled2::contrastStep, oled2::i2cClockHz, oled2::i2cClockTop, oled2::muxHoldStep, oled2::planeTimeStep, oled2::planeTimeStepOf, oled2::releasePage, oled2::rowPage, oled2::rowPageItem, oled2::settingsDefault, oled2::showMaskFor, oled2::spiClockIndexFor, oled2::transportAsync, oled2::transportForFamily, oled2::transportSpi · **reads** oled2::fast_family · **takes address** oled2::Settings::operator=, oled2::rowAdjust::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/../oled/grey_rows.h:190:15)::operator() · **called by** menuO2SettingRow, oled2::demoInput

## `firmware/minespclone/src/oled/grey_session.h` · 8 `#if` ranges not taken

- `oled2::fastOpen` :5 [device,esp8266] — **calls** oled2::i2sOpen, oled2::spiOpen, oled2::transportI2s · **reads** oled2::cur · **called by** oled2::sessionStart
- `oled2::fastClose` :6 [device,esp8266] — **calls** oled2::i2sClose, oled2::spiClose, oled2::transportI2s · **reads** oled2::cur · **called by** oled2::sessionStop
- `oled2::fastSendAll` :7 [device,esp8266] — **calls** oled2::i2sSendAll, oled2::spiSendAll, oled2::transportI2s · **reads** oled2::cur · **called by** oled2::present
- `oled2::fastSendRaw` :8 [device,esp8266] — **calls** oled2::i2sSendRaw, oled2::spiSendRaw, oled2::transportI2s · **reads** oled2::cur · **called by** oled2::sendSetup
- `oled2::fastAsyncStart` :9 [device,esp8266] — **calls** oled2::i2sAsyncStart, oled2::spiAsyncStart, oled2::transportI2s · **reads** oled2::cur · **called by** oled2::present
- `oled2::fastAsyncStop` :10 [device,esp8266] — **calls** oled2::i2sAsyncStop, oled2::spiAsyncStop, oled2::transportI2s · **reads** oled2::cur · **called by** oled2::demoApply
- `oled2::fastAsyncRunning` :11 [device,esp8266] — **calls** oled2::transportI2s · **reads** oled2::cur, oled2::i2s_async_running, oled2::spi_async_running · **called by** oled2::demoApply, oled2::present
- `oled2::i2cCommands` :14 [device,esp8266] — **calls** lgfx::LGFX_Device::endWrite, lgfx::LGFX_Device::startWrite, lgfx::LGFX_Device::writeCommand, lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::writeCommand · **reads** oled · **called by** oled2::present, oled2::sendSetup, oled2::sessionStop
- `oled2::hudPages` :24 [device,esp8266] — **reads** oled_menu_canvas · **called by** oled2::buildStreams, oled2::gamePageLo, oled2::hudChanged, oled2::present
- `oled2::i2c_parked` :31 (global) [device,esp8266] — **read by** oled2::present · **written by** oled2::present, oled2::sessionStart
- `oled2::i2c_park_us` :32 (global) [device,esp8266] — **read by** oled2::present · **written by** oled2::present
- `oled2::buildStreams` :34 [device,esp8266] — **calls** oled2::PlaneStream::resetPark, oled2::buildCommands, oled2::buildPageHeader, oled2::buildTail, oled2::cyclesPerUs, oled2::hudPages, oled2::lowMuxCommands, oled2::lowRestoreCommands, oled2::muxLowUsed, oled2::parkwGapUs, oled2::parkwShowUs, oled2::phaseTiming, oled2::planeMuxCommands, oled2::planeTimeOwn, oled2::planeUs, oled2::planeUsOf, oled2::releasePage, oled2::showMaskFor, oled2::spiClockHz, oled2::startLineWaitUs, oled2::transportI2s · **reads** display_oled_addr, oled2::cur, oled2::stream, oled2::stream_buf · **writes** oled2::stream · **called by** oled2::demoApply, oled2::sessionStart
- `oled2::sendSetup` :94 [device,esp8266] — **calls** oled2::buildCommands, oled2::fastSendRaw, oled2::i2cCommands, oled2::sessionCommands, oled2::setupChunkLen, platformLogImpl_P · **reads** display_oled_addr, oled2::cur · **called by** oled2::demoApply, oled2::sessionStart
- `oled2::gamePageLo` :109 [device,esp8266] — **calls** oled2::hudPages · **called by** oled2::present, oled2::sessionStart
- `oled2::planeAllocBytes` :111 [device,esp8266] — **called by** oled2::heapPlaneBytes, oled2::sessionStart
- `oled2::hud_sent_sum` :120 (global) [device,esp8266] — **read by** oled2::hudChanged · **written by** oled2::hudChanged
- `oled2::hud_sent_valid` :121 (global) [device,esp8266] — **read by** oled2::hudChanged · **written by** oled2::hudChanged, oled2::sessionStart
- `oled2::hudChanged` :122 [device,esp8266] — **calls** oled2::hudPages · **reads** oled2::hud_sent_sum, oled2::hud_sent_valid · **writes** oled2::hud_sent_sum, oled2::hud_sent_valid · **called by** oled2::present
- `oled2::heapPlaneBytes` :132 [device,esp8266] — **calls** oled2::planeAllocBytes · **reads** oled2::bufs · **called by** memViewBuild
- `oled2::heapStreamBytes` :138 [device,esp8266] — **reads** oled2::stream_buf · **called by** memViewBuild
- `oled2::heapDmaBytes` :139 [device,esp8266] — **calls** oled2::i2sRingBytes · **called by** memViewBuild
- `oled2::sessionRunning` :146 [device,esp8266] — **reads** oled2::active · **called by** memViewBuild
- `oled2::sessionBits` :147 [device,esp8266] — **reads** oled2::cur · **called by** memViewBuild
- `oled2::sessionTransport` :148 [device,esp8266] — **reads** oled2::cur · **called by** memViewBuild
- `oled2::freeBuffers` :149 [device,esp8266] — **reads** oled2::bufs, oled2::stream_buf · **writes** oled2::bufs, oled2::canv, oled2::stream_buf · **called by** oled2::sessionStart, oled2::sessionStop
- `oled2::panelAcks` :162 [device,esp8266] — **calls** displayI2cProbe, displayI2cRecover, oledMenuReattach, platformLogImpl_P · **reads** display_oled_addr, display_oled_scl, display_oled_sda · **called by** oled2::sessionStart
- `oled2::sessionStart` :176 [device,esp8266] — **calls** 49: LGFX_SSD1306::setI2cHz, MockEsp::getFreeHeap, NosdkESP::getFreeHeap, OledMenuCanvas::bindDirect, OledMenuCanvas::bindPages, OledMenuCanvas::clear, displayOledOnly, millis, oled2::FlashText::FlashText, oled2::FlashText::c, oled2::Settings::operator=, oled2::adjSigned, oled2::baseStartLine, oled2::buildStreams, oled2::fastOpen, oled2::freeBuffers, oled2::gamePageLo, oled2::i2cClockHz, oled2::lowMapWithPark, oled2::lowStartLine, oled2::muxHighCmd, oled2::muxHighOf, oled2::muxLowUsed, oled2::panelAcks, ... (query for all) · **reads** ESP, oled, oled2::bufs, oled2::canv, oled2::cur, oled2::nsets, oled2::stream_buf, oled_menu_canvas, oled_ready · **writes** oled2::active, oled2::bufs, oled2::cur, oled2::frame_rate, oled2::frames_drawn, oled2::game_clear, oled2::hud_sent_valid, oled2::i2c_parked, oled2::nsets, oled2::plane_rate, oled2::planes_sent, oled2::sda_high_bit, oled2::shot_valid, oled2::stat_frames, oled2::stat_ms, oled2::stat_planes, oled2::stream, oled2::stream_buf · **takes address** oled2::Settings::operator= · **called by** oled2::demoApply, oled2::demoInput, oled2::sessionBegin
- `oled2::planesTotal` :278 [device,esp8266] — **calls** oled2::transportAsync · **reads** oled2::cur, oled2::planes_sent, oled2::stream · **called by** oled2::sessionStop, oled2::updateRate
- `oled2::sessionStop` :281 [device,esp8266] — **calls** LGFX_SSD1306::setI2cHz, oled2::fastClose, oled2::freeBuffers, oled2::i2cCommands, oled2::planesTotal, oledMenuReattach, platformLogImpl_P · **reads** oled, oled2::active, oled2::cur · **writes** oled2::active · **called by** oled2::demoApply, oled2::demoExit, oled2::demoInput, oled2::sessionEnd
- `oled2::sessionBegin` :299 [device,esp8266] — **calls** oled2::sessionStart · **reads** oled2::active · **writes** oled2::demo · **called by** oled2::demoStart, renderOledWorld
- `oled2::sessionEnd` :305 [device,esp8266] — **calls** oled2::sessionStop · **reads** oled2::active · **writes** menu_dirty, oled2::demo · **called by** oled2::demoStart, oled2::probeStart, renderMenuScreen
- `oled2::holdUntil` :314 [device,esp8266] — **calls** micros, yield · **called by** oled2::present
- `oled2::present` :323 [device,esp8266] — **calls** lgfx::LGFX_Device::display, lgfx::v1::LGFX_Device::display, micros, oled2::fastAsyncRunning, oled2::fastAsyncStart, oled2::fastSendAll, oled2::gamePageLo, oled2::holdUntil, oled2::hudChanged, oled2::hudPages, oled2::i2cCommands, oled2::lowMuxCommands, oled2::lowRestoreCommands, oled2::mirrorPlane, oled2::parkwGapUs, oled2::parkwShowUs, oled2::planeMuxCommands, oled2::planeUsOf, oled2::releasePage, oled2::showMaskFor, oled2::startLineWaitUs · **reads** oled, oled2::active, oled2::bufs, oled2::cur, oled2::i2c_park_us, oled2::i2c_parked, oled2::nsets, oled2::planes_sent, oled2::stream · **writes** oled2::bufs, oled2::i2c_park_us, oled2::i2c_parked, oled2::planes_sent, oled2::stream · **called by** oled2::demoApply, oled2::demoInput, oled2::demoStart, oled2::service, oledMenuPresent
- `oled2::updateRate` :407 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, oled2::planesTotal, oled2::transportName, platformLogImpl_P · **reads** ESP, oled2::cur, oled2::frame_rate, oled2::frames_drawn, oled2::plane_rate, oled2::stat_frames, oled2::stat_ms, oled2::stat_planes · **writes** oled2::frame_rate, oled2::plane_rate, oled2::stat_frames, oled2::stat_ms, oled2::stat_planes · **called by** oled2::service
- `oled2::gameplayHeapReserve` :423 [device,esp8266] — **calls** displayOledOnly, oled2::Settings::Settings, oled2::settingsClamp, oled2::settingsLoad, oled2::spiAvailable, oled2::transportAsync, oled2::transportForBoard, oled2::transportI2s · **reads** cfg, oled2::active, oled2::gameplay, oled2::saved · **writes** oled2::gameplay_failed
- `oled2::settingsLoad` :452 [device,esp8266] — **calls** File::close, File::operator bool, File::read, MockLittleFS::open, NosdkLittleFS::open, oled2::Settings::operator=, oled2::i2cClockHz, oled2::settingsClamp, oled2::settingsDefault, oled2::spiAvailable, oled2::spiClockHz, oled2::spiI2cRate, oled2::transportFromBits, oled2::transportSpi · **reads** LittleFS, fs_ready, oled2::live, oled2::saved, oled2::settings_loaded · **writes** oled2::gameplay, oled2::settings_loaded · **takes address** oled2::Settings::operator= · **called by** maO2Gameplay, menuEnterPage, mvO2Gameplay, oled2::demoStart, oled2::gameplayHeapReserve, renderOledWorld
- `oled2::settingsSave` :486 [device,esp8266] — **calls** File::close, File::operator bool, File::write, MockLittleFS::open, NosdkLittleFS::open, oled2::Settings::Settings, oled2::transportToBits, platformLogImpl_P · **reads** LittleFS, fs_ready, oled2::gameplay, oled2::saved · **called by** maO2Apply, maO2Gameplay, oled2::demoExit

## `firmware/minespclone/src/oled/grey_settings.h`

- `oled2::fast_family` :12 (global) [device,esp8266] — **read by** oled2::rowAdjust, oled2::transportForFamily, oled2::transportFromBits · **written by** oled2::spiAvailable
- `oled2::transportAsync` :13 [device,esp8266] — **called by** oled2::demoApply, oled2::gameplayHeapReserve, oled2::planesTotal, oled2::rowAdjust, oled2::rowText, oled2::service, oled2::sessionStart, oled2::transportToBits
- `oled2::transportI2s` :14 [device,esp8266] — **called by** oled2::buildStreams, oled2::fastAsyncRunning, oled2::fastAsyncStart, oled2::fastAsyncStop, oled2::fastClose, oled2::fastOpen, oled2::fastSendAll, oled2::fastSendRaw, oled2::gameplayHeapReserve, oled2::i2cClockTop, oled2::sessionStart, oled2::transportForFamily, oled2::transportSclHz
- `oled2::transportSpi` :15 [device,esp8266] — **called by** oled2::i2cClockTop, oled2::rowAdjust, oled2::rowText, oled2::sessionStart, oled2::settingsLoad, oled2::transportForFamily, oled2::transportSclHz
- `oled2::transportForFamily` :17 [device,esp8266] — **calls** oled2::transportI2s, oled2::transportSpi · **reads** oled2::fast_family · **called by** oled2::i2cClockTop, oled2::rowAdjust, oled2::rowText, oled2::transportForBoard, oled2::transportSclHz
- `oled2::transportToBits` :26 [device,esp8266] — **calls** oled2::transportAsync · **called by** oled2::settingsSave
- `oled2::transportFromBits` :27 [device,esp8266] — **reads** oled2::fast_family · **called by** oled2::settingsLoad
- `oled2::spiClockDiv` :47 [device,esp8266] — **called by** oled2::spiClockHz, oled2::spiOpen
- `oled2::spiClockHz` :48 [device,esp8266] — **calls** oled2::spiClockDiv · **called by** oled2::buildStreams, oled2::rowText, oled2::sessionStart, oled2::settingsLoad, oled2::spiChunkUs, oled2::spiClockIndexFor, oled2::spiOpen, oled2::spiPrepare, oled2::transportSclHz
- `oled2::spiI2cRate` :49 [device,esp8266] — **called by** oled2::sessionStart, oled2::settingsLoad, oled2::spiClockIndexFor, oled2::transportSclHz
- `oled2::i2cClockHz` :105 [device,esp8266] — **called by** oled2::i2sOpen, oled2::rowAdjust, oled2::rowText, oled2::sessionStart, oled2::settingsClamp, oled2::settingsLoad, oled2::transportSclHz
- `oled2::spiClockIndexFor` :110 [device,esp8266] — **calls** oled2::spiClockHz, oled2::spiI2cRate · **called by** oled2::rowAdjust, oled2::settingsClamp, oled2::settingsDefault, oled2::transportSclHz
- `oled2::i2sSclHzFor` :120 [device,esp8266] — **called by** oled2::transportSclHz
- `oled2::i2cClockTop` :132 [device,esp8266] — **calls** oled2::transportForFamily, oled2::transportI2s, oled2::transportSpi · **called by** oled2::rowAdjust, oled2::settingsClamp
- `oled2::transportSclHz` :137 [device,esp8266] — **calls** oled2::i2cClockHz, oled2::i2sSclHzFor, oled2::spiClockHz, oled2::spiClockIndexFor, oled2::spiI2cRate, oled2::transportForFamily, oled2::transportI2s, oled2::transportSpi · **called by** oled2::rowText
- `oled2::muxHoldStep` :161 [device,esp8266] — **called by** oled2::rowAdjust
- `oled2::settingsDefault` :175 [device,esp8266] — **calls** oled2::Settings::Settings, oled2::spiClockIndexFor · **called by** oled2::rowAdjust, oled2::settingsClamp, oled2::settingsLoad
- `oled2::sdaHighBitFor` :193 [device,esp8266] — **called by** oled2::sessionStart
- `oled2::planeUs` :197 [device,esp8266] — **called by** oled2::buildStreams, oled2::sessionStart
- `oled2::planeTimeStep` :198 [device,esp8266] — **called by** oled2::planeTimeStepOf, oled2::rowAdjust
- `oled2::planeT10Of` :215 [device,esp8266] — **called by** oled2::planeUsOf
- `oled2::planeUsOf` :219 [device,esp8266] — **calls** oled2::planeT10Of · **called by** oled2::buildStreams, oled2::parkwShowUs, oled2::present, oled2::sessionStart
- `oled2::planeTimeOwn` :220 [device,esp8266] — **called by** oled2::buildStreams, oled2::rowText, oled2::sessionStart
- `oled2::planeTimeStepOf` :225 [device,esp8266] — **calls** oled2::planeTimeStep · **called by** oled2::rowAdjust
- `oled2::muxHighOf` :232 [device,esp8266] — **called by** oled2::muxHighCmd, oled2::muxHighCut, oled2::muxHighMax, oled2::muxHighMin, oled2::muxHighMixed, oled2::planeOffset, oled2::planeStartLine, oled2::rowText, oled2::sessionStart, oled2::setupCommands
- `oled2::muxHighCut` :236 [device,esp8266] — **calls** oled2::muxHighOf · **called by** oled2::planeOffsetMoved
- `oled2::muxHighMixed` :240 [device,esp8266] — **calls** oled2::muxHighOf · **called by** oled2::planeMapPerPlane, oled2::rowText
- `oled2::muxHighMax` :244 [device,esp8266] — **calls** oled2::muxHighOf · **called by** oled2::parkwShowUs, oled2::refreshEstimateHz
- `oled2::muxHighMin` :249 [device,esp8266] — **calls** oled2::muxHighOf · **called by** oled2::rowText
- `oled2::adjSigned` :258 [device,esp8266] — **called by** oled2::rowText, oled2::sessionStart
- `oled2::offsetAdjUsed` :259 [device,esp8266] — **called by** oled2::planeOffsetMoved
- `oled2::startAdjUsed` :263 [device,esp8266] — **called by** oled2::planeMapMoved
- `oled2::planeOffsetMoved` :267 [device,esp8266] — **calls** oled2::muxHighCut, oled2::offsetAdjUsed · **called by** oled2::lowRestoreCommands, oled2::planeMapMoved, oled2::planeMuxCommands
- `oled2::planeMapMoved` :268 [device,esp8266] — **calls** oled2::planeOffsetMoved, oled2::startAdjUsed · **called by** oled2::lowMapWithPark, oled2::lowRestoreNeeded, oled2::sessionStart
- `oled2::planeMapPerPlane` :269 [device,esp8266] — **calls** oled2::muxHighMixed · **called by** oled2::planeMuxCommands
- `oled2::muxLowUsed` :275 [device,esp8266] — **called by** oled2::buildStreams, oled2::lowMapWithPark, oled2::lowRestoreNeeded, oled2::rowText, oled2::rowVisible, oled2::sessionStart, oled2::startLineWaitUs
- `oled2::lowRestoreNeeded` :277 [device,esp8266] — **calls** oled2::muxLowUsed, oled2::planeMapMoved · **called by** oled2::planeMuxCommands
- `oled2::lowMapWithPark` :278 [device,esp8266] — **calls** oled2::muxLowUsed, oled2::planeMapMoved · **called by** oled2::lowMuxCommands, oled2::sessionStart
- `oled2::baseStartLine` :289 [device,esp8266] — **called by** oled2::lowMuxCommands, oled2::rowText, oled2::sessionStart
- `oled2::lowMuxCommands` :290 [device,esp8266] — **calls** oled2::baseStartLine, oled2::lowMapWithPark · **called by** oled2::buildStreams, oled2::present
- `oled2::lowStartLine` :298 [device,esp8266] — **called by** oled2::lowRestoreCommands, oled2::sessionStart
- `oled2::muxHighCmd` :309 [device,esp8266] — **calls** oled2::muxHighOf · **called by** oled2::planeMuxCommands, oled2::rowText, oled2::sessionStart, oled2::setupCommands
- `oled2::planeOffset` :311 [device,esp8266] — **calls** oled2::muxHighOf · **called by** oled2::planeMuxCommands, oled2::rowText, oled2::sessionStart, oled2::setupCommands
- `oled2::planeStartLine` :315 [device,esp8266] — **calls** oled2::muxHighOf · **called by** oled2::planeMuxCommands, oled2::rowText, oled2::sessionStart, oled2::setupCommands
- `oled2::lowRestoreCommands` :324 [device,esp8266] — **calls** oled2::lowStartLine, oled2::planeOffsetMoved · **called by** oled2::buildStreams, oled2::present
- `oled2::planeMuxCommands` :334 [device,esp8266] — **calls** oled2::lowRestoreNeeded, oled2::muxHighCmd, oled2::planeMapPerPlane, oled2::planeOffset, oled2::planeOffsetMoved, oled2::planeStartLine · **called by** oled2::buildStreams, oled2::present
- `oled2::startLineDelayUs` :351 [device,esp8266] — **calls** oled2::refreshEstimateHz · **called by** oled2::parkwGapUs, oled2::sessionStart, oled2::startLineWaitUs
- `oled2::releasePage` :360 [device,esp8266] — **called by** oled2::buildStreams, oled2::present, oled2::rowAdjust, oled2::rowText
- `oled2::parkwGapUs` :366 [device,esp8266] — **calls** oled2::startLineDelayUs · **called by** oled2::buildStreams, oled2::present, oled2::sessionStart, oled2::startLineWaitUs
- `oled2::parkwShowUs` :373 [device,esp8266] — **calls** oled2::muxHighMax, oled2::planeUsOf, oled2::refreshEstimateHz · **called by** oled2::buildStreams, oled2::parkwShowUs, oled2::present
- `oled2::parkwShowUs` :381 [device,esp8266] — **calls** oled2::parkwShowUs · **called by** oled2::buildStreams, oled2::sessionStart
- `oled2::startLineWaitUs` :382 [device,esp8266] — **calls** oled2::muxLowUsed, oled2::parkwGapUs, oled2::startLineDelayUs · **called by** oled2::buildStreams, oled2::present, oled2::rowText, oled2::sessionStart
- `oled2::settingsClamp` :388 [device,esp8266] — **calls** oled2::i2cClockHz, oled2::i2cClockTop, oled2::settingsDefault, oled2::spiClockIndexFor · **called by** oled2::gameplayHeapReserve, oled2::sessionStart, oled2::settingsLoad
- `oled2::setupCommands` :413 [device,esp8266] — **calls** oled2::muxHighCmd, oled2::muxHighOf, oled2::planeOffset, oled2::planeStartLine · **called by** oled2::sessionCommands
- `oled2::ssd1306CommandLen` :430 [device,esp8266] — **called by** oled2::setupChunkLen
- `oled2::setupChunkLen` :439 [device,esp8266] — **calls** oled2::ssd1306CommandLen · **called by** oled2::sendSetup
- `oled2::sessionCommands` :448 [device,esp8266] — **calls** oled2::setupCommands · **called by** oled2::sendSetup
- `oled2::refreshEstimateHz` :456 [device,esp8266] — **called by** oled2::refreshEstimateHz, oled2::rowText, oled2::sessionStart
- `oled2::refreshEstimateHz` :460 [device,esp8266] — **calls** oled2::muxHighMax, oled2::refreshEstimateHz · **called by** oled2::parkwShowUs, oled2::rowText, oled2::startLineDelayUs
- `oled2::showMaskFor` :465 [device,esp8266] — **called by** oled2::buildStreams, oled2::present, oled2::rowAdjust, oled2::rowText

## `firmware/minespclone/src/oled/grey_spi.h`

- `oled2::active` :4 (global) [device,esp8266] — **read by** oled2::demoExit, oled2::demoStart, oled2::gameplayHeapReserve, oled2::present, oled2::probeStart, oled2::service, oled2::sessionActive, oled2::sessionBegin, oled2::sessionEnd, oled2::sessionRunning, oled2::sessionStop · **written by** oled2::sessionStart, oled2::sessionStop
- `oled2::demo` :4 (global) [device,esp8266] — **read by** oled2::demoActive, oled2::demoInput, oled2::demoStart, oled2::service · **written by** oled2::demoExit, oled2::sessionBegin, oled2::sessionEnd
- `oled2::cur` :5 (global) [device,esp8266] — **read by** oled2::buildStreams, oled2::demoApply, oled2::demoDrawInto, oled2::fastAsyncRunning, oled2::fastAsyncStart, oled2::fastAsyncStop, oled2::fastClose, oled2::fastOpen, oled2::fastSendAll, oled2::fastSendRaw, oled2::i2sOpen, oled2::planesOf, oled2::planesTotal, oled2::present, oled2::sendSetup, oled2::service, oled2::sessionBits, oled2::sessionStart, oled2::sessionStop, oled2::sessionTransport, oled2::spiChunkUs, oled2::spiOpen, oled2::spiPrepare, oled2::updateRate · **written by** oled2::demoApply, oled2::sessionStart
- `oled2::nsets` :6 (global) [device,esp8266] — **read by** oled2::clearAllPlanes, oled2::demoDrawAllSets, oled2::drawPlanes, oled2::drawSet, oled2::present, oled2::service, oled2::sessionStart · **written by** oled2::sessionStart
- `oled2::bufs` :7 (global) [device,esp8266] — **read by** oled2::freeBuffers, oled2::heapPlaneBytes, oled2::present, oled2::sessionStart · **written by** oled2::freeBuffers, oled2::present, oled2::sessionStart
- `oled2::canv` :8 (global) [device,esp8266] — **read by** oled2::sessionStart · **written by** oled2::freeBuffers · **address taken by** oled2::planesOf
- `oled2::stream_buf` :9 (global) [device,esp8266] — **read by** oled2::buildStreams, oled2::freeBuffers, oled2::heapStreamBytes, oled2::sessionStart · **written by** oled2::freeBuffers, oled2::sessionStart
- `oled2::stream` :10 (global) [device,esp8266] — **read by** oled2::buildStreams, oled2::drawPlanes, oled2::drawSet, oled2::i2sAsyncStart, oled2::i2sAsyncStop, oled2::i2sFill, oled2::i2sSendAll, oled2::planesTotal, oled2::present, oled2::service, oled2::spiAsyncStart, oled2::spiAsyncStop, oled2::spiPump, oled2::spiSendAll · **written by** oled2::buildStreams, oled2::present, oled2::sessionStart
- `oled2::frames_drawn` :11 (global) [device,esp8266] — **read by** oled2::service, oled2::updateRate · **written by** oled2::service, oled2::sessionStart
- `oled2::planes_sent` :11 (global) [device,esp8266] — **read by** oled2::planesTotal, oled2::present · **written by** oled2::present, oled2::sessionStart
- `oled2::stat_frames` :12 (global) [device,esp8266] — **read by** oled2::updateRate · **written by** oled2::sessionStart, oled2::updateRate
- `oled2::stat_ms` :12 (global) [device,esp8266] — **read by** oled2::updateRate · **written by** oled2::sessionStart, oled2::updateRate
- `oled2::stat_planes` :12 (global) [device,esp8266] — **read by** oled2::updateRate · **written by** oled2::sessionStart, oled2::updateRate
- `oled2::frame_rate` :13 (global) [device,esp8266] — **read by** oled2::demoDrawInto, oled2::service, oled2::updateRate · **written by** oled2::sessionStart, oled2::updateRate
- `oled2::plane_rate` :13 (global) [device,esp8266] — **read by** oled2::demoDrawInto, oled2::updateRate · **written by** oled2::sessionStart, oled2::updateRate
- `oled2::spi_open` :14 (global) [device,esp8266] — **read by** oled2::spiClose · **written by** oled2::spiClose, oled2::spiOpen
- `oled2::settings_loaded` :15 (global) [device,esp8266] — **read by** oled2::settingsLoad · **written by** oled2::settingsLoad
- `oled2::spiWiring` :20 [device,esp8266] — **calls** displayOled2BitCapable · **called by** oled2::probeAvailable, oled2::probeStart, oled2::spiAvailable
- `oled2::i2sWiring` :27 [device,esp8266] — **calls** displayOledI2sCapable · **called by** oled2::spiAvailable
- `oled2::spiAvailable` :28 [device,esp8266] — **calls** oled2::i2sWiring, oled2::spiWiring · **writes** oled2::fast_family · **called by** menuBuildItems, menuO2SettingRow, oled2::demoDrawInto, oled2::demoInput, oled2::gameplayHeapReserve, oled2::labLogRow, oled2::sessionStart, oled2::settingsLoad, oled2::transportForBoard
- `oled2::transportForBoard` :34 [device,esp8266] — **calls** oled2::spiAvailable, oled2::transportForFamily · **called by** oled2::gameplayHeapReserve, oled2::sessionStart
- `oled2::sessionActive` :38 [device,esp8266] — **reads** oled2::active · **called by** oledGameplayPixelsImpl, oledMenuPresent, renderMenuScreen, renderOledWorld
- `oled2::demoActive` :39 [device,esp8266] — **reads** oled2::demo · **called by** handleMenuAction, renderMenuScreen
- `oled2::transportName` :41 [device,esp8266] — **calls** oled2::copyP · **called by** maO2Gameplay, memViewBuild, oled2::drawPrompt, oled2::sessionStart, oled2::updateRate
- `oled2::transportTag` :45 [device,esp8266] — **calls** oled2::copyP · **called by** mvO2Gameplay, oled2::demoDrawInto
- `oled2::planesOf` :49 [device,esp8266] — **calls** oled2::Planes::Planes · **reads** oled2::cur · **takes address** oled2::canv · **called by** oled2::clearAllPlanes, oled2::demoDrawInto, oled2::drawPlanes
- `oled2::draw_override` :56 (global) [device,esp8266] — **read by** oled2::drawPlanes · **written by** oled2::gameBody
- `oled2::drawPlanes` :57 [device,esp8266] — **calls** oled2::planesOf · **reads** oled2::draw_override, oled2::nsets, oled2::stream · **called by** oledGameplayPixelsImpl, renderOledWorld
- `oled2::shot_valid` :61 (global) [device,esp8266] — **read by** oled2::gameBody · **written by** oled2::demoDrawInto, oled2::gameBody, oled2::sessionStart
- `oled2::game_clear` :62 (global) [device,esp8266] — **read by** oled2::gameBody · **written by** oled2::gameBody, oled2::gameWorldBegin, oled2::sessionStart
- `oled2::clearAllPlanes` :63 [device,esp8266] — **calls** oled2::Planes::clear, oled2::planesOf · **reads** oled2::nsets · **called by** renderOledWorld
- `oled2::cyclesPerUs` :64 [device,esp8266] — **calls** NosdkESP::getCpuFreqMHz · **reads** ESP · **called by** oled2::buildStreams
- `oled2::nowCycles` :71 [device,esp8266] — **calls** NosdkESP::getCycleCount, micros · **reads** ESP
- `oled2::spiLoad` :82 [esp8266] — **called by** oled2::spiPump, oled2::spiSendRaw
- `oled2::spi_next` :91 (global) [esp8266] — **read by** oled2::spiPrepare, oled2::spiPump, oled2::spiSendAll · **written by** oled2::spiPump
- `oled2::spi_chunk_cycles` :92 (global) [esp8266] — **read by** oled2::spiPump · **written by** oled2::spiPrepare
- `oled2::spiPump` :95 [esp8266] — **calls** NosdkESP::getCycleCount, oled2::ChunkPrefetch::fill, oled2::spiLoad · **reads** ESP, oled2::spi_chunk_cycles, oled2::spi_next, oled2::stream · **writes** oled2::spi_next · **called by** oled2::spiSendAll, oled2::spiTimerIsr
- `oled2::spiTimerIsr` :105 [esp8266] — **calls** NosdkESP::getCycleCount, oled2::spiPump, timer1_disable · **reads** ESP · **writes** oled2::spi_async_running
- `oled2::spiWaitIdle` :112 [esp8266] — **called by** oled2::probeStop, oled2::spiAsyncStop, oled2::spiClose, oled2::spiSendAll, oled2::spiSendRaw
- `oled2::spiChunkUs` :151 [esp8266] — **calls** oled2::spiClockHz · **reads** oled2::cur · **called by** oled2::spiAsyncStart
- `oled2::spiPrepare` :152 [esp8266] — **calls** oled2::ChunkPrefetch::reset, oled2::spiClockHz · **reads** oled2::cur, oled2::spi_next · **writes** oled2::spi_chunk_cycles · **called by** oled2::spiAsyncStart, oled2::spiSendAll
- `oled2::spi_async_running` :296 (global) [device,esp8266] — **read by** oled2::fastAsyncRunning, oled2::spiAsyncStart, oled2::spiAsyncStop · **written by** oled2::spiAsyncStart, oled2::spiAsyncStop, oled2::spiTimerIsr
- `oled2::spiOpen` :297 [device,esp8266] — **calls** NosdkSPI::begin, NosdkSPI::setBitOrder, NosdkSPI::setDataMode, NosdkSPI::setFrequency, oled2::PhaseWriter::PhaseWriter, oled2::PhaseWriter::idleBlock, oled2::PhaseWriter::reset, oled2::spiClockDiv, oled2::spiClockHz, oled2::spiSendRaw, platformLogImpl_P · **reads** SPI, oled2::cur · **writes** oled2::spi_open · **called by** oled2::fastOpen
- `oled2::spiClose` :298 [device,esp8266] — **calls** NosdkSPI::end, oled2::spiAsyncStop, oled2::spiWaitIdle · **reads** SPI, oled2::spi_open · **writes** oled2::spi_open · **called by** oled2::fastClose
- `oled2::spiAsyncStop` :299 [device,esp8266] — **calls** millis, oled2::PlaneStream::requestStop, oled2::spiWaitIdle, timer1_detachInterrupt, timer1_disable, yield · **reads** oled2::spi_async_running, oled2::stream · **writes** oled2::spi_async_running · **called by** oled2::fastAsyncStop, oled2::spiClose
- `oled2::spiAsyncStart` :300 [device,esp8266] — **calls** oled2::PlaneStream::begin, oled2::spiChunkUs, oled2::spiPrepare, timer1_attachInterrupt, timer1_enable, timer1_write · **reads** oled2::spi_async_running, oled2::stream · **writes** oled2::spi_async_running · **takes address** oled2::spiTimerIsr · **called by** oled2::fastAsyncStart
- `oled2::spiSendAll` :301 [device,esp8266] — **calls** oled2::PlaneStream::begin, oled2::spiPrepare, oled2::spiPump, oled2::spiWaitIdle, yield · **reads** oled2::spi_next, oled2::stream · **called by** oled2::fastSendAll
- `oled2::spiSendRaw` :302 [device,esp8266] — **calls** oled2::spiLoad, oled2::spiWaitIdle · **called by** oled2::fastSendRaw, oled2::probeService, oled2::spiOpen

## `firmware/minespclone/src/oled/oled_2bit_i2s.h` · 1 `#if` ranges not taken

- `oled2::i2s::SlotMap::setDefault` :50 [device,esp8266] — **called by** oled2::i2sOpen
- `oled2::i2s::halfCode` :53 [device,esp8266] — **called by** oled2::i2s::Transcoder::emit
- `oled2::i2s::Words::build` :57 [device,esp8266] — **called by** oled2::i2sOpen
- `oled2::i2s::Words::word` :67 [device,esp8266] — **called by** oled2::i2s::Transcoder::idleWord, oled2::i2s::Transcoder::put
- `oled2::i2s::Transcoder::reset` :86 [device,esp8266] — **called by** oled2::i2sOpen
- `oled2::i2s::Transcoder::avail` :87 [device,esp8266] — **called by** oled2::i2sFill
- `oled2::i2s::Transcoder::pop` :88 [device,esp8266] — **called by** oled2::i2sFill
- `oled2::i2s::Transcoder::idleWord` :90 [device,esp8266] — **calls** oled2::i2s::Words::word · **called by** oled2::i2sFill
- `oled2::i2s::Transcoder::put` :91 [device,esp8266] — **calls** oled2::i2s::Words::word · **called by** oled2::i2s::Transcoder::emit
- `oled2::i2s::Transcoder::emit` :92 [device,esp8266] — **calls** oled2::i2s::Transcoder::put, oled2::i2s::halfCode · **called by** oled2::i2s::Transcoder::flushPending, oled2::i2s::Transcoder::push
- `oled2::i2s::Transcoder::push` :104 [device,esp8266] — **calls** oled2::i2s::Transcoder::emit · **called by** oled2::i2s::pushStreamByte
- `oled2::i2s::Transcoder::flushPending` :117 [device,esp8266] — **calls** oled2::i2s::Transcoder::emit · **called by** oled2::i2sFill
- `oled2::i2s::pushStreamByte` :121 [device,esp8266] — **calls** oled2::i2s::Transcoder::push · **called by** oled2::i2sFill
- `oled2::i2s::slotOfPulse` :134 [device,esp8266] — **called by** oled2::i2sProbeBit
- `oled2::i2s::probeLag` :155 [device,esp8266] — **called by** oled2::i2sOpen
- `oled2::i2s::dividersFor` :166 [device,esp8266] — **calls** oled2::i2s::Dividers::Dividers · **called by** oled2::i2sOpen
- `oled2::i2s::idleFramesFor` :179 [device,esp8266] — **called by** oled2::i2sOpen

## `firmware/minespclone/src/oled/phase_encoder.h`

- `oled2::copyP` :7 [device,esp8266] — **called by** oled2::FlashText::FlashText, oled2::appendP, oled2::demoInput, oled2::drawPrompt, oled2::planeTimeText, oled2::rowText, oled2::transportName, oled2::transportTag
- `oled2::appendP` :14 [device,esp8266] — **calls** oled2::copyP · **called by** oled2::rowText
- `oled2::FlashText::FlashText` :20 [device,esp8266] — **calls** oled2::copyP · **called by** oled2::demoApply, oled2::demoInput, oled2::drawPrompt, oled2::gameBody, oled2::probeStart, oled2::sessionStart
- `oled2::FlashText::c` :20 [device,esp8266] — **called by** oled2::demoApply, oled2::demoInput, oled2::drawPrompt, oled2::gameBody, oled2::probeStart, oled2::sessionStart
- `oled2::sda_high_bit` :29 (global) [device,esp8266] — **read by** oled2::i2sFill, oled2::pairOf · **written by** oled2::sessionStart
- `oled2::pairOf` :30 [device,esp8266] — **reads** oled2::sda_high_bit · **called by** oled2::PhaseWriter::push, oled2::PhaseWriter::reset
- `oled2::t_hstart` :37 (global) [device,esp8266] — **written by** oled2::phaseTiming
- `oled2::t_idle` :37 (global) [device,esp8266] — **read by** oled2::PhaseWriter::stop · **written by** oled2::phaseTiming
- `oled2::t_sstop` :37 (global) [device,esp8266] — **read by** oled2::PhaseWriter::stop · **written by** oled2::phaseTiming
- `oled2::phasesFor` :38 [device,esp8266] — **called by** oled2::phaseTiming
- `oled2::phaseTiming` :42 [device,esp8266] — **calls** oled2::phasesFor · **writes** oled2::t_hstart, oled2::t_idle, oled2::t_sstop · **called by** oled2::buildStreams
- `oled2::PhaseWriter::reset` :69 [device,esp8266] — **calls** oled2::pairOf · **called by** oled2::buildCommands, oled2::buildDataHead, oled2::buildHead, oled2::buildHeadCommands, oled2::buildPageHeader, oled2::buildTail, oled2::spiOpen, oled2::tablesInit
- `oled2::PhaseWriter::push` :70 [device,esp8266] — **calls** oled2::pairOf · **called by** oled2::PhaseWriter::byte, oled2::PhaseWriter::idleBlock, oled2::PhaseWriter::stop
- `oled2::PhaseWriter::idleBlock` :75 [device,esp8266] — **calls** oled2::PhaseWriter::push · **called by** oled2::PhaseWriter::stop, oled2::spiOpen
- `oled2::PhaseWriter::idle` :76 [device,esp8266] — **called by** oled2::buildCommands, oled2::buildDataHead, oled2::buildHead, oled2::buildHeadCommands, oled2::buildPageHeader
- `oled2::PhaseWriter::start` :77 [device,esp8266] — **called by** oled2::buildCommands, oled2::buildDataHead, oled2::buildHead, oled2::buildHeadCommands, oled2::buildPageHeader
- `oled2::PhaseWriter::byte` :78 [device,esp8266] — **calls** oled2::PhaseWriter::push · **called by** oled2::buildCommands, oled2::buildDataHead, oled2::buildHead, oled2::buildHeadCommands, oled2::buildPageHeader, oled2::tablesInit
- `oled2::PhaseWriter::stop` :84 [device,esp8266] — **calls** oled2::PhaseWriter::idleBlock, oled2::PhaseWriter::push · **reads** oled2::t_idle, oled2::t_sstop · **called by** oled2::buildCommands, oled2::buildDataHead, oled2::buildHead, oled2::buildHeadCommands, oled2::buildPageHeader, oled2::buildTail
- `oled2::phaseHold` :95 [device,esp8266] — **called by** oled2::buildCommands, oled2::buildDataHead, oled2::buildHead, oled2::buildHeadCommands, oled2::buildPageHeader, oled2::buildTail
- `oled2::u0` :98 (global) [device,esp8266] — **read by** oled2::expandByte · **written by** oled2::tablesInit
- `oled2::u1` :98 (global) [device,esp8266] — **read by** oled2::expandByte · **written by** oled2::tablesInit
- `oled2::u2` :98 (global) [device,esp8266] — **read by** oled2::expandByte · **written by** oled2::tablesInit
- `oled2::u3` :98 (global) [device,esp8266] — **read by** oled2::expandByte · **written by** oled2::tablesInit
- `oled2::u4` :98 (global) [device,esp8266] — **read by** oled2::expandByte · **written by** oled2::tablesInit
- `oled2::u5` :98 (global) [device,esp8266] — **read by** oled2::expandByte · **written by** oled2::tablesInit
- `oled2::u6` :98 (global) [device,esp8266] — **read by** oled2::expandByte · **written by** oled2::tablesInit
- `oled2::tablesInit` :100 [device,esp8266] — **calls** oled2::PhaseWriter::PhaseWriter, oled2::PhaseWriter::byte, oled2::PhaseWriter::reset · **writes** oled2::u0, oled2::u1, oled2::u2, oled2::u3, oled2::u4, oled2::u5, oled2::u6 · **takes address** oled2::tablesInit::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/../oled/phase_encoder.h:102:15)::operator() · **called by** oled2::sessionStart
- `oled2::expandByte` :112 [device,esp8266] — **reads** oled2::u0, oled2::u1, oled2::u2, oled2::u3, oled2::u4, oled2::u5, oled2::u6 · **called by** oled2::PlaneStream::next
- `oled2::buildCommands` :117 [device,esp8266] — **calls** oled2::PhaseWriter::PhaseWriter, oled2::PhaseWriter::byte, oled2::PhaseWriter::idle, oled2::PhaseWriter::reset, oled2::PhaseWriter::start, oled2::PhaseWriter::stop, oled2::phaseHold · **called by** oled2::buildStreams, oled2::sendSetup
- `oled2::buildHead` :130 [device,esp8266] — **calls** oled2::PhaseWriter::PhaseWriter, oled2::PhaseWriter::byte, oled2::PhaseWriter::idle, oled2::PhaseWriter::reset, oled2::PhaseWriter::start, oled2::PhaseWriter::stop, oled2::phaseHold
- `oled2::buildDataHead` :142 [device,esp8266] — **calls** oled2::PhaseWriter::PhaseWriter, oled2::PhaseWriter::byte, oled2::PhaseWriter::idle, oled2::PhaseWriter::reset, oled2::PhaseWriter::start, oled2::PhaseWriter::stop, oled2::phaseHold
- `oled2::buildPageHeader` :164 [device,esp8266] — **calls** oled2::PhaseWriter::PhaseWriter, oled2::PhaseWriter::byte, oled2::PhaseWriter::idle, oled2::PhaseWriter::reset, oled2::PhaseWriter::start, oled2::PhaseWriter::stop, oled2::phaseHold · **called by** oled2::buildStreams
- `oled2::buildHeadCommands` :174 [device,esp8266] — **calls** oled2::PhaseWriter::PhaseWriter, oled2::PhaseWriter::byte, oled2::PhaseWriter::idle, oled2::PhaseWriter::reset, oled2::PhaseWriter::start, oled2::PhaseWriter::stop, oled2::phaseHold
- `oled2::buildTail` :183 [device,esp8266] — **calls** oled2::PhaseWriter::PhaseWriter, oled2::PhaseWriter::reset, oled2::PhaseWriter::stop, oled2::phaseHold · **called by** oled2::buildStreams
- `oled2::rev8` :190 [device,esp8266] — **called by** oled2::PlaneStream::byteAt, oled2::mirrorByteAt, oled2::mirrorPlane, oled2::planeByte
- `oled2::mirrorByteAt` :192 [device,esp8266] — **calls** oled2::rev8
- `oled2::planeByte` :196 [device,esp8266] — **calls** oled2::rev8 · **called by** oled2::PlaneStream::byteAt
- `oled2::mirrorPlane` :202 [device,esp8266] — **calls** oled2::rev8 · **called by** oled2::present

## `firmware/minespclone/src/oled/plane_stream.h`

- `oled2::PlaneStream::byteAt` :51 [device,esp8266] — **calls** oled2::planeByte, oled2::rev8 · **called by** oled2::PlaneStream::next
- `oled2::PlaneStream::begin` :83 [device,esp8266] — **called by** oled2::i2sAsyncStart, oled2::i2sSendAll, oled2::spiAsyncStart, oled2::spiSendAll
- `oled2::PlaneStream::resetPark` :89 [device,esp8266] — **called by** oled2::buildStreams
- `oled2::PlaneStream::requestStop` :90 [device,esp8266] — **called by** oled2::i2sAsyncStop, oled2::spiAsyncStop
- `oled2::PlaneStream::next` :91 [device,esp8266] — **calls** oled2::PlaneStream::byteAt, oled2::expandByte · **called by** oled2::ChunkPrefetch::fill, oled2::i2sFill
- `oled2::ChunkPrefetch::reset` :148 [device,esp8266] — **called by** oled2::spiPrepare
- `oled2::ChunkPrefetch::fill` :149 [device,esp8266] — **calls** oled2::PlaneStream::next · **called by** oled2::spiPump
- `oled2::levelOf` :155 [device,esp8266] — **called by** oled2::drawDemoBody
- `oled2::Planes::set` :166 [device,esp8266] — **calls** OledMenuCanvas::setPixel · **called by** greyDiffuseRow, oled2::drawDemoBody, oledGameplayPixelsImpl
- `oled2::Planes::white` :167 [device,esp8266] — **calls** OledMenuCanvas::setPixel · **called by** oled2::clearRows
- `oled2::Planes::clear` :168 [device,esp8266] — **calls** OledMenuCanvas::clear · **called by** oled2::clearAllPlanes
- `oled2::Planes::top` :169 [device,esp8266] — **called by** greyDiffuseRow, oled2::drawDemoBody, oledGameplayPixelsImpl
- `oled2::clearRows` :171 [device,esp8266] — **calls** oled2::Planes::white · **called by** oled2::drawBodyText, oled2::drawDemoBody, oled2::drawHud, oled2::gameBody
- `oled2::demoIsGame` :180 [device,esp8266] — **called by** oled2::demoDrawInto, oled2::drawDemoBody
- `oled2::demoMoves` :181 [device,esp8266] — **called by** oled2::service
- `oled2::drawDemoBody` :182 [device,esp8266] — **calls** oled2::Planes::set, oled2::Planes::top, oled2::clearRows, oled2::demoIsGame, oled2::levelOf · **called by** oled2::demoDrawInto
- `oled2::drawHud` :239 [device,esp8266] — **calls** OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::setPixel, OledMenuCanvas::textWidthSmall, oled2::clearRows · **called by** oled2::demoDrawInto

## `firmware/minespclone/src/render/atlas.h` · 1 `#if` ranges not taken

- `AtlasByteRow::operator[]` :9 — no calls or globals
- `AtlasTable::operator[]` :15 — no calls or globals
- `AtlasTable::ptr` :16 — **called by** labNativeDiagnostic, labTexture, texelRead
- `atlasGrassGreen` :25 — **calls** hash2d · **called by** atlasSidePixel, atlasTopPixel
- `atlasDirtBase` :28 — **calls** hash2d · **called by** atlasSidePixel, atlasTopPixel
- `atlasIntegerSqrt` :31 — **calls** atlasIntegerSqrt · **called by** atlasIntegerSqrt, atlasWoodRing
- `atlasAbsFromSeven` :34 — **called by** atlasWoodRing
- `atlasWoodRing` :35 — **calls** atlasAbsFromSeven, atlasIntegerSqrt · **called by** atlasWoodTopPixel
- `atlasWoodTopPixel` :39 — **calls** atlasWoodRing · **called by** atlasTopPixel
- `atlasEdge` :46 — **called by** atlasCactusTopPixel, atlasGlassPixel
- `atlasGlassPixel` :47 — **calls** atlasEdge · **called by** atlasSidePixel
- `atlasCactusSidePixel` :53 — **calls** hash2d · **called by** atlasSidePixel
- `atlasCactusTopPixel` :56 — **calls** atlasEdge, hash2d · **called by** atlasTopPixel
- `atlasLavaPixel` :61 — **calls** hash2d · **called by** atlasSidePixel, atlasTopPixel
- `atlasSidePixel` :64 — **calls** atlasCactusSidePixel, atlasDirtBase, atlasGlassPixel, atlasGrassGreen, atlasLavaPixel, hash2d · **called by** atlasTopPixel, makeAtlasSideRow
- `atlasTopPixel` :82 — **calls** atlasCactusTopPixel, atlasDirtBase, atlasGrassGreen, atlasLavaPixel, atlasSidePixel, atlasWoodTopPixel · **called by** makeAtlasTopRow
- `makeAtlasSideRow` :95 — **calls** atlasSidePixel
- `makeAtlasTopRow` :99 — **calls** atlasTopPixel
- `makeAtlasSide` :103 — **calls** AtlasIndexSequence::AtlasIndexSequence · **template calls** 3 unresolved
- `makeAtlasTop` :107 — **calls** AtlasIndexSequence::AtlasIndexSequence · **template calls** 3 unresolved
- `palette_lut` :115 (global) — **read by** memViewBuild, skyColor, sweepShadePal, traceRaySpecialized · **written by** rebuildRenderPalette
- `texel_cache_ways` :134 (global) — **read by** maRnTexCache, mvRnTexCache, saveConfig, texelCacheApply · **written by** loadConfig, maRnTexCache, texelCacheApply
- `texel_cache_live_ways` :135 (global) — **read by** texelCacheApply, texelCacheReset, texelCacheSlow · **written by** texelCacheApply
- `texel_cache_word` :136 (global) — **read by** texelCacheApply, texelCacheSlow, texelRead · **written by** texelCacheApply, texelCacheSlow
- `texel_cache_tag` :137 (global) — **read by** texelCacheApply, texelCacheReset, texelCacheSlow, texelRead · **written by** texelCacheApply, texelCacheSlow
- `texelCacheBytes` :144 — **called by** mvRnTexCache, texelCacheApply
- `texelCacheReset` :145 — **calls** memset · **reads** texel_cache_live_ways, texel_cache_tag · **called by** initTexturesAndPalette, texelCacheApply
- `texelCacheApply` :150 — **calls** free, malloc, platformLog, platformLogImpl_P, texelCacheBytes, texelCacheReset · **reads** texel_cache_live_ways, texel_cache_tag, texel_cache_ways, texel_cache_word · **writes** texel_cache_live_ways, texel_cache_tag, texel_cache_ways, texel_cache_word · **called by** initTexturesAndPalette, maRnTexCache
- `texelCacheSlow` :171 — **calls** platformReadByte · **reads** texel_cache_live_ways, texel_cache_tag, texel_cache_word · **writes** texel_cache_tag, texel_cache_word · **called by** texelRead
- `texelRead` :194 — **calls** AtlasTable::ptr, platformReadByte, texelCacheSlow · **reads** texel_cache_tag, texel_cache_word · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn, sweepShade, traceRaySpecialized

## `firmware/minespclone/src/render/display_mode.h`

- `display_mode` :27 (global) — **read by** displayHasOled, displayHasTft, displayModeName, displayOled2BitCapable, displayOledI2sCapable, displayOledOnly · **written by** displayDetect
- `display_oled_addr` :28 (global) — **read by** displayDetect, oled2::buildStreams, oled2::panelAcks, oled2::sendSetup, platformBeginSsd1306Menu · **written by** displayFindOled, displayUsePins
- `display_oled_scl` :29 (global) — **read by** displayDetect, displayReclaimOledPins, oled2::panelAcks, platformBeginSsd1306Menu · **written by** displayFindOled, displayUsePins
- `display_oled_sda` :29 (global) — **read by** displayDetect, displayReclaimOledPins, oled2::panelAcks, platformBeginSsd1306Menu · **written by** displayFindOled, displayUsePins
- `display_wiring` :30 (global) — **read by** displayDetect, displayOled2BitCapable, displayOledI2sCapable · **written by** displayDetect, displayUsePins
- `output_on_oled` :32 (global) — **read by** applyOutputMode, loadConfig, maDpOutput, oledGameplayPixels, outputModeName, outputModeSelectForDisplay, output_mode, platformBeginPixels, platformEndPixels, platformPixels, renderStyleHit, renderVerticalSweep, saveConfig, styleEdgeHit, sweepColumn, uiTrace · **written by** appSetup
- `displayOledOnly` :34 — **reads** display_mode · **called by** appLoop, appSetup, menuPageDefFor, oled2::gameplayHeapReserve, oled2::sessionStart, renderFrame
- `displayHasOled` :35 — **reads** display_mode · **called by** appSetup, displayReclaimOledPins, drawSplashScreen, ensureOledMenuCanvas, menuOnOled, oledMenuPresent, renderMenuScreen, wifiCaretBlinkTick
- `displayHasTft` :36 — **reads** display_mode · **called by** appSetup, displayReclaimOledPins, drawSplashScreen, maNwStart, platformSaveUiBegin, platformSaveUiClearMap, platformSaveUiPaintRect, platformSaveUiProgress, renderMenuScreen, renderOledMenuScreen, startWorldFromMenu, wifiCaretBlinkTick
- `displayModeName` :37 — **reads** display_mode · **called by** displayDetect, drawSplashScreen
- `displayOled2BitCapable` :41 — **reads** display_mode, display_wiring · **called by** displayDetect, oled2::spiWiring
- `displayOledI2sCapable` :43 — **reads** display_mode, display_wiring · **called by** displayDetect, oled2::i2sWiring
- `displayWiringName` :44 — no calls or globals

## `firmware/minespclone/src/render/hdda.h`

- `hddaEmptySize` :31 — **calls** labCount · **called by** hddaChunkEmptySize
- `hddaChunkEmptySize` :42 — **calls** binaryVertical, chunkBinary, chunkBinaryTag, chunkFull, chunkInline, chunkSlot, hddaEmptySize, inlineSlabMask, labCount · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA, traceRaySpecialized
- `cubeCount8` :62 — **called by** cubeExit8, hddaSkipCube
- `cubeExit8` :70 — **calls** cubeCount8 · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `cubeAdvance` :88 — **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `hddaSkipCube` :95 — **calls** cubeCount8 · **called by** traceRaySpecialized
- `blendSkyFog` :157 — **calls** skyColor · **reads** cfg · **called by** sweepShadePal, traceRaySpecialized
- `glassFaceHidden` :180 — **calls** worldGetVoxel · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn, traceRaySpecialized
- `labLongRays` :190 — **reads** cfg · **called by** rayAxisDelta, rayAxisNext, rayAxisStart, renderStripsSpecialized, traceCrosshairRay, traceRaySpecialized
- `rayAxisDelta` :193 — **calls** labLongRays · **called by** labTraceRay, renderStripsSpecialized, traceCrosshairRay, traceRaySpecialized
- `rayAxisStart` :201 — **calls** labLongRays · **called by** labTraceRay, renderStripsSpecialized, traceCrosshairRay, traceRaySpecialized
- `rayAxisNext` :209 — **calls** labLongRays · **called by** traceRaySpecialized
- `traceRaySpecialized` :214 — **calls** blendSkyFog, chunkInline, chunkNonempty, chunkSlot, chunkVoxel, cloudSky, getRingColumn, glassFaceHidden, hddaChunkEmptySize, hddaSkipCube, labCount, labLongRays, labRayEvent, rayAxisDelta, rayAxisNext, rayAxisStart, renderSky, renderStyleHit, resColumnUnknown, resNoteFirstUnknown, resNoteHole, resTouchSlot, styleEdgeHit, texelRead · **reads** active_sub_y, active_world_d, active_world_h, active_world_w, bench_active, bench_warmup, cloud_row_t, nativeActive, palette_lut, prof, rayCapture, rayHitAxis, rayStepsUsed, rayTexturePal, render_style, render_yhi, render_ylo, renderer_mode, sweep_diagnostics, sweep_stats, unknown_fog · **writes** prof, sweep_stats · **called by** labTraceRay, traceCrosshairRay
- `traceCrosshairRay` :411 — **calls** cloudFrameSetup, cloudRayT, cloudsActive, labLongRays, rayAxisDelta, rayAxisStart, traceRaySpecialized · **reads** cfg, renderer_mode · **writes** cloud_row_t · **called by** engineStepPhysics
- `render_row_lo` :435 (global) — **read by** oled2::gameBody, renderOledWorld, renderRowStart, sweepColumn · **written by** oled2::gameBody, renderOledWorld
- `render_row_hi` :436 (global) — **read by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, sweepColumn · **written by** oled2::gameBody, renderOledWorld
- `renderRowStart` :437 — **reads** render_row_lo · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized
- `renderStripsSpecialized` :446 — **calls** cloudRayT, cloudSkyRow, cloudsActive, edgeBegin, edgePixel, edgeSkyRow, labLongRays, platformYield, rayAxisDelta, rayAxisStart, renderPixels, renderPixelsClose, renderRowStart, renderSky · **reads** active_world_h, bench_active, bench_warmup, cloud_row_t, prof, render_row_hi, render_style, render_yhi, render_ylo, renderer_mode, strip_buf · **writes** cloud_row_t, edge_have_prev, prof, strip_buf, style_hit_dist, style_hit_key · **template calls** 3 unresolved · **called by** engineRenderViewport

## `firmware/minespclone/src/render/palette.h`

- `strip_buf` :4 (global) — **read by** memViewBuild, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep · **written by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep
- `render_pixels_open` :8 (global) — **read by** renderPixels, renderPixelsClose · **written by** renderPixels, renderPixelsClose
- `renderPixels` :9 — **calls** platformBeginPixels, platformPixels · **reads** render_pixels_open · **writes** render_pixels_open · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep
- `renderPixelsClose` :13 — **calls** platformEndPixels · **reads** render_pixels_open · **writes** render_pixels_open · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep
- `rgb565` :20 — **called by** appSetup, convStackTft, drawSplashScreen, labTexture, memTftColor, memViewDrawBodyTft, memViewDrawMenuTft, menuDescriptionApplySgr, menuDescriptionBasicColor, menuDescriptionIndexedColor, menuRenderConsole, menuRenderDescription, menuTftHeader, rebuildRenderPalette, renderLogConvTft, renderMemDiagTft, renderMenuPageTft, renderServerStatsDisplay, renderWifiManagerTft, saveUiColor, tftGrassBlock
- `base_rgb` :28 (global) — **read by** labTexture, palette888, rebuildRenderPalette
- `rebuildRenderPalette` :45 — **calls** rgb565 · **reads** base_rgb, sky_night_mode · **writes** palette_lut · **called by** initTexturesAndPalette, setSkyNight
- `setSkyNight` :57 — **calls** rebuildRenderPalette · **reads** sky_night_mode · **writes** sky_night_mode · **called by** labSkyNight, maDpSkyTime
- `initTexturesAndPalette` :62 — **calls** rebuildRenderPalette, texelCacheApply, texelCacheReset · **called by** appSetup, labInit

## `firmware/minespclone/src/render/plane_sweep.h` · 18 `#if` ranges not taken

- `planeVoxelKey` :24 — **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneScopedCarry::pos` :55 [lab] — **called by** PlaneScopedCarry::blockKey
- `PlaneScopedCarry::blockIndex` :58 [lab] — **called by** PlaneEdgeHistory::material, PlaneEdgeHistory::rememberMaterial, PlaneScopedCarry::material, PlaneScopedCarry::rememberMaterial
- `PlaneScopedCarry::chunkIndex` :61 [lab] — **reads** active_cols_xz · **called by** PlaneEdgeHistory::empty, PlaneEdgeHistory::rememberEmpty, PlaneScopedCarry::empty, PlaneScopedCarry::rememberEmpty
- `PlaneScopedCarry::proofIndex` :68 [lab] — **called by** PlaneEdgeHistory::empty, PlaneEdgeHistory::rememberEmpty, PlaneScopedCarry::empty, PlaneScopedCarry::rememberEmpty
- `PlaneScopedCarry::octant` :69 [lab] — **called by** PlaneScopedCarry::empty, PlaneScopedCarry::rememberEmpty
- `PlaneScopedCarry::cube2` :70 [lab] — **called by** PlaneScopedCarry::empty, PlaneScopedCarry::rememberEmpty
- `PlaneScopedCarry::voxel` :71 [lab] — **called by** PlaneScopedCarry::empty, PlaneScopedCarry::rememberEmpty
- `PlaneScopedCarry::begin` :72 [lab] — **template calls** 1 unresolved · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneScopedCarry::blockKey` :81 [lab] — **calls** PlaneScopedCarry::pos · **called by** PlaneScopedCarry::material, PlaneScopedCarry::rememberMaterial
- `PlaneScopedCarry::material` :84 [lab] — **calls** PlaneScopedCarry::blockIndex, PlaneScopedCarry::blockKey · **called by** PlaneEdgeHistory::material, renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneScopedCarry::rememberMaterial` :88 [lab] — **calls** PlaneScopedCarry::blockIndex, PlaneScopedCarry::blockKey · **called by** PlaneEdgeHistory::rememberMaterial, renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneScopedCarry::empty` :91 [lab] — **calls** PlaneScopedCarry::chunkIndex, PlaneScopedCarry::cube2, PlaneScopedCarry::octant, PlaneScopedCarry::proofIndex, PlaneScopedCarry::voxel · **reads** active_world_h · **called by** PlaneEdgeHistory::empty, renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneScopedCarry::rememberEmpty` :102 [lab] — **calls** PlaneScopedCarry::chunkIndex, PlaneScopedCarry::cube2, PlaneScopedCarry::octant, PlaneScopedCarry::proofIndex, PlaneScopedCarry::voxel · **reads** active_world_h · **template calls** 1 unresolved · **called by** PlaneEdgeHistory::rememberEmpty, renderPlaneSweepAoS, renderPlaneSweepSoA
- `planeRowCarry` :119 (global) [lab] — **read by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneEdgeHistory::empty` :129 [lab] — **calls** PlaneScopedCarry::chunkIndex, PlaneScopedCarry::empty, PlaneScopedCarry::proofIndex · **reads** active_world_h · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneEdgeHistory::material` :134 [lab] — **calls** PlaneScopedCarry::blockIndex, PlaneScopedCarry::material · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneEdgeHistory::rememberEmpty` :138 [lab] — **calls** PlaneScopedCarry::chunkIndex, PlaneScopedCarry::proofIndex, PlaneScopedCarry::rememberEmpty · **reads** active_world_h · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `PlaneEdgeHistory::rememberMaterial` :147 [lab] — **calls** PlaneScopedCarry::blockIndex, PlaneScopedCarry::rememberMaterial · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `planeEdgeHistory` :152 (global) [lab] — **read by** labPlaneCache, renderPlaneSweepAoS, renderPlaneSweepSoA
- `planeHostCacheMode` :155 (global) [lab] — **read by** labPlaneCache, renderPlaneSweepAoS, renderPlaneSweepSoA · **written by** labPlaneCache
- `planeEdgeRevision` :157 [lab] — **calls** chunkBinaryTag, chunkInline, chunkNonempty, chunkSlot, getRingColumn, resColumnUnknown, resTouchSlot · **reads** active_world_h, planeSlotRevision · **called by** renderPlaneSweepAoS, renderPlaneSweepSoA
- `plane_lanesSoA` :194 (global) — **read by** planeLaneView, preparePlaneLanesSoA, releasePlaneLanesSoA, renderPlaneSweepSoA · **written by** preparePlaneLanesSoA, releasePlaneLanesSoA
- `plane_lane_capacitySoA` :195 (global) — **read by** preparePlaneLanesSoA, releasePlaneLanesSoA, renderPlaneSweepSoA · **written by** preparePlaneLanesSoA, releasePlaneLanesSoA
- `planeLaneView` :196 — **called by** planeLaneView
- `planeLaneView` :200 — **calls** planeLaneView · **reads** plane_lanesSoA · **indirect** via planeLaneView < 128 > ( plane_lanesSoA ), planeLaneView < 16 > ( plane_lanesSoA ), planeLaneView < 32 > ( plane_lanesSoA ), planeLaneView < 4 > ( plane_lanesSoA ), planeLaneView < 64 > ( plane_lanesSoA ), planeLaneView < 8 > ( plane_lanesSoA ) · **called by** renderPlaneSweepSoA
- `releasePlaneLanesSoA` :211 — **reads** plane_lane_capacitySoA, plane_lanesSoA · **writes** plane_lane_capacitySoA, plane_lanesSoA · **called by** preparePlaneLanes, preparePlaneLanesSoA, releasePlaneLanes
- `preparePlaneLanesSoA` :224 — **calls** PlaneLaneStorage::PlaneLaneStorage, releasePlaneLanesSoA, validPlaneWidth · **reads** plane_lane_capacitySoA, plane_lanesSoA · **writes** plane_lane_capacitySoA, plane_lanesSoA · **called by** preparePlaneLanes
- `plane_lanesAoS` :250 (global) — **read by** preparePlaneLanesAoS, releasePlaneLanesAoS, renderHorizontalSweep, renderPlaneSweepAoS · **written by** preparePlaneLanesAoS, releasePlaneLanesAoS
- `plane_lane_capacityAoS` :251 (global) — **read by** preparePlaneLanesAoS, renderHorizontalSweep, renderPlaneSweepAoS · **written by** preparePlaneLanesAoS, releasePlaneLanesAoS
- `releasePlaneLanesAoS` :253 — **reads** plane_lanesAoS · **writes** plane_lane_capacityAoS, plane_lanesAoS · **called by** preparePlaneLanes, preparePlaneLanesAoS, releasePlaneLanes
- `preparePlaneLanesAoS` :260 — **calls** PlaneLane::PlaneLane, releasePlaneLanesAoS, validPlaneWidth · **reads** plane_lane_capacityAoS, plane_lanesAoS · **writes** plane_lane_capacityAoS, plane_lanesAoS · **called by** preparePlaneLanes
- `releasePlaneLanes` :271 — **calls** releasePlaneLanesAoS, releasePlaneLanesSoA · **called by** appLoop, handleCameraCommand, releaseWorldMemoryAfterSave
- `preparePlaneLanes` :272 — **calls** preparePlaneLanesAoS, preparePlaneLanesSoA, releasePlaneLanesAoS, releasePlaneLanesSoA · **reads** renderer_mode · **called by** appLoop, labPlaneTraceSlice, labRender, oled2::gameWorldBegin
- `PlaneMask::operator bool` :276 — no calls or globals
- `PlaneMask::set` :277 — no calls or globals
- `PlaneMask::clear` :278 — no calls or globals
- `PlaneMask::test` :279 — no calls or globals
- `PlaneMask::pop` :280 — **calls** __builtin_ctz
- `planeSelectAxis` :287 — no calls or globals
- `renderPlaneSweepSoA` :302 — **calls** 46: CubeExit::CubeExit, PlaneEdgeHistory::empty, PlaneEdgeHistory::material, PlaneEdgeHistory::rememberEmpty, PlaneEdgeHistory::rememberMaterial, PlaneScopedCarry::begin, PlaneScopedCarry::empty, PlaneScopedCarry::material, PlaneScopedCarry::rememberEmpty, PlaneScopedCarry::rememberMaterial, __builtin_popcount, abs, chunkInline, chunkNonempty, chunkSlot, chunkVoxel, cloudRayT, cloudSkyRow, cloudsActive, cubeAdvance, cubeExit8, getRingColumn, glassFaceHidden, hddaChunkEmptySize, ... (query for all) · **reads** 27: active_world_d, active_world_h, active_world_w, bench_active, bench_warmup, cfg, cubeHistogram, lcd_interlace_phase, nativeActive, nativeIndex, nativeRays, planeEdgeHistory, planeHostCacheMode, planeRowCarry, plane_lane_capacitySoA, plane_lanesSoA, plane_width, prof, rayCapture, render_row_hi, render_style, render_yhi, render_ylo, strip_buf, ... (query for all) · **writes** bench_render_failed, cubeHistogram, prof, strip_buf, sweep_stats · **indirect** via planeLaneView ( width ) · **template calls** 33 unresolved · **called by** engineRenderViewport
- `renderPlaneSweepAoS` :660 — **calls** 45: CubeExit::CubeExit, PlaneEdgeHistory::empty, PlaneEdgeHistory::material, PlaneEdgeHistory::rememberEmpty, PlaneEdgeHistory::rememberMaterial, PlaneScopedCarry::begin, PlaneScopedCarry::empty, PlaneScopedCarry::material, PlaneScopedCarry::rememberEmpty, PlaneScopedCarry::rememberMaterial, __builtin_popcount, abs, chunkInline, chunkNonempty, chunkSlot, chunkVoxel, cloudRayT, cloudSkyRow, cloudsActive, cubeAdvance, cubeExit8, getRingColumn, glassFaceHidden, hddaChunkEmptySize, ... (query for all) · **reads** 27: active_world_d, active_world_h, active_world_w, bench_active, bench_warmup, cfg, cubeHistogram, lcd_interlace_phase, nativeActive, nativeIndex, nativeRays, planeEdgeHistory, planeHostCacheMode, planeRowCarry, plane_lane_capacityAoS, plane_lanesAoS, plane_width, prof, rayCapture, render_row_hi, render_style, render_yhi, render_ylo, strip_buf, ... (query for all) · **writes** bench_render_failed, cubeHistogram, prof, strip_buf, sweep_stats · **template calls** 33 unresolved · **called by** engineRenderViewport

## `firmware/minespclone/src/render/render_output.h`

- `outputModeFromV1` :41 — **called by** loadConfig
- `render_style` :43 (global) — **read by** applyOutputMode, cloudsActive, deviceRenderViewport, edgeDiffers, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderSky, renderStripsSpecialized, renderStyleHit, sweepColumn, sweepShadePal, traceRaySpecialized · **written by** applyOutputMode, edgeBegin
- `oled_dither` :44 (global) — **read by** applyOutputMode, oledGameplayPixelsImpl · **written by** applyOutputMode
- `output_mode` :45 (global) — **read by** applyOutputMode, maDpOutput, mvDpOutput, saveConfig, uiTrace · **written by** applyOutputMode, loadConfig, maDpOutput, outputModeSelectForDisplay
- `output_mode_saved_oled` :46 (global) — **read by** outputModeSelectForDisplay, saveConfig · **written by** loadConfig, saveConfig
- `output_mode_saved_tft` :46 (global) — **read by** outputModeSelectForDisplay, saveConfig · **written by** loadConfig, saveConfig
- `oled_brightness` :47 (global) — **read by** maDpBright, mvDpBright, oledGameplayPixelsImpl, saveConfig · **written by** loadConfig, maDpBright
- `oled_invert` :48 (global) — **read by** maDpInvert, mvDpInvert, oledGameplayPixelsImpl, saveConfig · **written by** loadConfig, maDpInvert
- `outputModeName` :57 — **calls** platformReadByte · **reads** output_on_oled · **called by** mvDpOutput, uiTrace
- `fs_err` :69 (global) — **read by** fsRelease, memViewBuild, oledGameplayPixelsImpl · **written by** fsRelease, oledGameplayPixelsImpl
- `fs_last_y` :70 (global) — **written by** fsRelease · **address taken by** oledGameplayPixelsImpl
- `fsRelease` :71 — **calls** free · **reads** fs_err · **writes** fs_err, fs_last_y · **called by** applyOutputMode
- `applyOutputMode` :75 — **calls** edgeRelease, fsRelease · **reads** oled_dither, output_mode, output_on_oled, render_style · **writes** oled_dither, output_mode, render_style · **called by** maDpOutput, outputModeSelectForDisplay
- `outputModeSelectForDisplay` :97 — **calls** applyOutputMode · **reads** output_mode_saved_oled, output_mode_saved_tft, output_on_oled · **writes** output_mode · **called by** appSetup, loadConfig
- `styleRgb565` :103 — **called by** renderStyleHit, styleBlockColor, styleGray565, styleHeat
- `styleGray565` :106 — **calls** styleRgb565 · **called by** renderStyleHit
- `styleBlockColor` :121 — **calls** platformReadByte, styleRgb565 · **called by** renderStyleHit, styleEdgeHit
- `styleBlockGray` :127 — **called by** renderStyleHit
- `styleHeat` :132 — **calls** styleRgb565 · **called by** renderStyleHit
- `renderStyleHit` :143 — **calls** styleBlockColor, styleBlockGray, styleGray565, styleHeat, styleRgb565 · **reads** output_on_oled, render_style · **called by** sweepShadePal, traceRaySpecialized
- `style_hit_key` :177 (global) — **read by** edgePixel · **written by** renderStripsSpecialized, styleEdgeHit
- `style_hit_dist` :178 (global) — **read by** edgePixel · **written by** renderStripsSpecialized, styleEdgeHit
- `edge_key` :179 (global) — **read by** edgeBegin, edgePixel, edgeRelease, memViewBuild · **written by** edgeBegin, edgePixel, edgeRelease, edgeSkyRow
- `edge_dist` :180 (global) — **read by** edgeBegin, edgeRelease, memViewBuild · **written by** edgeBegin, edgePixel, edgeRelease, edgeSkyRow
- `edge_have_prev` :181 (global) — **read by** edgePixel · **written by** edgeBegin, edgeSkyRow, renderStripsSpecialized
- `styleFaceKey` :183 — **called by** styleEdgeHit
- `stylePlaneOf` :188 — **called by** edgeDiffers
- `styleEdgeHit` :194 — **calls** styleBlockColor, styleFaceKey · **reads** output_on_oled · **writes** style_hit_dist, style_hit_key · **called by** traceRaySpecialized
- `edgeDiffers` :200 — **calls** stylePlaneOf · **reads** render_style · **called by** edgePixel
- `edgeRelease` :203 — **calls** free · **reads** edge_dist, edge_key · **writes** edge_dist, edge_key · **called by** applyOutputMode, edgeBegin
- `edgeBegin` :208 — **calls** edgeRelease, malloc · **reads** edge_dist, edge_key · **writes** edge_dist, edge_have_prev, edge_key, render_style · **called by** renderStripsSpecialized
- `edgePixel` :217 — **calls** edgeDiffers · **reads** edge_have_prev, edge_key, style_hit_dist, style_hit_key · **writes** edge_dist, edge_key · **called by** renderStripsSpecialized
- `edgeSkyRow` :226 — **writes** edge_dist, edge_have_prev, edge_key · **called by** renderStripsSpecialized

## `firmware/minespclone/src/render/renderer.h`

- `render_prof` :9 (global) [device,esp8266] — **read by** oledGameTimingReport, oledGameplayPixels, renderVerticalSweep, sweepColumn · **written by** oledGameplayPixels, renderVerticalSweep, sweepColumn
- `engineRenderViewport` :26 — **calls** MinespcloneDiag::setStageQuiet, cloudFrameSetup, cosf, rebuildRenderYBounds, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep, resFrameBegin, resFrameEnd, sinf, worldNowMs · **reads** cfg, lcd_interlace_phase, plane_width, player, renderer_mode, vertical_sweep · **writes** lcd_interlace_phase · **called by** deviceRenderViewport, labPlaneTraceSlice, labRender

## `firmware/minespclone/src/render/renderer_hsweep.h`

- `hsweepAdvance` :10 — **called by** renderHorizontalSweep
- `hsweepRunCount` :20 — **called by** renderHorizontalSweep
- `hsHostCacheMode` :56 (global) [lab] — **read by** hsSetHostCacheMode, labHSweepCache, renderHorizontalSweep · **written by** hsSetHostCacheMode
- `hsGather4` :70 — **called by** hsBuildTile, hsColMask
- `hsRowMask` :73 — **called by** renderHorizontalSweep
- `hsColMask` :76 — **calls** hsGather4 · **called by** renderHorizontalSweep
- `hsBuildTile` :80 — **calls** binaryVertical, chunkBinary, chunkBinaryTag, chunkFull, chunkInline, chunkNonempty, chunkSlot, chunkYMask, getRingColumn, hsGather4, resColumnUnknown, resTouchSlot · **reads** active_sub_y · **called by** hsReuseEdge, renderHorizontalSweep
- `hsEdgeTiles` :138 (global) — **read by** hsInvalidateAll, hsInvalidateSlot, hsReuseEdge
- `hsEdgeVictim` :139 (global) — **read by** hsInvalidateAll, hsReuseEdge · **written by** hsReuseEdge
- `hsTouchedSlots` :140 (global) — **read by** hsInvalidateAll, hsInvalidateSlot, hsReuseEdge · **written by** hsInvalidateSlot, hsReuseEdge
- `hsHistoryUsed` :141 (global) — **read by** hsInvalidateAll · **written by** hsInvalidateAll, hsReuseEdge
- `hsCanonicalSeen` :142 (global) — **read by** hsReuseEdge · **written by** hsInvalidateAll, hsReuseEdge
- `hsInvalidateAll` :144 — **calls** memset · **reads** hsEdgeTiles, hsEdgeVictim, hsHistoryUsed, hsTouchedSlots · **writes** hsCanonicalSeen, hsHistoryUsed · **called by** hsSetHostCacheMode, poolResetFree
- `hsInvalidateSlot` :150 [device,esp8266] — **reads** hsEdgeTiles, hsTouchedSlots · **writes** hsTouchedSlots · **called by** chunkBumpRevision, poolTake, subchunkStore
- `hsInvalidateSlot` :150 [lab] — **reads** hsEdgeTiles, hsTouchedSlots · **writes** hsTouchedSlots · **called by** chunkBumpRevision, poolTake, subchunkStore
- `hsRowTiles` :158 (global) [lab] — **read by** renderHorizontalSweep
- `hsSetHostCacheMode` :159 [lab] — **calls** hsInvalidateAll · **reads** hsHostCacheMode · **writes** hsHostCacheMode · **called by** labHSweepCache
- `hsTileIndex` :163 — **called by** hsReuseEdge
- `hsEdgeIdentity` :167 — **calls** chunkBinaryTag, chunkInline, chunkNonempty, chunkSlot, resColumnUnknown · **reads** active_sub_y · **called by** hsReuseEdge
- `hsReuseEdge` :176 — **calls** chunkSlot, chunkYMask, getRingColumn, hsBuildTile, hsEdgeIdentity, hsTileIndex, resTouchSlot · **reads** hsCanonicalSeen, hsEdgeTiles, hsEdgeVictim, hsTouchedSlots · **writes** hsCanonicalSeen, hsEdgeVictim, hsHistoryUsed, hsTouchedSlots · **called by** renderHorizontalSweep
- `renderHorizontalSweep` :219 — **calls** 28: HSTile::HSTile, __builtin_clz, __builtin_ctz, __builtin_popcount, abs, chunkVoxel, cloudRayT, cloudSkyRow, cloudsActive, glassFaceHidden, hsBuildTile, hsColMask, hsReuseEdge, hsRowMask, hsweepAdvance, hsweepRunCount, labCount, labNativeHit, platformYield, renderPixels, renderPixelsClose, renderRowStart, renderSky, resAddHoles, ... (query for all) · **reads** active_world_d, active_world_h, active_world_w, bench_active, bench_warmup, cfg, hsHostCacheMode, hsRowTiles, lcd_interlace_phase, nativeActive, nativeIndex, nativeRays, plane_lane_capacityAoS, plane_lanesAoS, prof, render_row_hi, render_style, render_yhi, render_ylo, strip_buf, sweep_diagnostics, sweep_stats, unknown_fog · **writes** bench_render_failed, prof, strip_buf, sweep_stats · **takes address** renderHorizontalSweep::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/core/../render/renderer_hsweep.h:234:14)::operator() · **called by** engineRenderViewport

## `firmware/minespclone/src/render/sky.h`

- `sky_night_mode` :5 (global) — **read by** cloudShade, labSkyNight, maDpSkyTime, mvDpSkyTime, rebuildRenderPalette, saveConfig, setSkyNight, sky888, skyColor · **written by** loadConfig, setSkyNight
- `nightSkyColor` :6 — **called by** sky888, skyColor
- `skyColor` :9 — **calls** nightSkyColor · **reads** palette_lut, sky_night_mode · **called by** blendSkyFog, labNativeDiagnostic, renderSky
- `renderSky` :13 — **calls** skyColor · **reads** render_style · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, sweepColumn, traceRaySpecialized
- `sky_cloud_mode` :29 (global) — **read by** cloudSky, cloudSkyRow, cloudsActive, labSkyClouds, maRnClouds, mvRnClouds, saveConfig, sweepColumn · **written by** labSkyClouds, loadConfig, maRnClouds
- `cloudLattice` :36 — **calls** hash2d · **called by** cloudCoarse, cloudFine
- `cloudLerp` :37 — **called by** cloudCoarse, cloudFine
- `cloudCoarse` :39 — **calls** cloudLattice, cloudLerp · **called by** cloudMapRow
- `cloudFine` :44 — **calls** cloudLattice, cloudLerp · **called by** cloudMapRow
- `cloudMapRow` :50 — **calls** cloudCoarse, cloudFine, cloudMapRow · **called by** cloudMapRow, makeCloudMap
- `makeCloudMap` :56 — **calls** cloudMapRow · **indirect** via CloudMap { { cloudMapRow ( int ( I ) ) ... } }
- `cloud_face_shade` :61 (global) — **read by** cloudChannel
- `base_rgb_cloud` :62 (global) — **read by** cloudChannel
- `night_rgb_cloud` :63 (global) — **read by** cloudChannel
- `cloudRgb565` :64 — **called by** cloudFadeEntry
- `cloudChannel` :67 — **reads** base_rgb_cloud, cloud_face_shade, night_rgb_cloud · **called by** cloudFadeEntry
- `cloudFadeEntry` :70 — **calls** cloudChannel, cloudRgb565 · **called by** makeCloudFade
- `makeCloudFade` :76 — **calls** cloudFadeEntry · **indirect** via CloudFade { { cloudFadeEntry ( int ( I ) , night ) ... } }
- `cloud_row_t` :79 (global) — **read by** renderStripsSpecialized, traceRaySpecialized · **written by** labTraceRay, renderStripsSpecialized, traceCrosshairRay
- `cloud_thick_t` :80 (global) — **read by** cloudSkyFancy · **written by** cloudSetThick
- `cloud_origin_x` :81 (global) — **read by** cloudSky, cloudSkyRow, cloudSkyRowFancy, sweepColumn · **written by** cloudFrameSetup
- `cloud_origin_z` :81 (global) — **read by** cloudSky, cloudSkyRow, cloudSkyRowFancy, sweepColumn · **written by** cloudFrameSetup
- `cloud_drift_x` :86 (global) — **read by** cloudDriftStep, cloudFrameSetup · **written by** cloudDriftStep
- `cloudDriftStep` :87 — **reads** cloud_drift_x · **writes** cloud_drift_x · **called by** engineStepPhysics
- `cloudsActive` :93 — **reads** render_style, sky_cloud_mode · **called by** labTraceRay, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep, traceCrosshairRay
- `cloudFrameSetup` :94 — **reads** cloud_drift_x, stream_offset_x, stream_offset_z · **writes** cloud_origin_x, cloud_origin_z · **called by** engineRenderViewport, labTraceRay, traceCrosshairRay
- `cloudSetThick` :102 — **writes** cloud_thick_t · **called by** cloudRayT, sweepColumn
- `cloudRayT` :104 — **calls** cloudSetThick · **reads** active_world_h · **called by** labTraceRay, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized, renderVerticalSweep, traceCrosshairRay
- `cloudCell` :114 — **calls** platformReadWord · **called by** cloudSky, cloudSkyFancy, sweepColumn
- `cloudShade` :121 — **calls** platformReadWord · **reads** sky_night_mode · **called by** cloudSky, cloudSkyFancy, cloudSkyRow, sweepColumn
- `cloudSkyFancy` :132 — **calls** cloudCell, cloudShade · **reads** cloud_thick_t · **called by** cloudSky, cloudSkyRowFancy
- `cloudSky` :162 — **calls** cloudCell, cloudShade, cloudSkyFancy · **reads** cloud_origin_x, cloud_origin_z, sky_cloud_mode · **called by** sweepColumn, traceRaySpecialized
- `cloudSkyRowFancy` :170 — **calls** cloudSkyFancy · **reads** cloud_origin_x, cloud_origin_z · **called by** cloudSkyRow
- `cloudSkyRow` :177 — **calls** cloudShade, cloudSkyRowFancy, platformReadWord · **reads** cloud_origin_x, cloud_origin_z, sky_cloud_mode · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderStripsSpecialized

## `firmware/minespclone/src/render/vertical_sweep.h` · 8 `#if` ranges not taken

- `sweep_slope` :11 (global) — **read by** memViewBuild, renderVerticalSweep, sweepColumn · **written by** renderVerticalSweep
- `sweep_inv_slope` :12 (global) — **read by** memViewBuild, renderVerticalSweep, sweepColumn · **written by** renderVerticalSweep
- `sweepRange` :15 — **called by** sweepBankRange
- `SweepRows::operator bool` :26 — no calls or globals
- `SweepRows::operator&` :27 — no calls or globals
- `SweepRows::operator|` :28 — no calls or globals
- `SweepRows::has` :29 — no calls or globals
- `SweepRows::clear` :30 — no calls or globals
- `SweepRows::nearest` :31 — **calls** __builtin_clz, __builtin_ctz · **indirect** via 32 * i
- `SweepRows::diagnostic` :38 — no calls or globals
- `sweepBankRange` :40 — **calls** sweepRange
- `sweepOccupancy` :43 — **calls** __builtin_ctz, chunkVertical
- `sweepUnknown` :47 — **calls** resColumnUnknown
- `reciprocalRefine` :73 — **called by** reciprocalNoDiv
- `reciprocalNoDiv` :80 — **calls** __builtin_clz, platformReadWord, reciprocalRefine · **called by** sweepDelta
- `sweepDelta` :97 — **calls** reciprocalNoDiv · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn
- `sweepShadePal` :116 — **calls** blendSkyFog, renderStyleHit · **reads** cfg, palette_lut, render_style · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn, sweepShade
- `sweepShade` :126 — **calls** sweepShadePal, texelRead
- `sweepAdvance` :136 — **called by** sweepColumn
- `sweepChunkY` :145 — **calls** __builtin_ctz, chunkCoarse
- `sweepColumn` :160 — **calls** 29: MockEsp::getCycleCount, NosdkESP::getCycleCount, __builtin_clz, __builtin_ctz, __builtin_popcount, chunkVoxel, cloudCell, cloudSetThick, cloudShade, cloudSky, getRingColumn, glassFaceHidden, labNativeHit, labSweepPending, labSweepWord, platformYield, renderSky, resNoteFirstUnknown, resNoteHole, resTouchColumn, sweepAdvance, sweepDelta, sweepShadePal, sweepTraceBegin, ... (query for all) · **reads** ESP, active_world_d, active_world_h, active_world_w, cloud_origin_x, cloud_origin_z, nativeActive, nativeColumn, nativeRays, output_on_oled, plane_width, render_prof, render_row_hi, render_row_lo, render_style, sky_cloud_mode, sweep_diagnostics, sweep_inv_slope, sweep_slope, sweep_stats, unknown_fog · **writes** nativeRays, render_prof, sweep_stats · **indirect** via SweepRows · **template calls** 38 unresolved · **called by** renderVerticalSweep
- `renderVerticalSweep` :459 — **calls** MockEsp::getCycleCount, NosdkESP::getCycleCount, abs, cloudRayT, cloudsActive, platformYield, renderPixels, renderPixelsClose, sweepColumn, tanf · **reads** ESP, active_world_h, cfg, lcd_interlace_phase, nativeActive, nativeColumn, output_on_oled, render_prof, strip_buf, sweepTraceAxis, sweepTraceIndex, sweep_inv_slope, sweep_slope · **writes** render_prof, strip_buf, sweep_inv_slope, sweep_slope · **called by** engineRenderViewport, labSweepTraceSlice

## `firmware/minespclone/src/ui/about_sprites.h`

- `aboutSprites::readByte` :255 [device,esp8266] — **calls** menuDatabaseReadChar · **called by** aboutSprites::color, aboutSprites::pixelIndex
- `aboutSprites::marker` :258 [device,esp8266] — **calls** aboutSprites::Sprite::Sprite, aboutSprites::Sprite::operator=, memcpy_P · **takes address** aboutSprites::Sprite::operator= · **called by** menuLogRenderSavedFile, renderOledAboutWindow
- `aboutSprites::pixelIndex` :268 [device,esp8266] — **calls** aboutSprites::readByte · **called by** menuAboutSpriteTft, renderOledAboutWindow
- `aboutSprites::color` :274 [device,esp8266] — **calls** aboutSprites::readByte · **called by** menuAboutSpriteTft
- `aboutSprites::oledLit` :277 [device,esp8266] — **called by** renderOledAboutWindow

## `firmware/minespclone/src/ui/device_font.h`

- `menu_font_tft_background` :5 (global) [device,esp8266] — **read by** menuFontPixelTft · **written by** menuFontBeginTft
- `menuFontBlend565` :7 [device,esp8266] — **called by** menuFontPixelTft
- `menuFontPixelTft` :23 [device,esp8266] — **calls** lgfx::LGFX_Device::writePixel, lgfx::v1::LGFX_Device::writePixel, menuFontBlend565 · **reads** lcd, menu_font_tft_background
- `menuFontBeginTft` :35 [device,esp8266] — **calls** font_drawfunc, font_load, font_setClip, lgfx::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::startWrite · **reads** lcd · **writes** menu_font_tft_background · **takes address** menuFontPixelTft · **called by** memViewDrawBodyTft, memViewDrawMenuTft, menuFontDrawTft, menuLogRenderSavedFile, menuRenderConsole, menuRenderDescription, renderLogConvTft, renderMemDiagTft, renderMenuScreenTft
- `menuFontEndTft` :44 [device,esp8266] — **calls** font_resetClip, lgfx::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::endWrite, platformYield · **reads** lcd · **called by** memViewDrawBodyTft, memViewDrawMenuTft, menuFontDrawTft, menuLogRenderSavedFile, menuRenderConsole, menuRenderDescription, renderLogConvTft, renderMemDiagTft, renderMenuScreenTft
- `menuFontTextTftRaw` :55 [device,esp8266] — **calls** font_text · **called by** memViewDrawBodyTft, memViewDrawMenuTft, menuFontDrawTft, menuRenderConsole, renderLogConvTft, renderMemDiagTft
- `menuFontCharTftRaw` :60 [device,esp8266] — **calls** font_draw · **called by** menuRenderConsole, menuRenderDescription, renderMenuScreenTft
- `menuFontDrawTft` :64 [device,esp8266] — **calls** menuFontBeginTft, menuFontEndTft, menuFontTextTftRaw · **called by** deviceUiDrawText, drawSplashScreen, menuAboutTitleTft, menuLogRenderSavedFile, menuTftHeader, renderMenuPageTft, wifiKeyboardTftText
- `menuFontWidth` :74 [device,esp8266] — **calls** font_load, font_width · **called by** drawSplashScreen, memViewDrawBodyTft, menuRenderConsole, menuTftHeader, renderLogConvTft, renderMenuPageTft, saveUiDrawTextAndBar

## `firmware/minespclone/src/ui/device_mem_view.h`

- `mem_low_free` :8 (global) [device,esp8266] — **read by** memDiagSample, memDiagTrack · **written by** memDiagReset, memDiagTrack
- `mem_peak_free` :8 (global) [device,esp8266] — **read by** memDiagSample, memDiagTrack · **written by** memDiagReset, memDiagTrack
- `memDiagTrack` :10 [device,esp8266] — **calls** platformFreeHeap · **reads** mem_low_free, mem_peak_free · **writes** mem_low_free, mem_peak_free · **called by** appLoop, memDiagReset, memDiagSample
- `memDiagSample` :15 [device,esp8266] — **calls** MemDiag::MemDiag, memDiagTrack, platformFreeHeap, platformFreeStack, platformHeapFragPct, platformMaxFreeBlock · **reads** mem_low_free, mem_peak_free · **called by** memViewBuild, menuOpenMemDiag
- `memDiagPct` :22 [device,esp8266] — no calls or globals
- `memDiagReset` :23 [device,esp8266] — **calls** memDiagTrack · **writes** mem_low_free, mem_peak_free · **called by** memViewInput
- `menuOpenMemDiag` :24 [device,esp8266] — **calls** memDiagSample, platformLogImpl_P · **writes** mem_diag_dirty, mem_view_menu, mem_view_menu_cursor, mem_view_page, mem_view_top, menu_dirty, menu_show_mem_diag, menu_sync_req · **called by** maOtMemory
- `memDiagTick` :32 [device,esp8266] — **called by** menuStatusSync
- `MemRowList::next` :53 [device,esp8266] — **calls** platformFlashCopy · **called by** MemRowList::bar, MemRowList::text
- `MemRowList::bar` :61 [device,esp8266] — **calls** MemRowList::next, snprintf_P · **called by** memViewBuild
- `MemRowList::text` :67 [device,esp8266] — **calls** MemRowList::next · **called by** MemRowList::bytes, memViewBuild
- `MemRowList::bytes` :71 [device,esp8266] — **calls** MemRowList::text, snprintf_P · **called by** memViewBuild
- `mem_view_rows` :77 (global) [device,esp8266] — **read by** memViewFreeRows, memViewRows · **written by** memViewFreeRows, memViewRows
- `memViewRows` :78 [device,esp8266] — **reads** mem_view_rows · **writes** mem_view_rows · **called by** memViewDrawBodyTft, memViewInput, memViewPrint, renderOledMemDiag
- `memViewFreeRows` :82 [device,esp8266] — **reads** mem_view_rows · **writes** mem_view_rows · **called by** memViewInput
- `memViewPageNameP` :85 [device,esp8266] — **called by** memViewPrintPage, memViewTitle
- `memViewTitle` :95 [device,esp8266] — **calls** memViewPageNameP, platformFlashCopy · **reads** mem_view_page · **called by** renderMemDiagTft, renderOledMemDiag
- `memViewBuild` :100 [device,esp8266] — **calls** 34: MemRowList::bar, MemRowList::bytes, MemRowList::text, MenuConsole::heapBytes, MockEsp::getCpuFreqMHz, MockEsp::getFreeSketchSpace, MockEsp::getSketchSize, NosdkESP::getCpuFreqMHz, NosdkESP::getFreeSketchSpace, NosdkESP::getSketchSize, flashguard::freeBytes, logPx1WindowSetting, logPx1WriterBytesOf, memDiagSample, oled2::heapDmaBytes, oled2::heapPlaneBytes, oled2::heapStreamBytes, oled2::sessionBits, oled2::sessionRunning, oled2::sessionTransport, oled2::transportName, platformDramStatic, platformDramTotal, platformFlashChipSize, ... (query for all) · **reads** 31: ESP, active_cols_xz, active_pool_slots, active_world_h, allocated_pool_capacity, edge_dist, edge_key, flashguard::state, fs_err, log_px1, menu_console, menu_log_usage_bytes, oled_menu_framebuffer, palette_lut, pool_display_reserve, res_class_loads, res_col_sum, res_first_unknown, res_first_unknown_count, res_guard_bytes, res_metrics, res_predicted, res_sum_key, res_touched, ... (query for all) · **called by** memViewDrawBodyTft, memViewInput, memViewPrintPage, renderOledMemDiag
- `memRowHeight` :214 [device,esp8266] — **called by** memViewDrawBodyTft, memViewFitFrom, memViewMaxTop, renderOledMemDiag
- `memViewFitFrom` :215 [device,esp8266] — **calls** memRowHeight · **called by** memViewDrawBodyTft, renderOledMemDiag
- `memViewMaxTop` :220 [device,esp8266] — **calls** memRowHeight · **called by** memViewDrawBodyTft, memViewInput, renderOledMemDiag
- `memMenuFirst` :239 [device,esp8266] — **reads** mem_view_menu_cursor · **called by** memViewDrawMenuTft, renderOledMemDiag
- `memViewMenuItems` :244 [device,esp8266] — **called by** memViewDrawMenuTft, memViewInput, renderOledMemDiag
- `memViewActNameP` :252 [device,esp8266] — **called by** memViewDrawMenuTft, renderOledMemDiag
- `memTftColor` :264 [device,esp8266] — **calls** rgb565 · **called by** memViewDrawBodyTft
- `memViewDrawBodyTft` :270 [device,esp8266] — **calls** lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect, memRowHeight, memTftColor, memViewBuild, memViewFitFrom, memViewMaxTop, memViewRows, menuFontBeginTft, menuFontEndTft, menuFontTextTftRaw, menuFontWidth, rgb565, snprintf_P · **reads** lcd, mem_view_page, mem_view_top · **writes** mem_view_top · **called by** renderMemDiagTft
- `memViewDrawMenuTft` :311 [device,esp8266] — **calls** lgfx::LGFX_Device::drawRect, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::drawRect, lgfx::v1::LGFX_Device::fillRect, memMenuFirst, memViewActNameP, memViewMenuItems, menuFontBeginTft, menuFontEndTft, menuFontTextTftRaw, platformFlashCopy, rgb565 · **reads** lcd, mem_view_menu_cursor, mem_view_page · **called by** renderMemDiagTft
- `renderMemDiagTft` :334 [device,esp8266] — **calls** memViewDrawBodyTft, memViewDrawMenuTft, memViewTitle, menuFontBeginTft, menuFontEndTft, menuFontTextTftRaw, menuTftHeader, platformFlashCopy, rgb565, snprintf_P · **reads** mem_diag_dirty, mem_view_menu, mem_view_page, menu_dirty · **writes** mem_diag_dirty, menu_console_dirty, menu_dirty, menu_status_dirty · **called by** renderMenuScreenTft
- `renderOledMemDiag` :352 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawTextClipped, OledMenuCanvas::fillRect, OledMenuCanvas::hline, OledMenuCanvas::textWidth, deviceOledScreens::titleBand, memMenuFirst, memRowHeight, memViewActNameP, memViewBuild, memViewFitFrom, memViewMaxTop, memViewMenuItems, memViewRows, memViewTitle, platformFlashCopy, snprintf_P · **reads** mem_view_menu, mem_view_menu_cursor, mem_view_page, mem_view_top, oled_menu_canvas · **writes** mem_view_top · **called by** renderOledSpecialScreen
- `memViewPrintPage` :415 [device,esp8266] — **calls** memViewBuild, memViewPageNameP, platformFlashCopy, platformLogImpl_P · **called by** memViewPrint
- `memViewPrint` :425 [device,esp8266] — **calls** memViewPrintPage, memViewRows, millis, platformLogImpl_P · **reads** mem_view_page · **called by** memViewInput
- `memViewInput` :433 [device,esp8266] — **calls** memDiagReset, memViewBuild, memViewFreeRows, memViewMaxTop, memViewMenuItems, memViewPrint, memViewRows, menuLogConvert, menuLogPickStart, menuOnOled, platformLogImpl_P · **reads** mem_view_menu, mem_view_menu_cursor, mem_view_page, mem_view_top · **writes** mem_diag_dirty, mem_view_menu, mem_view_menu_cursor, mem_view_page, mem_view_top, menu_dirty, menu_show_mem_diag, menu_sync_req · **called by** handleMenuAction
- `convAll` :473 [device,esp8266] — **calls** logconv::running · **reads** logconv::st · **called by** renderLogConvOled, renderLogConvTft
- `convFile` :477 [device,esp8266] — **reads** logconv::st · **called by** renderLogConvOled, renderLogConvTft
- `convPct` :478 [device,esp8266] — **called by** renderLogConvOled, renderLogConvTft
- `convOpNameP` :479 [device,esp8266] — **reads** logconv::st · **called by** renderLogConvOled, renderLogConvTft
- `convStackTft` :483 [device,esp8266] — **calls** lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect, rgb565 · **reads** lcd, logconv::st · **called by** renderLogConvTft
- `convStackOled` :492 [device,esp8266] — **calls** OledMenuCanvas::fillRect, OledMenuCanvas::setPixel · **reads** logconv::st · **called by** renderLogConvOled
- `renderLogConvTft` :502 [device,esp8266] — **calls** convAll, convFile, convOpNameP, convPct, convStackTft, logconv::running, logconv::srcPx1, logconv::whyText, menuFontBeginTft, menuFontEndTft, menuFontTextTftRaw, menuFontWidth, menuTftHeader, platformFlashCopy, rgb565, snprintf_P · **reads** logconv::st · **called by** renderMenuScreenTft
- `renderLogConvOled` :553 [device,esp8266] — **calls** OledMenuCanvas::clear, OledMenuCanvas::drawTextClipped, OledMenuCanvas::textWidth, convAll, convFile, convOpNameP, convPct, convStackOled, deviceOledScreens::titleBand, logconv::running, logconv::whyText, platformFlashCopy, snprintf_P · **reads** logconv::st, oled_menu_canvas · **called by** renderOledSpecialScreen

## `firmware/minespclone/src/ui/device_player.h`

- `updatePlayer` :7 [device,esp8266] — **calls** MockSerial::available, MockSerial::read, NosdkSerial::available, NosdkSerial::read, activeSerialKeyMask, dispatchSerialRemotePacket, engineStepPhysics, millis, platformLogImpl_P, queueAdmin, stopWorldFromMenu, usbhost::keys, usbhost::takeMouse, usbhost::takePresses, worldHandleConsoleCommand · **reads** Serial, camera_hold, demo_mode, player, ws_ctrl · **writes** player, ws_console_capture, ws_ctrl · **takes address** updatePlayer::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/device_player.h:93:26)::operator() · **called by** appLoop

## `firmware/minespclone/src/ui/device_ui.h`

- `menuLogSelectionHint` :40 [device,esp8266] — **calls** menuPoolCapacity, menuTftItemIdForIndex, platformFreeHeap, platformLogImpl_P, refreshSavedWorldFlag, regionstore::cacheBytes, regionstore::configuredCache · **reads** app_state, cfg, fs_ready, menu_cursor, saved_world_exists, ws_ctrl · **writes** menu_history_scroll · **called by** renderMenuScreen
- `menuTitleForState` :88 [device,esp8266] — **calls** menuViewingAbout, platformFlashCopy, snprintf_P · **reads** app_state, log_pick_mode, menu_erase_level, oled2::menu_page · **called by** renderMenuPageTft, renderMenuScreenTft, renderOledMenuPage, uiTrace
- `menuRenderDiagFinish` :119 [device,esp8266] — **calls** MinespcloneDiag::setStageQuiet, MockEsp::getFreeHeap, MockSerial::printf_P, NosdkESP::getFreeHeap, Print::printf_P, logAllowed, micros, millis, platformFlashCopy · **reads** ESP, Serial · **called by** renderMenuPageTft, renderMenuScreenTft
- `drawSplashScreen` :142 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, deviceOledScreens::renderSplash, deviceUiDrawText, displayHasOled, displayHasTft, displayModeName, ensureOledMenuCanvas, font_load, font_width, lgfx::LGFX_Device::drawPixel, lgfx::LGFX_Device::fillRect, lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::drawPixel, lgfx::v1::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillScreen, menuFontDrawTft, menuFontWidth, oledMenuPresent, platformFlashCopy, rgb565, snprintf_P, tftGrassBlock · **reads** ESP, lcd, oled_menu_canvas, oled_ready · **takes address** font_kouzuNx8 · **called by** appSetup
- `wifiCaretBlinkTick` :195 [device,esp8266] — **calls** deviceUiKeyboard::drawCaret, displayHasOled, displayHasTft, lgfx::LGFX_Device::endWrite, lgfx::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::startWrite, menuOnOled, millis, renderOledMenuScreen, wifiCaretOn · **reads** app_state, lcd, menu_dirty, oled_ready, wifiKeyboardTftBackend, wifi_candidate_ssid, wifi_caret_shown, wifi_clear_armed, wifi_clear_armed_at, wifi_keyboard_key, wifi_keyboard_lock, wifi_keyboard_numbers, wifi_keyboard_symbols, wifi_keyboard_upper, wifi_password_cursor, wifi_password_input, wifi_password_visible, wifi_ui_page · **writes** menu_dirty, wifi_caret_shown, wifi_clear_armed · **called by** renderMenuScreen
- `renderMenuScreen` :213 [device,esp8266] — **calls** displayHasOled, displayHasTft, menuLogSelectionHint, menuOnOled, millis, oled2::demoActive, oled2::probeActive, oled2::sessionActive, oled2::sessionEnd, oledMenuAnimationTick, renderMenuScreenTft, renderOledMenuScreen, wifiCaretBlinkTick · **reads** menu_console_dirty, menu_dirty, menu_status_dirty, oled_ready · **writes** menu_console_dirty, menu_dirty, menu_status_dirty · **called by** appLoop
- `renderFrame` :251 [device,esp8266] — **calls** SweepStats::operator=, displayOledOnly, renderLcdWorld, renderOledWorld, renderServerStatsDisplay · **reads** cfg, sweep_stats · **takes address** SweepStats::operator= · **called by** appLoop

## `firmware/minespclone/src/ui/device_ui_keyboard_renderer.h`

- `deviceUiKeyboard::color` :33 [device,esp8266] — no calls or globals
- `deviceUiKeyboard::text` :49 [device,esp8266] — **indirect** via deviceUiKeyboard::Backend::drawText · **called by** deviceUiKeyboard::render
- `deviceUiKeyboard::passwordText` :56 [device,esp8266] — **calls** deviceUiKeyboard::passwordText::(lambda at /home/runner/work/Minespclone/Minespclone/platforms/nosdk8266/../../firmware/minespclone/src/ui/device_ui_keyboard_renderer.h:65:14)::(lambda at /home/runner/work/Minespclone/Minespclone/platforms/nosdk8266/../../firmware/minespclone/src/ui/device_ui_keyboard_renderer.h:65:14), deviceUiKeyboard::passwordText::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/device_ui_keyboard_renderer.h:65:14)::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/device_ui_keyboard_renderer.h:65:14), kb::find, kb::keyAt, kb::windowStart · **takes address** deviceUiKeyboard::passwordText::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/device_ui_keyboard_renderer.h:65:14)::operator() · **indirect** via deviceUiKeyboard::Backend::textWidth · **called by** deviceUiKeyboard::drawCaret, deviceUiKeyboard::render
- `deviceUiKeyboard::drawCaret` :74 [device,esp8266] — **calls** deviceUiKeyboard::passwordText · **indirect** via deviceUiKeyboard::Backend::fillRect · **called by** deviceUiKeyboard::render, wifiCaretBlinkTick
- `deviceUiKeyboard::render` :79 [device,esp8266] — **calls** deviceUiKeyboard::drawCaret, deviceUiKeyboard::passwordText, deviceUiKeyboard::text, kb::charOf, kb::drawIcon, kb::hasIcon, kb::keyAt, kb::page, kb::present, kb::shiftIcon · **indirect** via deviceUiKeyboard::Backend::clear, deviceUiKeyboard::Backend::drawHLine, deviceUiKeyboard::Backend::drawRect, deviceUiKeyboard::Backend::fillRect, deviceUiKeyboard::Backend::textWidth · **called by** renderWifiManagerTft

## `firmware/minespclone/src/ui/device_ui_oled.h` · 2 `#if` ranges not taken

- `oled_menu_canvas` :9 (global) [device,esp8266] — **read by** drawSplashScreen, ensureOledMenuCanvas, oled2::drawPrompt, oled2::hudPages, oled2::probeStart, oled2::sessionStart, oledGameplayPixelsImpl, oledMenuAttachPanel, oledMenuPresent, oledMenuReattach, renderLogConvOled, renderOledAboutWindow, renderOledLiveLog, renderOledMemDiag, renderOledMenuPage, renderOledSavedLog, renderOledWifiPage, renderOledWorld
- `menuPlainDescription` :15 [device,esp8266] — **calls** menuTftDescriptionChar · **called by** renderOledMenuPage
- `oled_menu_hud_last_ms` :41 (global) [device,esp8266] — **read by** oledMenuAnimationTick · **written by** oledMenuAnimationTick
- `oled_menu_marquee` :42 (global) [device,esp8266] — **read by** oledMenuAnimationTick, renderOledMenuPage
- `oled_menu_row1_w` :43 (global) [device,esp8266] — **read by** renderOledMenuPage · **written by** renderOledMenuPage
- `oled_menu_row2_w` :44 (global) [device,esp8266] — **written by** renderOledMenuPage
- `oled_menu_hud_slide` :45 (global) [device,esp8266] — **read by** oledMenuAnimationTick, renderOledMenuPage · **written by** oledMenuAnimationTick
- `oled_menu_scroll_state` :47 (global) [device,esp8266] — **read by** renderOledMenuPage · **written by** renderOledMenuPage
- `oled_menu_scroll_cursor` :48 (global) [device,esp8266] — **read by** renderOledMenuPage · **written by** renderOledMenuPage
- `oledMenuAnimationTick` :50 [device,esp8266] — **calls** oledMarqueeTick · **reads** oled_menu_hud_last_ms, oled_menu_hud_slide, oled_menu_marquee · **writes** menu_dirty, oled_menu_hud_last_ms, oled_menu_hud_slide · **called by** renderMenuScreen
- `oled_menu_framebuffer` :66 (global) [device,esp8266] — **read by** ensureOledMenuCanvas, memViewBuild · **written by** ensureOledMenuCanvas
- `ensureOledMenuCanvas` :67 [device,esp8266] — **calls** OledMenuCanvas::bind, OledMenuCanvas::hasTarget, displayHasOled · **reads** oled_menu_canvas, oled_menu_framebuffer · **writes** oled_menu_framebuffer · **called by** drawSplashScreen, renderOledMenuScreen, renderOledWorld
- `oled_direct_mode` :78 (global) [device,esp8266] — **read by** oledMenuReattach · **written by** oledMenuAttachPanel
- `oledMenuAttachPanel` :80 [device,esp8266] — **calls** LGFX_SSD1306::framebuffer, OledMenuCanvas::bindDirect, OledMenuCanvas::bindPixelSink, platformBeginSsd1306Menu, platformLogImpl_P, platformOledDirectProbe · **reads** oled, oled_menu_canvas · **writes** oled_direct_mode · **takes address** oled, platformOledMenuClear, platformOledMenuDrawPixel · **called by** appSetup
- `oledMenuReattach` :95 [device,esp8266] — **calls** LGFX_SSD1306::framebuffer, OledMenuCanvas::bindDirect, platformBeginSsd1306Menu, platformLogImpl_P · **reads** oled, oled_direct_mode, oled_menu_canvas · **called by** oled2::panelAcks, oled2::probeStop, oled2::sessionStop
- `oledMenuPresent` :106 [device,esp8266] — **calls** displayHasOled, oled2::present, oled2::sessionActive, platformLogImpl_P, platformPresentOledMenu · **reads** oled_menu_canvas · **called by** drawSplashScreen, oled2::drawPrompt, oled2::probeStart, renderOledMenuPage, renderOledSpecialScreen, renderOledWorld
- `renderOledWifiPage` :133 [device,esp8266] — **calls** deviceOledScreens::renderConnect, deviceOledScreens::renderKeyboard, deviceOledScreens::renderScan, millis, wifiCaretOn · **reads** oled_menu_canvas, wifi_candidate_ssid, wifi_clear_armed, wifi_keyboard_key, wifi_keyboard_lock, wifi_keyboard_numbers, wifi_keyboard_symbols, wifi_keyboard_upper, wifi_manager_connect_state, wifi_password_cursor, wifi_password_input, wifi_password_visible, wifi_scan_count, wifi_scan_cursor, wifi_scan_locked, wifi_scan_rssi, wifi_scan_ssids, wifi_scan_state, wifi_ui_page · **writes** wifi_caret_shown · **called by** renderOledSpecialScreen
- `renderOledAboutWindow` :151 [device,esp8266] — **calls** OledMenuCanvas::drawTextBig, OledMenuCanvas::fillRect, OledMenuCanvas::textWidthBig, aboutSprites::Sprite::Sprite, aboutSprites::marker, aboutSprites::oledLit, aboutSprites::pixelIndex, deviceOledScreens::renderLogWindow, deviceOledScreens::splashBlockScaled, menuAboutLogoSlice, menuAboutTitle, snprintf_P · **reads** menu_saved_log_scroll, oled_menu_canvas · **called by** renderOledSavedLog
- `renderOledSavedLog` :185 [device,esp8266] — **calls** deviceOledScreens::renderLogWindow, menuLogFetchSavedWindow, menuViewingAbout, renderOledAboutWindow, snprintf_P · **reads** menu_log_view_path, menu_saved_log_scroll, oled_menu_canvas · **called by** renderOledSpecialScreen
- `renderOledLiveLog` :202 [device,esp8266] — **calls** MenuConsole::maxHistoryOffsetFor, MenuConsole::windowChar, MenuConsole::windowColor, deviceOledScreens::renderLogWindow · **reads** menu_console, menu_history_scroll, oled_menu_canvas · **writes** menu_history_scroll · **called by** renderOledSpecialScreen
- `renderOledSpecialScreen` :225 [device,esp8266] — **calls** logconv::visible, oledMenuPresent, renderLogConvOled, renderOledLiveLog, renderOledMemDiag, renderOledSavedLog, renderOledWifiPage · **reads** app_state, menu_show_file_log, menu_show_log, menu_show_mem_diag, wifi_ui_page · **writes** menu_console_dirty, menu_dirty, menu_status_dirty · **called by** renderOledMenuScreen
- `renderOledMenuPage` :240 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, OledMenuCanvas::textWidthSmall, menuAssignTftDescriptions, menuBuildItems, menuPlainDescription, menuTitleForState, millis, oledMarqueeOverflowPx, oledMarqueeReset, oledMarqueeScrollPx, oledMenuPresent, renderOledMenu, snprintf_P · **reads** ESP, app_state, cfg, menu_cursor, menu_scroll_direction, menu_window_base, oled_menu_canvas, oled_menu_hud_slide, oled_menu_marquee, oled_menu_row1_w, oled_menu_scroll_cursor, oled_menu_scroll_state, ws_ctrl · **writes** menu_cursor, oled_menu_row1_w, oled_menu_row2_w, oled_menu_scroll_cursor, oled_menu_scroll_state · **called by** renderOledMenuScreen
- `renderOledMenuScreen` :316 [device,esp8266] — **calls** displayHasTft, ensureOledMenuCanvas, platformLogImpl_P, renderMenuScreenTft, renderOledMenuPage, renderOledSpecialScreen · **writes** oled_game_clear_pending · **called by** renderMenuScreen, wifiCaretBlinkTick
- `greyDiffuseRow` :332 [device,esp8266] — **calls** deviceOledScreens::ditherTone, oled2::Planes::set, oled2::Planes::top · **called by** oledGameplayPixelsImpl
- `oledGameplayPixelsImpl` :349 [device,esp8266] — **calls** OledMenuCanvas::setPixel, deviceOledScreens::ditherPixelMode, deviceOledScreens::fsDiffuseRow, deviceOledScreens::gameCropTop, deviceOledScreens::greyLevelMode, greyDiffuseRow, oled2::Planes::set, oled2::Planes::top, oled2::drawPlanes, oled2::sessionActive · **reads** fs_err, oled_brightness, oled_dither, oled_invert, oled_menu_canvas, vertical_sweep · **writes** fs_err · **takes address** fs_last_y · **called by** oledGameplayPixels
- `oledGameplayPixels` :391 [device,esp8266] — **calls** MockEsp::getCycleCount, NosdkESP::getCycleCount, oledGameplayPixelsImpl · **reads** ESP, output_on_oled, render_prof · **writes** render_prof · **called by** platformPixels
- `oled_game_timing` :400 (global) [device,esp8266] — **read by** oledGameTimingReport, renderOledWorld · **written by** renderOledWorld
- `oledGameTimingReport` :401 [device,esp8266] — **calls** LogTiming::operator=, MockEsp::getCpuFreqMHz, MockEsp::getFlashChipSpeed, MockSerial::printf_P, NosdkESP::getCpuFreqMHz, NosdkESP::getFlashChipSpeed, OledGameTiming::operator=, Print::printf_P, RenderProf::operator=, logAllowed · **reads** ESP, Serial, log_timing, oled_game_timing, render_prof · **takes address** LogTiming::operator=, OledGameTiming::operator=, RenderProf::operator= · **called by** appLoop
- `renderOledWorld` :428 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, OledMenuCanvas::clear, OledMenuCanvas::drawTextClippedSmall, deviceOledScreens::gameCropTop, deviceOledScreens::gameCrosshair, deviceOledScreens::gameHud, deviceOledScreens::titleBand, deviceRenderViewport, ensureOledMenuCanvas, getBlockName, millis, oled2::clearAllPlanes, oled2::drawPlanes, oled2::sessionActive, oled2::sessionBegin, oled2::settingsLoad, oledMenuPresent, platformMicros, poolFreeCount, saveFlashFull, snprintf_P · **reads** ESP, active_pool_slots, cfg, oled2::gameplay, oled2::gameplay_failed, oled2::saved, oled_game_clear_pending, oled_game_timing, oled_menu_canvas, player, render_row_lo, ws_ctrl · **writes** oled2::gameplay_failed, oled_game_clear_pending, oled_game_timing, render_row_hi, render_row_lo · **called by** renderFrame

## `firmware/minespclone/src/ui/device_ui_tft.h` · 1 `#if` ranges not taken

- `save_ui_active_map_side` :5 (global) [device,esp8266] — **read by** platformSaveUiPaintRect · **written by** platformSaveUiBegin, platformSaveUiReset
- `deviceUiDrawText` :8 [device,esp8266] — **calls** menuFontDrawTft · **called by** deviceUiDrawTextfP, drawSplashScreen, renderWifiManagerTft, saveUiDrawTextAndBar
- `deviceUiDrawTextfP` :16 [device,esp8266] — **calls** __builtin_va_end, __builtin_va_start, deviceUiDrawText, vsnprintf_P · **called by** renderLcdWorld, renderServerStatsDisplay, renderWifiManagerTft
- `saveUiColor` :31 [device,esp8266] — **calls** rgb565 · **called by** platformSaveUiPaintRect
- `saveUiGeometry` :38 [device,esp8266] — **called by** platformSaveUiBegin, platformSaveUiClearMap, platformSaveUiPaintRect, platformSaveUiProgress
- `saveUiDrawTextAndBar` :50 [device,esp8266] — **calls** deviceUiDrawText, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect, menuFontWidth · **reads** lcd · **called by** platformSaveUiBegin, platformSaveUiProgress
- `platformSaveUiReset` :61 [device,esp8266] — **writes** save_ui_active_map_side · **called by** saveFullWorldStateToFlashImpl
- `platformSaveUiBegin` :63 [device,esp8266] — **calls** displayHasTft, lgfx::LGFX_Device::drawRect, lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::drawRect, lgfx::v1::LGFX_Device::fillScreen, saveUiDrawTextAndBar, saveUiGeometry · **reads** lcd · **writes** save_ui_active_map_side · **called by** saveFullWorldStateToFlashImpl
- `platformSaveUiProgress` :76 [device,esp8266] — **calls** displayHasTft, saveUiDrawTextAndBar, saveUiGeometry · **called by** saveCompactionProgress, saveFullWorldStateToFlashImpl, saveProgressDraw, saveProgressRefresh
- `platformSaveUiClearMap` :83 [device,esp8266] — **calls** displayHasTft, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect, saveUiGeometry · **reads** lcd · **called by** saveProgressRefresh
- `platformSaveUiPaintRect` :91 [device,esp8266] — **calls** displayHasTft, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect, saveUiColor, saveUiGeometry · **reads** lcd, save_ui_active_map_side · **called by** saveProgressPaintChunkColumn
- `tftGrassBlock` :108 [device,esp8266] — **calls** lgfx::LGFX_Device::drawPixel, lgfx::v1::LGFX_Device::drawPixel, rgb565 · **reads** lcd · **takes address** tftGrassBlock::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/device_ui_tft.h:109:16)::operator(), tftGrassBlock::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/ui/device_ui_tft.h:110:13)::operator() · **called by** drawSplashScreen, menuAboutLogoTft
- `menuAboutLogoTft` :135 [device,esp8266] — **calls** tftGrassBlock · **called by** menuLogRenderSavedFile
- `menuAboutTitleTft` :137 [device,esp8266] — **calls** font_load, font_width, menuFontDrawTft · **takes address** font_kouzuNx8 · **called by** menuLogRenderSavedFile
- `menuAboutSpriteTft` :144 [device,esp8266] — **calls** aboutSprites::color, aboutSprites::pixelIndex, lgfx::LGFX_Device::drawPixel, lgfx::v1::LGFX_Device::drawPixel · **reads** lcd · **called by** menuLogRenderSavedFile
- `menuLogRenderSavedFile` :152 [device,esp8266] — **calls** LogReader::LogReader, LogReader::close, LogReader::open, LogReader::operator bool, aboutSprites::Sprite::Sprite, aboutSprites::marker, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect, menuAboutLogoSlice, menuAboutLogoTft, menuAboutSpriteTft, menuAboutTitle, menuAboutTitleTft, menuFontBeginTft, menuFontDrawTft, menuFontEndTft, menuLogCountVisualRows, menuLogReadVisualRow, menuViewingAbout, platformFlashCopy · **reads** lcd, menu_log_view_path, menu_saved_log_scroll, menu_saved_log_total_rows · **writes** menu_saved_log_scroll · **called by** renderMenuScreenTft
- `menuDescriptionBasicColor` :189 [device,esp8266] — **calls** rgb565 · **called by** menuDescriptionApplySgr, menuDescriptionIndexedColor
- `menuDescriptionIndexedColor` :200 [device,esp8266] — **calls** menuDescriptionBasicColor, rgb565 · **called by** menuDescriptionApplySgr
- `menuDescriptionApplySgr` :212 [device,esp8266] — **calls** menuDescriptionBasicColor, menuDescriptionIndexedColor, rgb565 · **called by** menuRenderDescription
- `menuTftDescriptionChar` :234 [device,esp8266] — **calls** menuDatabaseReadChar · **called by** menuPlainDescription, menuRenderDescription, menuTftNextWordWidth, renderMenuPageTft
- `menuTftNextWordWidth` :241 [device,esp8266] — **calls** font_width, menuTftDescriptionChar · **called by** menuRenderDescription
- `menuRenderDescription` :265 [device,esp8266] — **calls** font_width, menuDescriptionApplySgr, menuFontBeginTft, menuFontCharTftRaw, menuFontEndTft, menuTftDescriptionChar, menuTftNextWordWidth, rgb565 · **called by** renderMenuPageTft
- `menuRenderConsole` :347 [device,esp8266] — **calls** MenuConsole::windowChar, MenuConsole::windowColor, MockEsp::getFreeHeap, NosdkESP::getFreeHeap, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect, menuFontBeginTft, menuFontCharTftRaw, menuFontEndTft, menuFontTextTftRaw, menuFontWidth, rgb565, snprintf_P, tftNameLinkOk · **reads** ESP, lcd, menu_console, tft_status_page, ws_ctrl · **called by** renderMenuPageTft, renderMenuScreenTft
- `wifiKeyboardTftClear` :402 [device,esp8266] — **calls** lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::fillScreen · **reads** lcd
- `wifiKeyboardTftFill` :403 [device,esp8266] — **calls** lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect · **reads** lcd
- `wifiKeyboardTftRect` :404 [device,esp8266] — **calls** lgfx::LGFX_Device::drawRect, lgfx::v1::LGFX_Device::drawRect · **reads** lcd
- `wifiKeyboardTftLine` :405 [device,esp8266] — **calls** lgfx::LGFX_Device::drawFastHLine, lgfx::v1::LGFX_Device::drawFastHLine · **reads** lcd
- `wifiKeyboardTftText` :406 [device,esp8266] — **calls** menuFontDrawTft · **takes address** font_kouzuNx8
- `wifiKeyboardTftTextWidth` :409 [device,esp8266] — **calls** font_load, font_width · **takes address** font_kouzuNx8
- `wifiKeyboardTftBackend` :413 (global) [device,esp8266] — **read by** renderWifiManagerTft, wifiCaretBlinkTick
- `renderWifiManagerTft` :418 [device,esp8266] — **calls** deviceUiDrawText, deviceUiDrawTextfP, deviceUiKeyboard::render, lgfx::LGFX_Device::drawFastHLine, lgfx::LGFX_Device::fillRect, lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::drawFastHLine, lgfx::v1::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillScreen, millis, rgb565, snprintf_P, wifiCaretOn · **reads** lcd, wifiKeyboardTftBackend, wifi_candidate_ssid, wifi_clear_armed, wifi_keyboard_key, wifi_keyboard_lock, wifi_keyboard_numbers, wifi_keyboard_symbols, wifi_keyboard_upper, wifi_manager_connect_state, wifi_password_cursor, wifi_password_input, wifi_password_visible, wifi_scan_count, wifi_scan_cursor, wifi_scan_locked, wifi_scan_rssi, wifi_scan_ssids, wifi_scan_state, wifi_ui_page · **writes** wifi_caret_shown · **called by** renderMenuScreenTft
- `menuTftHeader` :490 [device,esp8266] — **calls** MinespcloneDiag::setStageQuiet, font_load, font_width, lgfx::LGFX_Device::drawFastHLine, lgfx::LGFX_Device::fillRect, lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::drawFastHLine, lgfx::v1::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillScreen, menuFontDrawTft, menuFontWidth, rgb565, snprintf_P · **reads** lcd · **takes address** font_kouzuNx8 · **called by** renderLogConvTft, renderMemDiagTft, renderMenuPageTft, renderMenuScreenTft
- `renderMenuPageTft` :521 [device,esp8266] — **calls** MinespcloneDiag::setStageQuiet, lgfx::LGFX_Device::drawFastHLine, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::drawFastHLine, lgfx::v1::LGFX_Device::fillRect, menuAssignTftDescriptions, menuBuildItems, menuFontDrawTft, menuFontWidth, menuRenderConsole, menuRenderDescription, menuRenderDiagFinish, menuTftDescriptionChar, menuTftHeader, menuTitleForState, rgb565, snprintf_P · **reads** lcd, menu_cursor, menu_live_console_rows, menu_live_console_top, menu_scroll_direction, menu_window_base · **writes** menu_console_dirty, menu_cursor, menu_live_console_rows, menu_live_console_top, menu_status_dirty · **called by** renderMenuScreenTft
- `renderMenuScreenTft` :615 [device,esp8266] — **calls** MenuConsole::maxHistoryOffsetFor, MenuConsole::windowChar, MenuConsole::windowColor, MinespcloneDiag::setStageQuiet, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillRect, logconv::visible, menuFontBeginTft, menuFontCharTftRaw, menuFontEndTft, menuLogRenderSavedFile, menuLogViewRows, menuRenderConsole, menuRenderDiagFinish, menuTftHeader, menuTitleForState, menuViewingAbout, micros, renderLogConvTft, renderMemDiagTft, renderMenuPageTft, renderWifiManagerTft, snprintf_P · **reads** app_state, lcd, menu_console, menu_console_dirty, menu_dirty, menu_history_scroll, menu_live_console_rows, menu_live_console_top, menu_saved_log_scroll, menu_saved_log_total_rows, menu_show_file_log, menu_show_log, menu_show_mem_diag, menu_status_dirty, wifi_ui_page · **writes** mem_diag_dirty, menu_console_dirty, menu_dirty, menu_history_scroll, menu_status_dirty · **called by** main, renderMenuScreen, renderOledMenuScreen
- `renderServerStatsDisplay` :700 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, deviceUiDrawTextfP, lgfx::LGFX_Device::fillRect, lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::fillScreen, millis, poolFreeCount, rgb565 · **reads** ESP, active_pool_slots, active_world_d, active_world_h, active_world_w, cfg, lcd, player, stream_offset_x, stream_offset_z, ws_ctrl · **called by** renderFrame
- `renderLcdWorld` :724 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, deviceRenderViewport, deviceUiDrawTextfP, lgfx::LGFX_Device::drawFastHLine, lgfx::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::drawFastHLine, lgfx::v1::LGFX_Device::fillRect, poolFreeCount, saveFlashFull · **reads** ESP, active_pool_slots, lcd, player, stream_offset_x, stream_offset_z, ws_ctrl · **called by** renderFrame

## `firmware/minespclone/src/ui/fonts.h` · 1 `#if` ranges not taken

- `font_current` :39 (global) [device,esp8266] — **read by** font_load · **address taken by** OledMenuCanvas::blitGlyph, font_draw, font_width
- `font_bytesize` :40 (global) [device,esp8266] — **read by** OledMenuCanvas::canBlit, font_draw · **written by** font_load
- `font_bitdepth` :41 (global) [device,esp8266] — **read by** OledMenuCanvas::canBlit, font_draw · **written by** font_load
- `font_bitmask` :42 (global) [device,esp8266] — **read by** font_draw · **written by** font_load
- `font_unitvalue` :43 (global) [device,esp8266] — **read by** font_draw · **written by** font_load
- `font_xstrip` :44 (global) [device,esp8266] — **read by** OledMenuCanvas::canBlit, font_draw, font_text · **written by** font_load
- `font_clipMinX` :45 (global) [device,esp8266] — **read by** OledMenuCanvas::blitGlyph, font_draw · **written by** font_resetClip, font_setClip
- `font_clipMaxX` :46 (global) [device,esp8266] — **read by** OledMenuCanvas::blitGlyph, OledMenuCanvas::blitString, font_draw, font_text · **written by** font_resetClip, font_setClip
- `font_setClip` :48 [device,esp8266] — **writes** font_clipMaxX, font_clipMinX · **called by** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall, menuFontBeginTft
- `font_resetClip` :55 [device,esp8266] — **writes** font_clipMaxX, font_clipMinX · **called by** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall, menuFontEndTft
- `font_load` :61 [device,esp8266] — **calls** font_1b8p::operator= · **reads** font_current · **writes** font_bitdepth, font_bitmask, font_bytesize, font_unitvalue, font_xstrip · **takes address** font_1b8p::operator= · **called by** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall, OledMenuCanvas::textWidth, OledMenuCanvas::textWidthBig, OledMenuCanvas::textWidthSmall, drawSplashScreen, menuAboutTitleTft, menuFontBeginTft, menuFontWidth, menuTftHeader, wifiKeyboardTftTextWidth
- `font_load` :69 [device,esp8266] — **calls** font_1b8p::operator= · **reads** font_current · **writes** font_bitdepth, font_bitmask, font_bytesize, font_unitvalue, font_xstrip · **takes address** font_1b8p::operator=
- `font_load` :77 [device,esp8266] — **calls** font_1b8p::operator= · **reads** font_current · **writes** font_bitdepth, font_bitmask, font_bytesize, font_unitvalue, font_xstrip · **takes address** font_1b8p::operator=
- `isPointerInFlash` :86 [device,esp8266] — **called by** OledMenuCanvas::blitString, font_string_motion, font_text, font_width
- `fontReadWord` :93 [device,esp8266] — **called by** OledMenuCanvas::blitGlyph, font_draw, font_width
- `font_pixel` :100 (global) [device,esp8266] — **read by** font_draw · **written by** font_drawfunc
- `font_drawfunc` :103 [device,esp8266] — **writes** font_pixel · **called by** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall, menuFontBeginTft
- `font_draw` :110 [device,esp8266] — **calls** fontReadWord · **reads** font_bitdepth, font_bitmask, font_bytesize, font_clipMaxX, font_clipMinX, font_pixel, font_unitvalue, font_xstrip · **takes address** font_current · **indirect** via * font_pixel · **called by** OledMenuCanvas::drawText, OledMenuCanvas::drawTextBig, font_string_motion, font_text, menuFontCharTftRaw
- `font_text` :221 [device,esp8266] — **calls** font_draw, isPointerInFlash · **reads** font_clipMaxX, font_xstrip · **called by** OledMenuCanvas::drawTextClipped, OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall, font_string, menuFontTextTftRaw
- `font_drawarg` :239 [device,esp8266] — **calls** font_drawargs::font_drawargs
- `font_string` :252 [device,esp8266] — **calls** font_text
- `font_zerof` :256 [device,esp8266] — no calls or globals
- `font_motionarg` :267 [device,esp8266] — **calls** font_motionargs::font_motionargs · **takes address** font_zerof
- `font_string_motion` :281 [device,esp8266] — **calls** font_draw, isPointerInFlash · **indirect** via font_motionargs::t_func_c, font_motionargs::t_func_d, font_motionargs::t_func_x, font_motionargs::t_func_y
- `font_width` :295 [device,esp8266] — **calls** fontReadWord, isPointerInFlash · **takes address** font_current · **called by** OledMenuCanvas::textWidth, OledMenuCanvas::textWidthBig, OledMenuCanvas::textWidthSmall, drawSplashScreen, menuAboutTitleTft, menuFontWidth, menuRenderDescription, menuTftHeader, menuTftNextWordWidth, wifiKeyboardTftTextWidth

## `firmware/minespclone/src/ui/fonts/font_kouzuNx6.h`

- `font_kouzuNx6` :517 (global) [device,esp8266] — **address taken by** OledMenuCanvas::drawTextClippedSmall, OledMenuCanvas::drawTextMarqueeSmall, OledMenuCanvas::textWidthSmall

## `firmware/minespclone/src/ui/fonts/font_kouzuNx8.h`

- `font_kouzuNx8` :724 (global) [device,esp8266] — **address taken by** OledMenuCanvas::drawTextBig, OledMenuCanvas::textWidthBig, drawSplashScreen, menuAboutTitleTft, menuTftHeader, wifiKeyboardTftText, wifiKeyboardTftTextWidth

## `firmware/minespclone/src/ui/keyboard_layout.h` · 2 `#if` ranges not taken

- `kb::C` :23 [device,esp8266] — **called by** kb::findChar
- `kb::readU16` :62 [device,esp8266] — **called by** kb::drawIcon
- `kb::keyAt` :66 [device,esp8266] — **calls** kb::Key::Key · **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::passwordText, deviceUiKeyboard::render, kb::find, kb::navigate, kb::snap, wifiManagerKeyboardAction
- `kb::page` :71 [device,esp8266] — **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::render, wifiKeyboardPage
- `kb::charOf` :73 [device,esp8266] — **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::render, kb::present, wifiManagerKeyboardAction
- `kb::present` :81 [device,esp8266] — **calls** kb::charOf · **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::render, kb::navigate, kb::snap
- `kb::find` :84 [device,esp8266] — **calls** kb::keyAt · **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::passwordText, kb::findChar
- `kb::findChar` :88 [device,esp8266] — **calls** kb::C, kb::find
- `kb::navigate` :94 [device,esp8266] — **calls** kb::keyAt, kb::present · **called by** wifiKeyboardNavigate
- `kb::snap` :126 [device,esp8266] — **calls** kb::keyAt, kb::present · **called by** wifiKeyboardSnap
- `kb::hasIcon` :147 [device,esp8266] — **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::render
- `kb::drawIcon` :149 [device,esp8266] — **calls** kb::readU16 · **indirect** via kb::drawIcon::span · **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::render
- `kb::insertAt` :164 [device,esp8266] — **called by** wifiKeyboardType
- `kb::eraseAt` :169 [device,esp8266] — **called by** wifiManagerKeyboardAction
- `kb::windowStart` :177 [device,esp8266] — **indirect** via kb::windowStart::width · **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::passwordText
- `kb::shiftIcon` :186 [device,esp8266] — **indirect** via kb::shiftIcon::span · **called by** deviceOledScreens::renderKeyboard, deviceUiKeyboard::render

## `firmware/minespclone/src/ui/log_viewer.h`

- `menuLogReadVisualRow` :8 [device,esp8266] — **calls** LogReader::available, LogReader::peek, LogReader::read · **called by** menuLogFetchSavedWindow, menuLogRenderSavedFile
- `menuLogCountVisualRows` :29 [device,esp8266] — **calls** LogReader::available, LogReader::operator bool, LogReader::peek, LogReader::read, LogReader::seek · **called by** menuLogFetchSavedWindow, menuLogOpenSaved, menuLogRenderSavedFile, menuOpenAbout
- `menuLogViewRows` :55 [device,esp8266] — **calls** menuOnOled · **called by** handleMenuAction, menuOpenAbout, renderMenuScreenTft
- `menuLogScrollClamp` :61 [device,esp8266] — **called by** handleMenuAction
- `menuLogOpenSaved` :69 [device,esp8266] — **calls** LogReader::LogReader, LogReader::close, LogReader::open, LogReader::operator bool, menuLogCountVisualRows, snprintf_P · **reads** menu_log_files, menu_log_view_path · **writes** menu_dirty, menu_saved_log_scroll, menu_saved_log_total_rows, menu_show_file_log, menu_sync_req · **called by** handleMenuAction
- `menuLogFetchSavedWindow` :81 [device,esp8266] — **calls** LogReader::LogReader, LogReader::close, LogReader::open, LogReader::operator bool, menuContainsIgnoreCase, menuLogCountVisualRows, menuLogReadVisualRow · **reads** menu_log_view_path, menu_saved_log_total_rows · **called by** renderOledSavedLog
- `menuVirtualText` :234 [device,esp8266] — no calls or globals
- `menuViewingAbout` :236 [device,esp8266] — **reads** menu_log_view_path, menu_show_file_log · **called by** menuLogRenderSavedFile, menuTitleForState, renderMenuScreenTft, renderOledSavedLog
- `menuAboutLogoSlice` :241 [device,esp8266] — **called by** menuLogRenderSavedFile, renderOledAboutWindow
- `menuAboutTitle` :246 [device,esp8266] — **called by** menuLogRenderSavedFile, renderOledAboutWindow
- `menuOpenAbout` :249 [device,esp8266] — **calls** LogReader::LogReader, LogReader::close, LogReader::open, LogReader::operator bool, menuLogCountVisualRows, menuLogViewRows, snprintf_P · **reads** menu_log_view_path, menu_saved_log_total_rows · **writes** menu_dirty, menu_saved_log_scroll, menu_saved_log_total_rows, menu_show_file_log, menu_sync_req · **called by** maOtAbout

## `firmware/minespclone/src/ui/menu_console.h`

- `MenuConsole::MenuConsole` :17 [device,esp8266] — no calls or globals
- `MenuConsole::heapBytes` :24 [device,esp8266] — **called by** memViewBuild
- `MenuConsole::ensureStorage` :25 [device,esp8266] — **called by** MenuConsole::print
- `MenuConsole::clear` :35 [device,esp8266] — no calls or globals
- `MenuConsole::print` :47 [device,esp8266] — **calls** MenuConsole::ensureStorage, MenuConsole::newline, MenuConsole::parseSgr, MenuConsole::put · **called by** MenuConsole::println, platformLogImpl_P
- `MenuConsole::println` :83 [device,esp8266] — **calls** MenuConsole::newline, MenuConsole::print
- `MenuConsole::newline` :88 [device,esp8266] — **called by** MenuConsole::print, MenuConsole::println, MenuConsole::put
- `MenuConsole::lineCount` :98 [device,esp8266] — no calls or globals
- `MenuConsole::cursorColumn` :99 [device,esp8266] — no calls or globals
- `MenuConsole::lineChar` :102 [device,esp8266] — **called by** MenuConsole::displayChar, MenuConsole::historyChar, MenuConsole::windowChar
- `MenuConsole::lineColor` :109 [device,esp8266] — **called by** MenuConsole::displayColor, MenuConsole::historyColor, MenuConsole::windowColor
- `MenuConsole::displayChar` :117 [device,esp8266] — **calls** MenuConsole::lineChar
- `MenuConsole::displayColor` :121 [device,esp8266] — **calls** MenuConsole::lineColor
- `MenuConsole::historyChar` :127 [device,esp8266] — **calls** MenuConsole::lineChar
- `MenuConsole::historyColor` :131 [device,esp8266] — **calls** MenuConsole::lineColor
- `MenuConsole::windowChar` :137 [device,esp8266] — **calls** MenuConsole::lineChar · **called by** menuRenderConsole, renderMenuScreenTft, renderOledLiveLog
- `MenuConsole::windowColor` :142 [device,esp8266] — **calls** MenuConsole::lineColor · **called by** menuRenderConsole, renderMenuScreenTft, renderOledLiveLog
- `MenuConsole::maxHistoryOffset` :147 [device,esp8266] — no calls or globals
- `MenuConsole::maxHistoryOffsetFor` :150 [device,esp8266] — **called by** handleMenuAction, renderMenuScreenTft, renderOledLiveLog
- `MenuConsole::webSafeIndex` :171 [device,esp8266] — **called by** MenuConsole::applySgr, MenuConsole::basicColor, MenuConsole::indexedColor
- `MenuConsole::basicColor` :181 [device,esp8266] — **calls** MenuConsole::webSafeIndex · **called by** MenuConsole::applySgr, MenuConsole::indexedColor
- `MenuConsole::indexedColor` :192 [device,esp8266] — **calls** MenuConsole::basicColor, MenuConsole::webSafeIndex · **called by** MenuConsole::applySgr
- `MenuConsole::put` :208 [device,esp8266] — **calls** MenuConsole::newline · **called by** MenuConsole::print
- `MenuConsole::isAlertIndex` :220 [device,esp8266] — **called by** MenuConsole::applySgr
- `MenuConsole::applySgr` :226 [device,esp8266] — **calls** MenuConsole::basicColor, MenuConsole::indexedColor, MenuConsole::isAlertIndex, MenuConsole::webSafeIndex · **called by** MenuConsole::parseSgr
- `MenuConsole::parseSgr` :244 [device,esp8266] — **calls** MenuConsole::applySgr · **called by** MenuConsole::print

## `firmware/minespclone/src/ui/menu_database.h` · 4 `#if` ranges not taken

- `menuDatabaseRead` :232 [device,esp8266] — **calls** memcpy_P · **called by** menuDescriptorForId, menuTftDescriptionForId
- `menuDatabaseReadChar` :243 [device,esp8266] — **called by** LogReader::fetch, aboutSprites::readByte, menuNameForId, menuTftDescriptionChar
- `menuDatabaseReadU16` :251 [device,esp8266] — **called by** menuPageItemAt
- `menuParamPage` :264 [device,esp8266] — **called by** menuLeavePage, menuRunDescriptorAction
- `menuDatabaseIdValid` :266 [device,esp8266] — no calls or globals

## `firmware/minespclone/src/ui/menu_input.h`

- `menuEnterPage` :7 [device,esp8266] — **calls** menuItemCountForState, menuLogRefreshFiles, menuLogRefreshUsage, menuStateForPage, menuTftItemIdForIndex, menuViewLocked, oled2::Settings::operator=, oled2::settingsLoad, readSavedWorldMeta, refreshSavedWorldFlag, wifiScanRelease · **reads** cfg, menu_cursor, oled2::live, oled2::saved, saved_world_exists · **writes** app_state, cfg, menu_cursor, menu_dirty, menu_scroll_direction, menu_sync_req, oled2::menu_page, wifi_ui_page · **takes address** oled2::Settings::operator= · **called by** maLgLimit, menuEraseAsk, menuLogPickStart, menuRunDescriptorAction
- `menuLeavePage` :26 [device,esp8266] — **calls** menuDescriptorForId, menuItemCountForState, menuPageForState, menuParamPage, menuStateForPage, menuTftItemIdForIndex, oled2::Settings::operator=, oled2::liveChanged, platformLogImpl_P · **reads** app_state, oled2::live, oled2::saved · **writes** app_state, menu_cursor, menu_dirty, menu_scroll_direction, menu_sync_req, oled2::menu_page · **takes address** oled2::Settings::operator= · **called by** handleMenuAction, maEraseCancel, maLgTrimCancel, maLgTrimConfirm, maLgWipeConfirm, menuRunDescriptorAction, menuWifiModePick
- `menuRunDescriptorAction` :44 [device,esp8266] — **calls** menuDescriptorForId, menuEnterPage, menuLeavePage, menuParamPage, menuTftItemIdForIndex · **reads** menu_cursor · **called by** handleMenuAction
- `uiTrace` :55 [device,esp8266] — **calls** menuOnOled, menuTitleForState, outputModeName, platformLogImpl_P · **reads** app_state, menu_log_view_path, menu_saved_log_total_rows, menu_show_file_log, menu_show_log, menu_show_mem_diag, output_mode, output_on_oled, wifi_ui_page · **called by** appLoop
- `menu_key_repeat` :87 (global) [device,esp8266] — **read by** handleMenuAction, menuO2SettingRow · **written by** updateMenuInput
- `menuRowRepeats` :90 [device,esp8266] — **called by** menuCursorRepeats
- `menuCursorRepeats` :101 [device,esp8266] — **calls** menuRowRepeats, menuTftItemIdForIndex, oled2::menuRowAt, oled2::rowRepeats · **reads** menu_cursor · **called by** handleMenuAction
- `menuO2SettingRow` :109 [device,esp8266] — **calls** menuOnOled, menuRedraw, oled2::menuIndexOfRow, oled2::menuRowAt, oled2::rowAdjust, oled2::rowOpenTarget, oled2::rowPage, oled2::rowStep, oled2::rowText, oled2::spiAvailable, platformLogImpl_P · **reads** menu_cursor, menu_key_repeat, oled2::live, oled2::menu_page · **writes** menu_cursor, menu_scroll_direction, oled2::menu_page · **called by** handleMenuAction
- `handleMenuAction` :136 [device,esp8266] — **calls** 31: MenuConsole::maxHistoryOffsetFor, MenuSetting::MenuSetting, String::String, logconv::cancel, logconv::dismiss, logconv::running, logconv::start, logconv::visible, memViewInput, menuCursorRepeats, menuItemCountForState, menuLabelForRow, menuLeavePage, menuLogOpenSaved, menuLogScrollClamp, menuLogSessionId, menuLogViewRows, menuO2SettingRow, menuOnOled, menuRedraw, menuRowOfItem, menuRunDescriptorAction, menuSettingFor, menuTftItemIdForIndex, ... (query for all) · **reads** app_state, log_pick_mode, menu_console, menu_cursor, menu_history_scroll, menu_key_repeat, menu_log_file_count, menu_log_files, menu_saved_log_scroll, menu_saved_log_total_rows, menu_show_file_log, menu_show_log, menu_show_mem_diag, wifi_ui_page · **writes** log_pick_mode, menu_cursor, menu_dirty, menu_history_scroll, menu_log_view_path, menu_saved_log_scroll, menu_saved_log_total_rows, menu_scroll_direction, menu_show_file_log, menu_show_log, menu_sync_req · **indirect** via MenuSetting::act, MenuSetting::value · **called by** updateMenuInput
- `serial_key_mask` :249 (global) [device,esp8266] — **read by** activeSerialKeyMask · **written by** activeSerialKeyMask, dispatchSerialRemotePacket
- `serial_key_last_ms` :250 (global) [device,esp8266] — **read by** activeSerialKeyMask · **written by** dispatchSerialRemotePacket
- `activeSerialKeyMask` :251 [device,esp8266] — **reads** serial_key_last_ms, serial_key_mask · **writes** serial_key_mask · **called by** updateMenuInput, updatePlayer
- `dispatchSerialRemotePacket` :255 [device,esp8266] — **calls** MockSerial::println, Print::println, deviceRendererAllowed, platformLogImpl_P, stopWorldFromMenu, validPlaneWidth · **reads** Serial, camera_hold, requested_stats_toggle, ws_ctrl · **writes** player, requested_renderer, requested_stats_toggle, requested_sweep_width, serial_key_last_ms, serial_key_mask, ws_ctrl · **called by** updateMenuInput, updatePlayer
- `updateMenuInput` :318 [device,esp8266] — **calls** MockSerial::available, MockSerial::peek, MockSerial::read, MockSerial::readStringUntil, MockWiFi::scanDelete, NosdkSerial::available, NosdkSerial::read, NosdkSerial::readStringUntil, NosdkWiFi::scanDelete, Stream::peek, String::c_str, String::startsWith, String::substring, String::trim, activeSerialKeyMask, applyWifiConfig, dispatchSerialRemotePacket, handleMenuAction, millis, saveConfig, usbhost::keys, usbhost::takeMouse, usbhost::takePresses, wifiScanRelease · **reads** Serial, WiFi, cfg, wifi_ui_page, ws_ctrl · **writes** app_state, cfg, menu_cursor, menu_dirty, menu_key_repeat, menu_sync_req, wifi_password_input, wifi_ui_page · **called by** appLoop

## `firmware/minespclone/src/ui/menu_model.h`

- `menu_console` :15 (global) [device,esp8266] — **read by** handleMenuAction, memViewBuild, menuRenderConsole, platformLogImpl_P, renderMenuScreenTft, renderOledLiveLog
- `menu_console_dirty` :16 (global) [device,esp8266] — **read by** appLoop, renderMenuScreen, renderMenuScreenTft · **written by** main, platformLogImpl_P, renderMemDiagTft, renderMenuPageTft, renderMenuScreen, renderMenuScreenTft, renderOledSpecialScreen
- `menu_status_dirty` :17 (global) [device,esp8266] — **read by** appLoop, renderMenuScreen, renderMenuScreenTft · **written by** main, menuStatusSync, renderMemDiagTft, renderMenuPageTft, renderMenuScreen, renderMenuScreenTft, renderOledSpecialScreen
- `menu_scroll_direction` :18 (global) [device,esp8266] — **read by** renderMenuPageTft, renderOledMenuPage · **written by** handleMenuAction, menuEnterPage, menuLeavePage, menuO2SettingRow, wifiManagerHandleInput
- `menu_history_scroll` :19 (global) [device,esp8266] — **read by** handleMenuAction, renderMenuScreenTft, renderOledLiveLog · **written by** handleMenuAction, maLgShow, main, menuLogSelectionHint, renderMenuScreenTft, renderOledLiveLog
- `menu_show_log` :20 (global) [device,esp8266] — **read by** handleMenuAction, menuStatusSync, platformLogImpl_P, renderMenuScreenTft, renderOledSpecialScreen, uiTrace · **written by** handleMenuAction, maLgShow, main
- `menu_show_file_log` :21 (global) [device,esp8266] — **read by** handleMenuAction, menuViewingAbout, renderMenuScreenTft, renderOledSpecialScreen, uiTrace · **written by** handleMenuAction, main, menuLogOpenSaved, menuOpenAbout
- `menu_log_record_path` :22 (global) [device,esp8266] — **read by** logconv::isOpenSession, menuLogReleasePx1ForWorld, menuLogScanUsage, menuLogStartSession · **written by** menuLogCloseRecorder, menuLogStartSession
- `menu_log_view_path` :23 (global) [device,esp8266] — **read by** menuLogFetchSavedWindow, menuLogOpenSaved, menuLogRenderSavedFile, menuOpenAbout, menuViewingAbout, renderOledSavedLog, uiTrace · **written by** handleMenuAction
- `menu_saved_log_scroll` :24 (global) [device,esp8266] — **read by** handleMenuAction, menuLogRenderSavedFile, renderMenuScreenTft, renderOledAboutWindow, renderOledSavedLog · **written by** handleMenuAction, menuLogOpenSaved, menuLogRenderSavedFile, menuOpenAbout
- `menu_saved_log_total_rows` :25 (global) [device,esp8266] — **read by** handleMenuAction, menuLogFetchSavedWindow, menuLogRenderSavedFile, menuOpenAbout, renderMenuScreenTft, uiTrace · **written by** handleMenuAction, menuLogOpenSaved, menuOpenAbout
- `menu_log_files` :26 (global) [device,esp8266] — **read by** handleMenuAction, menuBuildItems, menuLogOpenSaved, menuLogRefreshFiles, px1bench::stepSource
- `menu_log_file_count` :27 (global) [device,esp8266] — **read by** handleMenuAction, menuAssignTftDescriptions, menuBuildItems, menuItemCountForState, menuLogRefreshFiles, menuTftItemIdForIndex, px1bench::stepSource · **written by** menuLogRefreshFiles
- `menu_status_snapshot_valid` :28 (global) [device,esp8266] — **read by** menuStatusSync · **written by** menuStatusSync
- `menu_last_sta` :29 (global) [device,esp8266] — **read by** menuStatusSync
- `menu_last_ap` :30 (global) [device,esp8266] — **read by** menuStatusSync
- `menu_last_free_kb` :31 (global) [device,esp8266] — **read by** menuStatusSync · **written by** menuStatusSync
- `menu_last_ws_clients` :32 (global) [device,esp8266] — **read by** menuStatusSync · **written by** menuStatusSync
- `menu_live_console_top` :33 (global) [device,esp8266] — **read by** renderMenuPageTft, renderMenuScreenTft · **written by** renderMenuPageTft
- `menu_live_console_rows` :34 (global) [device,esp8266] — **read by** renderMenuPageTft, renderMenuScreenTft · **written by** renderMenuPageTft
- `menuOnOled` :37 [device,esp8266] — **calls** displayHasOled · **called by** handleMenuAction, memViewInput, menuLogViewRows, menuO2SettingRow, menuStatusSync, renderMenuScreen, uiTrace, wifiCaretBlinkTick, wifiKeyboardNavigate
- `menu_show_mem_diag` :45 (global) [device,esp8266] — **read by** handleMenuAction, menuStatusSync, renderMenuScreenTft, renderOledSpecialScreen, uiTrace · **written by** memViewInput, menuLogConvert, menuLogPickStart, menuOpenMemDiag
- `mem_diag_dirty` :46 (global) [device,esp8266] — **read by** renderMemDiagTft · **written by** memViewInput, menuOpenMemDiag, menuStatusSync, renderMemDiagTft, renderMenuScreenTft
- `mem_view_menu_cursor` :48 (global) [device,esp8266] — **read by** memMenuFirst, memViewDrawMenuTft, memViewInput, renderOledMemDiag · **written by** memViewInput, menuOpenMemDiag
- `mem_view_page` :48 (global) [device,esp8266] — **read by** memViewDrawBodyTft, memViewDrawMenuTft, memViewInput, memViewPrint, memViewTitle, renderMemDiagTft, renderOledMemDiag · **written by** memViewInput, menuOpenMemDiag
- `mem_view_top` :48 (global) [device,esp8266] — **read by** memViewDrawBodyTft, memViewInput, renderOledMemDiag · **written by** memViewDrawBodyTft, memViewInput, menuOpenMemDiag, renderOledMemDiag
- `mem_view_menu` :49 (global) [device,esp8266] — **read by** memViewInput, renderMemDiagTft, renderOledMemDiag · **written by** memViewInput, menuLogConvert, menuLogPickStart, menuOpenMemDiag
- `tftNameLinkOk` :54 [device,esp8266] — **reads** net_dns_running, net_mdns_running, ws_ctrl · **called by** menuRenderConsole, menuStatusSync
- `tft_status_page` :58 (global) [device,esp8266] — **read by** menuRenderConsole, tftStatusPageTick · **written by** tftStatusPageTick
- `tft_status_page_ms` :59 (global) [device,esp8266] — **read by** tftStatusPageTick · **written by** tftStatusPageTick
- `tftStatusPageTick` :60 [device,esp8266] — **reads** tft_status_page, tft_status_page_ms · **writes** tft_status_page, tft_status_page_ms · **called by** menuStatusSync
- `menuStatusSync` :71 [device,esp8266] — **calls** MockEsp::getFreeHeap, NosdkESP::getFreeHeap, logConvVisible, memDiagTick, menuOnOled, millis, snprintf_P, tftNameLinkOk, tftStatusPageTick · **reads** ESP, menu_last_ap, menu_last_free_kb, menu_last_sta, menu_last_ws_clients, menu_show_log, menu_show_mem_diag, menu_status_snapshot_valid, ws_ctrl · **writes** mem_diag_dirty, menu_dirty, menu_last_free_kb, menu_last_ws_clients, menu_status_dirty, menu_status_snapshot_valid · **called by** appLoop
- `menuContainsIgnoreCase` :101 [device,esp8266] — **called by** menuLogAppend, menuLogFetchSavedWindow, platformLogImpl_P
- `logConvVisible` :122 [device,esp8266] — **calls** logconv::visible · **called by** menuStatusSync
- `menuSetItem` :127 [device,esp8266] — **called by** menuBuildItems
- `menuPageForState` :137 [device,esp8266] — **called by** menuItemCountForState, menuLeavePage, menuTftItemIdForIndex
- `menuStateForPage` :163 [device,esp8266] — **called by** menuEnterPage, menuLeavePage
- `menuTftItemIdForIndex` :189 [device,esp8266] — **calls** MenuPageDef::MenuPageDef, menuPageDefFor, menuPageForState, menuPageItemAt, oled2::menuRowCount · **reads** app_state, menu_log_file_count, oled2::menu_page, renderer_mode · **called by** handleMenuAction, menuAssignTftDescriptions, menuBuildItems, menuCursorRepeats, menuEnterPage, menuLabelForRow, menuLeavePage, menuLogSelectionHint, menuRowOfItem, menuRunDescriptorAction
- `menuSetTftDescription` :207 [device,esp8266] — **called by** menuAssignTftDescriptions
- `menu_dyn_desc` :215 (global) [device,esp8266] — **read by** menuPoolHint, menuPx1BenchHint, menuPx1Hint, menuViewHint
- `menuPx1Hint` :216 [device,esp8266] — **calls** logPx1AutoBudget, logPx1Choose, logPx1FormatBytes, logPx1Off, logPx1TableName, logPx1TableSetting, logPx1WindowSetting, logPx1WriterBytesFor, logPx1WriterBytesOf, platformFreeHeap, snprintf_P · **reads** log_px1, menu_dyn_desc · **called by** menuAssignTftDescriptions
- `menuPx1BenchHint` :254 [device,esp8266] — **calls** px1bench::runConfig, px1bench::runTableName, px1bench::whyText, snprintf_P · **reads** menu_dyn_desc, px1bench::st · **called by** menuAssignTftDescriptions
- `menuPoolCapacity` :279 [device,esp8266] — **calls** activeMaxPoolSlots, platformFreeHeap, worldPoolWindowLimit · **reads** allocated_pool_capacity, cfg, world_pool_display_reserve_hook · **indirect** via world_pool_display_reserve_hook · **called by** menuLogSelectionHint, menuPoolHint
- `menuPoolHint` :294 [device,esp8266] — **calls** menuPoolCapacity, platformFreeHeap, snprintf_P · **reads** cfg, menu_dyn_desc
- `menuViewHint` :315 [device,esp8266] — **calls** snprintf_P, viewDeviceResolution, viewPresetName · **reads** menu_dyn_desc, view_selection · **called by** menuAssignTftDescriptions
- `menuViewLocked` :329 [device,esp8266] — **reads** view_selection · **called by** handleMenuAction, menuBuildItems, menuEnterPage
- `menuViewSave` :336 [device,esp8266] — **calls** menuRedraw, saveConfig, viewApplyConfig · **called by** maEnOrder, maEnPool, maNwSize, maRnSteps, maView, menuResFeatureFlip
- `menu_window_base` :345 (global) [device,esp8266] — **read by** menuAssignTftDescriptions, menuBuildItems, renderMenuPageTft, renderOledMenuPage · **written by** menuBuildItems
- `menuWindowBaseFor` :346 [device,esp8266] — **reads** menu_cursor · **called by** menuBuildItems
- `menuAssignTftDescriptions` :352 [device,esp8266] — **calls** menuPx1BenchHint, menuPx1Hint, menuSetTftDescription, menuTftDescriptionForId, menuTftItemIdForIndex, menuViewHint, viewDeviceResolution · **reads** app_state, menu_cursor, menu_log_file_count, menu_window_base, px1bench::st · **called by** renderMenuPageTft, renderOledMenuPage
- `menuItemCountForState` :383 [device,esp8266] — **calls** MenuPageDef::MenuPageDef, menuPageDefFor, menuPageForState, oled2::menuRowCount · **reads** app_state, menu_log_file_count, oled2::menu_page, renderer_mode · **called by** handleMenuAction, main, menuBuildItems, menuEnterPage, menuLeavePage, menuRowOfItem
- `menuRowOfItem` :390 [device,esp8266] — **calls** menuItemCountForState, menuTftItemIdForIndex · **called by** handleMenuAction, maEraseCancel, wifiManagerHandleInput
- `menu_label_pool` :397 (global) [device,esp8266] — **read by** menuBuildItems, menuLabelForRow
- `menuLabelForRow` :398 [device,esp8266] — **calls** menuNameForId, menuTftItemIdForIndex · **reads** menu_label_pool · **called by** handleMenuAction, menuBuildItems

## `firmware/minespclone/src/ui/menu_pages.h` · 1 `#if` ranges not taken

- `menuPageDefFor` :91 [device,esp8266] — **calls** displayOledOnly, memcpy_P · **called by** menuItemCountForState, menuTftItemIdForIndex
- `menuPageItemAt` :116 [device,esp8266] — **calls** menuDatabaseReadU16 · **called by** menuTftItemIdForIndex

## `firmware/minespclone/src/ui/menu_settings.h` · 1 `#if` ranges not taken

- `oled_game_clear_pending` :10 (global) [device,esp8266] — **read by** renderOledWorld · **written by** maDpOutput, renderOledMenuScreen, renderOledWorld
- `menuRedraw` :15 [device,esp8266] — **writes** menu_dirty, menu_sync_req · **called by** 49: handleMenuAction, maDpBright, maDpInterlace, maDpInvert, maDpOutput, maDpSkyTime, maEnBudget, maEnCache, maEnRetry, maEnSteps, maExDemoMode, maExPx1Bench, maExUsbHost, maFlashFree, maLgEnabled, maLgLimit, maLgRecord, maLgShow, maLgTable, maLgUsage, maLgWindow, maLgWs, maNwGround, maNwHeight, ... (query for all)
- `mvPlaySlot` :35 [device,esp8266] — **calls** snprintf_P · **reads** cfg
- `maPlaySlot` :36 [device,esp8266] — **calls** menuRedraw, readSavedWorldMeta, refreshSavedWorldFlag, saveConfig · **reads** cfg · **writes** cfg
- `mvPlayMode` :37 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg
- `maPlayMode` :38 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** cfg · **writes** cfg
- `maPlayContinue` :39 [device,esp8266] — **calls** platformLogImpl_P, startWorldFromMenu
- `mlPlayContinue` :40 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg, saved_world_exists
- `mvNwPreset` :42 [device,esp8266] — **calls** snprintf_P, terrainName · **reads** cfg
- `maNwPreset` :43 [device,esp8266] — **calls** applyWorldPreset, menuRedraw · **reads** cfg
- `mvNwSeed` :44 [device,esp8266] — **calls** snprintf_P · **reads** worldSeed
- `maNwSeed` :45 [device,esp8266] — **calls** deriveSeed, menuRedraw, millis · **reads** worldSeed · **writes** worldSeed
- `mvView` :46 [device,esp8266] — **calls** platformFlashCopy · **reads** view_selection
- `maView` :56 [device,esp8266] — **calls** menuViewSave, viewDeviceResolution, viewSelect · **reads** view_selection
- `mvNwSize` :61 [device,esp8266] — **calls** snprintf_P, viewDeviceResolution · **reads** view_selection
- `maNwSize` :66 [device,esp8266] — **calls** menuViewSave · **reads** view_selection · **writes** view_selection
- `mvNwGround` :74 [device,esp8266] — **calls** snprintf_P · **reads** cfg
- `maNwGround` :75 [device,esp8266] — **calls** menuRedraw · **reads** cfg · **writes** cfg
- `mvNwWater` :84 [device,esp8266] — **calls** snprintf_P · **reads** cfg
- `maNwWater` :85 [device,esp8266] — **calls** menuRedraw · **reads** cfg · **writes** cfg
- `mvNwHeight` :93 [device,esp8266] — **calls** snprintf_P · **reads** cfg
- `maNwHeight` :94 [device,esp8266] — **calls** menuRedraw, refreshSavedWorldFlag, viewApplyConfig · **reads** cfg · **writes** cfg
- `maNwStart` :100 [device,esp8266] — **calls** displayHasTft, initNewWorld, lgfx::LGFX_Device::fillScreen, lgfx::v1::LGFX_Device::fillScreen, menuRedraw, millis, newWorldGeneratorVersion, platformLogImpl_P, saveConfig, viewLogWorldAllocation, viewPrepareWorld · **reads** lcd · **writes** app_state, generatorVersion, menu_sync_req, player
- `mvEnPool` :120 [device,esp8266] — **calls** snprintf_P, viewDeviceResolution · **reads** view_selection
- `maEnPool` :126 [device,esp8266] — **calls** activeMaxPoolSlots, menuViewSave · **reads** view_selection · **writes** view_selection
- `mvEnCache` :135 [device,esp8266] — **calls** regionstore::configuredCache, snprintf_P
- `maEnCache` :136 [device,esp8266] — **calls** menuRedraw, regionstore::configuredCache, regionstore::resizeCache, saveConfig
- `mvEnSteps` :137 [device,esp8266] — **calls** snprintf_P · **reads** stream_steps_per_tick
- `maEnSteps` :138 [device,esp8266] — **calls** menuRedraw, platformLogImpl_P, saveConfig · **reads** stream_steps_per_tick · **writes** stream_steps_per_tick
- `mvEnBudget` :145 [device,esp8266] — **calls** snprintf_P · **reads** stream_budget_index
- `maEnBudget` :149 [device,esp8266] — **calls** menuRedraw, platformLogImpl_P, saveConfig · **reads** stream_budget_index · **writes** stream_budget_index
- `mvEnRetry` :155 [device,esp8266] — **calls** snprintf_P · **reads** stream_retry_per_tick
- `maEnRetry` :156 [device,esp8266] — **calls** menuRedraw, platformLogImpl_P, saveConfig · **reads** stream_retry_per_tick · **writes** stream_retry_per_tick
- `mvEnOrder` :164 [device,esp8266] — **calls** platformFlashCopy · **reads** stream_order_view
- `maEnOrder` :165 [device,esp8266] — **calls** menuViewSave · **reads** view_selection · **writes** view_selection
- `mvRnFov` :171 [device,esp8266] — **calls** snprintf_P · **reads** cfg
- `maRnFov` :172 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** cfg · **writes** cfg
- `mvRnSteps` :173 [device,esp8266] — **calls** snprintf_P, viewDeviceResolution · **reads** view_selection
- `maRnSteps` :177 [device,esp8266] — **calls** menuViewSave, viewNextSteps · **reads** view_selection · **writes** view_selection
- `mlRnSteps` :182 [device,esp8266] — **calls** platformFlashCopy · **reads** renderer_mode
- `mvRnFog` :183 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg
- `maRnFog` :184 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** cfg · **writes** cfg
- `mvDpSkyTime` :185 [device,esp8266] — **calls** platformFlashCopy · **reads** sky_night_mode
- `maDpSkyTime` :186 [device,esp8266] — **calls** menuRedraw, saveConfig, setSkyNight · **reads** sky_night_mode
- `mvRnClouds` :187 [device,esp8266] — **calls** platformFlashCopy · **reads** sky_cloud_mode
- `maRnClouds` :188 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** sky_cloud_mode · **writes** sky_cloud_mode
- `mvRnUnknown` :192 [device,esp8266] — **calls** platformFlashCopy · **reads** unknown_fog
- `maRnUnknown` :193 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** unknown_fog · **writes** unknown_fog
- `menuResFeatureVal` :195 [device,esp8266] — **calls** platformFlashCopy · **reads** res_features · **called by** mvClBuried, mvClCooldown, mvClDemand, mvClEvict, mvClNear, mvClPredict, mvClPresave, mvClSwap
- `menuResFeatureFlip` :196 [device,esp8266] — **calls** menuRedraw, menuViewSave, platformLogImpl_P, resGuardSync, saveConfig · **reads** res_features, view_selection · **writes** res_features, view_selection · **called by** maClBuried, maClCooldown, maClDemand, maClEvict, maClNear, maClPredict, maClPresave, maClSwap
- `mvClDemand` :207 [device,esp8266] — **calls** menuResFeatureVal
- `maClDemand` :208 [device,esp8266] — **calls** menuResFeatureFlip
- `mvClPredict` :209 [device,esp8266] — **calls** menuResFeatureVal
- `maClPredict` :210 [device,esp8266] — **calls** menuResFeatureFlip
- `mvClEvict` :211 [device,esp8266] — **calls** menuResFeatureVal
- `maClEvict` :212 [device,esp8266] — **calls** menuResFeatureFlip
- `mvClPresave` :213 [device,esp8266] — **calls** menuResFeatureVal
- `maClPresave` :214 [device,esp8266] — **calls** menuResFeatureFlip
- `mvClCooldown` :215 [device,esp8266] — **calls** menuResFeatureVal
- `maClCooldown` :216 [device,esp8266] — **calls** menuResFeatureFlip
- `mvClSwap` :217 [device,esp8266] — **calls** menuResFeatureVal
- `maClSwap` :218 [device,esp8266] — **calls** menuResFeatureFlip
- `mvClNear` :219 [device,esp8266] — **calls** menuResFeatureVal
- `maClNear` :220 [device,esp8266] — **calls** menuResFeatureFlip
- `mvClBuried` :221 [device,esp8266] — **calls** menuResFeatureVal
- `maClBuried` :222 [device,esp8266] — **calls** menuResFeatureFlip
- `mvRnTexCache` :225 [device,esp8266] — **calls** platformFlashCopy, snprintf_P, texelCacheBytes · **reads** texel_cache_ways
- `maRnTexCache` :228 [device,esp8266] — **calls** menuRedraw, saveConfig, texelCacheApply · **reads** texel_cache_ways · **writes** texel_cache_ways
- `mvRnCross` :232 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg
- `maRnCross` :233 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** cfg · **writes** cfg
- `mvRnRenderer` :234 [device,esp8266] — **calls** platformFlashCopy · **reads** renderer_mode
- `maRnRenderer` :238 [device,esp8266] — **calls** deviceSelectRenderer, menuRedraw, saveConfig · **reads** renderer_mode · **writes** lcd_interlace_phase
- `mvRnPacket` :242 [device,esp8266] — **calls** snprintf_P · **reads** plane_width
- `maRnPacket` :243 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** plane_width, renderer_mode · **writes** lcd_interlace_phase, plane_width, saved_sweep_width
- `mvDpOutput` :250 [device,esp8266] — **calls** outputModeName · **reads** output_mode
- `maDpOutput` :251 [device,esp8266] — **calls** applyOutputMode, menuRedraw, saveConfig · **reads** output_mode, output_on_oled · **writes** lcd_interlace_phase, oled_game_clear_pending, output_mode
- `mvDpInterlace` :256 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg
- `maDpInterlace` :257 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** cfg · **writes** cfg
- `mvDpBright` :258 [device,esp8266] — **calls** snprintf_P · **reads** oled_brightness
- `maDpBright` :259 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** oled_brightness · **writes** oled_brightness
- `mvDpInvert` :260 [device,esp8266] — **calls** platformFlashCopy · **reads** oled_invert
- `maDpInvert` :261 [device,esp8266] — **calls** menuRedraw, saveConfig · **reads** oled_invert · **writes** oled_invert
- `mvWfMode` :263 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg
- `menuWifiModePick` :266 [device,esp8266] — **calls** applyWifiConfig, menuLeavePage, platformLogImpl_P, saveConfig · **reads** cfg · **writes** cfg · **called by** maWfMode0, maWfMode1, maWfMode2
- `mvWfMode0` :277 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg
- `mvWfMode1` :278 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg
- `mvWfMode2` :279 [device,esp8266] — **calls** platformFlashCopy · **reads** cfg
- `maWfMode0` :280 [device,esp8266] — **calls** menuWifiModePick
- `maWfMode1` :281 [device,esp8266] — **calls** menuWifiModePick
- `maWfMode2` :282 [device,esp8266] — **calls** menuWifiModePick
- `mvWfPortal` :284 [device,esp8266] — **calls** platformFlashCopy · **reads** net_portal_enabled
- `maWfPortal` :285 [device,esp8266] — **calls** menuRedraw, netPortalApply, saveConfig · **reads** net_portal_enabled · **writes** net_portal_enabled
- `maWfScan` :292 [device,esp8266] — **calls** wifiManagerStartScan
- `maWfReconnect` :293 [device,esp8266] — **calls** applyWifiConfig, menuRedraw
- `maLgShow` :295 [device,esp8266] — **calls** menuRedraw · **writes** menu_history_scroll, menu_show_log
- `mvLgRecord` :302 [device,esp8266] — **calls** platformFlashCopy, snprintf_P · **reads** log_flush_index, menu_log_record_enabled
- `maLgRecord` :307 [device,esp8266] — **calls** menuLogSaveOptions, menuLogSetRecording, menuRedraw, platformLogImpl_P · **reads** log_flush_index, menu_log_record_enabled · **writes** log_flush_index
- `mvLgEnabled` :328 [device,esp8266] — **calls** platformFlashCopy · **reads** log_enabled
- `maLgEnabled` :329 [device,esp8266] — **calls** menuLogSaveOptions, menuRedraw, platformLogImpl_P · **reads** log_enabled · **writes** log_enabled
- `menuLogToggleCategory` :339 [device,esp8266] — **calls** menuLogSaveOptions, menuRedraw · **reads** log_category_mask · **writes** log_category_mask · **called by** maLcChunk, maLcDebug, maLcFps, maLcOled, maLcOther, maLcPool, maLcSlot
- `maLcChunk` :347 [device,esp8266] — **calls** menuLogToggleCategory
- `mvLcChunk` :347 [device,esp8266] — **calls** platformFlashCopy · **reads** log_category_mask
- `maLcSlot` :348 [device,esp8266] — **calls** menuLogToggleCategory
- `mvLcSlot` :348 [device,esp8266] — **calls** platformFlashCopy · **reads** log_category_mask
- `maLcPool` :349 [device,esp8266] — **calls** menuLogToggleCategory
- `mvLcPool` :349 [device,esp8266] — **calls** platformFlashCopy · **reads** log_category_mask
- `maLcFps` :350 [device,esp8266] — **calls** menuLogToggleCategory
- `mvLcFps` :350 [device,esp8266] — **calls** platformFlashCopy · **reads** log_category_mask
- `maLcOled` :351 [device,esp8266] — **calls** menuLogToggleCategory
- `mvLcOled` :351 [device,esp8266] — **calls** platformFlashCopy · **reads** log_category_mask
- `maLcDebug` :352 [device,esp8266] — **calls** menuLogToggleCategory
- `mvLcDebug` :352 [device,esp8266] — **calls** platformFlashCopy · **reads** log_category_mask
- `maLcOther` :353 [device,esp8266] — **calls** menuLogToggleCategory
- `mvLcOther` :353 [device,esp8266] — **calls** platformFlashCopy · **reads** log_category_mask
- `mvLgWs` :355 [device,esp8266] — **calls** platformFlashCopy · **reads** menu_log_ws_enabled
- `maLgWs` :356 [device,esp8266] — **calls** menuLogSetWs, menuRedraw, platformLogImpl_P · **reads** menu_log_ws_enabled
- `log_pick_mode` :364 (global) [device,esp8266] — **read by** handleMenuAction, menuTitleForState · **written by** handleMenuAction, menuLogPickStart
- `menuLogConvert` :365 [device,esp8266] — **calls** logconv::start, menuRedraw · **writes** mem_view_menu, menu_show_mem_diag · **called by** maLgCompressAll, maLgRecompressAll, maLgUncompressAll, memViewInput
- `menuLogPickStart` :370 [device,esp8266] — **calls** menuEnterPage · **writes** log_pick_mode, mem_view_menu, menu_show_mem_diag · **called by** maLgCompressPick, memViewInput
- `maLgCompressAll` :375 [device,esp8266] — **calls** menuLogConvert
- `maLgCompressPick` :376 [device,esp8266] — **calls** menuLogPickStart
- `maLgRecompressAll` :377 [device,esp8266] — **calls** menuLogConvert
- `maLgUncompressAll` :378 [device,esp8266] — **calls** menuLogConvert
- `maLgWipeConfirm` :379 [device,esp8266] — **calls** menuLeavePage, menuLogRefreshUsage, menuLogRemoveSessions, platformLogImpl_P
- `mvLgLimit` :387 [device,esp8266] — **calls** logLimitEffective, snprintf_P · **reads** log_limit_index
- `menuLogApplyLimit` :388 [device,esp8266] — **calls** logLimitBytes, menuLogSaveOptions, platformLogImpl_P · **writes** log_limit_index · **called by** maLgLimit, maLgTrimConfirm
- `mvLgWindow` :395 [device,esp8266] — **calls** logPx1WindowSetting, snprintf_P · **called by** maLgWindow
- `maLgWindow` :399 [device,esp8266] — **calls** logPx1WindowSetting, menuLogSaveOptions, menuLogStartSession, menuRedraw, mvLgWindow, platformLogImpl_P · **reads** log_px1_suppressed, menu_log_record_enabled · **writes** log_px1_window_index
- `mvLgTable` :408 [device,esp8266] — **calls** logPx1TableSetting, snprintf_P · **called by** maLgTable
- `maLgTable` :412 [device,esp8266] — **calls** logPx1TableSetting, menuLogSaveOptions, menuLogStartSession, menuRedraw, mvLgTable, platformLogImpl_P · **reads** log_px1_suppressed, menu_log_record_enabled · **writes** log_px1_table_index
- `maLgLimit` :420 [device,esp8266] — **calls** logLimitBytes, logLimitEffective, logLimitMaxIndex, menuEnterPage, menuLogApplyLimit, menuLogRefreshUsage, menuRedraw · **reads** log_limit_index, menu_log_usage_bytes · **writes** log_limit_pending
- `mvLgUsage` :434 [device,esp8266] — **calls** snprintf_P · **reads** menu_log_usage_bytes
- `maLgUsage` :435 [device,esp8266] — **calls** menuLogRefreshUsage, menuRedraw
- `mvFlashFree` :436 [device,esp8266] — **calls** flashguard::freeBytes, snprintf_P · **reads** flashguard::state
- `maFlashFree` :440 [device,esp8266] — **calls** flashguard::freeBytes, flashguard::probe, menuRedraw, platformLogImpl_P · **reads** flashguard::state
- `maLgTrimCancel` :447 [device,esp8266] — **calls** menuLeavePage, platformLogImpl_P · **writes** log_limit_pending
- `maLgTrimConfirm` :453 [device,esp8266] — **calls** logLimitBytes, menuLeavePage, menuLogApplyLimit, menuLogTrimTo, platformLogImpl_P · **reads** log_limit_index, log_limit_pending, menu_log_usage_bytes · **writes** log_limit_pending
- `menu_erase_level` :470 (global) [device,esp8266] — **read by** maEraseCancel, maEraseConfirm, menuTitleForState, mlEraseConfirm · **written by** maEraseCancel, menuEraseAsk
- `menuEraseAsk` :473 [device,esp8266] — **calls** menuEnterPage · **writes** menu_cursor, menu_erase_level · **called by** maExFactory, maExSettings, maExSettingsLogs
- `menuEraseAndRestart` :474 [device,esp8266] — **calls** MockEeprom::commit, MockEeprom::write, MockEsp::restart, MockLittleFS::end, MockLittleFS::format, MockLittleFS::remove, MockSerial::printf_P, NosdkEEPROM::commit, NosdkEEPROM::write, NosdkESP::restart, NosdkLittleFS::end, NosdkLittleFS::format, NosdkLittleFS::remove, Print::printf_P, delay, logAllowed, menuLogCloseRecorder, menuLogRemoveSessions, platformLogImpl_P · **reads** EEPROM, ESP, LittleFS, MENU_LOG_OPTS_PATH, MENU_LOG_SETTING_PATH, MENU_LOG_WS_SETTING_PATH, Serial, fs_ready · **writes** menu_log_record_enabled · **called by** maEraseConfirm
- `mvExPx1Bench` :498 [device,esp8266] — **calls** snprintf_P · **reads** px1bench::st
- `maExPx1Bench` :509 [device,esp8266] — **calls** menuRedraw, px1bench::running, px1bench::start, px1bench::stop
- `mvExUsbHost` :516 [device,esp8266] — **calls** platformFlashCopy, usbhost::state
- `maExUsbHost` :525 [device,esp8266] — **calls** menuRedraw, saveConfig, usbhost::begin, usbhost::end · **reads** usb_host_enabled · **writes** usb_host_enabled
- `mvExDemoMode` :534 [device,esp8266] — **calls** platformFlashCopy · **reads** demo_mode
- `maExDemoMode` :535 [device,esp8266] — **calls** menuRedraw, millis, saveConfig · **reads** demo_mode · **writes** demo_mode, player
- `maExSettings` :541 [device,esp8266] — **calls** menuEraseAsk
- `maExSettingsLogs` :542 [device,esp8266] — **calls** menuEraseAsk
- `maExFactory` :543 [device,esp8266] — **calls** menuEraseAsk
- `maEraseCancel` :544 [device,esp8266] — **calls** menuLeavePage, menuRowOfItem · **reads** menu_erase_level · **writes** menu_cursor, menu_erase_level
- `maEraseConfirm` :552 [device,esp8266] — **calls** menuEraseAndRestart · **reads** menu_erase_level
- `mlEraseConfirm` :553 [device,esp8266] — **calls** platformFlashCopy · **reads** menu_erase_level
- `mvO2Gameplay` :558 [device,esp8266] — **calls** oled2::settingsLoad, oled2::transportTag, platformFlashCopy, snprintf_P · **reads** oled2::gameplay, oled2::gameplay_failed, oled2::saved
- `maO2Gameplay` :564 [device,esp8266] — **calls** menuRedraw, oled2::settingsLoad, oled2::settingsSave, oled2::transportName, platformLogImpl_P · **reads** oled2::gameplay, oled2::saved · **writes** oled2::gameplay, oled2::gameplay_failed
- `mvO2Demo` :573 [device,esp8266] — **calls** platformFlashCopy
- `mvO2Probe` :574 [device,esp8266] — **calls** oled2::probeAvailable, platformFlashCopy
- `maO2Probe` :575 [device,esp8266] — **calls** menuRedraw, oled2::probeStart
- `maO2Demo` :579 [device,esp8266] — **calls** menuRedraw, oled2::demoStart, platformLogImpl_P
- `mvO2Apply` :585 [device,esp8266] — **calls** oled2::liveChanged, platformFlashCopy
- `maO2Apply` :586 [device,esp8266] — **calls** menuRedraw, oled2::Settings::operator=, oled2::liveChanged, oled2::settingsSave, platformLogImpl_P · **reads** oled2::live, oled2::saved · **takes address** oled2::Settings::operator=
- `mvO2SetBack` :594 [device,esp8266] — **calls** oled2::liveChanged, platformFlashCopy
- `maOtAbout` :597 [device,esp8266] — **calls** menuOpenAbout
- `maOtMemory` :598 [device,esp8266] — **calls** menuOpenMemDiag
- `maOtReset` :600 [device,esp8266] — **calls** MockEsp::getFreeHeap, MockEsp::restart, NosdkESP::getFreeHeap, NosdkESP::restart, delay, menuLogRecordFlush, platformLogImpl_P · **reads** ESP
- `menuSettingFor` :699 [device,esp8266] — **calls** memcpy_P · **called by** handleMenuAction, menuBuildItems
- `menuBuildItems` :711 [device,esp8266] — **calls** MenuSetting::MenuSetting, menuItemCountForState, menuLabelForRow, menuSetItem, menuSettingFor, menuTftItemIdForIndex, menuViewLocked, menuWindowBaseFor, oled2::menuRowAt, oled2::rowText, oled2::spiAvailable, platformFlashCopy, snprintf_P · **reads** app_state, menu_cursor, menu_label_pool, menu_log_file_count, menu_log_files, menu_window_base, oled2::live · **writes** menu_cursor, menu_window_base · **indirect** via MenuSetting::label, MenuSetting::value · **called by** renderMenuPageTft, renderOledMenuPage

## `firmware/minespclone/src/ui/menu_tft_descriptions.h`

- `menuTftDescriptionForId` :348 [device,esp8266] — **calls** menuDatabaseRead · **called by** menuAssignTftDescriptions
- `menuDescriptorForId` :358 [device,esp8266] — **calls** menuDatabaseRead · **called by** menuLeavePage, menuNameForId, menuRunDescriptorAction
- `menuNameForId` :366 [device,esp8266] — **calls** menuDatabaseReadChar, menuDescriptorForId · **called by** menuLabelForRow

## `firmware/minespclone/src/ui/wifi_manager.h` · 2 `#if` ranges not taken

- `wifi_scan_state` :8 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiManagerHandleInput, wifiManagerPollScan · **written by** wifiManagerHandleInput, wifiManagerPollScan, wifiManagerStartScan
- `wifi_scan_started_ms` :9 (global) [device,esp8266] — **read by** wifiManagerPollScan · **written by** wifiManagerStartScan
- `wifi_scan_count` :10 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiManagerBeginPassword, wifiManagerHandleInput, wifiManagerPollScan · **written by** wifiManagerPollScan, wifiManagerStartScan, wifiScanRelease
- `wifi_scan_cursor` :11 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiManagerHandleInput · **written by** wifiManagerHandleInput, wifiManagerPollScan, wifiManagerStartScan
- `wifi_scan_ssids` :13 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiManagerBeginPassword, wifiManagerPollScan, wifiScanRelease · **written by** wifiManagerPollScan, wifiScanRelease
- `wifiScanRelease` :14 [device,esp8266] — **reads** wifi_scan_ssids · **writes** wifi_scan_count, wifi_scan_ssids · **called by** menuEnterPage, updateMenuInput, wifiManagerHandleInput
- `wifi_scan_rssi` :15 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft · **written by** wifiManagerPollScan
- `wifi_scan_locked` :16 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft · **written by** wifiManagerPollScan
- `wifi_keyboard_key` :17 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiKeyboardNavigate, wifiKeyboardSnap, wifiManagerKeyboardAction · **written by** wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_password_cursor` :18 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiKeyboardType, wifiManagerKeyboardAction · **written by** wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_caret_t0` :21 (global) [device,esp8266] — **read by** wifiCaretOn · **written by** wifiCaretRestart
- `wifi_caret_shown` :22 (global) [device,esp8266] — **read by** wifiCaretBlinkTick · **written by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick
- `wifiCaretOn` :23 [device,esp8266] — **reads** wifi_caret_t0 · **called by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick
- `wifiCaretRestart` :24 [device,esp8266] — **calls** millis · **writes** wifi_caret_t0 · **called by** wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_clear_armed` :27 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiManagerKeyboardAction · **written by** wifiCaretBlinkTick, wifiKeyboardNavigate, wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_clear_armed_at` :28 (global) [device,esp8266] — **read by** wifiCaretBlinkTick · **written by** wifiManagerKeyboardAction
- `wifi_keyboard_upper` :29 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiManagerKeyboardAction · **written by** wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_keyboard_numbers` :30 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiKeyboardPage, wifiManagerKeyboardAction · **written by** wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_keyboard_symbols` :31 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiKeyboardPage, wifiManagerKeyboardAction · **written by** wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_keyboard_lock` :32 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiManagerKeyboardAction · **written by** wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifi_password_visible` :33 (global) [device,esp8266] — **read by** renderOledWifiPage, renderWifiManagerTft, wifiCaretBlinkTick, wifiManagerKeyboardAction · **written by** wifiManagerBeginPassword, wifiManagerKeyboardAction
- `wifiManagerStartScan` :35 [device,esp8266] — **calls** MockWiFi::mode, MockWiFi::scanDelete, MockWiFi::scanNetworks, MockWiFi::softAP, NosdkWiFi::mode, NosdkWiFi::scanDelete, NosdkWiFi::scanNetworks, NosdkWiFi::softAP, millis · **reads** AP_PASS, AP_SSID, WiFi · **writes** menu_dirty, menu_sync_req, wifi_scan_count, wifi_scan_cursor, wifi_scan_started_ms, wifi_scan_state, wifi_ui_page · **called by** maWfScan, wifiManagerHandleInput
- `wifiManagerPollScan` :55 [device,esp8266] — **calls** MockWiFi::RSSI, MockWiFi::SSID, MockWiFi::encryptionType, MockWiFi::scanComplete, MockWiFi::scanDelete, NosdkWiFi::RSSI, NosdkWiFi::SSID, NosdkWiFi::encryptionType, NosdkWiFi::scanComplete, NosdkWiFi::scanDelete, String::c_str, String::length, millis, snprintf_P · **reads** WiFi, app_state, wifi_scan_count, wifi_scan_ssids, wifi_scan_started_ms, wifi_scan_state, wifi_ui_page · **writes** menu_dirty, menu_sync_req, wifi_scan_count, wifi_scan_cursor, wifi_scan_locked, wifi_scan_rssi, wifi_scan_ssids, wifi_scan_state · **called by** appLoop
- `wifiManagerBeginPassword` :88 [device,esp8266] — **calls** snprintf_P, wifiCaretRestart · **reads** wifi_candidate_ssid, wifi_scan_count, wifi_scan_ssids · **writes** menu_dirty, menu_sync_req, wifi_clear_armed, wifi_keyboard_key, wifi_keyboard_lock, wifi_keyboard_numbers, wifi_keyboard_symbols, wifi_keyboard_upper, wifi_manager_connect_state, wifi_password_cursor, wifi_password_input, wifi_password_visible, wifi_ui_page · **called by** wifiManagerHandleInput
- `wifiManagerConnectCandidate` :107 [device,esp8266] — **calls** MockWiFi::begin, MockWiFi::disconnect, MockWiFi::mode, MockWiFi::persistent, MockWiFi::scanDelete, MockWiFi::setSleepMode, MockWiFi::softAP, NosdkWiFi::begin, NosdkWiFi::disconnect, NosdkWiFi::mode, NosdkWiFi::persistent, NosdkWiFi::scanDelete, NosdkWiFi::setSleepMode, NosdkWiFi::softAP, millis, platformLogImpl_P, snprintf_P · **reads** AP_PASS, AP_SSID, WiFi, cfg, wifi_candidate_ssid, wifi_password_input, ws_ctrl · **writes** menu_dirty, menu_sync_req, wifi_candidate_pending, wifi_manager_connect_state, wifi_ui_page, ws_ctrl · **called by** wifiManagerKeyboardAction
- `wifiKeyboardPage` :140 [device,esp8266] — **calls** kb::page · **reads** wifi_keyboard_numbers, wifi_keyboard_symbols · **called by** wifiKeyboardNavigate, wifiKeyboardSnap, wifiManagerKeyboardAction
- `wifiKeyboardNavigate` :141 [device,esp8266] — **calls** kb::navigate, menuOnOled, wifiKeyboardPage · **reads** wifi_keyboard_key · **writes** wifi_clear_armed · **called by** wifiManagerHandleInput
- `wifiKeyboardSnap` :146 [device,esp8266] — **calls** kb::snap, wifiKeyboardPage · **reads** wifi_keyboard_key · **called by** wifiManagerHandleInput
- `wifiKeyboardType` :147 [device,esp8266] — **calls** kb::insertAt · **reads** wifi_password_cursor, wifi_password_input · **called by** wifiManagerKeyboardAction
- `wifiManagerKeyboardAction` :151 [device,esp8266] — **calls** kb::charOf, kb::eraseAt, kb::keyAt, millis, wifiCaretRestart, wifiKeyboardPage, wifiKeyboardType, wifiManagerConnectCandidate · **reads** wifi_clear_armed, wifi_keyboard_key, wifi_keyboard_lock, wifi_keyboard_numbers, wifi_keyboard_symbols, wifi_keyboard_upper, wifi_password_cursor, wifi_password_input, wifi_password_visible · **writes** menu_dirty, menu_sync_req, wifi_clear_armed, wifi_clear_armed_at, wifi_keyboard_key, wifi_keyboard_lock, wifi_keyboard_numbers, wifi_keyboard_symbols, wifi_keyboard_upper, wifi_password_cursor, wifi_password_input, wifi_password_visible, wifi_ui_page · **called by** wifiManagerHandleInput
- `wifiManagerHandleInput` :208 [device,esp8266] — **calls** MockWiFi::scanDelete, NosdkWiFi::scanDelete, applyWifiConfig, menuRowOfItem, wifiKeyboardNavigate, wifiKeyboardSnap, wifiManagerBeginPassword, wifiManagerKeyboardAction, wifiManagerStartScan, wifiScanRelease · **reads** WiFi, wifi_scan_count, wifi_scan_cursor, wifi_scan_state, wifi_ui_page · **writes** menu_cursor, menu_dirty, menu_scroll_direction, menu_sync_req, wifi_scan_cursor, wifi_scan_state, wifi_ui_page · **called by** handleMenuAction

## `firmware/minespclone/src/usb/usb_host.h` · 1 `#if` ranges not taken

- `usbhost::mem` :39 (global) [device,esp8266] — **read by** memViewBuild, usbhost::begin, usbhost::capture, usbhost::end, usbhost::logEvent, usbhost::service, usbhost::state, usbhost::takeMouse, usbhost::takePresses, usbhost::tick · **written by** usbhost::begin, usbhost::end, usbhost::takeMouse, usbhost::takePresses
- `usbhost::active` :40 (global) [device,esp8266] — **read by** usbhost::begin, usbhost::end, usbhost::keys, usbhost::service, usbhost::state · **written by** usbhost::begin, usbhost::end
- `usbhost::cap_runs` :41 (global) [device,esp8266] — **read by** usbhost::service · **written by** usbhost::tick
- `usbhost::cap_status` :41 (global) [device,esp8266] — **read by** usbhost::service · **written by** usbhost::tick
- `usbhost::job` :41 (global) [device,esp8266] — **read by** usbhost::service, usbhost::tick · **written by** usbhost::begin, usbhost::end, usbhost::service, usbhost::tick
- `usbhost::bus_reset` :42 (global) [device,esp8266] — **read by** usbhost::tick · **written by** usbhost::begin, usbhost::end, usbhost::service
- `usbhost::job_ack_data` :42 (global) [device,esp8266] — **read by** usbhost::capture · **written by** usbhost::service
- `usbhost::cyc_ms` :43 (global) [device,esp8266] — **read by** usbhost::begin, usbhost::tick · **written by** usbhost::begin
- `usbhost::per_q8` :43 (global) [device,esp8266] — **read by** usbhost::capture, usbhost::sendLevels, usbhost::service · **written by** usbhost::begin
- `usbhost::last_event` :44 (global) [device,esp8266] — **written by** usbhost::begin, usbhost::service
- `usbhost::fail_logged` :45 (global) [device,esp8266] — **read by** usbhost::logEvent · **written by** usbhost::begin, usbhost::logEvent
- `usbhost::held_keys` :46 (global) [device,esp8266] — **read by** usbhost::keys · **written by** usbhost::begin, usbhost::end, usbhost::service
- `usbhost::mock_xfer` :50 (global) [device] — **read by** usbhost::service
- `usbhost::mock_reset` :51 (global) [device] — **read by** usbhost::service
- `usbhost::isr_next` :56 (global) [esp8266] — **read by** usbhost::begin, usbhost::tick · **written by** usbhost::begin, usbhost::tick
- `usbhost::keepalive` :57 (global) [esp8266] — **read by** usbhost::tick
- `usbhost::ccount` :59 [esp8266] — **called by** usbhost::begin, usbhost::capture, usbhost::sendLevels, usbhost::tick
- `usbhost::sendLevels` :62 [esp8266] — **calls** usbhost::ccount · **reads** usbhost::per_q8 · **called by** usbhost::capture, usbhost::tick
- `usbhost::capture` :76 [esp8266] — **calls** usbhost::ccount, usbhost::sendLevels · **reads** usbhost::job_ack_data, usbhost::mem, usbhost::per_q8 · **called by** usbhost::tick
- `usbhost::tick` :97 [esp8266] — **calls** timer0_write, usbhost::capture, usbhost::ccount, usbhost::sendLevels · **reads** usbhost::bus_reset, usbhost::cyc_ms, usbhost::isr_next, usbhost::job, usbhost::keepalive, usbhost::mem · **writes** usbhost::cap_runs, usbhost::cap_status, usbhost::isr_next, usbhost::job
- `usbhost::logEvent` :114 [device,esp8266] — **calls** platformLogImpl_P, usbls::Host::kindMask · **reads** usbhost::fail_logged, usbhost::mem · **writes** usbhost::fail_logged · **called by** usbhost::service
- `usbhost::end` :134 [device,esp8266] — **calls** platformLogImpl_P, timer0_detachInterrupt, usbhost::Mem::~Mem · **reads** usbhost::active, usbhost::mem · **writes** usbhost::active, usbhost::bus_reset, usbhost::held_keys, usbhost::job, usbhost::mem · **called by** maExUsbHost
- `usbhost::begin` :144 [device,esp8266] — **calls** MockEsp::getCpuFreqMHz, NosdkESP::getCpuFreqMHz, interrupts, millis, noInterrupts, pinMode, platformLogImpl_P, timer0_attachInterrupt, timer0_isr_init, timer0_write, usbhost::Mem::Mem, usbhost::ccount, usbls::Host::start, usbls::txHandshake, usbls::txIdle · **reads** ESP, usbhost::active, usbhost::cyc_ms, usbhost::isr_next, usbhost::mem · **writes** usbhost::active, usbhost::bus_reset, usbhost::cyc_ms, usbhost::fail_logged, usbhost::held_keys, usbhost::isr_next, usbhost::job, usbhost::last_event, usbhost::mem, usbhost::per_q8 · **takes address** usbhost::tick · **called by** appSetup, maExUsbHost
- `usbhost::service` :175 [device,esp8266] — **calls** millis, usbhost::logEvent, usbls::Host::onResult, usbls::Host::running, usbls::Host::step, usbls::XResult::XResult, usbls::XResult::operator=, usbls::Xfer::Xfer, usbls::Xfer::operator=, usbls::buildXfer, usbls::classify, yield · **reads** usbhost::active, usbhost::cap_runs, usbhost::cap_status, usbhost::job, usbhost::mem, usbhost::mock_reset, usbhost::mock_xfer, usbhost::per_q8 · **writes** menu_dirty, usbhost::bus_reset, usbhost::held_keys, usbhost::job, usbhost::job_ack_data, usbhost::last_event · **takes address** usbls::XResult::operator=, usbls::Xfer::operator= · **indirect** via usbhost::mock_reset, usbhost::mock_xfer · **called by** appLoop
- `usbhost::keys` :225 [device,esp8266] — **reads** usbhost::active, usbhost::held_keys · **called by** updateMenuInput, updatePlayer
- `usbhost::takePresses` :226 [device,esp8266] — **reads** usbhost::mem · **writes** usbhost::mem · **called by** updateMenuInput, updatePlayer
- `usbhost::takeMouse` :227 [device,esp8266] — **reads** usbhost::mem · **writes** usbhost::mem · **called by** updateMenuInput, updatePlayer
- `usbhost::state` :232 [device,esp8266] — **calls** usbls::Host::kindMask, usbls::Host::running · **reads** usbhost::active, usbhost::mem · **called by** mvExUsbHost

## `firmware/minespclone/src/usb/usb_ls.h`

- `usbls::crc5` :29 [device,esp8266] — **called by** usbls::txToken
- `usbls::crc16` :39 [device,esp8266] — **called by** usbls::decode, usbls::txData
- `usbls::pidValid` :47 [device,esp8266] — **called by** usbls::decode
- `usbls::TxWriter::TxWriter` :56 [device,esp8266] — **called by** usbls::txData, usbls::txHandshake, usbls::txIdle, usbls::txToken
- `usbls::TxWriter::put` :57 [device,esp8266] — **called by** usbls::TxWriter::end, usbls::TxWriter::idle, usbls::TxWriter::sendBit
- `usbls::TxWriter::sendBit` :58 [device,esp8266] — **calls** usbls::TxWriter::put · **called by** usbls::TxWriter::sendByte
- `usbls::TxWriter::sendByte` :64 [device,esp8266] — **calls** usbls::TxWriter::sendBit · **called by** usbls::TxWriter::begin, usbls::txData, usbls::txHandshake, usbls::txToken
- `usbls::TxWriter::begin` :65 [device,esp8266] — **calls** usbls::TxWriter::sendByte · **called by** usbls::txData, usbls::txHandshake, usbls::txToken
- `usbls::TxWriter::end` :66 [device,esp8266] — **calls** usbls::TxWriter::put · **called by** usbls::txData, usbls::txHandshake, usbls::txToken
- `usbls::TxWriter::idle` :67 [device,esp8266] — **calls** usbls::TxWriter::put · **called by** usbls::txIdle
- `usbls::txToken` :70 [device,esp8266] — **calls** usbls::TxWriter::TxWriter, usbls::TxWriter::begin, usbls::TxWriter::end, usbls::TxWriter::sendByte, usbls::crc5 · **called by** usbls::buildXfer
- `usbls::txData` :76 [device,esp8266] — **calls** usbls::TxWriter::TxWriter, usbls::TxWriter::begin, usbls::TxWriter::end, usbls::TxWriter::sendByte, usbls::crc16 · **called by** usbls::buildXfer
- `usbls::txHandshake` :83 [device,esp8266] — **calls** usbls::TxWriter::TxWriter, usbls::TxWriter::begin, usbls::TxWriter::end, usbls::TxWriter::sendByte · **called by** usbhost::begin
- `usbls::txIdle` :84 [device,esp8266] — **calls** usbls::TxWriter::TxWriter, usbls::TxWriter::idle · **called by** usbhost::begin, usbls::buildXfer
- `usbls::packRun` :90 [device,esp8266] — no calls or globals
- `usbls::runLine` :93 [device,esp8266] — **called by** usbls::decodeRaw
- `usbls::decodeRaw` :102 [device,esp8266] — **calls** usbls::runLine · **called by** usbls::decode
- `usbls::decode` :125 [device,esp8266] — **calls** usbls::crc16, usbls::decodeRaw, usbls::pidValid · **called by** usbls::classify
- `usbls::buildXfer` :149 [device,esp8266] — **calls** usbls::txData, usbls::txIdle, usbls::txToken · **called by** usbhost::service
- `usbls::classify` :157 [device,esp8266] — **calls** usbls::RxPacket::RxPacket, usbls::decode · **called by** usbhost::service
- `usbls::hidKeyBit` :186 [device,esp8266] — **called by** usbls::hidKeyboard
- `usbls::hidPressBit` :195 [device,esp8266] — **called by** usbls::hidKeyboard
- `usbls::hidKeyboard` :205 [device,esp8266] — **calls** usbls::hidKeyBit, usbls::hidPressBit · **called by** usbls::Host::onResult
- `usbls::hidMouse` :223 [device,esp8266] — **called by** usbls::Host::onResult
- `usbls::Host::start` :262 [device,esp8266] — **called by** usbhost::begin
- `usbls::Host::stop` :263 [device,esp8266] — no calls or globals
- `usbls::Host::running` :264 [device,esp8266] — **called by** usbhost::service, usbhost::state
- `usbls::Host::ctrlBegin` :266 [device,esp8266] — **called by** usbls::Host::advanceProto, usbls::Host::getDescriptor, usbls::Host::onResult
- `usbls::Host::getDescriptor` :271 [device,esp8266] — **calls** usbls::Host::ctrlBegin · **called by** usbls::Host::onResult, usbls::Host::step
- `usbls::Host::ctrlXfer` :273 [device,esp8266] — **called by** usbls::Host::step
- `usbls::Host::ctrlResult` :281 [device,esp8266] — **called by** usbls::Host::onResult
- `usbls::Host::fail` :303 [device,esp8266] — **called by** usbls::Host::onResult
- `usbls::Host::parseConfig` :308 [device,esp8266] — **called by** usbls::Host::onResult
- `usbls::Host::nextProtoIface` :324 [device,esp8266] — **called by** usbls::Host::advanceProto
- `usbls::Host::step` :330 [device,esp8266] — **calls** usbls::Host::ctrlXfer, usbls::Host::getDescriptor, usbls::Xfer::operator= · **takes address** usbls::Xfer::operator= · **called by** usbhost::service
- `usbls::Host::onResult` :361 [device,esp8266] — **calls** usbls::Host::advanceProto, usbls::Host::ctrlBegin, usbls::Host::ctrlResult, usbls::Host::fail, usbls::Host::getDescriptor, usbls::Host::parseConfig, usbls::hidKeyboard, usbls::hidMouse · **called by** usbhost::service
- `usbls::Host::advanceProto` :401 [device,esp8266] — **calls** usbls::Host::ctrlBegin, usbls::Host::nextProtoIface · **called by** usbls::Host::onResult
- `usbls::Host::kindMask` :409 [device,esp8266] — **called by** usbhost::logEvent, usbhost::state

## `firmware/minespclone/src/world/gen_jobs.h` · 1 `#if` ranges not taken

- `worldCommitGenerated` :24 — **calls** chunkInline, chunkSetBinaryTag, chunkSetNonempty, chunkSetSubChunkResidency, chunkSlot, chunkTakeRecord, platformLog, platformLogImpl_P, platformMicros, poolFreeCount, resSlotLoaded, worldLogSlotEvent, worldPoolDiagRecordLoad, worldPoolRecordPhysicsRequest, worldRegionCoord · **called by** loadSubChunkResultImpl

## `firmware/minespclone/src/world/generator.h`

- `validPresetVersion` :8 — **called by** inspectSavedWorldMeta, labChunk, labScene
- `generatorScale` :11 — **reads** cfg, generatorVersion · **called by** carveRegionalRiver, climateAt, generateSubchunk, generatorCactusLimit, generatorTreeLimit, generatorWaterLevel, terrainHeight
- `generatorWaterLevel` :12 — **calls** generatorScale · **reads** cfg · **called by** cactusAllowed, generateSubchunk, initNewWorld, labMapField, oled2::gameWorldBegin, resComputeColumnSummary, shoreType, terrainHeight, treeAllowed, worldPreloadSpawnArea
- `generatorWorldHeight` :13 — **reads** cfg, generatorVersion · **called by** resComputeColumnSummary, terrainHeight
- `generatorTreeLimit` :14 — **calls** generatorScale · **called by** generateSubchunk, resComputeColumnSummary, treeAllowed
- `generatorCactusLimit` :15 — **calls** generatorScale · **called by** cactusAllowed, resComputeColumnSummary
- `newWorldGeneratorVersion` :16 — **called by** maNwStart, serviceAdmin, startWorldFromMenu
- `fieldSeed` :17 — **calls** deriveSeed · **reads** generatorVersion, worldSeed · **called by** beachSuitability, cactusHeightAt, carveRegionalRiver, continentalness, desertSuitability, generateCacti, generateSubchunk, generateTrees, labMapField, labVolumeField, moisture, resComputeColumnSummary, riverAvailability, riverDistance, ruggedness, temperature, terrainCave, terrainHeight, terrainLavaChamber, treeDensity
- `riverDistance` :25 — **calls** abs, fieldSeed, noise2 · **called by** carveRegionalRiver, labMapField, labRiverDistance, shoreType, terrainHeight
- `temperature` :30 — **calls** fieldSeed, noise2 · **called by** climateAt, desertSuitability, labMapField
- `moisture` :31 — **calls** fieldSeed, noise2 · **called by** climateAt, desertSuitability, labMapField, riverAvailability
- `ruggedness` :32 — **calls** fieldSeed, noise2 · **called by** labMapField, terrainCave, terrainHeight
- `continentalness` :33 — **calls** fieldSeed, noise2 · **called by** coastInfluence, labMapField, terrainHeight
- `coastInfluence` :35 — **calls** continentalness, noiseFade · **called by** desertSuitability, labMapField, riverAvailability
- `desertSuitability` :40 — **calls** coastInfluence, fieldSeed, moisture, noise2, temperature · **called by** climateAt, labMapField
- `climateAt` :48 — **calls** desertSuitability, generatorScale, moisture, temperature · **reads** cfg, generatorVersion · **called by** cactusAllowed, generateSubchunk, labMapField, treeAllowed
- `riverAvailability` :59 — **calls** coastInfluence, fieldSeed, moisture, noise2, noiseFade · **reads** cfg, generatorVersion · **called by** carveRegionalRiver, labMapField, shoreType
- `carveRegionalRiver` :68 — **calls** fieldSeed, generatorScale, noise2, noiseFade, noiseLerp, riverAvailability, riverDistance · **called by** terrainHeight
- `beachSuitability` :79 — **calls** fieldSeed, noise2 · **called by** labMapField, shoreType
- `terrainHeight` :80 — **calls** abs, carveRegionalRiver, continentalness, fieldSeed, generatorScale, generatorWaterLevel, generatorWorldHeight, noise2, noiseFade, noiseLerp, riverDistance, ruggedness · **reads** cfg, generatorVersion · **called by** cactusAllowed, generateCacti, generateSubchunk, generateTrees, initNewWorld, labMapField, labVolumeField, oled2::gameWorldBegin, resComputeColumnSummary, shoreType, terrainLavaChamber, worldPreloadSpawnArea
- `shoreType` :131 — **calls** abs, beachSuitability, generatorWaterLevel, riverAvailability, riverDistance, terrainHeight · **reads** cfg, generatorVersion · **called by** cactusAllowed, generateSubchunk, labMapField, treeAllowed
- `terrainCave` :153 — **calls** abs, fieldSeed, noise2, noise3, ruggedness · **reads** cfg · **called by** generateSubchunk, labVolumeField
- `terrainName` :160 — **called by** mvNwPreset
- `treeDensity` :161 — **calls** fieldSeed, noise2 · **called by** generateTrees, labMapField
- `treeAllowed` :162 — **calls** climateAt, generatorTreeLimit, generatorWaterLevel, shoreType · **reads** cfg, generatorVersion · **called by** generateTrees
- `generateTrees` :164 — **calls** abs, fieldSeed, hash2d, noiseCell, platformYield, terrainHeight, treeAllowed, treeDensity · **indirect** via generateTrees::get, generateTrees::put
- `cactusAllowed` :202 — **calls** climateAt, generatorCactusLimit, generatorWaterLevel, shoreType, terrainHeight · **reads** cfg · **called by** generateCacti
- `cactusHeightAt` :208 — **calls** fieldSeed, hash2d · **called by** generateCacti, resComputeColumnSummary
- `generateCacti` :216 — **calls** cactusAllowed, cactusHeightAt, fieldSeed, hash2d, noise2, noiseCell, terrainHeight · **reads** cfg · **indirect** via generateCacti::get, generateCacti::put
- `terrainLavaChamber` :245 — **calls** LavaChamber::LavaChamber, fieldSeed, hash2d, noiseCell, terrainHeight · **reads** cfg, generatorVersion · **called by** generateSubchunk, labVolumeField
- `terrainLavaMaterial` :268 — **called by** generateSubchunk, labVolumeField
- `generateSubchunk` :277 — **calls** climateAt, fieldSeed, generatorScale, generatorTreeLimit, generatorWaterLevel, hash2d, noiseCell, platformYield, shoreType, terrainCave, terrainHeight, terrainLavaChamber, terrainLavaMaterial · **reads** cfg, generatorVersion · **indirect** via generateSubchunk::get, generateSubchunk::put, terrainLavaChamber ( base_wx , base_wz , lo , hi ) · **template calls** 6 unresolved · **called by** labChunk, loadSubChunkResultImpl
- `applyWorldPreset` :320 — **calls** validWorldHeight · **reads** cfg · **writes** cfg · **called by** applyMapPreset, labScene, maNwPreset, serviceAdmin, setDefaultConfig

## `firmware/minespclone/src/world/physics.h`

- `engineStepPhysics` :3 — **calls** cloudDriftStep, cosf, floorf, hypotf, shiftWorldRing, sinf, sqrtf, tanf, traceCrosshairRay, update3DChunkStreamingTick, worldGetVoxel, worldSetVoxel, worldShiftLineHi, worldShiftLineLo · **reads** active_world_d, active_world_w, player, stream_budget_index, stream_steps_per_tick, vertical_sweep · **writes** player · **takes address** engineStepPhysics::(lambda at /home/runner/work/Minespclone/Minespclone/tools/../firmware/minespclone/src/core/../world/physics.h:23:19)::operator(), player · **called by** labStepAnalog, updatePlayer

## `firmware/minespclone/src/world/pool.h` · 8 `#if` ranges not taken

- `active_pool_slots` :18 (global) — **read by** 32: broadcastTelemetry, chunkReleaseRecord, evictFarthestSubChunk, evictForLoad, labChunkInspect, labLimitInfo, labLimits, memViewBuild, oled2::gameWorldBegin, poolHalfFree, poolHalfRelease, poolHalfTake, poolRelease, poolReleaseSub, poolResetFree, poolSplitSlots, poolTake, renderLcdWorld, renderOledWorld, renderServerStatsDisplay, resetPoolAndGrid, startWorldFromMenu, streamOrderPrepare, unloadSubChunk, ... (query for all) · **written by** releaseWorldMemoryAfterSave, resetPoolAndGrid, worldAllocationFailed, worldRegrowPoolForSpawn
- `active_cols_xz` :19 (global) — **read by** 42: PlaneScopedCarry::chunkIndex, chunkFailByte, chunkVictimExpire, continueSavedWorld, evictFarthestSubChunk, evictForLoad, getRingColumn, handleCameraCommand, labChunkInspect, labChunkVoxels, labLimitInfo, labLimits, memViewBuild, rebuildRenderYBounds, resCell, resFirstUnknownAt, resNoteEvicted, resNoteFirstUnknown, resShiftEdgeMissing, resSummary, resSummaryCount, resSummaryKeyAt, resSummaryShift, resSummaryStep, ... (query for all) · **written by** resetPoolAndGrid
- `active_sub_y` :20 (global) — **read by** 35: chunkColumnDirty, chunkColumnNonempty, chunkFailByte, chunkFailDropColumn, chunkVictimExpire, evictFarthestSubChunk, evictForLoad, getRingColumn, handleCameraCommand, hsBuildTile, hsEdgeIdentity, labChunkInspect, labChunkVoxels, labLimits, readStoredSubchunk, rebuildRenderYBounds, resCell, resColumnUnknown, resColumnUnknownMask, resFirstUnknownAt, resNoteEvicted, resNoteFirstUnknown, resShiftEdgeMissing, resSummaryKeyAt, ... (query for all) · **written by** resetPoolAndGrid
- `active_world_w` :21 (global) — **read by** engineStepPhysics, handleCameraCommand, initNewWorld, oled2::gameWorldBegin, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderServerStatsDisplay, representative, streamOrderPrepare, sweepColumn, traceRaySpecialized, worldGetVoxel, worldHandleConsoleCommand, worldPlayerProtectionBounds, worldSetVoxel · **written by** resetPoolAndGrid
- `active_world_d` :22 (global) — **read by** engineStepPhysics, handleCameraCommand, initNewWorld, oled2::gameWorldBegin, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderServerStatsDisplay, representative, streamOrderPrepare, sweepColumn, traceRaySpecialized, worldGetVoxel, worldHandleConsoleCommand, worldPlayerProtectionBounds, worldSetVoxel · **written by** resetPoolAndGrid
- `active_world_h` :23 (global) — **read by** 31: PlaneEdgeHistory::empty, PlaneEdgeHistory::rememberEmpty, PlaneScopedCarry::empty, PlaneScopedCarry::rememberEmpty, cloudRayT, handleCameraCommand, initNewWorld, labActiveWorldHeight, labChunkInspect, labLimits, labPlaneTraceSlice, labSweepTraceSlice, loadSubChunkResultImpl, memViewBuild, oled2::gameWorldBegin, planeEdgeRevision, rebuildRenderYBounds, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, renderServerStatsDisplay, renderStripsSpecialized, renderVerticalSweep, representative, ... (query for all) · **written by** resetPoolAndGrid
- `stream_steps_per_tick` :26 (global) — **read by** engineStepPhysics, maEnSteps, mvEnSteps, saveConfig · **written by** loadConfig, maEnSteps
- `stream_retry_per_tick` :27 (global) — **read by** maEnRetry, mvEnRetry, saveConfig, update3DChunkStreamingImpl · **written by** loadConfig, maEnRetry
- `stream_order_view` :30 (global) — **read by** labResFeatures, memViewBuild, mvEnOrder, resReport, saveConfig, update3DChunkStreamingImpl, viewReadConfig · **written by** labResFeatures, loadConfig, viewApplyConfig, worldApplyViewDistance
- `stream_budget_index` :37 (global) — **read by** engineStepPhysics, maEnBudget, mvEnBudget, saveConfig · **written by** loadConfig, maEnBudget
- `stream_budget_cuts` :38 (global) — **read by** update3DChunkStreamingImpl, worldStallReport · **written by** update3DChunkStreamingImpl, worldStallReport
- `subchunk_pool` :40 (global) — **read by** 27: chunkFull, chunkReplaceRecord, labChunkInspect, labChunkVoxels, labCommandRun, labLimits, labPlaneTraceSlice, labSaveScene, labStepAnalog, labSweepTraceSlice, labTraceRay, memViewBuild, oled2::gameWorldBegin, poolHalfBytes, poolReleaseSub, poolTakeFor, rebuildRenderYBounds, releaseWorldMemoryAfterSave, resetPoolAndGrid, saveOneDirtySubChunk, serviceDirtySaveQueue, startWorldFromMenu, stopWorldFromMenu, subchunkStore, ... (query for all) · **written by** chunkReplaceRecord, releaseWorldMemoryAfterSave, resetPoolAndGrid, worldRegrowPoolForSpawn · **address taken by** chunkReplaceRecord
- `allocated_pool_capacity` :41 (global) — **read by** labChunkInspect, memViewBuild, menuPoolCapacity, resetPoolAndGrid, viewLogWorldAllocation · **written by** releaseWorldMemoryAfterSave, resetPoolAndGrid, worldAllocationFailed, worldRegrowPoolForSpawn
- `world_pool_placement` :45 (global) — **read by** resetPoolAndGrid · **written by** worldSetPoolPlacement
- `pool_in_psram` :46 (global) — **read by** resetPoolAndGrid, worldPoolUsesPsram · **written by** releaseWorldMemoryAfterSave, resetPoolAndGrid, worldAllocationFailed, worldRegrowPoolForSpawn
- `world_requested_pool_slots` :47 (global) — **read by** oled2::gameWorldBegin, resetPoolAndGrid, worldRegrowPoolForSpawn · **written by** oled2::gameWorldBegin, worldApplyViewDistance
- `worldPsramFreeBytes` :48 — **called by** resetPoolAndGrid
- `worldPsramLargestBlock` :55 — **called by** resetPoolAndGrid
- `worldPoolUsesPsram` :62 — **reads** pool_in_psram
- `worldSetPoolPlacement` :63 — **writes** world_pool_placement · **called by** worldApplyViewDistance
- `worldNowMs` :74 — **calls** millis · **called by** chunkFailSet, chunkVictimBlock, dirtyBatchEdited, engineRenderViewport, evictFarthestSubChunk, evictForLoad, labDiagnostic, serviceDirtySaveQueue, shiftWorldRingImpl, streamRetryOneFailed, update3DChunkStreaming, update3DChunkStreamingImpl, worldHeapLowWarn, worldPoolDiagRecordEviction, worldPoolDiagRecordLoad, worldPoolRecordPhysicsRequest
- `dirty_batch` :95 (global) — **read by** dirtyBatchEdited, resetPoolAndGrid, saveClearDirty, serviceDirtySaveQueue, worldReleaseWindow · **written by** dirtyBatchEdited, saveClearDirty, serviceDirtySaveQueue
- `dirty_save_debounce_enabled` :96 (global) — **read by** saveClearDirty, serviceDirtySaveQueue, worldSetVoxel
- `dirtyBatchEdited` :97 — **calls** chunkDirty, worldNowMs · **reads** dirty_batch · **writes** dirty_batch · **called by** worldSetVoxel
- `worldFreeHeap` :107 — **calls** platformFreeHeap · **called by** resetPoolAndGrid, tryAllocatePoolBuffer, update3DChunkStreamingImpl, viewDeviceResolution, worldHeapLowWarn, worldPreloadSpawnWithRetry
- `pool_free_words` :141 (global) — **read by** poolRelease, poolResetFree, poolTake · **written by** poolResetFree, poolTake
- `pool_free_count` :142 (global) — **read by** poolFreeCount, poolRelease, poolTake · **written by** poolRelease, poolResetFree, poolTake
- `pool_split_words` :145 (global) — **read by** chunkReplaceRecord, poolHalfFree, poolHalfRelease, poolHalfTake, poolResetFree, poolSplitSlots · **written by** chunkReplaceRecord, poolHalfRelease, poolHalfTake
- `pool_half_used_words` :146 (global) — **read by** chunkReplaceRecord, poolHalfFree, poolHalfRelease, poolHalfTake, poolResetFree · **written by** chunkReplaceRecord, poolHalfRelease, poolHalfTake
- `pool_halves_used` :147 (global) — **read by** chunkReplaceRecord, labChunkInspect, poolFreeHalves, poolHalfRelease, poolHalfTake · **written by** chunkReplaceRecord, poolHalfRelease, poolHalfTake, poolResetFree
- `poolFreeCount` :149 — **reads** pool_free_count · **called by** broadcastTelemetry, chunkTakeRecord, evictFarthestSubChunk, evictForLoad, labChunkInspect, labLimitInfo, loadSubChunkResultImpl, memViewBuild, poolFreeHalves, poolTakeFor, renderLcdWorld, renderOledWorld, renderServerStatsDisplay, update3DChunkStreaming, update3DChunkStreamingImpl, worldCommitGenerated, worldPoolDiagReport, worldPreloadSpawnArea, worldPrintChunksStatus
- `pool_recent_evictions` :160 (global) — **read by** worldPoolDiagRecordEviction, worldPoolDiagRecordLoad, worldPoolDiagReset
- `pool_recent_eviction_next` :161 (global) — **read by** worldPoolDiagRecordEviction · **written by** worldPoolDiagRecordEviction, worldPoolDiagReset
- `pool_diag_loads` :162 (global) — **read by** worldPoolDiagRecordLoad, worldPoolDiagReport · **written by** worldPoolDiagRecordLoad, worldPoolDiagReset
- `pool_diag_evictions` :163 (global) — **read by** worldPoolDiagRecordEviction, worldPoolDiagReport · **written by** worldPoolDiagRecordEviction, worldPoolDiagReset
- `pool_diag_recent_reloads` :164 (global) — **read by** worldPoolDiagRecordLoad, worldPoolDiagReport · **written by** worldPoolDiagRecordLoad, worldPoolDiagReset
- `pool_diag_window_reloads` :165 (global) — **read by** worldPoolDiagRecordLoad, worldPoolDiagReport · **written by** worldPoolDiagRecordLoad, worldPoolDiagResetWindow
- `pool_diag_window_loads` :166 (global) — **read by** worldPoolDiagRecordLoad, worldPoolDiagReport · **written by** worldPoolDiagRecordLoad, worldPoolDiagResetWindow
- `pool_slot_physics_tick` :171 (global) — **read by** poolResetFree, worldPoolSlotRecentlyRequestedByPhysics · **written by** worldPoolRecordPhysicsRequest
- `pool_slot_physics_valid` :172 (global) — **read by** poolRelease, poolResetFree, worldPoolRecordPhysicsRequest, worldPoolSlotRecentlyRequestedByPhysics · **written by** poolRelease, worldPoolRecordPhysicsRequest
- `worldPoolRecordPhysicsRequest` :175 [device,esp8266] — **calls** worldNowMs · **reads** active_pool_slots, pool_slot_physics_valid · **writes** pool_slot_physics_tick, pool_slot_physics_valid · **called by** loadSubChunkResultImpl, worldCommitGenerated
- `worldPoolRecordPhysicsRequest` :175 [lab] — **calls** strcmp, worldNowMs · **reads** active_pool_slots, pool_slot_physics_valid · **writes** pool_slot_physics_tick, pool_slot_physics_valid · **called by** loadSubChunkResultImpl, worldCommitGenerated
- `worldPoolSlotRecentlyRequestedByPhysics` :183 [device,esp8266] — **reads** active_pool_slots, pool_slot_physics_tick, pool_slot_physics_valid · **called by** evictFarthestSubChunk, evictForLoad
- `worldPoolSlotRecentlyRequestedByPhysics` :183 [lab] — **reads** active_pool_slots, pool_slot_physics_tick, pool_slot_physics_valid · **called by** evictFarthestSubChunk, evictForLoad
- `worldPlayerProtectionBounds` :195 — **calls** fabsf, floorf · **reads** active_world_d, active_world_h, active_world_w, player · **called by** evictFarthestSubChunk, evictForLoad, streamOrderPrepare
- `worldSubChunkProtectsPlayer` :214 — **called by** evictFarthestSubChunk, evictForLoad, streamOrderClass
- `worldPoolDiagResetWindow` :229 — **writes** pool_diag_window_loads, pool_diag_window_reloads · **called by** appLoop, worldPoolDiagReport, worldPoolDiagReset
- `worldPoolDiagReset` :233 — **calls** memset, worldPoolDiagResetWindow · **reads** pool_recent_evictions · **writes** pool_diag_evictions, pool_diag_loads, pool_diag_recent_reloads, pool_recent_eviction_next · **called by** resetPoolAndGrid
- `worldPoolDiagRecordLoad` :240 — **calls** worldNowMs · **reads** pool_diag_loads, pool_diag_recent_reloads, pool_diag_window_loads, pool_diag_window_reloads, pool_recent_evictions · **writes** pool_diag_loads, pool_diag_recent_reloads, pool_diag_window_loads, pool_diag_window_reloads · **called by** loadSubChunkResultImpl, worldCommitGenerated
- `worldPoolDiagRecordEviction` :257 — **calls** worldNowMs · **reads** pool_diag_evictions, pool_recent_eviction_next, pool_recent_evictions · **writes** pool_diag_evictions, pool_recent_eviction_next · **called by** evictFarthestSubChunk, evictForLoad
- `world_stall_max_us` :268 (global) — **read by** worldStallNote, worldStallReport · **written by** worldStallNote, worldStallReport
- `world_stall_count` :269 (global) — **read by** worldStallNote, worldStallReport · **written by** worldStallNote, worldStallReport
- `world_stall_total_us` :270 (global) — **read by** worldStallNote, worldStallReport · **written by** worldStallNote, worldStallReport
- `worldStallNote` :272 — **calls** BrowserSerialShim::printf, MockSerial::printf_P, Print::printf_P, logAllowed, platformFreeHeap · **reads** Serial, world_stall_count, world_stall_max_us, world_stall_total_us · **writes** world_stall_count, world_stall_max_us, world_stall_total_us · **called by** evictFarthestSubChunk, evictForLoad, shiftWorldRing, update3DChunkStreaming
- `worldStallReport` :280 — **calls** BrowserSerialShim::printf, MockSerial::printf_P, Print::printf_P, logAllowed · **reads** Serial, stream_budget_cuts, world_stall_count, world_stall_max_us, world_stall_total_us · **writes** stream_budget_cuts, world_stall_count, world_stall_max_us, world_stall_total_us · **called by** worldPoolDiagReport
- `worldPoolDiagReport` :291 — **calls** BrowserSerialShim::printf, MockSerial::printf_P, Print::printf_P, logAllowed, poolFreeCount, resReport, worldPoolDiagResetWindow, worldStallReport, worldStreamStatsReport · **reads** Serial, active_pool_slots, pool_diag_evictions, pool_diag_loads, pool_diag_recent_reloads, pool_diag_window_loads, pool_diag_window_reloads · **called by** appLoop
- `planeSlotRevision` :312 (global) [lab] — **read by** planeEdgeRevision · **written by** chunkBumpRevision, poolTake, subchunkStore
- `planeNextSlotRevision` :313 (global) [lab] — **read by** chunkBumpRevision, poolTake, subchunkStore · **written by** chunkBumpRevision, poolTake, subchunkStore
- `poolTake` :315 — **calls** __builtin_ctz, hsInvalidateSlot · **reads** active_pool_slots, planeNextSlotRevision, pool_free_count, pool_free_words · **writes** planeNextSlotRevision, planeSlotRevision, pool_free_count, pool_free_words · **called by** poolHalfTake, poolTakeFor
- `poolRelease` :330 [device,esp8266] — **reads** active_pool_slots, pool_free_count, pool_free_words, pool_slot_physics_valid · **writes** pool_free_count, pool_slot_physics_valid · **called by** poolHalfRelease, poolReleaseSub, poolTakeFor
- `poolRelease` :330 [lab] — **reads** active_pool_slots, pool_free_count, pool_free_words, pool_slot_physics_valid · **writes** pool_free_count, pool_slot_physics_valid · **called by** poolHalfRelease, poolReleaseSub, poolTakeFor
- `poolSplitSlots` :336 — **calls** __builtin_popcount · **reads** active_pool_slots, pool_split_words · **called by** labChunkInspect, poolFreeHalves
- `poolFreeHalves` :342 — **calls** poolFreeCount, poolSplitSlots · **reads** pool_halves_used · **called by** labChunkInspect, memViewBuild, worldPrintChunksStatus
- `poolHalfFree` :343 — **reads** active_pool_slots, pool_half_used_words, pool_split_words · **called by** chunkTakeRecord, poolTakeFor, update3DChunkStreamingImpl
- `poolHalfTake` :349 — **calls** __builtin_ctz, poolTake · **reads** active_pool_slots, pool_half_used_words, pool_halves_used, pool_split_words · **writes** pool_half_used_words, pool_halves_used, pool_split_words · **called by** chunkTakeRecord, subchunkStore
- `poolHalfRelease` :366 — **calls** poolRelease · **reads** active_pool_slots, pool_half_used_words, pool_halves_used, pool_split_words · **writes** pool_half_used_words, pool_halves_used, pool_split_words · **called by** chunkReleaseRecord, chunkReplaceRecord, poolReleaseSub, subchunkStore
- `poolResetFree` :377 — **calls** hsInvalidateAll, memset · **reads** active_pool_slots, pool_free_words, pool_half_used_words, pool_slot_physics_tick, pool_slot_physics_valid, pool_split_words · **writes** pool_free_count, pool_free_words, pool_halves_used · **called by** releaseWorldMemoryAfterSave, resetPoolAndGrid, worldAllocationFailed
- `world_cols` :388 (global) — **read by** getRingColumn, rebuildRenderYBounds, resetPoolAndGrid, saveFullWorldStateToFlashImpl, saveProgressRefresh · **written by** resetPoolAndGrid, worldInstallWindow, worldReleaseWindow
- `world_fail` :389 (global) — **read by** chunkFailByte, chunkFailResetAll, chunkVictimExpire · **written by** chunkVictimExpire, worldInstallWindow, worldReleaseWindow
- `world_cone` :390 (global) — **read by** streamOrderPrepare · **written by** worldInstallWindow, worldReleaseWindow
- `world_window_memory` :391 (global) — **read by** resetPoolAndGrid, worldInstallWindow, worldReleaseWindow · **written by** worldInstallWindow, worldReleaseWindow
- `world_window_capacity` :392 (global) — **read by** labChunkInspect, memViewBuild, resetPoolAndGrid · **written by** worldInstallWindow, worldReleaseWindow
- `world_window_banks` :393 (global) — **read by** chunkFailResetAll, resetPoolAndGrid, worldInstallWindow · **written by** worldInstallWindow
- `stream_offset_x` :395 (global) — **read by** 25: broadcastTelemetry, cloudFrameSetup, continueSavedWorld, evictFarthestSubChunk, evictForLoad, handleCameraCommand, labChunkInspect, labLimits, loadSubChunkResultImpl, readStoredSubchunk, renderLcdWorld, renderServerStatsDisplay, resNoteShift, resShiftEdgeMissing, resSummaryKey, resSummaryShift, resSummaryStep, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, saveProgressRefresh, shiftWorldRingImpl, unloadSubChunk, verifyPendingSave, worldPreloadSpawnArea, ... (query for all) · **written by** continueSavedWorld, handleCameraCommand, initNewWorld, labLimits, oled2::gameWorldBegin, shiftWorldRingImpl
- `stream_offset_z` :396 (global) — **read by** 25: broadcastTelemetry, cloudFrameSetup, continueSavedWorld, evictFarthestSubChunk, evictForLoad, handleCameraCommand, labChunkInspect, labLimits, loadSubChunkResultImpl, readStoredSubchunk, renderLcdWorld, renderServerStatsDisplay, resNoteShift, resShiftEdgeMissing, resSummaryKey, resSummaryShift, resSummaryStep, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, saveProgressRefresh, shiftWorldRingImpl, unloadSubChunk, verifyPendingSave, worldPreloadSpawnArea, ... (query for all) · **written by** continueSavedWorld, handleCameraCommand, initNewWorld, labLimits, oled2::gameWorldBegin, shiftWorldRingImpl
- `ring_origin_cx` :397 (global) — **read by** chunkFailByte, getRingColumn, resSummary, resSummaryKey, resSummaryShift, serviceDirtySaveQueue, shiftWorldRingImpl · **written by** continueSavedWorld, handleCameraCommand, initNewWorld, labLimits, oled2::gameWorldBegin, shiftWorldRingImpl
- `ring_origin_cz` :398 (global) — **read by** chunkFailByte, getRingColumn, resSummary, resSummaryKey, resSummaryShift, serviceDirtySaveQueue, shiftWorldRingImpl · **written by** continueSavedWorld, handleCameraCommand, initNewWorld, labLimits, oled2::gameWorldBegin, shiftWorldRingImpl
- `world_chunks_frozen` :401 (global) — **read by** labChunkInspect, update3DChunkStreamingImpl, worldPrintChunksStatus · **written by** continueSavedWorld, initNewWorld, oled2::gameWorldBegin, worldHandleConsoleCommand
- `poolHalfBytes` :410 — **reads** subchunk_pool · **called by** binaryHalf, subchunkGetVoxelFull, subchunkStore
- `subchunkGetVoxelFull` :413 — **calls** poolHalfBytes · **called by** subchunkGetVoxel
- `subchunkGetVoxel` :418 — **calls** __builtin_expect, subchunkGetVoxelFull · **called by** chunkVoxel, subchunkMatchesRaw, subchunkUnpack
- `subchunkGetVoxel` :426 — **called by** labChunk, loadSubChunkResultImpl, worldSetVoxel
- `subchunkSetVoxelRaw` :431 — **called by** labChunk, loadSubChunkResultImpl, worldSetVoxel
- `subchunkRebuildPyramid` :437 — **called by** loadSubChunkResultImpl, worldSetVoxel
- `rawVoxelAt` :441 — **called by** binaryStore, chunkMatchesRaw, rawKinds, subchunkMatchesRaw, subchunkRebuildPyramidRaw, subchunkStore, surfacePoolChoose, surfacePoolStore
- `subchunkRebuildPyramidRaw` :447 — **calls** memset, rawVoxelAt · **called by** subchunkStore
- `subchunkUnpack` :464 — **calls** subchunkGetVoxel · **called by** chunkUnpack
- `subchunkMatchesRaw` :472 — **calls** rawVoxelAt, subchunkGetVoxel · **called by** chunkMatchesRaw
- `rawKinds` :477 — **calls** rawVoxelAt · **called by** chunkReplaceRecord, chunkTakeRecord, poolTakeFor, subchunkStore
- `subchunkStore` :491 — **calls** hsInvalidateSlot, memcpy, memset, poolHalfBytes, poolHalfRelease, poolHalfTake, rawKinds, rawVoxelAt, subchunkRebuildPyramidRaw · **reads** planeNextSlotRevision, subchunk_pool · **writes** planeNextSlotRevision, planeSlotRevision · **called by** chunkReplaceRecord, poolTakeFor
- `poolReleaseSub` :524 [device,esp8266] — **calls** poolHalfRelease, poolRelease · **reads** active_pool_slots, subchunk_pool · **called by** chunkReleaseRecord
- `poolReleaseSub` :524 [lab] — **calls** poolHalfRelease, poolRelease · **reads** active_pool_slots, subchunk_pool · **called by** chunkReleaseRecord
- `poolTakeFor` :531 — **calls** poolFreeCount, poolHalfFree, poolRelease, poolTake, rawKinds, subchunkStore · **reads** subchunk_pool · **called by** chunkReplaceRecord, chunkTakeRecord
- `world_binary_pool_enabled` :545 (global) — **read by** labResFeatures, worldHalfCodecEnabled, worldHandleConsoleCommand, worldPrintChunksStatus · **written by** labResFeatures, worldHandleConsoleCommand
- `world_inline_pool_enabled` :546 (global) — **read by** chunkReplaceRecord, chunkTakeRecord, labResFeatures, update3DChunkStreamingImpl, worldHandleConsoleCommand, worldPrintChunksStatus · **written by** labResFeatures, worldHandleConsoleCommand
- `world_surface_cap` :548 (global) — **read by** chunkChooseHalf, worldHalfCodecEnabled, worldHandleConsoleCommand, worldPrintChunksStatus · **written by** worldHandleConsoleCommand
- `worldHalfCodecEnabled` :549 — **reads** world_binary_pool_enabled, world_surface_cap · **called by** chunkReplaceRecord, chunkTakeRecord, update3DChunkStreamingImpl
- `inlineSlabEncode` :553 — **called by** inlineSlabFind
- `inlineSlabVoxel` :556 — **called by** chunkVoxel
- `inlineSlabMask` :559 — **called by** chunkCoarse, chunkVertical, chunkYMask, hddaChunkEmptySize
- `inlineSlabFind` :562 — **calls** inlineSlabEncode · **called by** chunkMatchesRaw, chunkReplaceRecord, chunkTakeRecord
- `chunkWriteInline` :576 — **calls** chunkSetBinaryTag, chunkSlot · **called by** chunkReplaceRecord, chunkTakeRecord
- `binaryStoreFrom` :588 — **calls** memset · **indirect** via binaryStoreFrom::voxelAt · **called by** binaryStore
- `binaryStore` :597 — **calls** binaryStoreFrom, rawVoxelAt · **called by** chunkWriteBinary
- `binaryVoxel` :601 — **calls** __builtin_expect, surfacePoolVoxel · **called by** chunkMatchesRaw, chunkUnpack, chunkVoxel
- `binaryVertical` :606 — **called by** chunkVertical, hddaChunkEmptySize, hsBuildTile
- `chunkHalf` :611 — **calls** chunkBinaryTag, chunkSlot · **called by** chunkBinary, chunkReleaseRecord, chunkReplaceRecord
- `binaryHalf` :614 — **calls** poolHalfBytes · **called by** chunkBinary, chunkWriteBinary
- `chunkBinary` :617 — **calls** binaryHalf, chunkHalf · **called by** chunkCoarse, chunkMatchesRaw, chunkUnpack, chunkVertical, chunkVoxel, chunkYMask, hddaChunkEmptySize, hsBuildTile, worldPrintChunksStatus
- `chunkFull` :620 — **calls** chunkSlot · **reads** subchunk_pool · **called by** chunkCoarse, chunkExtended, chunkMatchesRaw, chunkUnpack, chunkVertical, chunkVoxel, chunkYMask, hddaChunkEmptySize, hsBuildTile
- `chunkVoxel` :623 — **calls** binaryVoxel, chunkBinary, chunkBinaryTag, chunkFull, chunkInline, chunkSlot, inlineSlabVoxel, subchunkGetVoxel · **called by** labChunkVoxels, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn, traceRaySpecialized, worldGetVoxel
- `chunkYMask` :628 — **calls** chunkBinary, chunkBinaryTag, chunkFull, chunkInline, chunkSlot, inlineSlabMask · **called by** hsBuildTile, hsReuseEdge, rebuildRenderYBounds
- `chunkVertical` :632 — **calls** binaryVertical, chunkBinary, chunkBinaryTag, chunkFull, chunkInline, chunkSlot, inlineSlabMask · **called by** sweepOccupancy
- `chunkCoarse` :636 — **calls** chunkBinary, chunkBinaryTag, chunkFull, chunkInline, chunkSlot, inlineSlabMask · **called by** sweepChunkY
- `chunkExtended` :645 — **calls** chunkBinaryTag, chunkFull · **called by** chunkInspectCell
- `chunkUnpack` :648 — **calls** binaryVoxel, chunkBinary, chunkBinaryTag, chunkFull, chunkInline, chunkSlot, memset, subchunkUnpack · **called by** saveOneDirtySubChunk, verifyPendingSave, worldSetVoxel
- `chunkMatchesRaw` :661 — **calls** binaryVoxel, chunkBinary, chunkBinaryTag, chunkFull, chunkInline, chunkSlot, inlineSlabFind, rawVoxelAt, subchunkMatchesRaw · **called by** saveOneDirtySubChunk
- `chunkBumpRevision` :669 [device,esp8266] — **calls** hsInvalidateSlot · **called by** chunkReleaseRecord, chunkReplaceRecord, chunkWriteBinary
- `chunkBumpRevision` :669 [lab] — **calls** hsInvalidateSlot · **reads** planeNextSlotRevision · **writes** planeNextSlotRevision, planeSlotRevision · **called by** chunkReleaseRecord, chunkReplaceRecord, chunkWriteBinary
- `chunkWriteBinary` :677 — **calls** binaryHalf, binaryStore, chunkBumpRevision, chunkSetBinaryTag, chunkSlot, surfacePoolStore · **called by** chunkReplaceRecord, chunkTakeRecord
- `chunkChooseHalf` :684 — **calls** SurfacePoolChoice::SurfacePoolChoice, SurfacePoolChoice::operator=, surfacePoolChoose · **reads** world_surface_cap · **takes address** SurfacePoolChoice::operator= · **called by** chunkReplaceRecord, chunkTakeRecord
- `chunkTakeRecord` :689 — **calls** SurfacePoolChoice::SurfacePoolChoice, chunkChooseHalf, chunkSetBinaryTag, chunkSlot, chunkWriteBinary, chunkWriteInline, inlineSlabFind, poolFreeCount, poolHalfFree, poolHalfTake, poolTakeFor, rawKinds, worldHalfCodecEnabled · **reads** world_inline_pool_enabled · **called by** chunkReplaceRecord, loadSubChunkResultImpl, worldCommitGenerated, worldSetVoxel
- `chunkReleaseRecord` :705 — **calls** chunkBinaryTag, chunkBumpRevision, chunkHalf, chunkInline, chunkSetBinaryTag, chunkSlot, poolHalfRelease, poolReleaseSub · **reads** active_pool_slots · **called by** chunkReplaceRecord, unloadSubChunk, worldSetVoxel
- `chunkReplaceRecord` :713 — **calls** SurfacePoolChoice::SurfacePoolChoice, chunkBinaryTag, chunkBumpRevision, chunkChooseHalf, chunkHalf, chunkReleaseRecord, chunkSetBinaryTag, chunkSlot, chunkTakeRecord, chunkWriteBinary, chunkWriteInline, inlineSlabFind, poolHalfRelease, poolTakeFor, rawKinds, subchunkStore, worldHalfCodecEnabled · **reads** pool_half_used_words, pool_halves_used, pool_split_words, subchunk_pool, world_inline_pool_enabled · **writes** pool_half_used_words, pool_halves_used, pool_split_words, subchunk_pool · **takes address** subchunk_pool · **called by** worldSetVoxel
- `worldRegionCoord` :760 — **called by** loadSubChunkResultImpl, unloadSubChunk, worldCommitGenerated, worldLogRegionAccess, worldSetVoxel
- `getRingColumn` :764 — **reads** active_cols_xz, active_sub_y, ring_origin_cx, ring_origin_cz, world_cols · **called by** 30: chunkInspectCell, evictFarthestSubChunk, evictForLoad, handleCameraCommand, hsBuildTile, hsReuseEdge, labChunkVoxels, loadSubChunkResultImpl, planeEdgeRevision, renderPlaneSweepAoS, renderPlaneSweepSoA, resShiftEdgeMissing, saveColumnIfDirty, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, saveProgressRefresh, saveQueueEdgeColumn, serviceDirtySaveQueue, shiftWorldRingImpl, sweepColumn, traceRaySpecialized, unloadSubChunk, update3DChunkStreamingImpl, verifyPendingSave, ... (query for all)
- `chunkColumnDirty` :773 — **reads** active_sub_y · **called by** evictForLoad, handleCameraCommand, saveColumnIfDirty, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, saveProgressRefresh, saveQueueEdgeColumn, serviceDirtySaveQueue, shiftWorldRingImpl, unloadSubChunk, worldPrintChunksStatus
- `chunkColumnNonempty` :776 — **reads** active_sub_y · **called by** evictFarthestSubChunk, evictForLoad, resTouchColumn

## `firmware/minespclone/src/world/pool_lifecycle.h` · 5 `#if` ranges not taken

- `worldPoolWindowLimit` :7 — **called by** menuPoolCapacity, resetPoolAndGrid, worldPlanViewDistance
- `worldInternalAllocate` :12 — **calls** malloc · **called by** tryAllocatePoolBuffer, worldAllocateWindow
- `tryAllocatePoolBuffer` :19 — **calls** free, worldFreeHeap, worldInternalAllocate · **reads** pool_display_reserve · **called by** resetPoolAndGrid
- `worldWindowBytes` :42 — **calls** worldHeightBanks · **reads** cfg · **called by** labChunkInspect, labLimits, labScene, memViewBuild, resetPoolAndGrid, worldApplyViewDistance, worldPlanViewDistance
- `worldAllocateWindow` :53 — **calls** browserWindowAllocate, worldInternalAllocate · **called by** resetPoolAndGrid
- `worldFreeWindow` :60 — **calls** browserWindowFree · **called by** resetPoolAndGrid, worldInstallWindow, worldReleaseWindow
- `worldInstallWindow` :67 — **calls** resGuardSync, worldFreeWindow, worldHeightBanks · **reads** cfg, window_bitmap_bytes, window_columns, world_window_banks, world_window_memory · **writes** res_col_sum, res_first_unknown, window_bitmap_bytes, window_columns, world_cols, world_cone, world_fail, world_window_banks, world_window_capacity, world_window_memory · **called by** resetPoolAndGrid
- `worldReleaseWindow` :80 — **calls** DirtySaveBatch::operator=, PendingVerify::operator=, resGuardSync, worldFreeWindow · **reads** dirty_batch, pending_verify, world_window_memory · **writes** res_col_sum, res_first_unknown, window_bitmap_bytes, window_columns, world_cols, world_cone, world_fail, world_window_capacity, world_window_memory · **takes address** DirtySaveBatch::operator=, PendingVerify::operator= · **called by** releaseWorldMemoryAfterSave
- `worldApplyViewDistance` :100 — **calls** activeMaxPoolSlots, memset, worldSetPoolPlacement, worldWindowBytes · **reads** res_features, res_first_unknown, window_bitmap_bytes · **writes** cfg, res_features, res_first_unknown_count, stream_order_view, world_requested_pool_slots · **called by** viewPrepareWorld
- `worldPlanViewDistance` :131 — **calls** WorldViewPlan::WorldViewPlan, activeMaxPoolSlots, resGuardBytesFor, worldHeightBanks, worldPoolWindowLimit, worldWindowBytes · **reads** cfg, res_features · **called by** viewDeviceResolution
- `worldAllocationFailed` :156 — **calls** poolResetFree · **reads** subchunk_pool · **writes** active_pool_slots, allocated_pool_capacity, pool_in_psram · **called by** resetPoolAndGrid
- `resetPoolAndGrid` :164 — **calls** 27: ChunkColumn::operator=, DirtySaveBatch::operator=, PendingVerify::operator=, activeMaxPoolSlots, chunkFailResetAll, free, memset, platformFreeHeap, platformLog, platformLogImpl_P, poolResetFree, resGuardSync, resGuardSyncFor, resReset, tryAllocatePoolBuffer, validWorldHeight, worldAllocateWindow, worldAllocationFailed, worldFreeHeap, worldFreeWindow, worldHeightBanks, worldInstallWindow, worldPoolDiagReset, worldPoolWindowLimit, ... (query for all) · **reads** active_cols_xz, active_pool_slots, allocated_pool_capacity, browserPoolSlots, cfg, dirty_batch, pending_verify, pool_display_reserve, pool_in_psram, subchunk_pool, window_columns, world_cols, world_pool_display_reserve_hook, world_pool_placement, world_region_log_seen, world_requested_pool_slots, world_window_banks, world_window_capacity, world_window_memory · **writes** active_cols_xz, active_pool_slots, active_sub_y, active_world_d, active_world_h, active_world_w, allocated_pool_capacity, pool_display_reserve, pool_in_psram, subchunk_pool, world_cols, world_region_log_next · **takes address** ChunkColumn::operator=, DirtySaveBatch::operator=, PendingVerify::operator= · **indirect** via world_pool_display_reserve_hook · **called by** continueSavedWorld, handleCameraCommand, initNewWorld, labLimits, oled2::gameWorldBegin, worldRegrowPoolForSpawn
- `worldRegrowPoolForSpawn` :303 — **calls** free, platformLog, platformLogImpl_P, resetPoolAndGrid · **reads** active_pool_slots, cfg, spawn_preload_pool_short, subchunk_pool, world_pool_release_hook, world_requested_pool_slots · **writes** active_pool_slots, allocated_pool_capacity, pool_in_psram, subchunk_pool · **indirect** via world_pool_release_hook · **called by** worldPreloadSpawnWithRetry
- `worldPreloadSpawnWithRetry` :315 — **calls** platformLog, platformLogImpl_P, worldFreeHeap, worldPreloadSpawnArea, worldRegrowPoolForSpawn · **reads** active_pool_slots, spawn_preload_pool_short · **called by** continueSavedWorld, initNewWorld
- `initNewWorld` :325 — **calls** deleteSavedWorldSlot, floorf, generatorWaterLevel, platformLog, platformLogImpl_P, resetPoolAndGrid, saveFullWorldStateToFlash, terrainHeight, validWorldHeight, worldGetVoxel, worldPreloadSpawnWithRetry · **reads** active_world_d, active_world_h, active_world_w, cfg, fs_ready, generatorVersion, player · **writes** cfg, player, ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z, world_chunks_frozen, world_ignore_stored_regions · **called by** labScene, maNwStart, startWorldFromMenu
- `continueSavedWorld` :379 — **calls** EngineConfig::EngineConfig, EngineConfig::operator=, finishTallMetaRecovery, floorf, platformLog, platformLogImpl_P, readSavedWorldMeta, resetPoolAndGrid, saveConfig, worldPreloadSpawnWithRetry · **reads** active_cols_xz, cfg, generatorVersion, player, stream_offset_x, stream_offset_z, worldSeed · **writes** cfg, generatorVersion, player, ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z, worldSeed, world_chunks_frozen · **takes address** EngineConfig::operator= · **called by** labScene, startWorldFromMenu, stopWorldFromMenu
- `shiftWorldRingImpl` :437 — **calls** __builtin_popcount, chunkColumnDirty, chunkFailDropColumn, getRingColumn, resNoteShift, saveColumnIfDirty, unloadSubChunk, worldNowMs · **reads** active_cols_xz, active_sub_y, res_shift_saves, ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z · **writes** res_shift_saves, ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z · **called by** shiftWorldRing
- `shiftWorldRing` :481 — **calls** platformMicros, shiftWorldRingImpl, worldStallNote · **called by** engineStepPhysics

## `firmware/minespclone/src/world/region.h`

- `regionstore::key` :8 — **called by** labStoredChunk, readStoredSubchunk, saveOneDirtySubChunk, verifyPendingSave
- `regionstore::regionCoord` :9 — **called by** regionstore::path, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk
- `regionstore::worldDir` :12 — **calls** snprintf, snprintf_P · **called by** deleteSavedWorldSlot, saveFullWorldStateToFlashImpl, saveOneDirtySubChunk, saveProgressRefresh, startWorldFromMenu
- `regionstore::path` :13 — **calls** regionstore::regionCoord, snprintf, snprintf_P · **called by** labStoredChunk, readStoredSubchunk, saveOneDirtySubChunk, verifyPendingSave, worldLogRegionAccess
- `regionstore::variant` :17 — **called by** labStoredChunk, regionstore::append, regionstore::baseLookup, regionstore::compact, regionstore::mapFileStatuses, regionstore::scanDetailedImpl, worldLogRegionAccess
- `regionstore::parseRegionPath` :18 — **calls** strcmp, strrchr, strtol · **called by** regionstore::collectDirtyRegionVisitor, regionstore::compact, regionstore::compactWorld, regionstore::countDirtyVisitor, regionstore::nearestDirtyVisitor, saveDiscoveryVisitor, saveMapBuildVisitor
- `regionstore::readRecord` :30 [device,esp8266] — **calls** platformFileRead, regionstore::checksum, regionstore::read32, regionstore::readRecordLength, regionstore::validRecordHeader · **takes address** platformYield · **called by** regionstore::dirtyLookup, regionstore::snapshotLookup, regionstore::snapshotMapStatuses
- `regionstore::readRecord` :30 [lab] — **calls** platformFileRead, regionstore::checksum, regionstore::read32, regionstore::readRecordLength, regionstore::validRecordHeader · **takes address** platformYield · **called by** regionstore::dirtyLookup, regionstore::snapshotLookup, regionstore::snapshotMapStatuses
- `regionstore::decode` :31 — **calls** memset, voxelcodec::decode · **takes address** platformYield · **called by** labStoredChunk, regionstore::compact, regionstore::scanDetailedImpl
- `regionstore::cacheStorage` :49 (global) [lab] — **read by** regionstore::cache
- `regionstore::cache` :53 (global) — **read by** regionstore::findCache, regionstore::indexDirty, regionstore::resizeCache · **written by** regionstore::invalidateCache, regionstore::resizeCache · **address taken by** regionstore::findCache, regionstore::indexDirty
- `regionstore::cacheCapacity` :54 (global) — **read by** regionstore::cacheBytes, regionstore::configuredCache, regionstore::ensureCache, regionstore::findCache, regionstore::indexDirty, regionstore::invalidateCache, regionstore::resizeCache · **written by** regionstore::resizeCache
- `regionstore::cacheReuse` :56 (global) — **read by** regionstore::configuredCache, regionstore::indexDirty · **written by** regionstore::resizeCache
- `regionstore::cacheBytes` :57 — **reads** regionstore::cacheCapacity · **called by** broadcastTelemetry, memViewBuild, menuLogSelectionHint, regionstore::resizeCache, serviceAdmin
- `regionstore::resizeCache` :59 — **calls** memset, regionstore::cacheBytes · **reads** regionstore::cache, regionstore::cacheCapacity · **writes** regionstore::cache, regionstore::cacheCapacity, regionstore::cacheReuse · **called by** loadConfig, maEnCache, regionstore::ensureCache, serviceAdmin
- `regionstore::ensureCache` :70 — **calls** regionstore::resizeCache · **reads** regionstore::cacheCapacity · **called by** regionstore::indexDirty
- `regionstore::configuredCache` :71 — **reads** regionstore::cacheCapacity, regionstore::cacheReuse · **called by** maEnCache, menuLogSelectionHint, mvEnCache, saveConfig, serviceAdmin
- `regionstore::cacheStats` :72 (global) — **read by** broadcastTelemetry, regionstore::indexDirty, regionstore::scanDetailed, regionstore::segment::tail · **written by** regionstore::indexDirty, regionstore::scanDetailed, regionstore::segment::tail
- `regionstore::clockAge` :73 (global) — **read by** regionstore::indexDirty · **written by** regionstore::indexDirty
- `regionstore::samePath` :74 — **called by** regionstore::findCache
- `regionstore::invalidateCache` :75 — **reads** regionstore::cacheCapacity · **writes** regionstore::cache · **called by** deleteSavedWorldSlot, regionstore::indexDirty
- `regionstore::findCache` :76 — **calls** regionstore::samePath · **reads** regionstore::cache, regionstore::cacheCapacity · **takes address** regionstore::cache · **called by** regionstore::indexDirty, regionstore::invalidatePath, regionstore::scanDetailedImpl
- `regionstore::invalidatePath` :77 — **calls** regionstore::findCache · **called by** regionstore::compact
- `regionstore::regionReadScratch` :84 (global) — **read by** regionstore::indexDirty, regionstore::segment::checkpoint, regionstore::segment::prepareAppend, regionstore::segment::tail, regionstore::segment::writeCheckpoint, regionstore::snapshotMapStatuses
- `regionstore::regionReadScratchBusy` :85 (global) — **read by** regionstore::indexDirty, regionstore::segment::prepareAppend, regionstore::snapshotMapStatuses
- `regionstore::RegionScratchLock::RegionScratchLock` :90 — **called by** regionstore::indexDirty, regionstore::segment::prepareAppend, regionstore::snapshotMapStatuses
- `regionstore::RegionScratchLock::~RegionScratchLock` :91 — no calls or globals
- `regionstore::compactWorkspaceBusy` :109 (global) — **read by** regionstore::CompactWorkspaceLease::CompactWorkspaceLease · **written by** regionstore::CompactWorkspaceLease::CompactWorkspaceLease, regionstore::CompactWorkspaceLease::~CompactWorkspaceLease
- `regionstore::CompactWorkspaceLease::CompactWorkspaceLease` :113 — **calls** malloc · **reads** regionstore::compactWorkspaceBusy · **writes** regionstore::compactWorkspaceBusy · **called by** regionstore::compact
- `regionstore::CompactWorkspaceLease::~CompactWorkspaceLease` :119 — **calls** free · **writes** regionstore::compactWorkspaceBusy
- `regionstore::CompactWorkspaceLease::acquired` :122 — **called by** regionstore::compact
- `regionstore::indexDirty` :126 — **calls** File::operator bool, File::operator=, PlatformFile::operator bool, PlatformFile::operator=, memset, platformExists, platformFileClose, platformFileRead, platformFileSize, platformOpen, platformYield, regionstore::RegionScratchLock::RegionScratchLock, regionstore::checksum, regionstore::ensureCache, regionstore::findCache, regionstore::invalidateCache, regionstore::read32, regionstore::readRecordLength, regionstore::segment::magicPrefix, regionstore::segment::rebuild, regionstore::validRecordHeader, strncpy · **reads** regionstore::cache, regionstore::cacheCapacity, regionstore::cacheReuse, regionstore::cacheStats, regionstore::clockAge, regionstore::regionReadScratch, regionstore::regionReadScratchBusy · **writes** regionstore::cacheStats, regionstore::clockAge · **takes address** File::operator=, PlatformFile::operator=, platformYield, regionstore::cache · **indirect** via platformOpen ( p , "r" ) · **called by** regionstore::append, regionstore::dirtyLookup, regionstore::mapFileStatuses
- `regionstore::dirtyLookup` :166 — **calls** File::operator bool, PlatformFile::operator bool, platformFileClose, platformFileSeek, platformOpen, regionstore::indexDirty, regionstore::readRecord · **indirect** via platformOpen ( p , "r" ) · **called by** regionstore::latest, regionstore::scanDetailedImpl
- `regionstore::snapshotLookup` :173 — **calls** File::operator bool, PlatformFile::operator bool, platformExists, platformFileClose, platformFileRead, platformFileSeek, platformFileSize, platformOpen, regionstore::read32, regionstore::readRecord · **indirect** via platformOpen ( p , "r" ) · **called by** regionstore::baseLookup, regionstore::compact, regionstore::scanDetailedImpl
- `regionstore::tallPath` :174 — **called by** regionstore::baseLookup, regionstore::scanDetailedImpl
- `regionstore::baseLookup` :175 — **calls** platformExists, regionstore::snapshotLookup, regionstore::tallPath, regionstore::variant · **called by** regionstore::latest
- `regionstore::scanDetailedImpl` :181 — **calls** platformExists, regionstore::Record::Record, regionstore::decode, regionstore::dirtyLookup, regionstore::findCache, regionstore::snapshotLookup, regionstore::tallPath, regionstore::variant · **called by** regionstore::scanDetailed, regionstore::scanImpl
- `regionstore::scanImpl` :203 — **calls** regionstore::scanDetailedImpl
- `regionstore::scanDetailed` :204 — **calls** platformMicros, regionstore::scanDetailedImpl · **reads** regionstore::cacheStats · **writes** regionstore::cacheStats · **called by** readStoredSubchunk, regionstore::scan, saveOneDirtySubChunk, verifyPendingSave
- `regionstore::scan` :208 — **calls** regionstore::scanDetailed · **called by** labStorageTest
- `regionstore::snapshotMapStatuses` :211 — **calls** File::operator bool, PlatformFile::operator bool, memset, platformExists, platformFileClose, platformFileRead, platformFileSeek, platformFileSize, platformOpen, platformYield, regionstore::RegionScratchLock::RegionScratchLock, regionstore::read32, regionstore::readRecord · **reads** regionstore::regionReadScratch, regionstore::regionReadScratchBusy · **indirect** via platformOpen ( p , "r" ) · **called by** regionstore::mapFileStatuses
- `regionstore::mapFileStatuses` :227 — **calls** memset, platformExists, regionstore::indexDirty, regionstore::snapshotMapStatuses, regionstore::variant · **called by** regionstore::mapRecordStatus, saveMapBuildVisitor, saveMapPaintRegionRecords
- `regionstore::mapRecordStatus` :240 — **calls** regionstore::mapFileStatuses
- `regionstore::lastCompactDeferred` :246 (global) — **read by** regionstore::compactWorld · **written by** regionstore::compact
- `regionstore::lastCompactNeedBytes` :247 (global) — **read by** regionstore::compact, saveFullWorldStateToFlashImpl · **written by** regionstore::compact
- `regionstore::lastAppendFail` :252 (global) — **read by** saveOneDirtySubChunk · **written by** regionstore::append
- `regionstore::appendFailName` :253 — **called by** saveOneDirtySubChunk
- `regionstore::append` :258 — **calls** File::operator bool, MinespcloneDiag::setStorageContext, PlatformFile::operator bool, platformFileClose, platformFileSize, platformFileTruncate, platformFileWrite, platformFinishWrite, platformOpen, platformYield, regionstore::Record::Record, regionstore::encodeRecord, regionstore::indexDirty, regionstore::segment::prepareAppend, regionstore::variant · **writes** regionstore::lastAppendFail · **takes address** platformYield · **indirect** via platformOpen ( d , "a" ), platformOpen ( d , "r+" ) · **called by** labStorageTest, saveOneDirtySubChunk
- `regionstore::latest` :288 — **calls** regionstore::baseLookup, regionstore::dirtyLookup · **called by** labStoredChunk, regionstore::compact
- `regionstore::compactColumnMaskFromTable` :289 — **calls** regionstore::read32 · **called by** regionstore::compact
- `regionstore::compact` :300 — **calls** 32: File::operator bool, MinespcloneDiag::ContStackProbeScope::ContStackProbeScope, MinespcloneDiag::ContStackProbeScope::complete, MinespcloneDiag::ContStackProbeScope::measuresStack, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::setStorageContext, MockEsp::getFreeContStack, MockEsp::resetFreeContStack, NosdkESP::getFreeContStack, NosdkESP::resetFreeContStack, PlatformFile::operator bool, flashguard::freeBytes, flashguard::probe, memset, platformExists, platformFileWrite, platformFinishWrite, platformOpen, platformRemove, platformRename, platformYield, regionstore::CompactWorkspaceLease::CompactWorkspaceLease, regionstore::CompactWorkspaceLease::acquired, regionstore::compactColumnMaskFromTable, ... (query for all) · **reads** ESP, regionstore::lastCompactNeedBytes · **writes** regionstore::lastCompactDeferred, regionstore::lastCompactNeedBytes · **indirect** via platformOpen ( w . temp , "w" ), regionstore::compact::progress · **called by** labStorageTest, regionstore::compactOneRegion
- `regionstore::countDirtyVisitor` :378 — **calls** regionstore::parseRegionPath
- `regionstore::dirtyRegionCount` :381 — **calls** platformVisitRegionFiles · **takes address** regionstore::countDirtyVisitor · **called by** regionstore::compactWorld, saveFullWorldStateToFlashImpl
- `regionstore::nearestDirtyVisitor` :383 — **calls** memcpy, regionstore::parseRegionPath, strcmp, strlen, textCopy
- `regionstore::nextDirtyNearest` :391 — **calls** platformVisitRegionFiles, strcpy, strlen · **takes address** regionstore::nearestDirtyVisitor · **called by** regionstore::compactWorld
- `regionstore::regionDistanceSquared` :399 — **called by** regionstore::collectDirtyRegionVisitor
- `regionstore::dirtyRegionLess` :405 — **called by** regionstore::dirtyRegionSiftDown
- `regionstore::dirtyRegionSiftDown` :411 — **calls** regionstore::DirtyRegionRef::DirtyRegionRef, regionstore::DirtyRegionRef::operator=, regionstore::dirtyRegionLess · **takes address** regionstore::DirtyRegionRef::operator= · **called by** regionstore::sortDirtyRegionRefs
- `regionstore::sortDirtyRegionRefs` :419 — **calls** regionstore::DirtyRegionRef::DirtyRegionRef, regionstore::DirtyRegionRef::operator=, regionstore::dirtyRegionSiftDown · **takes address** regionstore::DirtyRegionRef::operator= · **called by** regionstore::compactWorld
- `regionstore::collectDirtyRegionVisitor` :427 — **calls** regionstore::parseRegionPath, regionstore::regionDistanceSquared
- `regionstore::compactOneRegion` :433 — **calls** MinespcloneDiag::ContStackProbeScope::ContStackProbeScope, MinespcloneDiag::ContStackProbeScope::complete, MinespcloneDiag::ContStackProbeScope::measuresStack, MinespcloneDiag::recordContStackProbe, MockEsp::getFreeContStack, MockEsp::resetFreeContStack, NosdkESP::getFreeContStack, NosdkESP::resetFreeContStack, platformYield, regionstore::compact, snprintf, snprintf_P · **reads** ESP · **indirect** via regionstore::compactOneRegion::progress · **called by** regionstore::compactWorld
- `regionstore::compactWorld` :447 — **calls** MinespcloneDiag::ContStackProbeScope::ContStackProbeScope, MinespcloneDiag::ContStackProbeScope::complete, MinespcloneDiag::ContStackProbeScope::measuresStack, MinespcloneDiag::recordContStackProbe, MockEsp::getFreeContStack, MockEsp::resetFreeContStack, NosdkESP::getFreeContStack, NosdkESP::resetFreeContStack, free, malloc, platformFreeHeap, platformVisitRegionFiles, regionstore::compactOneRegion, regionstore::dirtyRegionCount, regionstore::nextDirtyNearest, regionstore::parseRegionPath, regionstore::sortDirtyRegionRefs · **reads** ESP, regionstore::lastCompactDeferred · **takes address** regionstore::collectDirtyRegionVisitor · **indirect** via regionstore::compactWorld::shouldStop · **called by** saveFullWorldStateToFlashImpl

## `firmware/minespclone/src/world/region_segment.h`

- `regionstore::segment::crc` :8 — **called by** regionstore::segment::checkpoint, regionstore::segment::writeCheckpoint
- `regionstore::segment::magicPrefix` :13 — **calls** memcmp · **called by** regionstore::indexDirty, regionstore::segment::checkpoint
- `regionstore::segment::widthFor` :17 — **called by** regionstore::segment::makePayload
- `regionstore::segment::makePayload` :18 — **calls** memset, regionstore::put32, regionstore::segment::widthFor · **called by** regionstore::segment::prepareAppend, regionstore::segment::writeCheckpoint
- `regionstore::segment::restorePayload` :39 — **calls** memset, regionstore::read32 · **called by** regionstore::segment::checkpoint
- `regionstore::segment::writeCheckpoint` :57 [device,esp8266] — **calls** platformFileWrite, regionstore::put32, regionstore::segment::crc, regionstore::segment::makePayload · **reads** regionstore::regionReadScratch · **called by** regionstore::segment::prepareAppend
- `regionstore::segment::writeCheckpoint` :57 [lab] — **calls** platformFileWrite, regionstore::put32, regionstore::segment::crc, regionstore::segment::makePayload · **reads** regionstore::regionReadScratch · **called by** regionstore::segment::prepareAppend
- `regionstore::segment::OpenRead::OpenRead` :71 — **calls** platformOpen · **indirect** via platformOpen ( p , "r" ) · **called by** regionstore::segment::rebuild
- `regionstore::segment::OpenRead::~OpenRead` :72 — **calls** File::operator bool, PlatformFile::operator bool, platformFileClose
- `regionstore::segment::checkpoint` :74 — **calls** File::operator bool, PlatformFile::operator bool, platformFileRead, platformFileSeek, regionstore::read32, regionstore::segment::crc, regionstore::segment::magicPrefix, regionstore::segment::restorePayload · **reads** regionstore::regionReadScratch · **called by** regionstore::segment::rebuild
- `regionstore::segment::tail` :93 — **calls** platformFileRead, platformYield, regionstore::checksum, regionstore::read32, regionstore::readRecordLength, regionstore::validRecordHeader · **reads** regionstore::cacheStats, regionstore::regionReadScratch · **writes** regionstore::cacheStats · **takes address** platformYield · **called by** regionstore::segment::rebuild
- `regionstore::segment::rebuild` :123 — **calls** regionstore::segment::OpenRead::OpenRead, regionstore::segment::checkpoint, regionstore::segment::tail · **called by** regionstore::indexDirty
- `regionstore::segment::prepareAppend` :147 [device,esp8266] — **calls** platformFileWrite, regionstore::RegionScratchLock::RegionScratchLock, regionstore::segment::makePayload, regionstore::segment::writeCheckpoint · **reads** regionstore::regionReadScratch, regionstore::regionReadScratchBusy · **called by** regionstore::append
- `regionstore::segment::prepareAppend` :147 [lab] — **calls** memset, platformFileWrite, regionstore::RegionScratchLock::RegionScratchLock, regionstore::segment::makePayload, regionstore::segment::writeCheckpoint · **reads** regionstore::regionReadScratch, regionstore::regionReadScratchBusy · **called by** regionstore::append

## `firmware/minespclone/src/world/residency.h` · 4 `#if` ranges not taken

- `res_metrics` :41 (global) — **read by** memViewBuild, resAddHoles, resFrameEnd, resNoteHole, resNoteShift, resReport, resReset, resShiftEdgeMissing, resStreamTickEnd · **written by** resAddHoles, resFrameBegin, resNoteHole, resReset
- `res_touched` :43 (global) — **read by** memViewBuild, resFrameBegin, resFrameEnd, resReset, resTouchSlot, resTouchedCount · **written by** resTouchSlot
- `res_seen` :51 (global) — **read by** resFrameEnd, resReset, resSeenTurn, resSlotLoaded, resSlotSeen · **written by** resSlotLoaded
- `res_fresh` :57 (global) — **read by** resSeenTurn, resSlotFresh, resSlotLoaded · **written by** resGuardSyncFor, resSlotLoaded
- `res_seen_cur` :58 (global) — **read by** resFrameEnd, resSeenTurn, resSlotLoaded · **written by** resReset, resSeenTurn
- `res_seen_frames` :58 (global) — **read by** resFrameEnd · **written by** resFrameEnd, resReset, resSeenTurn
- `res_seen_turn_ms` :59 (global) — **read by** resFrameEnd, resStreamTickEnd · **written by** resReset, resSeenTurn
- `resSeenTurn` :60 — **calls** memset · **reads** res_fresh, res_seen, res_seen_cur · **writes** res_seen_cur, res_seen_frames, res_seen_turn_ms · **called by** resFrameEnd, resStreamTickEnd
- `window_bitmap_bytes` :76 (global) — **read by** resEvictedTick, resFrameBegin, resFrameEnd, resGuardSync, resNoteShift, resReset, worldApplyViewDistance, worldInstallWindow · **written by** worldInstallWindow, worldReleaseWindow
- `window_columns` :76 (global) — **read by** chunkFailResetAll, resReset, resSummaryStep, resetPoolAndGrid, streamOrderPrepare, worldInstallWindow · **written by** worldInstallWindow, worldReleaseWindow
- `res_evicted` :77 (global) — **read by** resEvictedLately, resEvictedTick, resNoteEvicted, resNoteShift · **written by** resGuardSyncFor, resNoteEvicted
- `res_evicted_cur` :78 (global) — **read by** resEvictedTick, resNoteEvicted · **written by** resEvictedTick, resGuardSyncFor, resReset
- `res_evicted_turn_ms` :79 (global) — **read by** resEvictedTick · **written by** resEvictedTick, resReset
- `resCell` :80 — **reads** active_cols_xz, active_sub_y · **called by** resEvictedLately, resNoteEvicted
- `resEvictedTick` :82 — **calls** memset, resGuardSync · **reads** res_evicted, res_evicted_cur, res_evicted_turn_ms, window_bitmap_bytes · **writes** res_evicted_cur, res_evicted_turn_ms · **called by** update3DChunkStreamingImpl
- `resNoteEvicted` :91 — **calls** resCell · **reads** active_cols_xz, active_sub_y, res_evicted, res_evicted_cur · **writes** res_evicted · **called by** evictFarthestSubChunk, evictForLoad
- `resEvictedLately` :97 — **calls** resCell · **reads** res_evicted · **called by** update3DChunkStreamingImpl
- `res_evict_dirty` :103 (global) — **read by** evictForLoad, resReport · **written by** evictForLoad, resReset
- `res_evict_seen` :103 (global) — **read by** evictForLoad, resReport · **written by** evictForLoad, resReset
- `res_evict_unseen` :103 (global) — **read by** evictForLoad, resReport · **written by** evictForLoad, resReset
- `res_edge_presaves` :105 (global) — **read by** resReport, serviceDirtySaveQueue · **written by** resReset, serviceDirtySaveQueue
- `res_shift_saves` :105 (global) — **read by** resReport, shiftWorldRingImpl · **written by** resReset, shiftWorldRingImpl
- `unknown_fog` :108 (global) — **read by** labResFeatures, maRnUnknown, mvRnUnknown, rebuildRenderYBounds, renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, resReport, saveConfig, sweepColumn, traceRaySpecialized · **written by** labResFeatures, loadConfig, maRnUnknown
- `res_features` :125 (global) — **read by** evictForLoad, labResFeatures, loadConfig, loadSubChunkResultImpl, menuResFeatureFlip, menuResFeatureVal, resGuardSyncFor, saveConfig, serviceDirtySaveQueue, streamOrderClass, streamOrderPrepare, update3DChunkStreamingImpl, viewApplyConfig, viewReadConfig, worldApplyViewDistance, worldPlanViewDistance · **written by** labResFeatures, loadConfig, menuResFeatureFlip, viewApplyConfig, worldApplyViewDistance
- `res_guard_memory` :130 (global) — **read by** resGuardSyncFor, resReset · **written by** resGuardSyncFor
- `res_guard_bytes` :131 (global) — **read by** labChunkInspect, memViewBuild, resGuardSyncFor, resReset · **written by** resGuardSyncFor
- `res_guard_failed` :132 (global) — **read by** resGuardSyncFor · **written by** resGuardSyncFor
- `resGuardBytesFor` :133 — **called by** resGuardSyncFor, worldPlanViewDistance
- `resGuardAllocate` :144 — **calls** browserGuardAllocate · **called by** resGuardSyncFor
- `resGuardFree` :145 — **calls** browserGuardFree · **called by** resGuardSyncFor
- `resGuardSyncFor` :147 — **calls** memset, platformLog, platformLogImpl_P, resGuardAllocate, resGuardBytesFor, resGuardFree · **reads** res_features, res_guard_bytes, res_guard_failed, res_guard_memory · **writes** res_evicted, res_evicted_cur, res_fresh, res_guard_bytes, res_guard_failed, res_guard_memory · **called by** resGuardSync, resetPoolAndGrid
- `resGuardSync` :169 — **calls** resGuardSyncFor · **reads** window_bitmap_bytes · **called by** menuResFeatureFlip, resEvictedTick, resetPoolAndGrid, worldInstallWindow, worldReleaseWindow
- `res_first_unknown` :173 (global) — **read by** memViewBuild, resFirstUnknownAt, resFrameBegin, resFrameEnd, resNoteFirstUnknown, resNoteShift, resReset, worldApplyViewDistance · **written by** resNoteFirstUnknown, worldInstallWindow, worldReleaseWindow
- `res_first_unknown_count` :175 (global) — **read by** memViewBuild, resReport · **written by** resFrameEnd, resNoteShift, resReset, worldApplyViewDistance
- `res_col_sum` :181 (global) — **read by** memViewBuild, resReset, resSummary, resSummaryCount, resSummaryStep · **written by** worldInstallWindow, worldReleaseWindow
- `res_sum_key` :182 (global) — **read by** memViewBuild, resPredictEmpty, resSummaryShift, resSummaryStep, streamOrderPrepare · **written by** resReset, resSummaryShift, resSummaryStep
- `res_predicted` :183 (global) — **read by** loadSubChunkResultImpl, memViewBuild, resReport · **written by** loadSubChunkResultImpl, resReset
- `res_class_loads` :190 (global) — **read by** memViewBuild, resReport, resReset, update3DChunkStreamingImpl · **written by** update3DChunkStreamingImpl
- `resColumnUnknown` :197 — **calls** chunkSubChunkResidency · **reads** active_sub_y · **called by** hsBuildTile, hsEdgeIdentity, planeEdgeRevision, renderPlaneSweepAoS, renderPlaneSweepSoA, resColumnUnknownMask, resShiftEdgeMissing, sweepUnknown, traceRaySpecialized
- `resColumnUnknownMask` :201 — **calls** resColumnUnknown · **reads** active_sub_y
- `resNoteFirstUnknown` :206 — **reads** active_cols_xz, active_sub_y, res_first_unknown · **writes** res_first_unknown · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA, sweepColumn, traceRaySpecialized
- `resFirstUnknownAt` :210 — **reads** active_cols_xz, active_sub_y, res_first_unknown · **called by** chunkInspectCell, streamOrderClass
- `resTouchSlot` :214 [device,esp8266] — **reads** res_touched · **writes** res_touched · **called by** hsBuildTile, hsReuseEdge, renderPlaneSweepAoS, renderPlaneSweepSoA, resTouchColumn, traceRaySpecialized
- `resTouchSlot` :214 [lab] — **reads** res_touched · **writes** res_touched · **called by** hsBuildTile, hsReuseEdge, planeEdgeRevision, renderPlaneSweepAoS, renderPlaneSweepSoA, resTouchColumn, traceRaySpecialized
- `resSlotSeen` :217 [device,esp8266] — **reads** res_seen · **called by** evictForLoad
- `resSlotSeen` :217 [lab] — **reads** res_seen · **called by** evictForLoad
- `resSlotLoaded` :220 [device,esp8266] — **reads** res_fresh, res_seen, res_seen_cur · **writes** res_fresh, res_seen · **called by** loadSubChunkResultImpl, worldCommitGenerated
- `resSlotLoaded` :220 [lab] — **reads** res_fresh, res_seen, res_seen_cur · **writes** res_fresh, res_seen · **called by** loadSubChunkResultImpl, worldCommitGenerated
- `resSlotFresh` :226 [device,esp8266] — **reads** res_fresh · **called by** evictForLoad
- `resSlotFresh` :226 [lab] — **reads** res_fresh · **called by** evictForLoad
- `resNoteHole` :230 — **reads** res_metrics · **writes** res_metrics · **called by** sweepColumn, traceRaySpecialized
- `resAddHoles` :235 — **reads** res_metrics · **writes** res_metrics · **called by** renderHorizontalSweep, renderPlaneSweepAoS, renderPlaneSweepSoA
- `resTouchColumn` :244 — **calls** __builtin_ctz, chunkColumnNonempty, chunkInline, chunkSlot, resTouchSlot · **called by** sweepColumn
- `resFrameBegin` :250 — **calls** memset · **reads** res_first_unknown, res_touched, window_bitmap_bytes · **writes** res_metrics · **called by** engineRenderViewport, labDiagnostic
- `resTouchedCount` :258 — **calls** __builtin_popcount · **reads** res_touched · **called by** resFrameEnd
- `resFrameEnd` :264 — **calls** __builtin_popcount, resSeenTurn, resTouchedCount · **reads** player, res_first_unknown, res_metrics, res_seen, res_seen_cur, res_seen_frames, res_seen_turn_ms, res_touched, window_bitmap_bytes · **writes** res_first_unknown_count, res_seen_frames · **called by** engineRenderViewport, labDiagnostic
- `resShiftEdgeMissing` :308 — **calls** getRingColumn, resColumnUnknown · **reads** active_cols_xz, active_sub_y, res_metrics, stream_offset_x, stream_offset_z · **called by** resStreamTickEnd
- `resStreamTickEnd` :322 — **calls** resSeenTurn, resShiftEdgeMissing · **reads** res_metrics, res_seen_turn_ms · **called by** update3DChunkStreaming
- `resNoteShift` :343 — **calls** memset, resSummaryShift · **reads** res_evicted, res_first_unknown, res_metrics, stream_offset_x, stream_offset_z, window_bitmap_bytes · **writes** res_first_unknown_count · **called by** shiftWorldRingImpl
- `resReset` :360 — **calls** ResidencyMetrics::operator=, memset · **reads** player, res_class_loads, res_col_sum, res_first_unknown, res_guard_bytes, res_guard_memory, res_metrics, res_seen, res_touched, window_bitmap_bytes, window_columns · **writes** res_edge_presaves, res_evict_dirty, res_evict_seen, res_evict_unseen, res_evicted_cur, res_evicted_turn_ms, res_first_unknown_count, res_metrics, res_predicted, res_seen_cur, res_seen_frames, res_seen_turn_ms, res_shift_saves, res_sum_key · **takes address** ResidencyMetrics::operator= · **called by** resetPoolAndGrid
- `resReport` :377 — **calls** BrowserSerialShim::printf, MockSerial::printf_P, Print::printf_P, logAllowed, resSummaryCount · **reads** Serial, res_class_loads, res_edge_presaves, res_evict_dirty, res_evict_seen, res_evict_unseen, res_first_unknown_count, res_metrics, res_predicted, res_shift_saves, stream_order_view, unknown_fog · **called by** worldPoolDiagReport, worldPrintChunksStatus
- `resSummary` :403 — **reads** active_cols_xz, res_col_sum, ring_origin_cx, ring_origin_cz · **called by** resPredictEmpty, resSummaryCount, resSummaryShift, resSummaryStep, streamOrderClass, worldPreloadSpawnArea
- `resSummaryKeyAt` :410 — **reads** active_cols_xz, active_sub_y, active_world_h, cfg, generatorVersion, worldSeed · **called by** resSummaryKey, resSummaryShift
- `resSummaryKey` :419 — **calls** resSummaryKeyAt · **reads** ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z · **called by** resPredictEmpty, resSummaryShift, resSummaryStep, streamOrderPrepare
- `resComputeColumnSummary` :424 — **calls** cactusHeightAt, fieldSeed, generatorCactusLimit, generatorTreeLimit, generatorWaterLevel, generatorWorldHeight, hash2d, noiseCell, terrainHeight · **reads** cfg, generatorVersion · **indirect** via ResColumnSummary { ( uint8_t ) low , ( uint8_t ) top } · **called by** resSummaryStep
- `resSummaryCount` :466 — **calls** resSummary · **reads** active_cols_xz, res_col_sum · **called by** memViewBuild, resReport
- `resSummaryStep` :475 — **calls** ResColumnSummary::operator=, memset, resComputeColumnSummary, resSummary, resSummaryKey · **reads** active_cols_xz, res_col_sum, res_sum_key, stream_offset_x, stream_offset_z, window_columns · **writes** res_sum_key · **takes address** ResColumnSummary::operator= · **called by** update3DChunkStreamingImpl, worldPreloadSpawnArea
- `resSummaryShift` :489 — **calls** resSummary, resSummaryKey, resSummaryKeyAt · **reads** active_cols_xz, res_sum_key, ring_origin_cx, ring_origin_cz, stream_offset_x, stream_offset_z · **writes** res_sum_key · **called by** resNoteShift
- `resPredictEmpty` :503 — **calls** resSummary, resSummaryKey · **reads** res_sum_key · **called by** loadSubChunkResultImpl

## `firmware/minespclone/src/world/save_map.h`

- `saveMapCeilDiv` :25 [lab] — **called by** saveMapLayout
- `saveMapCeilDiv` :25 [device,esp8266] — **called by** saveMapLayout
- `saveMapLayout` :29 — **calls** SaveMapLayout::SaveMapLayout, saveMapCeilDiv · **called by** saveFullWorldStateToFlashImpl
- `saveMapClear` :46 — no calls or globals
- `saveMapGet` :50 — **called by** saveMapNextDiffRun
- `saveMapSet` :59 — **called by** saveMapPaintChunkColumn
- `saveMapNextDiffRun` :77 — **calls** saveMapGet
- `saveMapChunkColumnRect` :97 — **called by** saveMapPaintChunkColumn, saveProgressPaintChunkColumn
- `saveMapPaintChunkColumn` :117 — **calls** saveMapChunkColumnRect, saveMapSet · **indirect** via saveMapChunkColumnRect ( m , gx , gz )

## `firmware/minespclone/src/world/storage.h` · 3 `#if` ranges not taken

- `getMetaFilePath` :17 — **calls** snprintf, snprintf_P · **called by** finishTallMetaRecovery, readSavedWorldMeta, refreshSavedWorldFlag, saveFullWorldStateToFlashImpl, writeSavedWorldMetaAtomic
- `refreshSavedWorldFlag` :21 — **calls** getMetaFilePath, platformExists · **reads** cfg, fs_ready · **writes** saved_world_exists · **called by** appSetup, maNwHeight, maPlaySlot, menuEnterPage, menuLogSelectionHint, startWorldFromMenu
- `pending_verify` :36 (global) — **read by** resetPoolAndGrid, serviceDirtySaveQueue, verifyPendingSave, worldReleaseWindow · **written by** saveOneDirtySubChunk, serviceDirtySaveQueue, verifyPendingSave
- `saveBytesChecksum` :40 — **called by** saveOneDirtySubChunk, verifyPendingSave
- `save_backoff_until_ms` :50 (global) — **read by** saveOneDirtySubChunk · **written by** saveOneDirtySubChunk
- `save_backoff_active` :51 (global) — **read by** saveOneDirtySubChunk · **written by** saveFullWorldStateToFlash, saveOneDirtySubChunk
- `save_fail_count` :52 (global) — **read by** saveOneDirtySubChunk · **written by** saveOneDirtySubChunk
- `save_flash_full` :57 (global) — **read by** saveEnterFlashFull, saveFlashFull, saveFlashGate, saveFullWorldStateToFlashImpl · **written by** saveEnterFlashFull, saveFlashGate, saveFullWorldStateToFlash, startWorldFromMenu
- `save_flash_full_probe_ms` :58 (global) — **read by** saveFlashGate · **written by** saveEnterFlashFull, saveFlashGate
- `save_quit_mode` :59 (global) — **read by** saveFlashGate, saveFullWorldStateToFlash, saveOneDirtySubChunk · **written by** saveFullWorldStateToFlash
- `saveFlashFull` :60 — **reads** save_flash_full · **called by** renderLcdWorld, renderOledWorld
- `save_ui_text` :62 (global) — **read by** saveFullWorldStateToFlashImpl
- `saveEnterFlashFull` :64 — **calls** flashguard::freeBytes, millis, platformFlashCopy, platformLog, platformLogImpl_P · **reads** flashguard::state, save_flash_full · **writes** save_flash_full, save_flash_full_probe_ms · **called by** saveFlashGate, saveOneDirtySubChunk, startWorldFromMenu
- `saveFlashGate` :75 — **calls** flashguard::freeBytes, flashguard::probe, flashguard::savesAllowed, millis, platformLog, platformLogImpl_P, saveEnterFlashFull · **reads** save_flash_full, save_flash_full_probe_ms, save_quit_mode · **writes** save_flash_full, save_flash_full_probe_ms · **called by** saveOneDirtySubChunk
- `saveLogFsUsage` :92 — **calls** FSInfo::FSInfo, MockLittleFS::info, NosdkLittleFS::info · **reads** LittleFS · **called by** saveOneDirtySubChunk
- `saveClearDirty` :101 — **calls** chunkDirty, chunkSetDirty · **reads** dirty_batch, dirty_save_debounce_enabled · **writes** dirty_batch · **called by** saveOneDirtySubChunk, verifyPendingSave
- `saveOneDirtySubChunk` :112 — **calls** 30: chunkColumnDirty, chunkDirty, chunkMatchesRaw, chunkNonempty, chunkUnpack, flashguard::noteWritten, flashguard::probe, flashguard::savesAllowed, getRingColumn, memcmp, memset, millis, platformExists, platformLog, platformLogImpl_P, platformMicros, platformMkdir, platformYield, regionstore::append, regionstore::appendFailName, regionstore::key, regionstore::path, regionstore::regionCoord, regionstore::scanDetailed, ... (query for all) · **reads** active_sub_y, cfg, fs_ready, regionstore::lastAppendFail, save_backoff_active, save_backoff_until_ms, save_fail_count, save_quit_mode, stream_offset_x, stream_offset_z, subchunk_pool · **writes** pending_verify, save_backoff_active, save_backoff_until_ms, save_fail_count · **called by** saveColumnIfDirty, serviceDirtySaveQueue
- `saveColumnIfDirty` :218 — **calls** chunkColumnDirty, getRingColumn, saveOneDirtySubChunk · **called by** saveFullWorldStateToFlashImpl, shiftWorldRingImpl, unloadSubChunk
- `dirty_save_cursor` :231 (global) — **read by** serviceDirtySaveQueue · **written by** serviceDirtySaveQueue
- `dirty_save_last_ms` :232 (global) — **read by** serviceDirtySaveQueue · **written by** serviceDirtySaveQueue
- `verifyPendingSave` :238 — **calls** PendingVerify::PendingVerify, chunkDirty, chunkNonempty, chunkUnpack, getRingColumn, platformLog, platformLogImpl_P, platformMicros, regionstore::key, regionstore::path, regionstore::scanDetailed, saveBytesChecksum, saveClearDirty · **reads** active_cols_xz, active_sub_y, cfg, fs_ready, pending_verify, stream_offset_x, stream_offset_z, subchunk_pool · **writes** pending_verify · **called by** serviceDirtySaveQueue
- `saveQueueEdgeColumn` :280 — **calls** chunkColumnDirty, floorf, getRingColumn, worldShiftLineHi, worldShiftLineLo · **reads** active_cols_xz, player · **called by** serviceDirtySaveQueue
- `serviceDirtySaveQueue` :302 — **calls** chunkColumnDirty, chunkDirty, getRingColumn, saveOneDirtySubChunk, saveQueueEdgeColumn, verifyPendingSave, worldNowMs · **reads** active_cols_xz, active_sub_y, dirty_batch, dirty_save_cursor, dirty_save_debounce_enabled, dirty_save_last_ms, fs_ready, pending_verify, res_edge_presaves, res_features, ring_origin_cx, ring_origin_cz, subchunk_pool · **writes** dirty_batch, dirty_save_cursor, dirty_save_last_ms, pending_verify, res_edge_presaves · **called by** appLoop
- `save_progress_layout` :385 (global) — **read by** saveCompactionProgress, saveFullWorldStateToFlashImpl, saveProgressDraw, saveProgressPaintChunkColumn, saveProgressRefresh
- `save_progress_overall` :386 (global) — **read by** saveFullWorldStateToFlashImpl · **written by** saveCompactionProgress, saveProgressDraw, saveProgressRefresh
- `save_compaction_cancel_requested` :387 (global) — **read by** saveShouldStopCompaction · **written by** saveCompactionProgress, saveFullWorldStateToFlashImpl, saveShouldStopCompaction
- `saveDiscoveryVisitor` :396 — **calls** regionstore::parseRegionPath
- `saveProgressDraw` :406 — **calls** platformSaveUiProgress · **reads** save_progress_layout · **writes** save_progress_overall · **called by** saveFullWorldStateToFlashImpl, saveMapBuildVisitor
- `saveProgressPaintChunkColumn` :414 — **calls** platformSaveUiPaintRect, saveMapChunkColumnRect · **reads** save_progress_layout · **indirect** via saveMapChunkColumnRect ( save_progress_layout , gx , gz ) · **called by** saveCompactionProgress, saveFullWorldStateToFlashImpl, saveMapBuildVisitor, saveMapPaintRegionRecords, saveProgressRefresh
- `saveMapBuildVisitor` :420 — **calls** platformSavePollCancel, platformYield, regionstore::mapFileStatuses, regionstore::parseRegionPath, saveProgressDraw, saveProgressPaintChunkColumn, snprintf, snprintf_P
- `saveProgressRefresh` :451 — **calls** chunkColumnDirty, getRingColumn, platformSaveUiClearMap, platformSaveUiProgress, platformVisitRegionFiles, regionstore::worldDir, saveProgressPaintChunkColumn, snprintf, snprintf_P · **reads** active_cols_xz, cfg, save_progress_layout, stream_offset_x, stream_offset_z, world_cols · **writes** save_progress_overall · **takes address** saveMapBuildVisitor · **called by** saveFullWorldStateToFlashImpl
- `saveMapPaintRegionRecords` :471 — **calls** regionstore::mapFileStatuses, saveProgressPaintChunkColumn
- `saveCompactionProgress` :481 — **calls** platformSavePollCancel, platformSaveUiProgress, platformYield, saveProgressPaintChunkColumn, snprintf, snprintf_P · **reads** save_progress_layout · **writes** save_compaction_cancel_requested, save_progress_overall
- `saveShouldStopCompaction` :522 — **calls** platformSavePollCancel · **reads** save_compaction_cancel_requested · **writes** save_compaction_cancel_requested
- `writeSavedWorldMetaAtomic` :527 — **calls** File::operator bool, MinespcloneDiag::setStorageContext, PlatformFile::operator bool, getMetaFilePath, platformExists, platformFileClose, platformFileRead, platformFileSize, platformFileWrite, platformFinishWrite, platformOpen, platformRemove, platformRename, platformYield, snprintf, snprintf_P · **reads** cfg · **indirect** via platformOpen ( tmp , "r" ), platformOpen ( tmp , "w" ) · **called by** saveFullWorldStateToFlashImpl
- `saveFullWorldStateToFlash` :564 — **calls** flashguard::probe, saveFullWorldStateToFlashImpl · **reads** save_quit_mode · **writes** save_backoff_active, save_flash_full, save_quit_mode · **called by** initNewWorld, labLimits, labSaveScene, serviceAdmin, stopWorldFromMenu
- `saveFullWorldStateToFlashImpl` :572 — **calls** 39: MinespcloneDiag::ContStackProbeScope::ContStackProbeScope, MinespcloneDiag::ContStackProbeScope::complete, MinespcloneDiag::ContStackProbeScope::measuresStack, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::setStorageContext, MockEsp::getFreeContStack, MockEsp::resetFreeContStack, NosdkESP::getFreeContStack, NosdkESP::resetFreeContStack, SaveMapLayout::operator=, chunkColumnDirty, flashguard::freeBytes, flashguard::probe, getMetaFilePath, getRingColumn, platformExists, platformFlashCopy, platformLog, platformLogImpl_P, platformMkdir, platformSavePollCancel, platformSaveUiBegin, platformSaveUiProgress, platformSaveUiReset, ... (query for all) · **reads** ESP, active_cols_xz, cfg, fs_ready, generatorVersion, player, regionstore::lastCompactNeedBytes, save_flash_full, save_progress_layout, save_progress_overall, save_ui_text, stream_offset_x, stream_offset_z, worldSeed, world_cols · **writes** save_compaction_cancel_requested, saved_world_exists · **takes address** SaveMapLayout::operator=, saveCompactionProgress, saveDiscoveryVisitor, saveMapBuildVisitor, saveShouldStopCompaction · **called by** saveFullWorldStateToFlash
- `deleteSavedWorldSlot` :757 — **calls** platformExists, platformRemoveDirectory, regionstore::invalidateCache, regionstore::worldDir · **reads** fs_ready · **writes** saved_world_exists · **called by** initNewWorld
- `inspectSavedWorldMeta` :769 — **calls** File::operator bool, PlatformFile::operator bool, platformExists, platformFileClose, platformFileRead, platformFileSize, platformOpen, validPresetVersion · **reads** cfg · **indirect** via platformOpen ( path , "r" ) · **called by** finishTallMetaRecovery, readSavedWorldMeta, readSavedWorldMetaCandidate
- `readSavedWorldMetaCandidate` :784 — **calls** inspectSavedWorldMeta · **called by** finishTallMetaRecovery, readSavedWorldMeta
- `readSavedWorldMeta` :787 — **calls** SavedWorldMeta::operator=, getMetaFilePath, inspectSavedWorldMeta, platformExists, platformLog, platformLogImpl_P, platformRemove, platformRename, readSavedWorldMetaCandidate, snprintf, snprintf_P · **reads** cfg, fs_ready · **takes address** SavedWorldMeta::operator= · **called by** continueSavedWorld, loadConfig, maPlaySlot, menuEnterPage, startWorldFromMenu
- `finishTallMetaRecovery` :831 — **calls** getMetaFilePath, inspectSavedWorldMeta, platformExists, platformRename, readSavedWorldMetaCandidate, snprintf, snprintf_P · **reads** cfg · **called by** continueSavedWorld
- `readStoredSubchunk` :844 — **calls** regionstore::key, regionstore::path, regionstore::scanDetailed · **reads** active_sub_y, cfg, stream_offset_x, stream_offset_z · **called by** loadSubChunkResultImpl

## `firmware/minespclone/src/world/streaming.h` · 17 `#if` ranges not taken

- `world_ignore_stored_regions` :3 (global) — **read by** loadSubChunkResultImpl · **written by** initNewWorld, oled2::gameWorldBegin, oled2::gameWorldEnd
- `loadSubChunkResult` :15 — **calls** loadSubChunkResultImpl · **called by** loadSingleSubChunk, streamRetryOneFailed, update3DChunkStreamingImpl, worldPreloadSpawnArea
- `loadSubChunkResultImpl` :25 — **calls** 27: chunkFailClear, chunkFailSet, chunkInline, chunkSetBinaryTag, chunkSetNonempty, chunkSetSubChunkResidency, chunkSlot, chunkSubChunkResidency, chunkTakeRecord, generateSubchunk, getRingColumn, platformLog, platformLogImpl_P, platformMicros, poolFreeCount, readStoredSubchunk, resPredictEmpty, resSlotLoaded, subchunkGetVoxel, subchunkRebuildPyramid, subchunkSetVoxelRaw, worldCommitGenerated, worldLogRegionAccess, worldLogSlotEvent, ... (query for all) · **reads** active_world_h, cfg, fs_ready, res_features, res_predicted, stream_offset_x, stream_offset_z, world_ignore_stored_regions · **writes** res_predicted · **called by** loadSubChunkResult
- `loadSingleSubChunk` :143 — **calls** loadSubChunkResult
- `spawn_preload_pool_short` :148 (global) — **read by** worldPreloadSpawnWithRetry, worldRegrowPoolForSpawn · **written by** worldPreloadSpawnArea
- `world_pool_release_hook` :151 (global) — **read by** worldRegrowPoolForSpawn
- `world_pool_display_reserve_hook` :154 (global) — **read by** menuPoolCapacity, resetPoolAndGrid, viewDeviceResolution
- `pool_display_reserve` :155 (global) — **read by** memViewBuild, resetPoolAndGrid, tryAllocatePoolBuffer · **written by** resetPoolAndGrid
- `worldPreloadSpawnArea` :162 — **calls** chunkSubChunkIsResident, floorf, generatorWaterLevel, getRingColumn, loadSubChunkResult, platformLog, platformLogImpl_P, platformYield, poolFreeCount, resSummary, resSummaryStep, terrainHeight, worldSubChunkResidency · **reads** active_cols_xz, active_pool_slots, active_sub_y, active_world_h, cfg, generatorVersion, player, stream_offset_x, stream_offset_z · **writes** spawn_preload_pool_short · **called by** oled2::gameWorldBegin, worldPreloadSpawnWithRetry
- `evictFarthestSubChunk` :283 — **calls** chunkColumnNonempty, chunkInline, chunkNonempty, chunkSlot, chunkVictimBlock, chunkVictimBlocked, chunkVictimExpire, getRingColumn, platformFreeHeap, platformLog, platformLogImpl_P, platformMicros, poolFreeCount, resNoteEvicted, subchunkDistSq3D, unloadSubChunk, worldNowMs, worldPlayerProtectionBounds, worldPoolDiagRecordEviction, worldPoolSlotRecentlyRequestedByPhysics, worldStallNote, worldSubChunkProtectsPlayer · **reads** active_cols_xz, active_pool_slots, active_sub_y, stream_offset_x, stream_offset_z · **called by** update3DChunkStreamingImpl
- `worldHeapLowWarn` :344 — **calls** platformLog, platformLogImpl_P, worldFreeHeap, worldNowMs · **called by** update3DChunkStreamingImpl
- `streamRetryOneFailed` :360 — **calls** chunkFailClear, chunkFailed, loadSubChunkResult, worldNowMs · **reads** active_cols_xz, active_sub_y, world_retry_cursor, world_retry_interval_ms · **writes** world_fail_count, world_retry_cursor, world_retry_interval_ms, world_retry_next_ms · **called by** update3DChunkStreamingImpl
- `resNearRadius` :410 — **called by** streamOrderPrepare
- `streamOrderPrepare` :416 — **calls** cosf, floorf, memset, resNearRadius, resSummaryKey, sinf, sqrtf, worldPlayerProtectionBounds · **reads** active_cols_xz, active_pool_slots, active_world_d, active_world_w, cfg, player, res_features, res_sum_key, window_columns, world_cone · **called by** update3DChunkStreamingImpl
- `streamOrderClass` :459 — **calls** resFirstUnknownAt, resSummary, worldSubChunkProtectsPlayer · **reads** active_cols_xz, res_features · **called by** evictForLoad, update3DChunkStreamingImpl
- `evictForLoad` :499 — **calls** 25: chunkColumnDirty, chunkColumnNonempty, chunkInline, chunkNonempty, chunkSlot, chunkVictimBlock, chunkVictimBlocked, chunkVictimExpire, getRingColumn, platformLog, platformLogImpl_P, platformMicros, poolFreeCount, resNoteEvicted, resSlotFresh, resSlotSeen, streamOrderClass, subchunkDistSq3D, unloadSubChunk, worldNowMs, worldPlayerProtectionBounds, worldPoolDiagRecordEviction, worldPoolSlotRecentlyRequestedByPhysics, worldStallNote, ... (query for all) · **reads** active_cols_xz, active_pool_slots, active_sub_y, res_evict_dirty, res_evict_seen, res_evict_unseen, res_features, stream_offset_x, stream_offset_z · **writes** res_evict_dirty, res_evict_seen, res_evict_unseen · **called by** update3DChunkStreamingImpl
- `update3DChunkStreamingImpl` :565 — **calls** StreamOrder::StreamOrder, chunkFailed, chunkSubChunkResidency, evictFarthestSubChunk, evictForLoad, floorf, getRingColumn, loadSubChunkResult, platformMicros, platformYield, poolFreeCount, poolHalfFree, resEvictedLately, resEvictedTick, resSummaryStep, strcmp, streamOrderClass, streamOrderPrepare, streamRetryOneFailed, subchunkDistSq3D, worldFreeHeap, worldHalfCodecEnabled, worldHeapLowWarn, worldNowMs · **reads** active_cols_xz, active_sub_y, player, res_class_loads, res_features, stream_budget_cuts, stream_order_view, stream_retry_per_tick, world_chunks_frozen, world_fail_count, world_inline_pool_enabled, world_retry_next_ms · **writes** res_class_loads, stream_budget_cuts · **called by** update3DChunkStreaming
- `update3DChunkStreaming` :727 — **calls** platformMicros, poolFreeCount, resStreamTickEnd, update3DChunkStreamingImpl, worldNowMs, worldStallNote · **called by** handleCameraCommand, labLimits, update3DChunkStreamingTick
- `update3DChunkStreamingTick` :735 — **calls** update3DChunkStreaming · **called by** engineStepPhysics

## `firmware/minespclone/src/world/surface_pool.h`

- `SurfacePoolChoice::SurfacePoolChoice` :7 — **called by** chunkChooseHalf, chunkReplaceRecord, chunkTakeRecord, surfacePoolChoose
- `surfacePoolCount` :10 — **called by** surfacePoolVoxel, worldPrintChunksStatus
- `surfacePoolException` :13 — **called by** surfacePoolVoxel
- `surfacePoolDefault` :18 — **called by** surfacePoolStore, surfacePoolVoxel
- `surfacePoolVoxel` :25 — **calls** surfacePoolCount, surfacePoolDefault, surfacePoolException · **called by** binaryVoxel
- `surfacePoolChoose` :51 — **calls** SurfacePoolChoice::SurfacePoolChoice, SurfacePoolChoice::operator=, rawVoxelAt · **takes address** SurfacePoolChoice::operator= · **called by** chunkChooseHalf
- `surfacePoolStore` :78 — **calls** __builtin_clz, memset, rawVoxelAt, surfacePoolDefault · **called by** chunkWriteBinary

## `firmware/minespclone/src/world/voxels.h` · 1 `#if` ranges not taken

- `rebuildRenderYBounds` :6 — **calls** __builtin_clz, __builtin_ctz, chunkNonempty, chunkYMask · **reads** active_cols_xz, active_sub_y, active_world_h, renderer_mode, subchunk_pool, unknown_fog, world_cols · **writes** render_yhi, render_ylo · **called by** engineRenderViewport, labDiagnostic, labTraceRay, releaseWorldMemoryAfterSave
- `worldGetVoxel` :30 — **calls** chunkNonempty, chunkSubChunkResidency, chunkVoxel, getRingColumn · **reads** active_world_d, active_world_h, active_world_w · **called by** engineStepPhysics, glassFaceHidden, initNewWorld, oled2::gameWorldBegin, representative
- `worldSubChunkResidency` :51 — **calls** chunkSubChunkResidency, getRingColumn · **reads** active_cols_xz, active_sub_y · **called by** worldPreloadSpawnArea
- `worldSubChunkIsKnown` :58 — **calls** chunkSubChunkIsResident, getRingColumn · **reads** active_cols_xz, active_sub_y
- `worldSetVoxel` :65 — **calls** chunkInline, chunkNonempty, chunkReleaseRecord, chunkReplaceRecord, chunkSetDirty, chunkSetNonempty, chunkSetSubChunkResidency, chunkSlot, chunkSubChunkIsResident, chunkTakeRecord, chunkUnpack, dirtyBatchEdited, getRingColumn, platformLog, platformLogImpl_P, subchunkGetVoxel, subchunkRebuildPyramid, subchunkSetVoxelRaw, worldLogSlotEvent, worldRegionCoord · **reads** active_world_d, active_world_h, active_world_w, dirty_save_debounce_enabled, stream_offset_x, stream_offset_z · **called by** engineStepPhysics
- `worldShiftLineLo` :125 — **reads** active_cols_xz · **called by** engineStepPhysics, saveQueueEdgeColumn
- `worldShiftLineHi` :129 — **reads** active_cols_xz · **called by** engineStepPhysics, saveQueueEdgeColumn
- `world_region_log_seen` :138 (global) — **read by** resetPoolAndGrid, worldLogRegionAccess
- `world_region_log_next` :139 (global) — **read by** worldLogRegionAccess · **written by** resetPoolAndGrid, worldLogRegionAccess
- `worldRegionFileBytes` :140 — **calls** File::operator bool, PlatformFile::operator bool, platformExists, platformFileClose, platformFileSize, platformOpen · **indirect** via platformOpen ( path , "r" ) · **called by** worldLogRegionAccess
- `worldLogRegionAccess` :145 — **calls** platformLog, platformLogImpl_P, regionstore::path, regionstore::variant, worldRegionCoord, worldRegionFileBytes · **reads** cfg, fs_ready, world_region_log_next, world_region_log_seen · **writes** world_region_log_next · **called by** loadSubChunkResultImpl
- `worldLogSlotEvent` :165 [device,esp8266] — **calls** platformLogImpl_P · **called by** loadSubChunkResultImpl, unloadSubChunk, worldCommitGenerated, worldSetVoxel
- `worldLogSlotEvent` :165 [lab] — **calls** platformLog · **called by** loadSubChunkResultImpl, unloadSubChunk, worldCommitGenerated, worldSetVoxel
- `releaseWorldMemoryAfterSave` :175 — **calls** chunkFailResetAll, free, platformLog, platformLogImpl_P, poolResetFree, rebuildRenderYBounds, releasePlaneLanes, worldReleaseWindow · **reads** subchunk_pool · **writes** active_pool_slots, allocated_pool_capacity, pool_in_psram, subchunk_pool · **called by** oled2::gameWorldEnd, saveFullWorldStateToFlashImpl, stopWorldFromMenu
- `subchunkDistSq3D` :192 — **called by** evictFarthestSubChunk, evictForLoad, update3DChunkStreamingImpl
- `unloadSubChunk` :200 — **calls** chunkColumnDirty, chunkInline, chunkNonempty, chunkReleaseRecord, chunkSetNonempty, chunkSetSubChunkResidency, chunkSlot, getRingColumn, saveColumnIfDirty, worldLogSlotEvent, worldRegionCoord · **reads** active_pool_slots, stream_offset_x, stream_offset_z · **called by** evictFarthestSubChunk, evictForLoad, shiftWorldRingImpl

## `firmware/minespclone/src/world/world_console.h` · 2 `#if` ranges not taken

- `world_fail_count` :19 (global) — **read by** chunkFailClear, chunkFailDropColumn, chunkFailSet, labChunkInspect, update3DChunkStreamingImpl, worldPrintChunksStatus · **written by** chunkFailClear, chunkFailDropColumn, chunkFailResetAll, chunkFailSet, streamRetryOneFailed
- `world_retry_interval_ms` :20 (global) — **read by** chunkFailSet, streamRetryOneFailed, worldPrintChunksStatus · **written by** chunkFailResetAll, chunkFailSet, streamRetryOneFailed
- `world_retry_next_ms` :20 (global) — **read by** update3DChunkStreamingImpl · **written by** chunkFailResetAll, chunkFailSet, streamRetryOneFailed
- `world_retry_cursor` :21 (global) — **read by** streamRetryOneFailed · **written by** chunkFailResetAll, streamRetryOneFailed
- `world_victim_blocks` :22 (global) — **read by** chunkVictimBlock, chunkVictimBlocked, chunkVictimExpire, worldPrintChunksStatus · **written by** chunkFailResetAll, chunkVictimBlock, chunkVictimExpire
- `world_victim_expire_ms` :23 (global) — **read by** chunkVictimExpire · **written by** chunkVictimBlock
- `chunkFailByte` :25 — **reads** active_cols_xz, active_sub_y, ring_origin_cx, ring_origin_cz, world_fail · **called by** chunkFailClear, chunkFailDropColumn, chunkFailSet, chunkFailed, chunkInspectCell, chunkVictimBlock, chunkVictimBlocked
- `chunkFailed` :32 — **calls** chunkFailByte, chunkLocal · **called by** streamRetryOneFailed, update3DChunkStreamingImpl
- `chunkFailSet` :33 — **calls** chunkFailByte, chunkLocal, worldNowMs · **reads** world_fail_count, world_retry_interval_ms · **writes** world_fail_count, world_retry_interval_ms, world_retry_next_ms · **called by** loadSubChunkResultImpl
- `chunkFailClear` :43 — **calls** chunkFailByte, chunkLocal · **reads** world_fail_count · **writes** world_fail_count · **called by** loadSubChunkResultImpl, streamRetryOneFailed
- `chunkFailDropColumn` :50 — **calls** __builtin_popcount, chunkFailByte · **reads** active_sub_y, world_fail_count · **writes** world_fail_count · **called by** shiftWorldRingImpl
- `chunkVictimBlocked` :53 — **calls** chunkFailByte · **reads** world_victim_blocks · **called by** evictFarthestSubChunk, evictForLoad
- `chunkVictimBlock` :54 — **calls** chunkFailByte, worldNowMs · **reads** world_victim_blocks · **writes** world_victim_blocks, world_victim_expire_ms · **called by** evictFarthestSubChunk, evictForLoad
- `chunkVictimExpire` :59 — **reads** active_cols_xz, active_sub_y, world_fail, world_victim_blocks, world_victim_expire_ms · **writes** world_fail, world_victim_blocks · **called by** evictFarthestSubChunk, evictForLoad
- `chunkFailResetAll` :64 — **calls** memset · **reads** window_columns, world_fail, world_window_banks · **writes** world_fail_count, world_retry_cursor, world_retry_interval_ms, world_retry_next_ms, world_victim_blocks · **called by** releaseWorldMemoryAfterSave, resetPoolAndGrid
- `worldStreamStatsReport` :105 — **called by** worldPoolDiagReport, worldPrintChunksStatus
- `worldPrintChunksStatus` :109 — **calls** chunkBinary, chunkBinaryTag, chunkColumnDirty, chunkInline, chunkSubChunkResidency, getRingColumn, platformFreeHeap, platformLog, platformLogImpl_P, poolFreeCount, poolFreeHalves, resReport, surfacePoolCount, worldStreamStatsReport · **reads** active_cols_xz, active_pool_slots, active_sub_y, player, world_binary_pool_enabled, world_chunks_frozen, world_fail_count, world_inline_pool_enabled, world_retry_interval_ms, world_surface_cap, world_victim_blocks · **called by** worldHandleConsoleCommand
- `worldCommandTokenEq` :150 — **called by** worldHandleConsoleCommand, worldPrintCommandHelp
- `worldPrintCommandHelp` :165 — **calls** platformLog, platformLogImpl_P, worldCommandTokenEq · **called by** worldHandleConsoleCommand
- `worldHandleConsoleCommand` :188 — **calls** isfinite, millis, platformLog, platformLogImpl_P, sscanf, strncpy, worldCommandTokenEq, worldPrintChunksStatus, worldPrintCommandHelp · **reads** active_world_d, active_world_w, player, world_binary_pool_enabled, world_inline_pool_enabled, world_surface_cap · **writes** player, world_binary_pool_enabled, world_chunks_frozen, world_inline_pool_enabled, world_surface_cap · **called by** labCommandRun, updatePlayer

## `platforms/nosdk8266/littlefs/lfs_util.h` · 16 `#if` ranges not taken

- `lfs_max` :108 [esp8266] — no calls or globals
- `lfs_min` :112 [esp8266] — no calls or globals
- `lfs_aligndown` :117 [esp8266] — **called by** lfs_alignup
- `lfs_alignup` :121 [esp8266] — **calls** lfs_aligndown
- `lfs_npw2` :126 [esp8266] — no calls or globals
- `lfs_ctz` :143 [esp8266] — no calls or globals
- `lfs_popc` :152 [esp8266] — no calls or globals
- `lfs_scmp` :164 [esp8266] — no calls or globals
- `lfs_fromle32` :169 [esp8266] — **called by** lfs_tole32
- `lfs_tole32` :187 [esp8266] — **calls** lfs_fromle32
- `lfs_frombe32` :192 [esp8266] — **calls** __builtin_bswap32 · **called by** lfs_tobe32
- `lfs_tobe32` :210 [esp8266] — **calls** lfs_frombe32
- `lfs_malloc` :227 [esp8266] — no calls or globals
- `lfs_free` :239 [esp8266] — no calls or globals

## `platforms/nosdk8266/main.cpp`

- `setup` :10 [esp8266] — **calls** appSetup
- `loop` :14 [esp8266] — **calls** appLoop

## `platforms/nosdk8266/shim/Arduino.h` · 1 `#if` ranges not taken

- `nosdk_periph_mhz` :37 (global) [esp8266] — **read by** nosdk_spi_clk_reg, timer1_write
- `timer1_attachInterrupt` :46 [esp8266] — **calls** nosdk_timer1_attach · **called by** oled2::spiAsyncStart
- `timer1_detachInterrupt` :47 [esp8266] — **calls** nosdk_timer1_detach · **called by** oled2::spiAsyncStop
- `timer1_enable` :48 [esp8266] — **calls** nosdk_timer1_enable · **called by** oled2::spiAsyncStart
- `timer1_disable` :49 [esp8266] — **calls** nosdk_timer1_disable · **called by** oled2::spiAsyncStop, oled2::spiTimerIsr
- `timer1_write` :50 [esp8266] — **calls** nosdk_timer1_write · **reads** nosdk_periph_mhz · **called by** oled2::spiAsyncStart
- `nosdk_spi_clk_reg` :56 [esp8266] — **reads** nosdk_periph_mhz · **called by** NosdkSPI::setFrequency, lgfx::v1::LGFX_Device::hspiInit
- `pgm_read_byte` :102 [esp8266] — **called by** Print::print, logReadChar, memcpy_P, pgm_read_dword, pgm_read_word, platformReadByte, strcmp_P, strcpy_P, strlen_P, strncpy_P
- `pgm_read_word` :107 [esp8266] — **calls** pgm_read_byte
- `pgm_read_dword` :111 [esp8266] — **calls** pgm_read_byte · **called by** pgm_read_ptr, platformReadWord
- `pgm_read_ptr` :120 [esp8266] — **calls** pgm_read_dword
- `memcpy_P` :123 [esp8266] — **calls** pgm_read_byte · **called by** String::String, aboutSprites::marker, menuDatabaseRead, menuPageDefFor, menuSettingFor, platformSsd1306Clean
- `strlen_P` :129 [esp8266] — **calls** pgm_read_byte · **called by** String::String
- `strcpy_P` :134 [esp8266] — **calls** pgm_read_byte · **called by** platformLogImpl_P
- `strncpy_P` :139 [esp8266] — **calls** pgm_read_byte · **called by** platformFlashCopy, vsnprintf_P
- `strcmp_P` :145 [esp8266] — **calls** pgm_read_byte · **called by** platformStrcmpP
- `vsnprintf_P` :151 [esp8266] — **calls** strncpy_P · **called by** Print::printf_P, deviceUiDrawTextfP, platformLogImpl_P, snprintf_P
- `snprintf_P` :157 [esp8266] — **calls** __builtin_va_end, __builtin_va_start, vsnprintf_P · **called by** 105: MemRowList::bar, MemRowList::bytes, MinespcloneDiag::beginBoot, appLoop, applyWifiConfig, broadcastTelemetry, deviceOledScreens::gameHud, deviceOledScreens::renderLogWindow, deviceOledScreens::renderScan, deviceOledScreens::renderSplash, displayDetect, drawSplashScreen, filesApiOp, filesApiOpStatus, filesApiStat, filesApiUpload, filesGate, filesServiceOps, finishTallMetaRecovery, getMetaFilePath, handleCameraCommand, logPx1FormatBytes, logPx1TableName, logconv::path, ... (query for all)
- `nosdk_cpu_mhz` :199 (global) [esp8266] — **read by** NosdkESP::getCpuFreqMHz, delayMicroseconds, micros, millis
- `noInterrupts` :216 [esp8266] — **called by** usbhost::begin
- `interrupts` :217 [esp8266] — **called by** usbhost::begin
- `timer0_isr_init` :218 [esp8266] — **calls** nosdk_timer0_init · **called by** usbhost::begin
- `timer0_attachInterrupt` :219 [esp8266] — **calls** nosdk_timer0_attach · **called by** usbhost::begin
- `timer0_detachInterrupt` :220 [esp8266] — **calls** nosdk_timer0_detach · **called by** usbhost::end
- `timer0_write` :221 [esp8266] — **called by** usbhost::begin, usbhost::tick
- `nosdk_ccount` :223 [esp8266] — **called by** NosdkESP::getCycleCount, delayMicroseconds, nosdk_cycles64
- `g_nosdk_last_cc` :227 (global) [esp8266] — **read by** nosdk_cycles64 · **written by** nosdk_cycles64
- `g_nosdk_total_cc` :228 (global) [esp8266] — **read by** nosdk_cycles64 · **written by** nosdk_cycles64
- `nosdk_cycles64` :230 [esp8266] — **calls** nosdk_ccount · **reads** g_nosdk_last_cc, g_nosdk_total_cc · **writes** g_nosdk_last_cc, g_nosdk_total_cc · **called by** micros, millis
- `nosdk_iomux_reg` :250 [esp8266] — **called by** nosdk_pin_function, pinMode
- `nosdk_pin_function` :263 [esp8266] — **calls** nosdk_iomux_reg · **called by** NosdkSPI::begin, lgfx::v1::LGFX_Device::hspiInit, oled2::i2sOpen
- `nosdk_spi1_clock` :270 [esp8266] — **called by** NosdkSPI::setFrequency
- `String::ensure` :310 [esp8266] — **called by** String::String, String::assign, String::operator+=, String::reserve
- `String::assign` :318 [esp8266] — **calls** String::ensure · **called by** String::String, String::operator=, String::substring
- `String::String` :340 [device,esp8266] — **calls** String::assign · **called by** MockWiFi::SSID, String::operator+, adminNumber, adminRoutes, adminSeed, filesNumParam, platformVisitRegionFiles
- `String::String` :341 [device,esp8266] — **called by** MockSerial::readStringUntil, NosdkSerial::readStringUntil, String::operator+, String::substring, operator+
- `String::~String` :342 [esp8266] — no calls or globals
- `String::operator=` :343 [device,esp8266] — **calls** String::assign, String::c_str · **called by** filesApiBundle, filesParam, filesUploadBody
- `String::operator=` :344 [device,esp8266] — **called by** AsyncWebServerRequest::url, FilesDirIter::next, filesCopyTree, filesFirstChild, filesGate, filesParam, platformNextDirty
- `Print::~Print` :405 [esp8266] — no calls or globals
- `Print::write` :406 [esp8266] — **calls** nosdk_uart_putc · **called by** Print::print, Print::write
- `Print::write` :407 [esp8266] — **calls** Print::write · **called by** Print::print, Print::printf, Print::printf_P
- `Print::print` :411 [esp8266] — **calls** Print::write · **called by** Print::print, Print::println, filesJsonName, platformLogImpl_P
- `Print::print` :412 [esp8266] — **calls** Print::write
- `Print::print` :413 [esp8266] — **calls** Print::print
- `Print::print` :414 [esp8266] — **calls** Print::print
- `Print::print` :415 [esp8266] — **calls** Print::print
- `Print::print` :416 [esp8266] — **calls** Print::print
- `Print::print` :417 [esp8266] — **calls** Print::print, String::c_str
- `Print::print` :418 [esp8266] — **calls** Print::write, pgm_read_byte · **called by** filesApiList
- `Print::println` :425 [esp8266] — **calls** Print::print · **called by** Print::println
- `Print::println` :426 [esp8266] — **calls** Print::println · **template calls** 1 unresolved · **called by** MinespcloneDiag::beginBoot, dispatchSerialRemotePacket, platformBeginSsd1306Menu
- `Print::printf` :427 [esp8266] — **calls** Print::write, __builtin_va_end, __builtin_va_start
- `Print::printf_P` :434 [esp8266] — **calls** Print::write, __builtin_va_end, __builtin_va_start, vsnprintf_P · **called by** MinespcloneDiag::beginBoot, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::storeStage, appLoop, displayDetect, filesApiList, menuEraseAndRestart, menuLogAppend, menuLogCloseRecorder, menuLogStartSession, menuLogTrimTo, menuRenderDiagFinish, oledGameTimingReport, platformHeapTraceP, px1bench::reportRun, px1bench::start, resReport, worldPoolDiagReport, worldStallNote, worldStallReport
- `Stream::available` :445 [esp8266] — no calls or globals
- `Stream::read` :446 [esp8266] — no calls or globals
- `Stream::peek` :447 [esp8266] — **called by** updateMenuInput
- `Stream::flush` :448 [esp8266] — no calls or globals
- `NosdkSerial::begin` :452 [esp8266] — **called by** appSetup
- `NosdkSerial::available` :453 [esp8266] — **calls** nosdk_uart_available · **called by** appLoop, platformSavePollCancel, updateMenuInput, updatePlayer
- `NosdkSerial::read` :454 [esp8266] — **calls** nosdk_uart_getc · **called by** NosdkSerial::readStringUntil, appLoop, platformSavePollCancel, updateMenuInput, updatePlayer
- `NosdkSerial::flush` :455 [esp8266] — **calls** nosdk_uart_flush
- `NosdkSerial::readStringUntil` :456 [esp8266] — **calls** NosdkSerial::read, String::String, String::operator+=, millis · **takes address** String::operator+= · **called by** updateMenuInput
- `NosdkESP::getFreeHeap` :472 [esp8266] — **calls** nosdk_free_heap_bytes · **called by** 25: MinespcloneDiag::recordAdminHeapSnapshot, MinespcloneDiag::recordSplashHeapSnapshot, appLoop, appSetup, broadcastTelemetry, drawSplashScreen, filesApiBundle, filesApiDownload, filesApiList, filesGate, maOtReset, menuRenderConsole, menuRenderDiagFinish, menuStatusSync, oled2::demoDrawInto, oled2::gameWorldBegin, oled2::sessionStart, oled2::updateRate, platformFreeHeap, platformHeapTraceP, renderLcdWorld, renderOledMenuPage, renderOledWorld, renderServerStatsDisplay, ... (query for all)
- `NosdkESP::getMaxFreeBlockSize` :473 [esp8266] — **calls** nosdk_free_heap_bytes · **called by** MinespcloneDiag::recordAdminHeapSnapshot, MinespcloneDiag::recordSplashHeapSnapshot, platformHeapTraceP, platformMaxFreeBlock
- `NosdkESP::getFreeContStack` :474 [esp8266] — **called by** appLoop, loop_end, platformFreeStack, regionstore::compact, regionstore::compactOneRegion, regionstore::compactWorld, saveFullWorldStateToFlashImpl, stopWorldFromMenu
- `NosdkESP::resetFreeContStack` :475 [esp8266] — **called by** appLoop, loop_end, regionstore::compact, regionstore::compactOneRegion, regionstore::compactWorld, saveFullWorldStateToFlashImpl, stopWorldFromMenu
- `NosdkESP::getCpuFreqMHz` :476 [esp8266] — **reads** nosdk_cpu_mhz · **called by** MinespcloneDiag::beginBoot, memViewBuild, oled2::cyclesPerUs, oled2::i2sOpen, oled2::i2sProbeBit, oledGameTimingReport, px1bench::stepSource, usbhost::begin
- `NosdkESP::getCycleCount` :477 [esp8266] — **calls** nosdk_ccount · **called by** oled2::i2sOpen, oled2::i2sProbeBit, oled2::i2sWaitSent, oled2::nowCycles, oled2::spiPump, oled2::spiTimerIsr, oledGameplayPixels, renderVerticalSweep, sweepColumn
- `NosdkESP::getFlashChipRealSize` :478 [esp8266] — **called by** platformFlashChipSize
- `NosdkESP::getFlashChipSize` :479 [esp8266] — no calls or globals
- `NosdkESP::getFlashChipSpeed` :481 [esp8266] — **called by** MinespcloneDiag::beginBoot, oledGameTimingReport
- `NosdkESP::getSketchSize` :490 [esp8266] — **called by** memViewBuild
- `NosdkESP::getFreeSketchSpace` :491 [esp8266] — **called by** memViewBuild
- `NosdkESP::getChipId` :492 [esp8266] — no calls or globals
- `NosdkESP::getHeapFragmentation` :493 [esp8266] — **called by** platformHeapFragPct
- `NosdkESP::getResetReason` :494 [esp8266] — **calls** String::String · **called by** MinespcloneDiag::beginBoot
- `NosdkESP::getResetInfo` :495 [esp8266] — **calls** String::String · **called by** MinespcloneDiag::beginBoot
- `NosdkESP::rtcUserMemoryRead` :496 [esp8266] — **called by** MinespcloneDiag::readBreadcrumb, MinespcloneDiag::readContStackSnapshot, MinespcloneDiag::readCrashRecord, MinespcloneDiag::readHeapSnapshotAt, MinespcloneDiag::readStorageOperationRecord
- `NosdkESP::rtcUserMemoryWrite` :503 [esp8266] — **called by** MinespcloneDiag::recordAdminHeapSnapshot, MinespcloneDiag::recordContStackProbe, MinespcloneDiag::recordSplashHeapSnapshot, MinespcloneDiag::storeStage, MinespcloneDiag::writeStorageOperationRecord, custom_crash_callback
- `NosdkESP::getCoreVersion` :510 [esp8266] — **calls** String::String
- `NosdkESP::wdtFeed` :511 [esp8266] — no calls or globals
- `NosdkESP::restart` :512 [esp8266] — **calls** nosdk_reboot · **called by** maOtReset, menuEraseAndRestart
- `random` :516 [esp8266] — **called by** random
- `random` :517 [esp8266] — **calls** random
- `randomSeed` :518 [esp8266] — no calls or globals

## `platforms/nosdk8266/shim/DNSServer.h`

- `DNSServer::start` :8 [esp8266] — **called by** netPortalApply

## `platforms/nosdk8266/shim/EEPROM.h`

- `NosdkEEPROM::begin` :12 [esp8266] — **calls** nosdk_flash_read · **called by** loadConfig
- `NosdkEEPROM::read` :17 [esp8266] — **called by** loadConfig, viewReadConfig
- `NosdkEEPROM::write` :18 [esp8266] — **called by** loadConfig, menuEraseAndRestart, saveConfig, viewWriteConfig
- `NosdkEEPROM::get` :19 [esp8266] — **template calls** 1 unresolved · **called by** loadConfig
- `NosdkEEPROM::put` :23 [esp8266] — **template calls** 1 unresolved · **called by** loadConfig, saveConfig
- `NosdkEEPROM::commit` :27 [esp8266] — **calls** nosdk_flash_write_sector · **called by** NosdkEEPROM::end, loadConfig, menuEraseAndRestart, saveConfig
- `NosdkEEPROM::end` :34 [esp8266] — **calls** NosdkEEPROM::commit

## `platforms/nosdk8266/shim/ESP8266WiFi.h`

- `NosdkWiFi::mode` :21 [esp8266] — **called by** applyWifiConfig, pollWifiStatusAsync, wifiManagerConnectCandidate, wifiManagerStartScan
- `NosdkWiFi::getMode` :22 [esp8266] — **called by** netPortalApply
- `NosdkWiFi::persistent` :23 [esp8266] — **called by** applyWifiConfig, wifiManagerConnectCandidate
- `NosdkWiFi::setAutoReconnect` :24 [esp8266] — no calls or globals
- `NosdkWiFi::setSleepMode` :25 [esp8266] — **called by** applyWifiConfig, wifiManagerConnectCandidate
- `NosdkWiFi::hostname` :26 [esp8266] — no calls or globals
- `NosdkWiFi::begin` :27 [esp8266] — **called by** applyWifiConfig, wifiManagerConnectCandidate
- `NosdkWiFi::disconnect` :28 [esp8266] — **called by** applyWifiConfig, wifiManagerConnectCandidate
- `NosdkWiFi::reconnect` :29 [esp8266] — no calls or globals
- `NosdkWiFi::softAP` :30 [esp8266] — **called by** applyWifiConfig, pollWifiStatusAsync, wifiManagerConnectCandidate, wifiManagerStartScan
- `NosdkWiFi::softAPConfig` :31 [esp8266] — no calls or globals
- `NosdkWiFi::softAPdisconnect` :32 [esp8266] — no calls or globals
- `NosdkWiFi::status` :33 [esp8266] — **called by** pollWifiStatusAsync
- `NosdkWiFi::localIP` :34 [esp8266] — **calls** IPAddress::IPAddress · **called by** pollWifiStatusAsync
- `NosdkWiFi::softAPIP` :35 [esp8266] — **calls** IPAddress::IPAddress · **called by** applyWifiConfig, netPortalApply, pollWifiStatusAsync
- `NosdkWiFi::SSID` :36 [esp8266] — **calls** String::String
- `NosdkWiFi::SSID` :37 [esp8266] — **calls** String::String · **called by** wifiManagerPollScan
- `NosdkWiFi::RSSI` :38 [esp8266] — no calls or globals
- `NosdkWiFi::RSSI` :39 [esp8266] — **called by** wifiManagerPollScan
- `NosdkWiFi::encryptionType` :40 [esp8266] — **called by** wifiManagerPollScan
- `NosdkWiFi::softAPgetStationNum` :41 [esp8266] — no calls or globals
- `NosdkWiFi::scanNetworks` :42 [esp8266] — **called by** wifiManagerStartScan
- `NosdkWiFi::scanComplete` :43 [esp8266] — **called by** wifiManagerPollScan
- `NosdkWiFi::scanDelete` :44 [esp8266] — **called by** updateMenuInput, wifiManagerConnectCandidate, wifiManagerHandleInput, wifiManagerPollScan, wifiManagerStartScan

## `platforms/nosdk8266/shim/ESP8266mDNS.h`

- `NosdkMDNS::begin` :4 [esp8266] — **called by** netPortalApply
- `NosdkMDNS::addService` :5 [esp8266] — **called by** netPortalApply
- `NosdkMDNS::update` :6 [esp8266] — **called by** netPortalService
- `NosdkMDNS::end` :7 [esp8266] — **called by** netPortalApply

## `platforms/nosdk8266/shim/ESPAsyncWebServer.h`

- `AsyncWebHeader::name` :17 [esp8266] — **calls** String::String
- `AsyncWebHeader::value` :18 [esp8266] — **calls** String::String
- `AsyncWebParameter::name` :23 [esp8266] — **calls** String::String
- `AsyncWebParameter::value` :24 [esp8266] — **calls** String::String · **called by** adminNumber, adminRoutes, adminSeed, filesNumParam, filesParam
- `AsyncWebParameter::isPost` :25 [esp8266] — no calls or globals
- `AsyncWebParameter::isFile` :26 [esp8266] — no calls or globals
- `AsyncWebServerResponse::addHeader` :32 [esp8266] — **called by** adminRoutes, filesApiBundle, filesApiDownload, filesApiList, filesApiRead, filesApiStat, filesReplyJson, netPortalLanding
- `AsyncWebServerResponse::setContentLength` :33 [esp8266] — no calls or globals
- `AsyncResponseStream::write` :38 [esp8266] — no calls or globals
- `AsyncWebServerRequest::hasParam` :48 [esp8266] — no calls or globals
- `AsyncWebServerRequest::getParam` :50 [esp8266] — no calls or globals
- `AsyncWebServerRequest::getHeader` :52 [esp8266] — no calls or globals
- `AsyncWebServerRequest::authenticate` :53 [esp8266] — **called by** adminAuth
- `AsyncWebServerRequest::requestAuthentication` :54 [esp8266] — **called by** adminAuth
- `AsyncWebServerRequest::send` :55 [esp8266] — **calls** String::String · **called by** MscRouter::handleRequest, filesApiLogFlush, filesApiUpload, filesGate
- `AsyncWebServerRequest::send_P` :58 [esp8266] — no calls or globals
- `AsyncWebServerRequest::redirect` :59 [esp8266] — no calls or globals
- `AsyncWebServerRequest::redirect` :60 [esp8266] — no calls or globals
- `AsyncWebServerRequest::beginResponse` :62 [esp8266] — **calls** String::String · **called by** filesApiDownload
- `AsyncWebServerRequest::beginResponse_P` :63 [esp8266] — no calls or globals
- `AsyncWebServerRequest::beginResponse_P` :64 [esp8266] — no calls or globals
- `AsyncWebServerRequest::beginChunkedResponse` :65 [esp8266] — **called by** filesApiBundle, filesApiDownload
- `AsyncWebServerRequest::beginResponseStream` :66 [esp8266] — **called by** filesApiList, filesApiRead
- `AsyncWebSocketClient::queueLen` :74 [esp8266] — no calls or globals
- `AsyncWebSocketClient::binary` :78 [esp8266] — no calls or globals
- `AsyncWebSocketClient::close` :79 [esp8266] — no calls or globals
- `AsyncWebSocket::textAll` :89 [esp8266] — no calls or globals
- `AsyncWebSocket::binaryAll` :91 [esp8266] — no calls or globals
- `AsyncWebSocket::closeAll` :92 [esp8266] — no calls or globals
- `AsyncWebSocket::availableForWriteAll` :94 [esp8266] — **called by** broadcastTelemetry
- `AsyncWebServer::end` :110 [esp8266] — no calls or globals
- `AsyncWebServer::addHandler` :111 [esp8266] — **called by** initWifiAndWebSocket
- `AsyncWebServer::on` :113 [esp8266] — no calls or globals
- `AsyncWebServer::on` :114 [esp8266] — no calls or globals
- `AsyncWebServer::on` :115 [esp8266] — no calls or globals
- `AsyncWebServer::onNotFound` :116 [esp8266] — no calls or globals

## `platforms/nosdk8266/shim/FS.h`

- `nosdk_lfs_detail::stripSlash` :40 [esp8266] — **called by** Dir::Dir, NosdkLittleFS::exists, NosdkLittleFS::mkdir, NosdkLittleFS::open, NosdkLittleFS::remove, NosdkLittleFS::rename, NosdkLittleFS::rmdir
- `nosdk_lfs_detail::bdRead` :46 [esp8266] — **calls** nosdk_flash_read
- `nosdk_lfs_detail::bdProg` :53 [esp8266] — **calls** nosdk_flash_write
- `nosdk_lfs_detail::bdErase` :60 [esp8266] — **calls** nosdk_flash_erase_sector
- `nosdk_lfs_detail::bdSync` :65 [esp8266] — no calls or globals
- `File::Impl::~Impl` :84 [esp8266] — **calls** File::Impl::close
- `File::Impl::close` :85 [esp8266] — **calls** lfs_file_close · **called by** File::Impl::~Impl, File::close
- `File::File` :95 [esp8266] — **called by** NosdkLittleFS::open
- `File::File` :96 [device,esp8266] — no calls or globals
- `File::operator=` :98 [esp8266] — **calls** File::release
- `File::isDirectory` :117 [esp8266] — **called by** filesApiDownload, filesApiRead, filesApiStat, filesIsDir
- `File::name` :118 [esp8266] — no calls or globals
- `File::size` :120 [esp8266] — **calls** lfs_file_size · **called by** File::available, filesApiDownload, filesApiRead, filesApiStat, filesCopyFile, filesTreeSize, platformFileSize
- `File::position` :126 [esp8266] — **calls** lfs_file_tell · **called by** File::available, logconv::srcPos
- `File::available` :132 [esp8266] — **calls** File::position, File::size
- `File::write` :158 [esp8266] — **calls** File::write · **called by** File::print, File::println
- `File::print` :163 [esp8266] — **calls** File::write, String::c_str, String::length
- `File::println` :164 [esp8266] — **calls** File::write
- `File::release` :190 [esp8266] — **called by** File::operator=, File::~File
- `Dir::Dir` :205 [esp8266] — **calls** lfs_dir::lfs_dir, lfs_info::lfs_info
- `Dir::operator=` :212 [device,esp8266] — **calls** Dir::close, lfs_dir::operator=, lfs_info::operator= · **takes address** lfs_dir::operator=, lfs_info::operator= · **called by** FilesDirIter::open
- `Dir::~Dir` :224 [esp8266] — **calls** Dir::close
- `Dir::fileName` :253 [esp8266] — **calls** String::String · **called by** FilesDirIter::next, filesApiList, filesCopyTree, filesFirstChild, filesTreeSize, logconv::scan, menuLogRefreshFiles, menuLogRemoveSessions, menuLogScanUsage, menuLogStartSession, platformNextDirty, platformRemoveDirectory, platformVisitRegionFiles
- `Dir::fileSize` :254 [esp8266] — **called by** FilesDirIter::next, filesApiList, filesTreeSize, logconv::scan, menuLogScanUsage
- `Dir::isFile` :255 [esp8266] — no calls or globals
- `Dir::isDirectory` :256 [esp8266] — **called by** FilesDirIter::next, filesApiList, filesTreeSize
- `NosdkLittleFS::begin` :271 [esp8266] — **calls** NosdkLittleFS::initConfig, lfs_format, lfs_mount · **called by** appSetup
- `NosdkLittleFS::end` :284 [esp8266] — **calls** lfs_unmount · **called by** menuEraseAndRestart
- `NosdkLittleFS::format` :291 [esp8266] — **calls** NosdkLittleFS::initConfig, lfs_format, lfs_mount, lfs_unmount · **called by** menuEraseAndRestart
- `NosdkLittleFS::info` :303 [esp8266] — **calls** lfs_fs_size · **called by** filesApiList, flashguard::readUsage, saveLogFsUsage
- `NosdkLittleFS::exists` :315 [esp8266] — **calls** lfs_stat, nosdk_lfs_detail::stripSlash · **called by** NosdkLittleFS::exists, logconv::dropTmp, menuLogEnsureDirectory, menuLogLoadOptions, menuLogLoadRecordSetting, menuLogScanUsage, platformExists
- `NosdkLittleFS::exists` :322 [esp8266] — **calls** NosdkLittleFS::exists, String::c_str · **called by** FilesDirIter::open, filesApiList, filesApiOp, filesApiUpload, filesRemoveTree, filesUploadBody
- `NosdkLittleFS::mkdir` :324 [esp8266] — **calls** lfs_mkdir, nosdk_lfs_detail::stripSlash · **called by** NosdkLittleFS::mkdir, menuLogEnsureDirectory, platformMkdir
- `NosdkLittleFS::mkdir` :331 [esp8266] — **calls** NosdkLittleFS::mkdir, String::c_str · **called by** filesCopyTree, filesServiceOps
- `NosdkLittleFS::rmdir` :333 [esp8266] — **calls** lfs_remove, nosdk_lfs_detail::stripSlash · **called by** NosdkLittleFS::rmdir, platformRemoveDirectory
- `NosdkLittleFS::rmdir` :339 [esp8266] — **calls** NosdkLittleFS::rmdir, String::c_str · **called by** filesRemoveTree
- `NosdkLittleFS::remove` :341 [esp8266] — **calls** lfs_remove, nosdk_lfs_detail::stripSlash · **called by** NosdkLittleFS::remove, filesApiUpload, filesUploadDrop, logconv::commit, logconv::dropTmp, menuEraseAndRestart, menuLogRemoveSessions, menuLogTrimTo, platformRemove, px1bench::cleanup, px1bench::reportRun, px1bench::start
- `NosdkLittleFS::remove` :347 [esp8266] — **calls** NosdkLittleFS::remove, String::c_str · **called by** filesApiUpload, filesCopyFile, filesRemoveTree, platformRemoveDirectory
- `NosdkLittleFS::rename` :349 [esp8266] — **calls** NosdkLittleFS::ensureParentDirs, lfs_rename, nosdk_lfs_detail::stripSlash · **called by** filesApiUpload, filesServiceOps, logconv::commit, platformRename
- `NosdkLittleFS::open` :358 [esp8266] — **calls** File::File, File::Impl::Impl, NosdkLittleFS::ensureParentDirs, lfs_file_opencfg, nosdk_lfs_detail::stripSlash · **called by** Dir::openFile, LogReader::open, NosdkLittleFS::open, filesUploadBody, logconv::openNext, menuLogLoadOptions, menuLogLoadRecordSetting, menuLogPersistRecordSetting, menuLogSaveOptions, menuLogSetWs, menuLogStartSession, oled2::settingsLoad, oled2::settingsSave, platformOpen, px1bench::finish, px1bench::openRun, px1bench::resultLine, px1bench::start, px1bench::stepVerify
- `NosdkLittleFS::open` :390 [esp8266] — **calls** NosdkLittleFS::open, String::c_str · **called by** FilesBundle::advance, filesApiDownload, filesApiRead, filesApiStat, filesCopyFile, filesIsDir, filesTreeSize
- `NosdkLittleFS::openDir` :392 [esp8266] — **calls** Dir::Dir · **called by** NosdkLittleFS::openDir, logconv::scan, menuLogRefreshFiles, menuLogRemoveSessions, menuLogScanUsage, menuLogStartSession, platformNextDirty, platformRemoveDirectory, platformVisitRegionFiles
- `NosdkLittleFS::openDir` :395 [esp8266] — **calls** NosdkLittleFS::openDir, String::c_str · **called by** FilesDirIter::open, filesApiList, filesCopyTree, filesFirstChild, filesTreeSize
- `NosdkLittleFS::initConfig` :398 [esp8266] — **takes address** nosdk_lfs_detail::bdErase, nosdk_lfs_detail::bdProg, nosdk_lfs_detail::bdRead, nosdk_lfs_detail::bdSync · **called by** NosdkLittleFS::begin, NosdkLittleFS::format
- `NosdkLittleFS::ensureParentDirs` :416 [esp8266] — **calls** lfs_mkdir · **called by** NosdkLittleFS::open, NosdkLittleFS::rename
- `Dir::Dir` :439 [esp8266] — **calls** lfs_dir_open, nosdk_lfs_detail::stripSlash · **called by** NosdkLittleFS::openDir
- `Dir::openFile` :452 [esp8266] — **calls** File::File, NosdkLittleFS::open
- `LittleFS` :456 (global) [esp8266] — **read by** 54: FilesBundle::advance, FilesDirIter::open, LogReader::open, appSetup, filesApiDownload, filesApiList, filesApiOp, filesApiRead, filesApiStat, filesApiUpload, filesCopyFile, filesCopyTree, filesFirstChild, filesIsDir, filesRemoveTree, filesServiceOps, filesTreeSize, filesUploadBody, filesUploadDrop, flashguard::readUsage, logconv::commit, logconv::dropTmp, logconv::openNext, logconv::scan, ... (query for all)

## `platforms/nosdk8266/shim/LovyanGFX.hpp`

- `lgfx::v1::Bus_SPI::config` :37 [esp8266] — **calls** lgfx::v1::Bus_SPI::config_t::config_t · **called by** LGFX_ESP8266_ST7735::LGFX_ESP8266_ST7735
- `lgfx::v1::Bus_SPI::config` :38 [esp8266] — **calls** lgfx::v1::Bus_SPI::config_t::operator= · **takes address** lgfx::v1::Bus_SPI::config_t::operator= · **called by** LGFX_ESP8266_ST7735::LGFX_ESP8266_ST7735
- `lgfx::v1::Bus_I2C::config` :43 [esp8266] — **calls** lgfx::v1::Bus_I2C::config_t::config_t · **called by** LGFX_SSD1306::LGFX_SSD1306, LGFX_SSD1306::configure, LGFX_SSD1306::setI2cHz
- `lgfx::v1::Bus_I2C::config` :44 [esp8266] — **calls** lgfx::v1::Bus_I2C::config_t::operator= · **takes address** lgfx::v1::Bus_I2C::config_t::operator= · **called by** LGFX_SSD1306::LGFX_SSD1306, LGFX_SSD1306::configure, LGFX_SSD1306::setI2cHz
- `lgfx::v1::panel::Panel_ST7735::config` :56 [esp8266] — **calls** lgfx::v1::panel::Panel_ST7735::config_t::config_t · **called by** LGFX_ESP8266_ST7735::LGFX_ESP8266_ST7735
- `lgfx::v1::panel::Panel_ST7735::config` :57 [esp8266] — **calls** lgfx::v1::panel::Panel_ST7735::config_t::operator= · **takes address** lgfx::v1::panel::Panel_ST7735::config_t::operator= · **called by** LGFX_ESP8266_ST7735::LGFX_ESP8266_ST7735
- `lgfx::v1::panel::Panel_ST7735::setBus` :58 [esp8266] — **called by** LGFX_ESP8266_ST7735::LGFX_ESP8266_ST7735
- `lgfx::v1::panel::Panel_ST7735::setBus` :59 [esp8266] — no calls or globals
- `lgfx::v1::panel::Panel_SSD1306::config` :67 [esp8266] — **calls** lgfx::v1::panel::Panel_SSD1306::config_t::config_t · **called by** LGFX_SSD1306::LGFX_SSD1306
- `lgfx::v1::panel::Panel_SSD1306::config` :68 [esp8266] — **calls** lgfx::v1::panel::Panel_SSD1306::config_t::operator= · **takes address** lgfx::v1::panel::Panel_SSD1306::config_t::operator= · **called by** LGFX_SSD1306::LGFX_SSD1306
- `lgfx::v1::panel::Panel_SSD1306::setBus` :69 [esp8266] — **called by** LGFX_SSD1306::LGFX_SSD1306, LGFX_SSD1306::configure
- `lgfx::v1::panel::Panel_SSD1306::setBus` :70 [esp8266] — no calls or globals
- `lgfx::v1::hspiReg` :75 [esp8266] — **called by** lgfx::v1::LGFX_Device::hspiInit, lgfx::v1::LGFX_Device::hspiWait, lgfx::v1::LGFX_Device::hspiWrite4, lgfx::v1::LGFX_Device::hspiWriteByte, lgfx::v1::LGFX_Device::writePixels
- `lgfx::v1::LGFX_Device::hspiWait` :95 [esp8266] — **calls** lgfx::v1::hspiReg · **called by** lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::hspiInit, lgfx::v1::LGFX_Device::hspiWrite4, lgfx::v1::LGFX_Device::hspiWriteByte, lgfx::v1::LGFX_Device::sendCmd, lgfx::v1::LGFX_Device::writePixels
- `lgfx::v1::LGFX_Device::hspiInit` :97 [esp8266] — **calls** lgfx::v1::LGFX_Device::hspiWait, lgfx::v1::hspiReg, nosdk_pin_function, nosdk_spi_clk_reg · **called by** lgfx::v1::LGFX_Device::init
- `lgfx::v1::LGFX_Device::hspiWriteByte` :121 [esp8266] — **calls** lgfx::v1::LGFX_Device::hspiWait, lgfx::v1::hspiReg · **called by** lgfx::v1::LGFX_Device::init, lgfx::v1::LGFX_Device::sendCmd, lgfx::v1::LGFX_Device::sendData
- `lgfx::v1::LGFX_Device::hspiWrite4` :128 [esp8266] — **calls** lgfx::v1::LGFX_Device::hspiWait, lgfx::v1::hspiReg · **called by** lgfx::v1::LGFX_Device::setAddrWindow
- `lgfx::v1::LGFX_Device::sendCmd` :135 [esp8266] — **calls** lgfx::v1::LGFX_Device::hspiWait, lgfx::v1::LGFX_Device::hspiWriteByte · **called by** lgfx::v1::LGFX_Device::invertDisplay, lgfx::v1::LGFX_Device::setAddrWindow, lgfx::v1::LGFX_Device::setRotation, lgfx::v1::LGFX_Device::st7735Init, lgfx::v1::LGFX_Device::writeCommand
- `lgfx::v1::LGFX_Device::sendData` :143 [esp8266] — **calls** lgfx::v1::LGFX_Device::hspiWriteByte · **called by** lgfx::v1::LGFX_Device::setRotation, lgfx::v1::LGFX_Device::st7735Init
- `lgfx::v1::LGFX_Device::st7735Init` :147 [esp8266] — **calls** delay, lgfx::v1::LGFX_Device::sendCmd, lgfx::v1::LGFX_Device::sendData · **called by** lgfx::v1::LGFX_Device::init
- `lgfx::v1::LGFX_Device::i2cSda` :175 [esp8266] — **called by** lgfx::v1::LGFX_Device::i2cSetupPins, lgfx::v1::LGFX_Device::i2cStart, lgfx::v1::LGFX_Device::i2cStop, lgfx::v1::LGFX_Device::i2cWriteByte, lgfx::v1::LGFX_Device::init
- `lgfx::v1::LGFX_Device::i2cScl` :176 [esp8266] — **called by** lgfx::v1::LGFX_Device::i2cSetupPins, lgfx::v1::LGFX_Device::i2cStart, lgfx::v1::LGFX_Device::i2cStop, lgfx::v1::LGFX_Device::i2cWriteByte, lgfx::v1::LGFX_Device::init
- `lgfx::v1::LGFX_Device::i2cAddr` :177 [esp8266] — **called by** lgfx::v1::LGFX_Device::display, lgfx::v1::LGFX_Device::oledSendCmds, lgfx::v1::LGFX_Device::startWrite
- `lgfx::v1::LGFX_Device::i2cDelay` :179 [esp8266] — **calls** delayMicroseconds · **called by** lgfx::v1::LGFX_Device::i2cStart, lgfx::v1::LGFX_Device::i2cStop, lgfx::v1::LGFX_Device::i2cWriteByte
- `lgfx::v1::LGFX_Device::i2cRel` :180 [esp8266] — **called by** lgfx::v1::LGFX_Device::i2cStart, lgfx::v1::LGFX_Device::i2cStop, lgfx::v1::LGFX_Device::i2cWriteByte
- `lgfx::v1::LGFX_Device::i2cLow` :185 [esp8266] — **called by** lgfx::v1::LGFX_Device::i2cStart, lgfx::v1::LGFX_Device::i2cStop, lgfx::v1::LGFX_Device::i2cWriteByte
- `lgfx::v1::LGFX_Device::i2cStart` :191 [esp8266] — **calls** lgfx::v1::LGFX_Device::i2cDelay, lgfx::v1::LGFX_Device::i2cLow, lgfx::v1::LGFX_Device::i2cRel, lgfx::v1::LGFX_Device::i2cScl, lgfx::v1::LGFX_Device::i2cSda · **called by** lgfx::v1::LGFX_Device::display, lgfx::v1::LGFX_Device::oledSendCmds, lgfx::v1::LGFX_Device::startWrite
- `lgfx::v1::LGFX_Device::i2cStop` :198 [esp8266] — **calls** lgfx::v1::LGFX_Device::i2cDelay, lgfx::v1::LGFX_Device::i2cLow, lgfx::v1::LGFX_Device::i2cRel, lgfx::v1::LGFX_Device::i2cScl, lgfx::v1::LGFX_Device::i2cSda · **called by** lgfx::v1::LGFX_Device::display, lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::oledSendCmds
- `lgfx::v1::LGFX_Device::i2cWriteByte` :205 [esp8266] — **calls** lgfx::v1::LGFX_Device::i2cDelay, lgfx::v1::LGFX_Device::i2cLow, lgfx::v1::LGFX_Device::i2cRel, lgfx::v1::LGFX_Device::i2cScl, lgfx::v1::LGFX_Device::i2cSda · **called by** lgfx::v1::LGFX_Device::display, lgfx::v1::LGFX_Device::oledSendCmds, lgfx::v1::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::writeCommand
- `lgfx::v1::LGFX_Device::i2cSetupPins` :221 [esp8266] — **calls** lgfx::v1::LGFX_Device::i2cScl, lgfx::v1::LGFX_Device::i2cSda, pinMode · **called by** lgfx::v1::LGFX_Device::init
- `lgfx::v1::LGFX_Device::oledSendCmds` :226 [esp8266] — **calls** lgfx::v1::LGFX_Device::i2cAddr, lgfx::v1::LGFX_Device::i2cStart, lgfx::v1::LGFX_Device::i2cStop, lgfx::v1::LGFX_Device::i2cWriteByte · **called by** lgfx::v1::LGFX_Device::display, lgfx::v1::LGFX_Device::init, lgfx::v1::LGFX_Device::invertDisplay, lgfx::v1::LGFX_Device::setBrightness, lgfx::v1::LGFX_Device::writeCommand
- `lgfx::v1::LGFX_Device::setPanel` :235 [esp8266] — **called by** LGFX_ESP8266_ST7735::LGFX_ESP8266_ST7735
- `lgfx::v1::LGFX_Device::setPanel` :241 [esp8266] — **called by** LGFX_SSD1306::LGFX_SSD1306
- `lgfx::v1::LGFX_Device::init` :246 [esp8266] — **calls** delay, digitalWrite, lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::hspiInit, lgfx::v1::LGFX_Device::hspiWriteByte, lgfx::v1::LGFX_Device::i2cScl, lgfx::v1::LGFX_Device::i2cSda, lgfx::v1::LGFX_Device::i2cSetupPins, lgfx::v1::LGFX_Device::oledSendCmds, lgfx::v1::LGFX_Device::setRotation, lgfx::v1::LGFX_Device::st7735Init, lgfx::v1::LGFX_Device::startWrite, pinMode · **called by** appSetup, platformBeginSsd1306Menu
- `lgfx::v1::LGFX_Device::setRotation` :280 [esp8266] — **calls** lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::sendCmd, lgfx::v1::LGFX_Device::sendData, lgfx::v1::LGFX_Device::startWrite · **called by** appSetup, lgfx::v1::LGFX_Device::init, platformBeginSsd1306Menu
- `lgfx::v1::LGFX_Device::setSwapBytes` :302 [esp8266] — **called by** appSetup
- `lgfx::v1::LGFX_Device::setBrightness` :303 [esp8266] — **calls** lgfx::v1::LGFX_Device::oledSendCmds · **called by** platformSsd1306Clean
- `lgfx::v1::LGFX_Device::getBrightness` :307 [esp8266] — **called by** platformSsd1306Clean
- `lgfx::v1::LGFX_Device::setAutoDisplay` :308 [esp8266] — **called by** platformBeginSsd1306Menu
- `lgfx::v1::LGFX_Device::writeCommand` :309 [esp8266] — **calls** lgfx::v1::LGFX_Device::i2cWriteByte, lgfx::v1::LGFX_Device::oledSendCmds, lgfx::v1::LGFX_Device::sendCmd · **called by** oled2::i2cCommands, platformSsd1306Clean
- `lgfx::v1::LGFX_Device::invertDisplay` :314 [esp8266] — **calls** lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::oledSendCmds, lgfx::v1::LGFX_Device::sendCmd, lgfx::v1::LGFX_Device::startWrite
- `lgfx::v1::LGFX_Device::startWrite` :318 [esp8266] — **calls** lgfx::v1::LGFX_Device::i2cAddr, lgfx::v1::LGFX_Device::i2cStart, lgfx::v1::LGFX_Device::i2cWriteByte · **called by** lgfx::v1::LGFX_Device::drawPixel, lgfx::v1::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::init, lgfx::v1::LGFX_Device::invertDisplay, lgfx::v1::LGFX_Device::pushImage, lgfx::v1::LGFX_Device::setRotation, menuFontBeginTft, oled2::i2cCommands, platformBeginPixels, platformSsd1306Clean, wifiCaretBlinkTick
- `lgfx::v1::LGFX_Device::endWrite` :328 [esp8266] — **calls** lgfx::v1::LGFX_Device::hspiWait, lgfx::v1::LGFX_Device::i2cStop · **called by** lgfx::v1::LGFX_Device::drawPixel, lgfx::v1::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::init, lgfx::v1::LGFX_Device::invertDisplay, lgfx::v1::LGFX_Device::pushImage, lgfx::v1::LGFX_Device::setRotation, menuFontEndTft, oled2::i2cCommands, platformEndPixels, platformSsd1306Clean, wifiCaretBlinkTick
- `lgfx::v1::LGFX_Device::setAddrWindow` :335 [esp8266] — **calls** lgfx::v1::LGFX_Device::hspiWrite4, lgfx::v1::LGFX_Device::sendCmd · **called by** lgfx::v1::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::pushImage, lgfx::v1::LGFX_Device::setWindow, lgfx::v1::LGFX_Device::writePixel
- `lgfx::v1::LGFX_Device::setWindow` :344 [esp8266] — **calls** lgfx::v1::LGFX_Device::setAddrWindow · **called by** platformLcdPixels
- `lgfx::v1::LGFX_Device::writePixels` :345 [esp8266] — **calls** lgfx::v1::LGFX_Device::hspiWait, lgfx::v1::hspiReg · **called by** lgfx::v1::LGFX_Device::fillRect, lgfx::v1::LGFX_Device::pushImage, lgfx::v1::LGFX_Device::pushPixels, lgfx::v1::LGFX_Device::writePixel, platformLcdPixels
- `lgfx::v1::LGFX_Device::pushPixels` :365 [esp8266] — **calls** lgfx::v1::LGFX_Device::writePixels
- `lgfx::v1::LGFX_Device::pushImage` :366 [esp8266] — **calls** lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::setAddrWindow, lgfx::v1::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::writePixels
- `lgfx::v1::LGFX_Device::fillRect` :369 [esp8266] — **calls** lgfx::v1::LGFX_Device::drawPixel, lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::setAddrWindow, lgfx::v1::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::writePixels · **called by** convStackTft, drawSplashScreen, lgfx::v1::LGFX_Device::drawFastHLine, lgfx::v1::LGFX_Device::drawFastVLine, lgfx::v1::LGFX_Device::fillScreen, memViewDrawBodyTft, memViewDrawMenuTft, menuLogRenderSavedFile, menuRenderConsole, menuTftHeader, platformSaveUiClearMap, platformSaveUiPaintRect, renderLcdWorld, renderMenuPageTft, renderMenuScreenTft, renderServerStatsDisplay, renderWifiManagerTft, saveUiDrawTextAndBar, wifiKeyboardTftFill
- `lgfx::v1::LGFX_Device::fillScreen` :387 [esp8266] — **calls** lgfx::v1::LGFX_Device::fillRect · **called by** appSetup, drawSplashScreen, lgfx::v1::LGFX_Device::clear, maNwStart, menuTftHeader, platformBeginSsd1306Menu, platformOledDirectProbe, platformOledMenuClear, platformSaveUiBegin, renderServerStatsDisplay, renderWifiManagerTft, startWorldFromMenu, wifiKeyboardTftClear
- `lgfx::v1::LGFX_Device::clear` :388 [esp8266] — **calls** lgfx::v1::LGFX_Device::fillScreen
- `lgfx::v1::LGFX_Device::writePixel` :389 [esp8266] — **calls** lgfx::v1::LGFX_Device::setAddrWindow, lgfx::v1::LGFX_Device::writePixels · **called by** lgfx::v1::LGFX_Device::drawPixel, menuFontPixelTft
- `lgfx::v1::LGFX_Device::drawPixel` :401 [esp8266] — **calls** lgfx::v1::LGFX_Device::endWrite, lgfx::v1::LGFX_Device::startWrite, lgfx::v1::LGFX_Device::writePixel · **called by** drawSplashScreen, lgfx::v1::LGFX_Device::fillRect, menuAboutSpriteTft, platformOledDirectProbe, platformOledMenuDrawPixel, tftGrassBlock
- `lgfx::v1::LGFX_Device::drawFastHLine` :405 [esp8266] — **calls** lgfx::v1::LGFX_Device::fillRect · **called by** lgfx::v1::LGFX_Device::drawRect, menuTftHeader, renderLcdWorld, renderMenuPageTft, renderWifiManagerTft, wifiKeyboardTftLine
- `lgfx::v1::LGFX_Device::drawFastVLine` :406 [esp8266] — **calls** lgfx::v1::LGFX_Device::fillRect · **called by** lgfx::v1::LGFX_Device::drawRect
- `lgfx::v1::LGFX_Device::drawRect` :407 [esp8266] — **calls** lgfx::v1::LGFX_Device::drawFastHLine, lgfx::v1::LGFX_Device::drawFastVLine · **called by** memViewDrawMenuTft, platformSaveUiBegin, wifiKeyboardTftRect
- `lgfx::v1::LGFX_Device::display` :411 [esp8266] — **calls** lgfx::v1::LGFX_Device::display · **called by** platformBeginSsd1306Menu
- `lgfx::v1::LGFX_Device::display` :412 [esp8266] — **calls** lgfx::v1::LGFX_Device::i2cAddr, lgfx::v1::LGFX_Device::i2cStart, lgfx::v1::LGFX_Device::i2cStop, lgfx::v1::LGFX_Device::i2cWriteByte, lgfx::v1::LGFX_Device::oledSendCmds · **called by** lgfx::v1::LGFX_Device::display, oled2::present, platformPresentOledMenu
- `lgfx::v1::LGFX_Device::width` :434 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::height` :435 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::setTextSize` :436 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::setTextColor` :437 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::setTextColor` :438 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::setTextWrap` :439 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::setCursor` :440 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::print` :441 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::println` :442 [esp8266] — no calls or globals
- `lgfx::v1::LGFX_Device::printf` :443 [esp8266] — no calls or globals

## `platforms/nosdk8266/shim/SPI.h`

- `NosdkSPI::begin` :12 [esp8266] — **calls** NosdkSPI::setFrequency, nosdk_pin_function · **called by** oled2::probeStart, oled2::spiOpen
- `NosdkSPI::end` :20 [esp8266] — **calls** pinMode · **called by** oled2::probeStop, oled2::spiClose
- `NosdkSPI::setFrequency` :21 [esp8266] — **calls** nosdk_spi1_clock, nosdk_spi_clk_reg · **called by** NosdkSPI::begin, oled2::probeStart, oled2::spiOpen
- `NosdkSPI::setDataMode` :22 [esp8266] — **called by** oled2::probeStart, oled2::spiOpen
- `NosdkSPI::setBitOrder` :26 [esp8266] — **called by** oled2::probeStart, oled2::spiOpen
- `SPI` :31 (global) [esp8266] — **read by** oled2::probeStart, oled2::probeStop, oled2::spiClose, oled2::spiOpen

## `platforms/nosdk8266/shim/Schedule.h`

- `schedule_function` :2 [esp8266] — no calls or globals

## `platforms/nosdk8266/shim/initializer_list`

- `std::initializer_list::initializer_list<E>` :8 [esp8266] — no calls or globals
- `std::initializer_list::initializer_list<E>` :10 [esp8266] — no calls or globals
- `std::initializer_list::size` :11 [esp8266] — no calls or globals
- `std::initializer_list::begin` :12 [esp8266] — no calls or globals
- `std::initializer_list::end` :13 [esp8266] — **template calls** 1 unresolved

## `platforms/nosdk8266/shim/memory`

- `std::shared_ptr::release` :11 [esp8266] — **called by** std::shared_ptr::operator=, std::shared_ptr::~shared_ptr<T>
- `std::shared_ptr::shared_ptr<T>` :21 [esp8266] — **called by** filesApiBundle, filesApiDownload
- `std::shared_ptr::shared_ptr<T>` :22 [esp8266] — no calls or globals
- `std::shared_ptr::shared_ptr<T>` :23 [esp8266] — no calls or globals
- `std::shared_ptr::~shared_ptr<T>` :24 [esp8266] — **calls** std::shared_ptr::release
- `std::shared_ptr::operator=` :25 [esp8266] — **calls** std::shared_ptr::release · **indirect** via this
- `std::shared_ptr::get` :29 [esp8266] — no calls or globals
- `std::shared_ptr::operator->` :30 [esp8266] — **called by** filesApiBundle, filesApiDownload
- `std::shared_ptr::operator*` :31 [esp8266] — no calls or globals
- `std::shared_ptr::operator bool` :32 [esp8266] — **template calls** 1 unresolved · **called by** filesApiDownload

## `platforms/nosdk8266/shim/new`

- `operator new` :12 [esp8266] — no calls or globals
- `operator delete` :16 [esp8266] — no calls or globals
- `operator delete[]` :17 [esp8266] — no calls or globals
- `operator new` :18 [esp8266] — no calls or globals
- `operator new[]` :19 [esp8266] — no calls or globals
- `operator delete` :20 [esp8266] — no calls or globals
- `operator delete[]` :21 [esp8266] — no calls or globals

## `platforms/nosdk8266/shim/user_interface.h`

- `system_get_free_heap_size` :6 [esp8266] — no calls or globals

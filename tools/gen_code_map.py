#!/usr/bin/env python3
"""Regenerate docs/MAP.md: a compact code index so an AI (or you) can find a function
without opening whole files.  Usage: python3 tools/gen_code_map.py [repo_root]
Line numbers go stale after edits; rerun this script before sharing the map."""
import os,re,sys,datetime,hashlib
from paths import FIRMWARE_DIR, ROOT as REPO_ROOT
ROOT=os.path.abspath(sys.argv[1]) if len(sys.argv)>1 else REPO_ROOT
# path -> (mode, purpose).  mode: cpp | js | both | none
FIRMWARE={
'minespclone.ino':('none','Arduino entry: streaming diagnostics option, setup() and loop().'),
'minespclone_app.h':('none','Application include order for the sketch, bare-metal ports and host adapters.'),
'types.h':('cpp','Shared types: EngineConfig, BlockID, SubChunkResidency, ChunkColumn, RayHit, PlayerState, SavedWorldMeta.'),
'noise.h':('cpp','Deterministic hashing and 2D/3D noise.'),
'codec.h':('cpp','R55 record framing and FNV-style checksum.'),
'engine_state.h':('none','Global engine state (world ring, pool, player, config instance).'),
'engine_config.h':('none','Compile-time limits and defaults.'),
'engine.h':('none','Single-translation-unit include order for the engine core.'),
'generator.h':('cpp','Procedural terrain: climate, rivers, shores, caves, trees; generateSubchunk, applyWorldPreset.'),
'world.h':('none','World core entry (Refactor v2 Phase 4): includes the six parts below in order.'),
'pool.h':('cpp','World part: subchunk pool, eviction diagnostics, chunk/voxel record access.'),
'world_console.h':('cpp','World part: chunk-fail state, stream stats, console commands.'),
'voxels.h':('cpp','World part: worldGetVoxel/worldSetVoxel, residency queries, region log, unloadSubChunk.'),
'gen_jobs.h':('cpp','World part: LoadResult, worldCommitGenerated, terrain generation jobs.'),
'streaming.h':('cpp','World part: loadSingleSubChunk, evictFarthestSubChunk, stream order, update3DChunkStreaming.'),
'pool_lifecycle.h':('cpp','World part: pool window allocation, view distance, resetPoolAndGrid, initNewWorld, shiftWorldRing.'),
'region.h':('cpp','R55 region store (namespace regionstore): scan, append, compact, dirty overlays, map statuses.'),
'storage.h':('cpp','Persistence: dirty-save queue, world meta read/write, full save, compaction orchestration, save-progress hooks.'),
'save_map.h':('cpp','LCD save-progress map layout and diff helpers.'),
'physics.h':('cpp','Player physics step (movement, collision, jump, free-fly).'),
'renderer.h':('cpp','Rendering entry: includes the render pieces below in order, then engineRenderViewport.'),
'atlas.h':('cpp','Texture atlas tables, palette LUT, texel cache (split from renderer.h).'),
'sky.h':('cpp','Sky colour and clouds (split from renderer.h).'),
'palette.h':('cpp','Strip buffer, RGB565 palette, initTexturesAndPalette (split from renderer.h).'),
'hdda.h':('cpp','HDDA tracer (traceRaySpecialized) and strip renderer (split from renderer.h).'),
'vertical_sweep.h':('cpp','Vertical sweep renderer (split from renderer.h).'),
'plane_sweep.h':('cpp','Plane sweep renderer, SoA and AoS (split from renderer.h).'),
'device_platform.h':('cpp','ESP platform adapter: LittleFS file ops, displays (ST7735, SSD1306), heap trace, yield.'),
'device_session.h':('cpp','App states, config load/save, start/stop world from menu.'),
'device_app.h':('cpp','appSetup / appLoop and camera command handling.'),
'device_ui.h':('cpp','UI entry (Refactor v2 Phase 4): includes the menu parts in order and keeps the pinned-status helpers, splash, caret blink, renderMenuScreen and renderFrame.'),
'menu_model.h':('cpp','UI part: menu item record, menu/status state, TFT status footer, page/state maps, descriptions, pool/view hints.'),
'log_viewer.h':('cpp','UI part: saved-log viewer (visual rows, scroll, file window) and the About screen.'),
'menu_settings.h':('cpp','UI part: MenuInput/MenuSetting, per-row value and action functions, menu_settings[] table, menuBuildItems.'),
'wifi_manager.h':('cpp','UI part: Wi-Fi manager state, scan polling, connect, password keyboard actions, page input.'),
'menu_input.h':('cpp','UI part: page enter/leave, descriptor actions, handleMenuAction, serial remote, updateMenuInput.'),
'device_ui_tft.h':('cpp','ST7735 drawing (V63cs): save progress, menu descriptions/console, saved-log viewer, Wi-Fi manager and keyboard, menu screen, gameplay HUD.'),
'device_ui_oled.h':('cpp','SSD1306 drawing (V63cs): menu canvas/panel/preview, special screens, menu screen, OLED-only gameplay.'),
'device_log.h':('cpp','Session-log recorder (V63cs): Log to Flash state, PX1 writer, sessions, trimming, options, LogReader, platformLogImpl.'),
'device_player.h':('cpp','Gameplay input to engineStepPhysics (V63cs).'),
'device_px1_bench.h':('cpp','Experimental > Benchmark PX1-K: every log option timed on the device, results in /logs/px1bench.txt (V63dk).'),
'device_oled_2bit.h':('cpp','Experimental > OLED Special Mode: grey-mode settings (saved/live) and declarations used by the menu (V63dz/V63ea).'),
'device_oled_2bit_impl.h':('cpp','Includes grey_spi.h, grey_i2s.h, grey_session.h, grey_demo.h. OLED grey sessions: 1-4 planes, I2C / SPI / SPI Async (Timer1) / I2S / I2S Async (SLC DMA) transports, tuning demo with HUD and Apply dialog, /oled2.cfg (V63ea).'),
'grey_spi.h':('cpp','OLED grey piece of device_oled_2bit_impl.h (Refactor v2 Phase 4): wiring, session globals, SPI FIFO + Timer1 and ESP32 DMA transports.'),
'grey_i2s.h':('cpp','OLED grey piece of device_oled_2bit_impl.h: I2S + SLC DMA transport (ESP8266).'),
'grey_session.h':('cpp','OLED grey piece of device_oled_2bit_impl.h: transport dispatch, panel commands, streams, session start/stop, present, /oled2.cfg.'),
'grey_demo.h':('cpp','OLED grey piece of device_oled_2bit_impl.h: SPI probe, gameplay body, tuning demo and lab.'),
'oled_2bit_core.h':('cpp','OLED grey core (V63ea, host-tested): shared preamble; includes the four pieces below in order.'),
'phase_encoder.h':('cpp','OLED grey core piece: FlashText helpers and the I2C phase encoder for the SPI FIFO.'),
'plane_stream.h':('cpp','OLED grey core piece: PlaneStream, ChunkPrefetch, levels, demo drawing, HUD, SPI probe.'),
'grey_settings.h':('cpp','OLED grey core piece: Transport, Settings, mux, plane time, clamp, session commands.'),
'grey_rows.h':('cpp','OLED grey core piece: settings Row/PageItem, rowText, rowAdjust.'),
'esp8266_slc_i2s_regs.h':('cpp','SLC DMA + I2S register macros, SLC IRQ and audio-clock enable for the bare-metal nosdk8266 / nonos8266 I2S OLED transports (VNEXT).'),
'oled_2bit_i2s.h':('cpp','OLED grey over the ESP8266 I2S transmitter: phase stream -> one 32-bit word per SCL cycle (WS = SCL, DOUT = SDA), slot map + calibration, I2S dividers (VNEXT, host-tested).'),
'device_diagnostics.h':('cpp','RTC crash records, breadcrumbs, heap/stack snapshots, storage-operation tracing.'),
'device_scheduler_diagnostics.h':('none','Scheduler diagnostics hooks.'),
'device_font.h':('none','Device font adapter.'),
'device_oled_menu.h':('cpp','SSD1306 128x64 menu canvas and renderer.'),
'device_oled_transport.h':('none','OLED framebuffer transport.'),
'device_ui_keyboard_renderer.h':('none','Shared on-screen keyboard renderer.'),
'menu_console.h':('cpp','Rolling menu console ring buffer with ANSI colors and history.'),
'menu_database.h':('cpp','Menu page/item IDs, actions, descriptors.'),
'menu_tft_descriptions.h':('none','Flash-resident TFT menu descriptions keyed by item ID.'),
'fonts.h':('cpp','Font loader/renderer (font_load, font_draw, font_string, font_width). Glyph data in fonts/.'),
'device_files.h':('both','/files read-only LittleFS browser: path checks, paged list/stat/read/download handlers, embedded page (hex, R55 inspector, ZIP and map-JSON export). Needs adminAuth from server.h.'),
'server.h':('both','ESPAsyncWebServer: embedded browser controller page, WebSocket, admin routes, Wi-Fi config.'),
}
# Phase 3 layout: headers live in firmware/minespclone/src/<area>/. Locate each described file by its base name.
SRC_DIR=f'{FIRMWARE_DIR}/src'
SRC_FILES={}
for _r,_d,_fs in os.walk(os.path.join(ROOT,SRC_DIR)):
    for _f in _fs:
        _rel=os.path.relpath(os.path.join(_r,_f),os.path.join(ROOT,FIRMWARE_DIR)).replace(os.sep,'/')
        SRC_FILES.setdefault(_f,_rel)
P={f'{FIRMWARE_DIR}/{SRC_FILES.get(name,name)}': info for name,info in FIRMWARE.items()}
P.update({
'platforms/nosdk32/nosdk32_boot.c':('cpp','nosdk32 (bare-metal classic ESP32) runtime: call_start_cpu0 entry, watchdog disable, CCOUNT timing, polled UART0/GPIO/VSPI, ROM SPI flash calls, free-list heap, newlib stubs.'),
'platforms/nosdk32/main.cpp':('none','nosdk32 entry translation unit: includes the firmware headers against platforms/nosdk32/shim and calls appSetup/appLoop.'),
'platforms/nosdk32/build-nosdk32.sh':('none','Builds nosdk32 with xtensa-esp32-elf-gcc (MAIN_MHZ=240/160/80) into an app image for 0x10000.'),
'platforms/nosdk32/make-merged-bin.py':('none','Wraps a nosdk32 0x10000 app image with bootloader + partitions into a 4 MB merged image for emulators.'),
'platforms/nosdk32/shim/Arduino.h':('cpp','nosdk32 Arduino shim (String, Serial, millis, pins) over nosdk32_boot.c.'),
'desktop/native_platform.h':('cpp','Native (desktop) platform adapter: file ops, timing, pixels.'),
'desktop/native_sdl.cpp':('cpp','SDL2 desktop frontend: window, input, presentation.'),
'desktop/native_smoke.cpp':('cpp','Native smoke test of the engine adapter.'),
'engine/simulator.cpp':('cpp','WASM adapter and lab/diagnostic exports used by the browser.'),
'web/simulator.html':('js','Browser simulator UI: viewport, controls, touch, console, scenes, settings.'),
'web/map.html':('none','Map / volumetric inspector page markup and styles.'),
'web/map.js':('js','Map / volumetric inspector logic (inside one IIFE).'),
'web/scene.js':('js','SceneCodec: portable scene encode/decode, legacy import/export, archives.'),
'web/lab.js':('js','createLab: wrapper around the WASM exports.'),
'web/ray_inspector.js':('js','createRayInspector: ray plot panel.'),
'web/preview.js':('none','Preview helper.'),
'web/status.html':('none','Opens the status board: redirects to doc.html?f=docs/DEVELOPMENT.md with a 60 s reload.'),
'web/doc.html':('js','GitHub-style Markdown viewer for Pages (marked + GitHub CSS from CDN, built-in fallback renderer); ?f=path.md, ?refresh=seconds.'),
'web/index.html':('none','Web entry page.'),
'tests/cpp/streaming_failure_test.cpp':('none','Streaming failure and scale tests (stress, burst recovery, ring shifts); build with g++ -std=c++17 -O1 ... -lm.'),
'tests/files/handlers_test.cpp':('none','Host test of device_files.h handlers (ESP8266 and ESP32 variants) against mocks; run with a scratch copy of a saves tree.'),
'tests/ui/ui_harness.cpp':('cpp','Host characterization test for the TFT menu: compiles the real ESP8266 firmware headers against mocks, snapshots every page (labels, values, description IDs), Select/adjust results and cursor wrap, and smoke-renders each page.'),
'tests/ui/run.sh':('none','Builds and runs the UI harness; compares with tests/ui/golden/menu_snapshot.txt (--update rewrites it).'),
'tools/paths.py':('none','Repository-relative firmware directory and version header for tools and workflows.'),
'tools/release_bump.py':('none','Assigns version IDs to merged changelog fragments (docs/changes/*.md): CHANGELOG entry, version_history note, MINESPCLONE_VERSION, DEVELOPMENT.md header, VNEXT placeholder; --check / --dry-run. Run by .github/workflows/version-bump.yml.'),
'tests/cpp/release_bump_test.sh':('none','Host test for tools/release_bump.py on a scratch copy (ID sequence, two fragments, version override, bad fragments).'),
'docs/changes/README.md':('none','Changelog fragment format: PRs add docs/changes/<name>.md instead of bumping the version.'),
'tests/ui/web_routes_test.cpp':('none','Host test: real initWifiAndWebSocket() registers all routes behind one handler; methods, 404s, trailing slash.'),
'tests/cpp/route_table_test.cpp':('none','Native test for the compact route table (route_table.h).'),
'tests/ui/golden/menu_snapshot_oled.txt':('none','Golden OLED snapshot: shared description rows, marquee travel and framebuffer hashes per page/cursor.'),
'tests/cpp/oled_marquee_state_test.cpp':('none','Native test for the OLED description split and marquee state machine (device_oled_menu.h).'),
'tests/ui/golden/menu_snapshot.txt':('none','Golden menu snapshot produced by the current hard-coded menu; a table-driven refactor must reproduce it.'),
'tests/ui/mock/Arduino.h':('none','Mock Arduino-ESP8266 core: String, Serial, ESP, PSTR/F, controllable millis() and free heap.'),
'tests/ui/mock/FS.h':('none','Host-backed LittleFS mock (File, Dir, FSInfo) rooted at g_fs_root; LittleFS.h wraps it.'),
'tests/ui/mock/ESP8266WiFi.h':('none','Mock WiFi and IPAddress.'),
'tests/ui/mock/ESPAsyncWebServer.h':('none','Mock AsyncWebServer, AsyncWebSocket and request objects.'),
'tests/ui/mock/LovyanGFX.hpp':('none','Mock LovyanGFX display with a 128x128 RGB565 framebuffer and TFT_* colours.'),
'tests/files/page_test.js':('none','Node test of the /files page script: R55 inspector, export completeness, display cap boundaries, map import.'),
'tests/cpp/native_test.cpp':('none','Main native engine regression suite.'),
'scripts/build-wasm.sh':('none','Build the WASM simulator.'),
'scripts/run-webserver.bat':('none','Serve the web/ folder locally.'),
})
LOOKUP=[
('Chunk streaming, loading, eviction','world.h: update3DChunkStreaming, loadSingleSubChunk, evictFarthestSubChunk, shiftWorldRing, worldPreloadSpawnArea'),
('Pool / memory slots','world.h: poolTake, poolRelease, tryAllocatePoolBuffer, resetPoolAndGrid'),
('Saving and loading a world','storage.h: saveOneDirtySubChunk, serviceDirtySaveQueue, saveFullWorldStateToFlash, readSavedWorldMeta, readStoredSubchunk'),
('Region files, compaction, dirty overlays','region.h: regionstore::scanDetailed, append, compact, compactWorld'),
('Terrain generation','generator.h: terrainHeight, generateSubchunk, applyWorldPreset'),
('Ray rendering','renderer.h: traceRaySpecialized, renderVerticalSweep, renderPlaneSweepSoA/AoS, engineRenderViewport'),
('Player movement and collision','physics.h: engineStepPhysics'),
('Menus (TFT/OLED)','menu_settings.h: menuBuildItems; menu_input.h: handleMenuAction; device_ui_tft.h: renderMenuScreenTft; device_ui_oled.h: renderOledMenuScreen; menu_database.h for IDs'),
('Menu log / console on device','device_log.h: menuLog* recorder, LogReader, platformLogImpl; log_viewer.h: saved-log viewer; device_ui_tft.h: menuRenderConsole; menu_console.h'),
('Wi-Fi setup','wifi_manager.h: wifiManager* logic; device_ui_tft.h / device_ui_oled.h: its screens; server.h: applyWifiConfig, initWifiAndWebSocket'),
('Web server, WebSocket, admin','server.h: adminRoutes, onAsyncWsEvent, serviceAdmin, broadcastTelemetry'),
('Crash / heap / stack diagnostics','device_diagnostics.h'),
('File access on ESP','device_platform.h: platformOpen ... platformVisitRegionFiles'),
('WASM exports and lab diagnostics','engine/simulator.cpp: lab* functions'),
('Browser scene import/export','web/scene.js: SceneCodec (fromLegacy, encode, decode, namedKeys)'),
('Map inspector','web/map.js, web/map.html'),
('menu behaviour (pages, items, Select/adjust)','menu_settings.h: menuBuildItems; menu_model.h: menuTftItemIdForIndex; menu_input.h: handleMenuAction; pinned by tests/ui/golden/menu_snapshot.txt (TFT) and menu_snapshot_oled.txt (OLED)'),
('/files browser','device_files.h: filesApiList, filesApiRead, filesApiDownload, fileRoutes; tests in tests/files/'),
('Streaming failures and retries','world.h: chunkFail* helpers, streamRetryOneFailed, loadSubChunkResult; tests/cpp/streaming_failure_test.cpp'),
('Version numbers, changelog on merge','docs/changes/README.md, tools/release_bump.py, .github/workflows/version-bump.yml'),
('Bare-metal ESP32 (nosdk32)','platforms/nosdk32/nosdk32_boot.c: call_start_cpu0, nosdk32_clock_init, nosdk32_partitions_init, nosdk32_vspi_*, nosdk_flash_*; platforms/nosdk32/build-nosdk32.sh; shims in platforms/nosdk32/shim/'),
('Project status / roadmap','docs/DEVELOPMENT.md (live board, web/status.html), docs/ROADMAP.md'),
]
def syms(path,mode):
    out=[];seen=set()
    try: lines=open(path,encoding='utf-8',errors='replace').read().split('\n')
    except Exception: return out
    for i,l in enumerate(lines,1):
        m=None
        if mode in('cpp','both'):
            m=re.match(r'^(?:static\s+|inline\s+|constexpr\s+|template\s*<[^>]*>\s*)*(?:struct|enum(?:\s+class)?|namespace|class)\s+(\w+)',l)
            if not m:
                m=re.match(r'^(?:static\s+|inline\s+|IRAM_ATTR\s+|constexpr\s+|extern\s+"C"\s+)*(?:[A-Za-z_][\w:<>\*&]*\s+[\*&]*)+([A-Za-z_]\w*)\s*\([^;]*$',l)
                if m and m.group(1) in('if','for','while','switch','return','else'): m=None
        if not m and mode in('js','both'):
            m=re.match(r'^ {0,4}(?:async\s+)?function\s+([A-Za-z_]\w*)\s*\(',l) or re.match(r'^ {0,4}(?:const|let|var)\s+([A-Za-z_]\w*)\s*=\s*(?:async\s*)?(?:\(|function|class)',l) or re.match(r'^ {0,4}class\s+(\w+)',l)
        if m and m.group(1) not in seen:
            seen.add(m.group(1)); out.append((i,m.group(1)))
    return out
def info(p):
    full=os.path.join(ROOT,p)
    b=open(full,'rb').read()
    return len(b),b.count(b'\n')+1
rows=[];detail=[]
for p,(mode,desc) in P.items():
    if not os.path.exists(os.path.join(ROOT,p)): continue
    sz,ln=info(p)
    rows.append((p,sz,ln,desc))
    s=syms(os.path.join(ROOT,p),mode)
    if s and (sz>6000):
        detail.append((p,sz,ln,s))
# unlisted source files
known=set(P)
extra=[]
for d in(FIRMWARE_DIR,*sorted(os.path.relpath(r,ROOT).replace(os.sep,'/') for r,_x,_y in os.walk(os.path.join(ROOT,SRC_DIR)) if os.path.basename(r)!='fonts'),'desktop','engine','web','tests/cpp','tests/files','tests/ui','tests/ui/golden','tests/ui/mock','tests/javascript','tools','docs','docs/changes'):
    dd=os.path.join(ROOT,d)
    if not os.path.isdir(dd): continue
    for f in sorted(os.listdir(dd)):
        rp=f'{d}/{f}'
        if rp in known or not os.path.isfile(os.path.join(dd,f)): continue
        if f.endswith(('.exe',)): continue
        extra.append(rp)
o=[]
o.append('# Code map\n')
WITA=datetime.timezone(datetime.timedelta(hours=8))
now=datetime.datetime.now(WITA).strftime('%Y-%m-%d %H:%M:%S')
h=hashlib.sha256()
for p_,_,_,_ in rows:
    h.update(p_.encode()); h.update(open(os.path.join(ROOT,p_),'rb').read())
o.append(f'Generated {now} WITA (UTC+08:00) by `tools/gen_code_map.py`. Source fingerprint: `{h.hexdigest()[:12]}` (hash of the indexed files). Line numbers match the tree at generation time; if you changed a file since then, regenerate before sharing.\n')
o.append('Purpose: give an AI (or yourself) enough structure to ask for one function or one file instead of pasting the whole project. Paste this file first, then send only the file or line range you need.\n')
o.append('## Architecture in one paragraph\n')
o.append('Single translation unit. `minespclone.ino` includes `minespclone_app.h`, which loads `device_platform.h` (the platform adapter), then `engine.h` (types, noise, codec, engine_state, world, renderer, engine_config, physics), then the device layer (session, UI, app). The same engine builds natively (`desktop/native_platform.h`) and for the browser (`engine/simulator.cpp`, WASM). Storage is R55 region files under `/wN/` (`region.h`, `storage.h`).\n')
o.append('## Where to look\n')
o.append('| Topic | Where |\n|---|---|')
for a,b in LOOKUP: o.append(f'| {a} | {b} |')
o.append('\n## Files\n')
o.append('| File | Bytes | Lines | Purpose |\n|---:|---:|---:|---|')
for p,sz,ln,desc in rows: o.append(f'| `{p}` | {sz} | {ln} | {desc} |')
if extra:
    o.append('\nOther files present (not described above): '+', '.join(f'`{e}`' for e in extra[:60])+(' ...' if len(extra)>60 else '')+'.')
# docs/MAP-TREE.md (tools/symbol_deps.py tree): one line per function / global with its calls, globals and
# callers. The symbol index below points at that line as (Tn) instead of repeating the tree here.
TREE={}
tree_path=os.path.join(ROOT,'docs','MAP-TREE.md')
if os.path.exists(tree_path):
    cur=None
    for tn,tl in enumerate(open(tree_path,encoding='utf-8',errors='replace').read().split('\n'),1):
        mh=re.match(r'^## `([^`]+)`',tl)
        if mh: cur=mh.group(1); continue
        mt=re.match(r'^- `([^`]+)` :(\d+)',tl)
        if mt and cur:
            nm=mt.group(1).split('::')[-1]
            TREE.setdefault((cur,nm),tn)
o.append('\n## Symbol index (files over 6000 bytes)\n')
o.append('`name:line`. For C++ these are top-level structs, namespaces and functions; for JS, functions and constants indented at most four spaces.'
         +(' `(T812)` after a name means line 812 of [MAP-TREE.md](MAP-TREE.md), which lists what that function calls, which globals it reads and writes, and what calls it.' if TREE else '')+'\n')
for p,sz,ln,s in detail:
    o.append(f'### `{p}` ({ln} lines)\n')
    o.append(', '.join(f'{n}:{i}'+(f' (T{TREE[(p,n)]})' if (p,n) in TREE else '') for i,n in s[:150])+('' if len(s)<=150 else f' ... (+{len(s)-150} more)')+'\n')
open(os.path.join(ROOT,'docs','MAP.md') if len(sys.argv)<3 else sys.argv[2],'w',encoding='utf-8').write('\n'.join(o))
print('files',len(rows),'indexed',len(detail))

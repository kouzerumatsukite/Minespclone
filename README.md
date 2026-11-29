# V59b — Riverlands

Adds preset ID 4, Riverlands. Existing IDs and V59 save metadata and browser storage namespace are unchanged; V59 worlds are compatible with V59b. Do not downgrade a Riverlands save to V59. Riverlands uses Hills-like terrain with ground 13 and water 7 by default, warped 96-block value noise contours, a channel threshold of 7, and smooth banks up to 24 noise units. These thresholds are not physical widths. River water is static; channels do not guarantee downhill flow or ocean connections. Existing local water filling may also produce lakes. Caves remain active. Map River field mode shows the candidate channel/bank field even for non-Riverlands presets; only Riverlands applies it. Terrain and compression map remain procedural rather than saved-world views. Climate, oceans, Mixed, sparse residency, and flash persistence are deferred.

Validation: WASM build, five-preset terrain regression including saved-world reload and renderer pixel equality, river channel water check, native test, histogram accounting, Node JS syntax check. Physical firmware compilation, browser GUI and hardware performance remain untested. The default Riverlands map sample is available separately as a 256x256-block top-down material map (nearest-neighbor enlarged).

---

# V59 — Fixed-height terrain presets

New worlds are always 32 blocks high (four 8³ subchunks). Plains (default ground 8), Hills (12), Mountains (15), Superflat (5). Integer hashed value noise with smooth interpolation at multiple scales; mountain mask and warped ridges, and two intersecting 3D noise bands for caves in Hills and Mountains. Bedrock is preserved at Y=0; caves leave two surface layers intact. Trees are deterministic, confined to each column and absent in Superflat. The preset parameters are fixed defaults, not separate seeds; the LCD menu can still adjust base height and water level (water ignored in Superflat). Mountains cap at Y=29. The LCD height row is informational only.

Select a preset in the new-world LCD menu, or in `/admin` before starting an unused slot. Continuing an existing V59 slot restores its saved preset and ground/water settings, ignoring the new-slot preset selection. V59 metadata has a new magic and stores the terrain preset. **V58b and older saves cannot be continued in V59.** Existing old slot files are not automatically deleted; use an unused slot or explicitly recreate a slot in the LCD new-world menu (destructive). Back up before upgrading. EEPROM retains the existing configuration layout, with a version marker in spare byte +6; first upgrade resets terrain defaults to Plains but retains other valid settings. Browser storage uses a new `minespclone:v59:` namespace.

`map.html` selects any of the four presets independently of the simulator. Cache is cleared on switching presets. Existing top-down shaded terrain, local slice, compression and LRU histograms retained. `simulator.html` selects a new terrain on reset; reload restores the saved world. Map inspection is procedural, not a live view of saved edits.

Generation builds one temporary 344-byte subchunk and constructs the occupancy hierarchy once, then allocates only if nonempty. This avoids repeatedly rebuilding the hierarchy while generating voxels. Existing empty-subchunk representation is retained. Uniform-solid elision, improved loader/eviction priority, persistent generated terrain, and world editor are intentionally deferred. The existing loader may still stop at pool pressure even if some unclassified chunks are empty. Cave noise and flash loading are synchronous; ESP frame latency and stack/heap use not yet measured.

Validation: `sh build.sh`, `node test.js`, `node map_test.js`, `node map_stats_test.js`, `node terrain_test.js`, and native tests (`g++ -std=c++11 -O2 native_test.cpp -o native_test && ./native_test`, also with `-DENGINE_SMALL_POOL`). The terrain test samples 4096 subchunks per preset over X/Z -128..127 and checks bedrock, caves, flat height, mountain peaks, codec round trips and exact HDDA/Plane 4/8/16/32 pixels on each preset's spawn scene, including reload. Native and WASM tests pass; ESP build/hardware and interactive GUI remain untested. V58b benchmark reference checksums no longer apply to new terrain.

---

# V58 — Remote administration and configurable cache

Open `http://192.168.4.1/admin` on the default AP (or use the ESP's STA address). The existing controller at `/` links to it. Both pages and the WebSocket handshake use username `admin`, password `change-this-admin`; change `ADMIN_PASSWORD` in `main/server.h` before flashing. This is HTTP authentication, not TLS; use only on a trusted private network, never expose to the internet. Browser WebSocket authentication compatibility and Arduino builds still require hardware testing. The existing AP password is unchanged.

The admin page starts/continues a selected slot with one of the three existing play modes, saves, or saves and stops. Missing metadata with an existing region directory is refused rather than silently erased. Start/stop commands run in the main loop, including the legacy remote MENU command. Stopping after successful save releases the slab pool and lane workspace; failures keep the world running. Server mode remains the existing LCD stats/remote-control placeholder, not a functional WebGL gameplay server. LCD initialization is still mandatory. New-world overwrite and world import/export are not exposed in this release.

Engine settings: pool preference (0=auto or 24–platform maximum, currently capped at 252) and region cache entries 0–16. These and network credentials can be changed when the world is stopped. LCD Engine menu also exposes cache count. Cache preference persists in EEPROM spare bytes +4/+5 without changing EngineConfig layout. ESP/native caches allocate on heap; WASM reserves a separate fixed 16-entry backing store because its allocator is limited to two arenas. Zero disables cache reuse but keeps one 332-byte scratch entry; resizing allocates replacement before releasing old memory and preserves old settings on allocation failure. Existing compile-time default remains 2 ESP8266 / 4 otherwise. Actual entry size is platform dependent. Cache byte telemetry reports active slots, not the full WASM backing store.

Wi-Fi mode AP/AP+STA/STA (AP fallback on timeout), SSID and password can be entered in the browser, stored in existing EEPROM config; the 31-byte limit of the old fields is retained for both. Blank password denotes open network. Existing credentials are not returned by the page. Network changes may disconnect the browser. No network scan or AP credential editor yet. No encrypted credential storage or TLS. EEPROM commit return value is not checked by the inherited config writer. The status displays current preferences, not editable field auto-population. The command response is queue acceptance, not completion; status reports last operation result. The HTTP mailbox uses a critical section on ESP32 and cooperative callbacks on ESP8266; other legacy WS state remains as before. Physical board tests are still required.

Native tests cover resize, disable-reuse, existing cache and fault-injection tests, renderer checksums and large world. WASM build, Node rendering/storage test and compression map test pass. Browser/Arduino integration not run. `.r55` world format and browser storage namespace unchanged. Cooperative chunk loading and network chunk streaming remain future versions.

---

# V57 — Cached region indices

V57 preserves `.r55` storage and the browser storage namespace. No format migration. `REGION_CACHE_ENTRIES` defaults to 2 on ESP8266 and 4 otherwise; override at compile time (1–32). Each entry holds 64 record offsets (offset + 1, so zero means absent), a path, LRU age, valid-prefix length and state. Native sizeof entry is 332 bytes. The cache is static, not dynamically sized. No chunk payloads are cached. Missing dirty files and absence of both base and backup are cached. All storage mutations must go through regionstore; call invalidateCache after external modifications or storage replacement. Successful appends update the offset directly; failed writes and compaction invalidate entries. Directory deletion invalidates all entries. Cached reads still validate the requested record checksum.

Browser remote-control telemetry appends index hits/misses, empty-log hits, records scanned, average/max scan time and cache bytes. Counters are cumulative uint32 values, include compaction/append index accesses where applicable and can wrap. Timing counts scan() calls only; not generation or rendering. No hard real-time guarantee: cold log scans and recovery compaction remain synchronous. Cooperative indexing/loading is deferred. No hardware compilation or physical flash latency measurements yet.

Native tests cover cold scan, repeated warm lookups, append updates, negative hits, LRU eviction, compaction invalidation, prior fault injection and rendering checksums. External mutations in tests explicitly invalidate the cache to simulate a restart or storage replacement.

## Previous documentation

# V56 — Storage reliability update

V56 retains the V55 `.r55` disk format and browser storage namespace. No migration is required.

- A short trailing header or a valid header with an incomplete trailing payload can be recovered by compacting the valid prefix together with the prior snapshot. Appending then resumes in a fresh dirty log. This deliberately uses the existing temporary snapshot/backup protocol instead of relying on platform-specific file truncation.
- Complete malformed records, checksum failures and ambiguous I/O failures are not automatically erased. They require investigation or manual recovery.
- If both a primary and backup exist during compaction, the primary is validated before removing the stale backup and moving the primary into its place. This avoids deleting a newer primary merely because a backup exists.
- Native tests inject persistent mutation failures (including short writes) at 40 successive operation positions in compaction, check recoverability and retry, exercise every nonempty truncated suffix of a sample record, and verify complete corruption protection. Some positions exceed the number of operations and exercise successful completion.
- Native and WASM reference renderer checksums are unchanged. Build with `g++ -std=c++11 -O2 native_test.cpp -o native_test && ./native_test`, `sh build.sh`, and `node test.js`.

Limitations: recovery compaction requires temporary space and can block; failure retains the dirty overlay and is reported rather than ignored. Dirty index and negative lookup caches, cooperative loading, separate save/compaction status, and atomic world metadata updates remain future work. ESP adapter flush/close currently cannot reliably report all physical flash failures. Native fault injection is not physical power-loss testing. ESP8266/ESP32 compilation remains untested.

## Previous documentation (V55 and earlier)

# Minespclone V52 — hardware-adaptive pool

Open `main/main.ino` in Arduino IDE. In Engine / DRAM Tweak, select **Auto** (new device configurations default to Auto). Old EEPROM manual settings remain intact; select Auto explicitly to migrate. Pool allocation happens when a world is initialized, loaded or its grid is reset, not every frame. Automatic capacity is bounded by free heap minus reserve, grid capacity plus edit slots, and platform slot limit. Allocation retries reduce capacity by four slots, with a minimum allocation of 16. A failed allocation logs an error; no slots are exposed. The reserve is 14 KiB on ESP8266 and 36 KiB on ESP32. This is a policy, not a guarantee against later allocation failures. Pool memory remains allocated when individual chunks are evicted.

| Target | Grid maximum | Pool maximum | Slot index |
|---|---|---|---|
| ESP8266 | 48 x 48 x 32 | 144 | 8-bit |
| ESP32 / native / WASM | 128 x 128 x 32 | 1024 | 16-bit |

The configuration byte retains its previous EEPROM layout: zero means Auto; manual settings run from 24 to 144 (ESP8266) or 252 (ESP32), in increments of four. ESP32 fresh configuration defaults to a 96 x 96 window, but presets and existing worlds retain their own dimensions. Change Horiz Size in New World before creating a new world. Larger worlds cannot be loaded by small-grid firmware; the Continue path preserves the existing save if it cannot load it. Back up worlds before flashing. Vertical height remains limited to 16/24/32, and ray step budget still limits visibility. Larger grids incur streaming scan overhead.

LCD pin macros are grouped in main.ino. ESP8266 GPIO 14/13/4/5/16 are unchanged. ESP32 GPIO 18/23/5/27/33 and SPI2_HOST are example defaults for classic ESP32 DevKit; edit for your board. ESP32 uses the ordinary allocator, not an explicit PSRAM allocator. Actual ESP32 and ESP8266 builds and wiring are untested; no Arduino toolchain available. Existing ESP32 networking adapter remains preparatory; concurrent WebSocket callbacks have not been stress-tested. No codec, world transfer or WebGL client changes.

Native tests: `g++ -std=c++11 -O2 native_test.cpp -o native_test && ./native_test`; repeat with `-DENGINE_SMALL_POOL` for compact layout. Tests cover pool exhaustion, release/reuse, low simulated heap, larger procedural scene with 393 occupied slots, matching renderer checksums, and original reference scene. WASM lab remains pinned to the 40-slot reference scene for reproducibility; larger-grid tests currently run natively. WASM storage keeps the V51 namespace. Run `node test.js` for reference pixel comparisons. The prebuilt wasm is included.

## Earlier architecture and laboratory notes (historical)

# Minespclone V50 — architecture refactor

Open `main/main.ino` in Arduino IDE (the sketch folder must be named `main`), with `engine.h` and `server.h` beside it. Existing ESP8266 pin assignments, libraries, EEPROM layout, LittleFS file formats, WebSocket commands and benchmark camera token format are retained. Back up your world before flashing.

- `main/main.ino`: LCD configuration, platform adapter, EEPROM, menus, input, HUD and application loop.
- `main/engine.h`: single-translation-unit engine, terrain, sparse chunk pool, persistence logic, physics, projection, software renderers and optional profiling. Defaults to the original V48 axis selector (`PLANE_FAST_AXIS=0`); Newton reciprocal remains enabled (`FAST_SWEEP_RECIPROCAL=2`).
- `main/server.h`: Wi-Fi, HTTP, WebSocket handlers, embedded controller UI and telemetry. The application still coordinates benchmark/camera commands and menu state. ESP32 network include/sleep and filesystem directory branches are preparatory, not a tested ESP32 port; the LCD hardware config remains the original ESP8266 config.

## Adapter contract

Include `engine.h` once after defining `PlatformFile` (with bool conversion, size/read/write/seek/close), `PLATFORM_SEEK_CUR`, `ENGINE_IRAM`, `ENGINE_FLASH`, `platformOpen`, `platformExists`, `platformMkdir`, `platformRemoveDirectory`, `platformFreeHeap`, `platformMicros`, `platformYield`, `platformReadWord`, `platformLog`, `platformBeginPixels`, `platformEndPixels`, and `platformPixels(x,y,w,h,pixels)`. Define `static void saveConfig()` after inclusion (the engine forward-declares it). The viewport callback supports both horizontal and vertical strips. The native adapter demonstrates this interface using RAM-backed files and a framebuffer. It is not the eventual browser storage implementation.

## Native smoke test

```
g++ -std=c++11 -O2 native_test.cpp -o native_test
./native_test
g++ -std=c++11 -O2 -DTRAVERSAL_PROFILE=1 native_test.cpp -o native_profile
./native_profile
```

The test exercises metadata save/reload, procedural generation, the saved camera A coordinates and world window, and two interlaced passes per renderer. It asserts equal framebuffer checksums for HDDA and each Plane width in this scene. Vertical Sweep is intentionally not compared for equality because it uses a different projection. The scene is reconstructed using default engine settings for parameters not stored in the token, RAM-backed storage, and no imported edits; it is not a hardware pixel comparison. Native math library and floating-point behavior may differ from ESP8266.

## Verification and limits

Native GCC C++11 smoke tests passed with profiling off/on and with experimental axis selector enabled. Node syntax check passed for embedded JS. ESP8266/ESP32 compilation and physical testing were not performed (Arduino CLI and board toolchain unavailable). No WASM build, localStorage, world transfer, codec or WebGL client is implemented in this release. This is the foundation for the virtual lab, not the lab itself.

## V51 virtual laboratory

Run `python3 -m http.server 8000` in this folder, then open `http://localhost:8000/simulator.html`. The prebuilt `engine.wasm` requires no compiler. The browser uses a namespaced localStorage filesystem with Base64 binary file values. Reset deletes only the laboratory slot; do not use this for irreplaceable world saves. Storage quota/errors abort the operation; no transactional save guarantee. The UI reconstructs camera A, rather than implementing gameplay or arbitrary camera import. `node test.js` tests WASM in Node with a localStorage-compatible RAM map, including a reload with a fresh instance and pixel-by-pixel comparison. `./build.sh` rebuilds WASM with Clang and wasm-ld, without Emscripten. The freestanding adapter uses two 64 KiB allocation slots (pool and lane), simulated free heap, JS trigonometry, and host timing. All runs are instrumented. No browser GUI execution or physical board build was performed. World export/import, WebGL gameplay and compression are later work. Histogram records iterative empty cube skip attempts (2,4,8), including termination before cube exit; 8 counts fallback only. Engine histogram adds 828 B only in profile builds; default firmware remains uninstrumented. Native and WASM checksums agree for reconstructed camera A, not a hardware pixel capture. Host timings do not predict Xtensa timing.

## V53 — hybrid codec and procedural chunk explorer

Run `python3 -m http.server 8000` in this directory and open
`http://localhost:8000/map.html` (or follow the link in simulator.html).
The prebuilt engine.wasm contains the same procedural terrain generator as the firmware.
Drag to pan, wheel or +/- to zoom, select a vertical subchunk layer, hover to inspect,
click to lock/unlock an inspection, and click histogram bins to filter the map.
The inspector includes a selectable 8x8 voxel slice, material counts, and codec distribution.
The map uses a separate temporary filesystem and bounded 8192-entry statistics cache;
it does not load or modify the saved rendering-laboratory world. It analyzes generated
terrain with the reference scene's settings, not imported player edits. The terrain view
colors each cell by one material in its highest occupied local layer.
Host generation/encoding time is measured on first inspection and cached; it is not
ESP8266 timing. The visible-area histogram and aggregate ratio include all visible cells.

### Codec format (experimental)

Each independently encoded 8x8x8 subchunk resets its move-to-front LRU to IDs 0..15.
Voxel order is the engine's existing Y/Z/X packed order (X fastest, low nibble first).
The top-level command high bits select the stream; low six bits plus one encode:

* `00`: reserved, rejected by decoder.
* `01`: number of LRU opcode bytes following (1–64).
* `10`: number of packed RAW bytes following (1–64; two voxels each).
* `11`: number of repeated voxels (1–64), followed by one material byte (0–15).

LRU byte formats: `1000aaaa` (1 index, 4 bits), `00aaabbb` (2 indices, 3 bits),
`01aabbcc` (3 indices, 2 bits), `1001abcd` (4 indices, 1 bit), `101abcde`
(5 indices, 1 bit), `11abcdef` (6 indices, 1 bit). Indices decode most-significant
first and update the LRU immediately after each voxel. RAW and RLE update it too.
Greedy encoding chooses runs of at least 8, otherwise the longest eligible LRU opcode
or a RAW pair. Adjacent compatible payloads are grouped. If the output would exceed
260 bytes, the encoder emits four 64-byte RAW streams (260 bytes including headers).
Decoder checks exact input/output length and rejects invalid/truncated streams.
Caller provides a 260-byte output buffer and a 256-byte decoded buffer. No heap
allocation in the codec. Uniform chunks cost 16 bytes with this command layout.
No checksum is embedded in the codec itself; future region containers need integrity
checks. This version does not change the firmware's save format or network protocol.

### Tests

`./build.sh` rebuilds WASM; `node test.js` runs the existing rendering and storage tests.
`g++ -std=c++11 -O2 -fsanitize=undefined codec_test.cpp -o codec_test && ./codec_test`
checks 20,000 round trips and truncated streams.
`node map_test.js` measures 4096 procedural chunks (X/Z -16..15, Y 0..3) and
verifies that map analysis leaves the renderer checksum unchanged. Recorded result:
1,048,576 raw bytes, 130,152 encoded bytes, 8.0565x aggregate compression;
16–129 encoded bytes per chunk. LRU/RAW/RLE account for 241668/8200/1847284 voxels.
All V52 reference checksums preserved in the WASM test. Browser GUI interaction and
ESP hardware compilation are not verified here. Region storage, loader throttling,
network chunk streaming and traversal-order/optimal encoder experiments remain future work.

## V55 — indexed region snapshots and dirty overlays

New incompatible `.r55` format (no migration requested). Each stable region begins with four magic bytes `MR55` and 64 little-endian uint32 offsets (260 bytes total); offset zero means absent. Offsets reference the existing V54 compressed records, including explicit air. Reads seek directly to a snapshot record. `_dirty.r55` is an append-only overlay, scanned for the last valid record before a malformed tail. A bad tail blocks further appends and compaction; valid earlier records remain readable and absent records fall back to the snapshot. Corrupt tails require manual recovery, not automatic truncation.

Full world save flushes dirty resident chunks, then enumerates dirty region files, even those outside the current window. Compaction copies compressed records into `_temp.r55`, validates every indexed record, renames the old snapshot to `_bak.r55`, installs the new snapshot, and removes the dirty overlay only after installation. A missing snapshot falls back to the backup. This is per-region recovery, not an atomic whole-world transaction. Existing metadata writes remain nontransactional. The filesystem adapter cannot confirm physical flash durability of flush/close. Temporary extra flash space is required. Back up important worlds.

Dirty lookups still scan the log, and compaction scans it repeatedly to keep RAM bounded. No dirty index cache, background compaction, time-budgeted loading, network streaming or WebGL gameplay yet. The localStorage namespace is now v55. Browser renames use copy then delete; this is not a general atomic filesystem rename. Hardware and browser GUI are untested.

Validation: native region tests (including interrupted rename, malformed tail fallback, explicit air, failed eviction), reference and expanded-window rendering checksums, and Node WASM persistence tests. Run `g++ -std=c++11 -O2 native_test.cpp -o native_test && ./native_test`, `./build.sh`, `node test.js`.

## V58b — interface cleanup

Firmware: `/` is the remote controller, `/bench` is the dedicated benchmark and camera panel with storage telemetry, `/admin` is administration. All three retain the existing authentication. The admin status response explicitly copies the temporary RAM buffer into an Arduino String, avoiding a possible flash-pointer or lifetime overload issue. The browser rejects unexpected HTML status responses. Actual hardware verification of the reported admin issue is still needed.

Laboratory: `map.html` defaults to full-resolution shaded terrain (highest non-air voxel per XZ column across all four Y subchunks); elevation and compression overlay modes, shading and opacity controls, and per-voxel hover readout. Histograms continue to cover the selected subchunk layer. The selected chunk's LRU index, raw and RLE voxel distributions, opcode counts, run lengths and byte totals are computed from actual encoded WASM output. `map.js` is scoped to avoid the browser `top` collision. `node map_stats_test.js` verifies accounting across 4096 chunks. The rebuilt WASM must be used with the updated `lab.js`. No renderer, storage format or codec changes. Browser GUI and ESP compilation remain unverified.

# Experimental 32/64/128-block worlds (#129)

Draft implementation, 2026-12-22 14:46 WITA (UTC+08:00). No main-branch deployment or physical-board validation claimed.

## Compatibility contract

- Play Game > New World > World Height: 32 (default), 64 or 128. 32 uses existing Slot 1–3; 64/128 select Tall 1–3, independently of legacy slots. The row names the actual destination. Continue uses saved height before resolving View Distance/Auto; it never implicitly creates a tall save. Existing worlds cannot be resized.
- Tall metadata uses a separate magic and independent /t0, /t1, /t2 directories; **all** banks, including zero, are stored there. Legacy /w0–/w2 metadata, paths and 64-entry R55 records remain unchanged. In tall directories, r_RX_RZ_bBANK.r55 (and its dirty/temp/backup variants) identifies the complete bank. Absolute subchunk Y selects bank sy / 4; the R55 key uses local sy % 4. Old firmware cannot discover or delete these directories via its ordinary slot operations; filesystem-wide factory reset is still destructive.
- A tall primary that is unsupported, corrupt or unreadable is refused, not silently replaced by a backup. Missing primary can use a valid temp or backup; an unsupported temp cannot fall back. Recovery is read-only until world allocation and spawn preload succeed. Failed Continue does not become New World. Tall non-torn overlay corruption and unreadable primary snapshots fail closed; existing legacy recovery behavior is retained.
- Generator remains exactly the legacy lower 32 blocks including tree/cactus clipping. Higher banks initially generate empty building space. This explicitly resolves Terra's tree witness (Hills seed 2, X=-671 Z=-1055) without introducing a new terrain profile; later height-aware terrain is separate. Authoritative stored records, including explicit all-air edits, win over generation.
- Live column metadata uses the existing four-layer ChunkColumn bank. The actual height determines the 1/2/4-bank stride, failure bytes, first-unknown/eviction bitmaps and preload masks. 32 does not reserve tall metadata. Y-Sweep uses 1/2/4 32-bit words and absolute Y hits; Plane material cache has a 7-bit vertical key (firmware retains a 32-bit cache word with 4-bit voxel ID). Tall Fog traverses unknown upper layers instead of pruning them as sky. HDDA, both Plane layouts, collision and crosshair share bank-aware lookup. Legacy Y-Sweep stays in tier-3 IRAM; tall specializations stay in flash.
- The device menu is shared with SDL/device simulator. Freestanding Render Lab has an experimental lab.worldHeight(h) API before scene creation, preserving its original maximum metadata arenas by limiting total vertical cells; the portable scene editor/UI format remains 32-block and is not enabled for tall worlds.

## RAM

Exact host allocation sizes below include window metadata and enabled load guards, not pool payload, display, region cache, heap allocator rounding or filesystem transient allocations. Narrow is 1-byte PoolSlot (ESP8266 layout); wide is 2-byte slot (ESP32/host layout, **not** an ESP32 measured heap).

| Layout / horizontal width | 32 | 64 | 128 | Additional 64 / 128 |
|---|---:|---:|---:|---:|
| Narrow 12×12 | 1,810 B | 3,250 B | 6,130 B | 1,440 / 4,320 B |
| Narrow 17×17 | 3,571 B | 6,459 B | 12,239 B | 2,888 / 8,668 B |
| Wide 12×12 | 2,722 B | 4,882 B | 9,202 B | 2,160 / 6,480 B |
| Wide 17×17 | 5,208 B | 9,541 B | 18,211 B | 4,333 / 13,003 B |

Same 9×9 Auto ESP8266 NoSDK boot in espemu (160 MHz CPU, 80 MHz flash, Riverlands, TFT, no binary or inline opt-ins):

| Height | Auto pairs (240 B each) | Heap after allocation | Heap in gameplay |
|---|---:|---:|---:|
| 32 | 212 | 9,748 B | 9,164 B |
| 64 | 208 | 9,900 B | 9,316 B |
| 128 | 200 | 10,204 B | 9,620 B |

These are observational emulator allocations, not equal pool capacity or physical-board heap. The 32-block pool capacity matches the existing V64cx configuration. The apparent higher free heap at 128 comes from sacrificing 12 whole pairs (2,880 B). Save-time minimum free heap/largest block still need direct measurement on the board, including ESP32 internal RAM/PSRAM.

ESP8266 NoSDK build: IRAM 28,996/32,768 B, static DRAM 11,968 B (unchanged from V64cx), IROM 386,972 B. The first attempt exceeded IRAM by 3,132 B due to inlining taller Y-Sweep variants; separate noinline instantiations with only the legacy sweep in tier 3 fixed it. All three heights booted and ran all renderers in espemu. A subsequent 128-block save-and-quit at Y=121 followed by Continue restored a 9×16×9 window, preloaded body layer 15, and resumed normal gravity. Heap before/after quit was 9,620/61,708 B and 9,620 B after reload (not save-time low-water). The initial smoke used a different camera height per world (25/57/121), so FPS must **not** be interpreted as an equal-scene speedup.

## Verification

- tests/cpp/world_height_test.cpp: narrow/wide host fixtures exercise banks at negative and positive regions, same local key in different banks, distinct high-layer edits, explicit air, ring shift/eviction, collision and crosshair across boundaries, centre pixel matching all four renderers (full HDDA/Plane frame parity, V-Sweep's known shading differences), Air/Fog, failed allocation, forced upper-bank storage read, interrupted metadata commit, unsupported primary and prior legacy namespace isolation. Injected compaction mutations at 20 cut points in all four banks preserve committed overlay data; an invalid non-torn overlay is refused. Terra's seed/coordinate witness remains identical below 32. Standalone tests use disposable in-memory storage, not board storage.
- tests/javascript/world_height_test.js: actual WebAssembly, tall creation, upper-band streaming/rendering, metadata reload and unchanged legacy namespace. Cross-version suite and legacy pixel/diagnostic parity pass against V64cx base engine. Device simulator tests require its Emscripten-generated sim.js/sim.wasm, not the freestanding engine alone.
- tools/espemu_renderer_bench.py --height=32|64|128: chooses height through firmware menu; default 6 downward steps now include World Height. Host tests and UI characterization run; no physical hardware validation. Keep experimental until Sol's independent safety review and hardware heap/save tests.

Open limitations: malformed tall primary fails safely and requires deliberate recovery rather than silent rollback; unknown upper banks initially load through standard streaming. The render lab portable scene schema and bank-aware diagnostic visualization beyond the legacy folded 32-bit mask remain separate work; no terrain scaling or existing-world resizing.

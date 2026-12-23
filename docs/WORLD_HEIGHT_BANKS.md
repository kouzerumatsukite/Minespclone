# Experimental 32/64/128-block worlds (#129)

Draft implementation, 2026-12-22 14:46 WITA (UTC+08:00). No main-branch deployment or physical-board validation claimed.

## Compatibility contract

- Play Game > New World > World Height: 32 (default), 64 or 128. 32 uses existing Slot 1–3; 64/128 select Tall 1–3, independently of legacy slots. The row names the actual destination. Continue uses saved height before resolving View Distance/Auto; it never implicitly creates a tall save. Existing worlds cannot be resized.
- Tall metadata uses a separate magic and independent /t0, /t1, /t2 directories; **all** banks, including zero, are stored there. Legacy /w0–/w2 metadata, paths and 64-entry R55 records remain unchanged. In tall directories, r_RX_RZ_bBANK.r55 (and its dirty/temp/backup variants) identifies the complete bank. Absolute subchunk Y selects bank sy / 4; the R55 key uses local sy % 4. Old firmware cannot discover or delete these directories via its ordinary slot operations; filesystem-wide factory reset is still destructive.
- A tall primary that is unsupported, corrupt or unreadable is refused, not silently replaced by a backup. Missing primary can use a valid temp or backup; an unsupported temp cannot fall back. Recovery is read-only until world allocation and spawn preload succeed. Failed Continue does not become New World. Tall non-torn overlay corruption and unreadable primary snapshots fail closed; existing legacy recovery behavior is retained.
- Existing generator versions 0–8 retain their exact lower-32 terrain, including tree/cactus clipping, with empty upper banks. New 32-block worlds use V8; new 64/128-block worlds use V9 height-aware generation (see follow-up below). Authoritative stored records, including explicit all-air edits, win over generation.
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

## #159 current-main integration and memory-pressure validation (2026-12-22 20:01 WITA, UTC+08:00)

Original draft `a3af8cbc8453c42f171c9679d867a8b5ab9ce20f` integrated V64de main `f1c231c2085ba5f7d89e9f43853a75010cbe44e0` without rewriting either history. This includes the merged H-Sweep #155, not Terra's unmerged experiments or R64. H-Sweep's tile builder and shared history now resolve absolute layer occupancy and physical records via the bank-aware accessors; its original direct four-layer indexing would incorrectly treat upper layers as air/out-of-bounds. Plane's 7-bit Y key and browser Off/16-row/Shared controls are both retained. Browser H-Sweep Off/8-row/64-shared remains available.

### Verification on current main

- Native full C++ and UI suites passed. Narrow/wide ASan/UBSan height tests cover all five renderer paths at 32/64/128 (HDDA/Plane SoA/Plane AoS/H-Sweep exact frame equality; Y-Sweep centre material equality), bank boundaries, allocator exhaustion, failed dirty save and eviction refusal, retry, low-heap compaction fallback, interrupted compaction, cannot replace a corrupt tall save. The final narrow/wide fixture also checks upper-bank binary and inline H-Sweep identities across local-Y aliases, edits and history invalidation. The native test uses injected heap policy/storage failures, not simulated physical heap.
- Freestanding WASM rebuilt, height scene test exercises all five render modes and verifies persisted metadata/legacy namespace. Normal TFT menu drives all three heights on real ESP8266 NoSDK in espemu; all five renderers run, Auto 205/205/197 pairs (different camera elevations, **not** a speed comparison).
- GCC 13.3.0 / picolibc 1.8.10, NoSDK 160/80 MHz: normal build IRAM 28,616/32,768 B, DRAM 12,776 B, flash 393,380 B; 6,144 B reserved stack. Different compiler/main revision from original #140, not a controlled RAM delta.
- Isolated NoSDK probe (`tools/tall159_probe_build.sh`) uses actual LittleFS with the full app loop still linked. +32 B static memory compared with this normal build. Creates deterministic fixtures at Y=31/32, 63/64, 95/96, 127 when valid, explicit all-air records, all renderers, streaming, actual Save & Exit, holds real allocator blocks until free heap is <= ~3 KB to force Continue allocation refusal, releases them and retries, checks all stored voxels. Then quits and starts a **new emulator process** on the persisted 4 MiB image; all three heights cold-Continue, verify boundary edits and full 512-voxel explicit-air records. No personal saves were touched.

### Actual ESP8266 NoSDK heap samples in espemu (bytes)

Each cell is **minimum total free / minimum largest contiguous free span** during that phase. At each instrumented allocation boundary and selected stream ticks, the test samples `nosdk_free_heap_bytes()`, inspects the verified Debian picolibc 1.8.10 allocator's free list (size at node−4, next at node), and includes the unclaimed sbrk tail. It rejects the span measure if total disagrees with the allocator. Span includes allocator headers and is not a guaranteed allocatable payload. NoSDK's normal `getMaxFreeBlockSize()` is only an alias for total free, not a largest-block measurement. These are sampled lows, not guaranteed every internal/transient allocation peak, not board measurements.

| Phase | 32 | 64 | 128 |
|---|---:|---:|---:|
| Initial creation | 9,708 / 9,708 | 8,900 / 6,712 | 9,204 / 7,016 |
| Streaming | 10,588 / 9,708 | 9,780 / 7,592 | 10,084 / 7,896 |
| Save flush | 10,148 / 9,708 | 9,340 / 7,152 | 9,644 / 7,456 |
| Compaction (pool released) | 58,964 / 49,256 | 58,940 / 56,752 | 58,892 / 56,704 |
| Retry Continue | 10,148 / 7,960 | 9,340 / 7,152 | 9,644 / 7,456 |
| Fresh emulator cold Continue | 10,148 / 10,148 | 9,340 / 9,340 | 9,644 / 9,340 |

Minimum free whole pool pairs during streaming/flush were 153/160/148, respectively; this deliberately small build/edit fixture is not a saturated live route. The native full-pool test separately exercises zero free pairs, transactional refusal, existing dirty record preservation, successful retry, and low-heap compaction fallback. Real heap pressure is used for failed Continue; real flash power-loss and allocation-fault injection during dirty append remain physical-board checks. [Raw probe samples](benchmarks/tall159_nosdk_heap.csv).

### Reproduce on disposable images

```sh
# normal host / sanitizer / WASM
bash tests/cpp/run.sh
bash tests/ui/run.sh
g++ -std=gnu++17 -O1 -g -fsanitize=address,undefined -DENGINE_SMALL_POOL -I. tests/cpp/world_height_test.cpp -o /tmp/tall159-test -lm
(cd /tmp && ASAN_OPTIONS=detect_leaks=0 ./tall159-test)
sh scripts/build-wasm.sh
# tools/tall159_probe_build.sh expects the same GCC13/picolibc paths documented in AGENTS.md.
OUT_DIR=/tmp/tall159-probe MAIN_MHZ=160 bash tools/tall159_probe_build.sh
python3 tools/tall159_probe_run.py /path/to/esp8266emu /tmp/tall159-probe/minespclone_nosdk.elf /tmp/tall159-disposable-output
```

The test-image script modifies only a temporary copy, includes malloc/free/calloc/realloc observation and splits the save/compaction phases; never flash this test image to a personal device. ESP32 classic NoSDK compiled and linked at 240 MHz with the CI-pinned Espressif 12.2.0_20230208 toolchain: ELF size text 355,648 B, data 72,844 B, BSS 14,424 B. No ESP32 emulator/board runtime measurements; these section totals are not free-heap estimates. Keep host wide-index evidence separate from actual firmware linking and device heap. Neither physical ESP8266 nor ESP32 boards were available. R55 remains the format; backwards downgrade/migration is optional at pre-release per #125, but this draft preserves existing 32-block namespaces and refuses unsupported tall primary records.

### Physical-board checklist before enabling production

1. Back up and verify a dedicated disposable flash image; on **each** target, create 32/64/128 worlds and log actual internal free heap/largest block, stack low-water, pool reserve while walking, editing across bank boundaries, and saving under memory pressure. Treat ESP32 PSRAM and internal RAM separately.
2. At each height, edit distinct material IDs on both sides of every bank boundary and explicitly clear one whole slab. Save & Exit, power cycle and Continue. Read back all edited voxels against the independent expected data.
3. Interrupt power repeatedly during dirty-record append, metadata temp/backup rename, snapshot compaction write and rename, and overlay cleanup. Use externally controlled board power only on the disposable image; record stage and whether the edit was acknowledged, reopen cold, verify acknowledged voxels/air and unrelated banks. Unacknowledged edits may be absent, but no torn record may become visible or older committed edit disappear.
4. Refuse undersized pool/preload and invalid metadata without altering the directory. Recover after releasing pressure, verify dirty data and old save contents. Exercise repeated shifts, full pool and all renderers in Air/Fog, compressed and plain allocation. Report hardware minimum heap/largest free block, peak stack, frame tails, flash operation errors and exact boards/configs.

Keep #140 draft until current-format physical durability and target memory constraints have been reviewed. Optional yellow progress-map A/B scan still uses bank zero; it is disabled by default and has no effect on saved voxels.

## VNEXT follow-up: deterministic LittleFS partial cuts

Current-main V64dl integration preserves the bank-aware compressed-record accessor with full surface/binary/inline defaults. The [power-cut report](TALL_POWER_CUT.md) records 51/51 actual NoSDK espemu byte-prefix interruptions and cold recovery on 64/128-height disposable images. Physical board power loss and hardware resource validation still remain unmeasured.


## Height-aware generator and browser tools (2026-12-23, 10:49 WITA)

- New tall worlds use generator V9. Elevation relief, ground and sea levels scale by 2×/4×, not horizontal feature spacing or tree/cactus size. River beds deepen accordingly, caves continue above Y=32, and climate uses normalized elevation. The saved ground/water fields retain their 32-block reference units; device controls display scaled physical values.
- V0–V8 are preserved, including already-created tall worlds. V9 at height 32 is also byte-identical to V8. Independent baseline comparison of 44,352 legacy subchunks (66 preset/version combinations, two seeds, 12 coordinates, all layers at 32/64/128) matched aggregate FNV hash `cf24a115`. Native V9 tests exercise all nine presets, upper-bank features, conservative residency prediction, safe spawn, and save/Continue, including ASan/UBSan.
- Sampled Mountains elevations: 8–29, 16–61, 33–125 at 32/64/128; Hills: 3–22, 3–44, 3–88. More terrain may consume more streaming slots than empty sky; these are not FPS measurements.
- Map and Render Lab expose World Height 32/64/128, choose V9 for tall generation, and still allow explicit legacy generators. Map generation stays isolated from the active game. Slices, layer selection, height shading, archives and named scenes cover the full height. Render Lab caps the horizontal metadata window at 255/180/127 columns, respectively. New generation changes height; loading an existing scene restores the saved height and generator. Portable ME2/ME3 use absolute subchunk Y and the existing height field; R55 interchange resolves the bank and retains independent 32/tall namespaces.
- ESP8266 160 MHz NoSDK linked: IRAM 28,624/32,768 B, DRAM 12,776/81,920 B, IROM 395,604/983,040 B. Physical-device performance and power-cut behavior of V9 remain unmeasured.

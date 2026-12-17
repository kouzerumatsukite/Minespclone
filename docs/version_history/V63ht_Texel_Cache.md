# V63ht — Texel cache: texture colours read from a small RAM cache instead of flash per pixel

**Timestamp:** 2026-12-17 15:20 WITA (UTC+08:00)

## What changed

Every textured pixel used to read its palette index straight from the texture atlases in flash (`tex_atlas` /
`top_atlas`, 2 × 4 KB): one `platformReadByte` per pixel in `traceRaySpecialized` (HDDA) and in `sweepShade`
(V-Sweep, Plane SoA, Plane AoS). On the ESP8266 each of those reads goes through the 32 KB flash cache that the code
also uses, and a miss there refills a line over SPI.

The owner asked for a small cache "just like plane sweep" (the plane sweep's 8-entry direct-mapped voxel cache,
tag and value side by side). `texelRead()` in `renderer.h` does the same for texels:

- 64 sets × 2 ways. An entry holds one 4-texel word of a face (4 neighbouring u in one row of the 16×16 texture)
  in `texel_cache_word[way][set]` and its tag in `texel_cache_tag[way][set]`. Way 0 is the most recently used.
- Set = word index (0..63) of the face; tag = face (`top * 16 + block`). Textures tile, so every grass block on
  screen shares the same sets, and the two ways hold two faces (say grass top and dirt side) at once.
- The tracers inline only the way-0 test: one byte load (tag), one word load and a byte extract, all from DRAM.
  Otherwise `texelCacheSlow()` (out of line, in flash) checks way 1: a hit there swaps the two ways; a miss moves
  way 0 to way 1 and reads the 4 bytes into way 0 with `platformReadByte` (the atlas rows are not 4-byte aligned, so
  no 32-bit flash load). Two ways with way 0 kept most recent is exact LRU.
- `texelCacheReset()` empties the tags; `initTexturesAndPalette()` calls it at boot. The atlases never change, so
  the cache is never flushed after that.
- `TEXEL_CACHE_BITS` (default 6) sets the size; `TEXEL_CACHE_STATS=1` counts hits and misses (host builds only).

Pictures are unchanged: a hit returns exactly the flash byte.

The first version of this PR was one way of 64 slots (320 B, 92.5 % hits on the 5 test views, 91.5 % on 72 views).
The owner asked to cut the misses; the second way did it (below).

## Sizes

Real ESP8266 Arduino build (esp8266 core 3.1.2 cloned from GitHub, `d1_mini:xtal=160,eesz=4M2M,vt=flash`,
LovyanGFX 1.3.1, ESPAsyncTCP 2.0.0, ESPAsyncWebServer 3.12.1), V63hs main vs V63ht (one-way first try in brackets):

| | V63hs | V63ht | change |
|---|---:|---:|---:|
| IRAM | 32,051 B | 32,055 B | +4 B |
| BSS | 34,440 B | 35,080 B | +640 B (one way: +320 B) |
| DATA / RODATA | 2,616 / 8,020 B | same | 0 |
| IROM (code in flash) | 804,344 B | 804,952 B | +608 B (one way: +528 B) |

`nosdk8266` (`MAIN_MHZ=160`): IRAM 3,940 B unchanged, .bss 9,176 → 9,816 B (+640), IROM 355,380 → 355,868 B.

World pool: the pool is sized from free heap at boot in 344 B `SubChunk` slots, so 640 B of cache costs one or two
slots, depending on how much free heap was left over after the last whole slot.

Side finding: in this Arduino core 3.1.2 build the `traceRaySpecialized<H, FOG>` instantiations are placed in flash
(addresses 0x4020xxxx), not in IRAM, although they carry `ENGINE_IRAM`. Not changed here.

## Hit rate (host, `tests/cpp/texel_cache_test.cpp`)

Second (warm) frame, new world at spawn, fog on, all 4 renderers.

| Layout (DRAM) | 5 test views | 72 views (12 yaws × 3 pitches, 2 heights) | worst frame misses (72 views) |
|---|---:|---:|---:|
| 1 way × 64, row words (320 B, first try) | 92.5 % | 91.5 % (95,832 misses) | 2,534 |
| **2 ways × 64, row words (640 B, V63ht)** | **99.0 %** | **98.2 % (20,614 misses)** | **1,029** |
| 1 way × 128, set = word + face × 123 (640 B) | 97.1 % | 97.4 % | 1,170 |
| fully associative LRU × 64 (320 B, bound for that size) | 90.5 % | n/a | 1,551 |
| 2 ways × 32 / 4 ways × 16 (320 B) | 91.8 % / 91.1 % | 90.7 % / n/a | |
| 4 texels as a 2×2 tile or a column, 1 way × 64 (320 B) | 92.3 % / 92.0 % | | |
| 8-texel 2×4 tiles, 1 way × 32 (320 B) | 93.6 % | 92.8 % | 1,764 |

Why: a view shows up to 192–272 distinct 4-texel words per frame (3–4 whole faces). 320 B holds one face, so even a
fully associative cache misses about as often as the direct-mapped one; the gain needs room for a second face.
Way 1 holds 6.6 % of the hits on the 5 test views (a swap, no flash read).

## Per-pixel cost (estimate, not measured on the board)

From the Arduino build's disassembly of `sweepShade`: the way-0 hit path is about 10 instructions more than
before (face / word / set / tag arithmetic, one `l8ui` and compare, one `l32i` from DRAM) in place of one flash
`l32i`. A way-1 hit adds a call and the swap; a miss adds a call and 4 flash byte reads. Whether this is faster on the ESP8266 depends on how often the old
per-pixel flash read missed the flash cache, which only a board run shows: compare the OLED render profile's
`shade` time (`render_prof.shade_cyc`) before and after.

## Validation

- Source written.
- Host: `tests/cpp/texel_cache_test.cpp` (every block, face and texel equals the atlas byte, in order and in 200,000
  random reads; warm frame equals cold frame) — added to `tests/ui/run.sh`. Frame hashes of the same 20 frames built
  against V63hs main, the one-way and the two-way V63ht are identical. `sh tests/ui/run.sh` passes.
- Firmware compile: ESP8266 Arduino core 3.1.2 and `nosdk8266`, cloud build only (both for the one-way and the
  two-way version).
- Not flashed; not run on hardware. `engine.wasm` / `sim.wasm` not rebuilt (output is identical).

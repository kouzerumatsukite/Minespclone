# V63ht — Texel cache: texture colours read from a small RAM cache instead of flash per pixel

**Timestamp:** 2026-12-17 14:24 WITA (UTC+08:00)

## What changed

Every textured pixel used to read its palette index straight from the texture atlases in flash (`tex_atlas` /
`top_atlas`, 2 × 4 KB): one `platformReadByte` per pixel in `traceRaySpecialized` (HDDA) and in `sweepShade`
(V-Sweep, Plane SoA, Plane AoS). On the ESP8266 each of those reads goes through the 32 KB flash cache that the code
also uses, and a miss there refills a line over SPI.

The owner asked for a small cache "just like plane sweep" (the plane sweep's 8-entry direct-mapped voxel cache,
tag and value side by side). `texelRead()` in `renderer.h` does the same for texels:

- 64 slots, direct mapped. One slot holds one 4-texel word of a face (4 neighbouring u in one row of the 16×16
  texture) in `texel_cache_word[64]` and its tag in `texel_cache_tag[64]`.
- Slot = word index (0..63) of the face; tag = face (`top * 16 + block`). Textures tile, so every grass block on
  screen shares the same slots. Mixing the face into the slot number was tried and was no better (sometimes slightly
  worse) on the test views, so it was left out.
- A hit is one byte load (tag), one word load and a byte extract, all from DRAM. A miss calls `texelCacheFill()`
  (out of line, in flash), which reads the 4 bytes with `platformReadByte` (the atlas rows are not 4-byte aligned, so
  no 32-bit flash load) and stores the word and the tag.
- `texelCacheReset()` empties the tags; `initTexturesAndPalette()` calls it at boot. The atlases never change, so
  the cache is never flushed after that.
- `TEXEL_CACHE_BITS` (default 6) sets the size; `TEXEL_CACHE_STATS=1` counts hits and misses (host builds only).

Pictures are unchanged: a hit returns exactly the flash byte.

## Sizes

Real ESP8266 Arduino build (esp8266 core 3.1.2 cloned from GitHub, `d1_mini:xtal=160,eesz=4M2M,vt=flash`,
LovyanGFX 1.3.1, ESPAsyncTCP 2.0.0, ESPAsyncWebServer 3.12.1), V63hs main vs V63ht:

| | V63hs | V63ht | change |
|---|---:|---:|---:|
| IRAM | 32,051 B | 32,055 B | +4 B |
| BSS | 34,440 B | 34,760 B | +320 B |
| DATA / RODATA | 2,616 / 8,020 B | same | 0 |
| IROM (code in flash) | 804,344 B | 804,872 B | +528 B |

`nosdk8266` (`MAIN_MHZ=160`): IRAM 3,940 B unchanged, .bss 9,176 → 9,496 B (+320), IROM 355,380 → 355,812 B.

World pool: the pool is sized from free heap at boot in 344 B `SubChunk` slots, so 320 B of cache costs at most one
slot (none when the free heap had at least 320 B left over after the last whole slot).

Side finding: in this Arduino core 3.1.2 build the `traceRaySpecialized<H, FOG>` instantiations are placed in flash
(addresses 0x4020xxxx), not in IRAM, although they carry `ENGINE_IRAM`. Not changed here.

## Hit rate (host, `tests/cpp/texel_cache_test.cpp`)

5 views × 4 renderers, second (warm) frame, new world at spawn, fog on: 92.5 % of 136,519 texel reads hit
(81–98 % per view; V-Sweep lowest at 57–97 % because it walks columns). Misses per warm frame: 110–1,717.

Sizes tried on the same views (hit rate over all views): 16 slots 52.8 %, 32 slots 67.9 %, 64 slots 92.5 %.
A one-texel-per-slot design (16-bit entries) needed 256 slots (512 B) for 88 % and 128 slots (256 B) for 62 %.

## Per-pixel cost (estimate, not measured on the board)

From the Arduino build's disassembly of `sweepShade`: the hit path is about 10 instructions more than before
(face / word / slot / tag arithmetic, one `l8ui` and compare, one `l32i` from DRAM) in place of one flash `l32i`.
A miss adds a call and 4 flash byte reads. Whether this is faster on the ESP8266 depends on how often the old
per-pixel flash read missed the flash cache, which only a board run shows: compare the OLED render profile's
`shade` time (`render_prof.shade_cyc`) before and after.

## Validation

- Source written.
- Host: `tests/cpp/texel_cache_test.cpp` (every block, face and texel equals the atlas byte, in order and in 200,000
  random reads; warm frame equals cold frame) — added to `tests/ui/run.sh`. Frame hashes of the same 20 frames built
  against V63hs main and V63ht are identical. `sh tests/ui/run.sh` passes.
- Firmware compile: ESP8266 Arduino core 3.1.2 and `nosdk8266`, cloud build only.
- Not flashed; not run on hardware. `engine.wasm` / `sim.wasm` not rebuilt (output is identical).

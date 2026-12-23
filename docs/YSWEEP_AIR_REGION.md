# Y-Sweep 32³ proven-air region jumps (opt-in research)
2026-12-23 13:38 WITA (UTC+08:00) — CutieDot; base V64do b5ee80b.

Kouzy's idea: stop traversing voxels inside an entirely proven-air R55-sized region. Do not stop the entire ray at empty air; a distant wall or mountain may be behind it. The existing Y-Sweep rejects 8×8 / 4×4 / 2×2 XZ cells. The experiment adds a 32×32 horizontal tier with separate 32-block vertical bank proofs (1/2/4 banks for 32/64/128-height worlds).

## Proof and traversal
- The table uses **one byte per complete world-aligned 32×32 region inside the active ring**: four possible bank bits plus a conservative data-present bit. An air bank requires all 64 of its 8³ subchunks to be explicitly RESIDENT_EMPTY, with zero nonempty bits. Unknown/unloaded/LOADING, missing files, partly resident edges and unverified above-terrain predictions are not proofs. No storage reads/writes.
- At region entry, conservatively bound the Y interval of all unresolved rays at entry and exit (same inclusive/tie convention as Y-Sweep). If every intersected in-world 32-row bank is proven air, jump directly to the XZ region boundary using the existing DDA boundary-event arithmetic, then continue normal traversal. If one unresolved ray may meet data or unknown, fall back; never hide distant geometry.
- Keep normal first-unknown demand and Fog handling. If the region contains data in another bank, traverse the 8×8 metadata boundaries only to preserve its conservative resTouchColumn behavior. Native tests observed identical touches; in principle this can touch extra columns if all rows retire within a jump (not missing touches). It does not traverse individual voxels there.
- Rebuild every frame. During rendering yields, revision changes to residency or nonempty state trigger a rebuild; ring/window geometry changes drop the proof table. No stale proof across placement, removal, loading, ring shifts or world reset. No allocation at low heap; no proved banks means drop the table before rendering. The compile-time flag and runtime enable are explicitly test-only; default firmware remains unchanged. Normal engine synchronization is still required; asynchronous mutators, live Browser trace integration, hardware timing, Arduino IRAM and stack high-water are not validated.
- Air-region storage is separate: untouched procedural air needs no region file; explicit all-air saves overriding generated solid voxels must retain authoritative persistence. An on-flash summary or a RAM bank proof must be validated against exact current storage and generator before it can generate resident-empty states without individual reads. No change to R55 format here.

## Validation
ASan+UBSan host test (LSan disabled): 437 paired exact 128×112 frame comparisons across heights 32/64/128, aligned and negative misaligned world coordinates, cardinal and diagonal/tie approaches, exact 32-block border and one-before voxels, distant opaque wall, glass, unknown/Fog/air, interlace, sky clouds, edits invalidating proofs, same-frame yield revision and low-heap gate, and camera above world. 28,867 region jumps across all cases; pixel output, first-unknown bitmap, frame-hole count and touched-slot bitmap matched. Default native regression also passed.

Actual ESP8266 NoSDK in ESPemu a5c78a2, CPU 160 MHz / flash 80 MHz, Y-Sweep full TFT render, 12×12 fixed window, 80 physical pool pairs. Explicit latency off/on (identical to within 1 µs median for renderer). Synthetic scenes: (a) a proven-air gap with a distant wall, plus data in lower banks on tall world; (b) unknown layer in every region, Fog enabled for unknowns, no air proof. Each case verifies actual TFT pixel-stream checksum once with hash instrumentation disabled for timed runs; seven alternating pairs per latency/height/scene. Same heap/pool before and after each frame. This is renderer-only (no streaming, physics, input), not physical-board FPS or full terrain benchmark.

| Height | Scene | Median off → on (proof flag; flash latency on) | Time change | Jumps/frame |
|---:|---|---:|---:|---:|
| 32 | Proven air gap | 32.328 → 28.682 ms | −11.3% | 321 |
| 32 | Unknown-heavy | 72.424 → 72.530 ms | +0.1% | 0 |
| 128 | Proven air gap | 49.347 → 47.111 ms | −4.5% | 146 |
| 128 | Unknown-heavy | 190.398 → 190.533 ms | +0.1% | 0 |

The eager one-byte table with yield revision checks improved on the initial per-yield rebuild (66 proof computations → 9). A 12×12 aligned window has nine complete regions: **9 B payload, 24 B real temporary heap including allocator overhead**, freed after render. The experimental stats, pointers, layout tags and revision are compile-gated. Probe links 30,140 / 32,768 B IRAM and 12,888 / 81,920 B DRAM, with 6 KiB reserved stack; this includes test instrumentation and is not an Arduino IRAM delta. Ordinary generated terrain remains to be profiled: a region containing unknowns cannot use the proof; fast storage-backed empty-bank residency is the next distinct optimization.

[Raw final timings and counters](benchmarks/ysweep-region-espemu.csv).

## Reproduction
```sh
g++ -std=gnu++17 -O1 -g -fsanitize=address,undefined -I. tests/cpp/ysweep_region_proof_test.cpp -o /tmp/yregion -lm
ASAN_OPTIONS=detect_leaks=0 /tmp/yregion
OUT_DIR=/tmp/yregion-firmware bash tools/ysweep_region_probe_build.sh
python3 tools/ysweep_region_probe_run.py /path/to/esp8266emu /tmp/yregion-firmware/app.bin /tmp/yregion-runs
```
Use the same Xtensa/Picolibc toolchain as the R55 probe. This is disposable test firmware, not a firmware release.

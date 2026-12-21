---
title: Carry Plane SoA and AoS cache proofs across Render Lab packets
summary: Reuse proven empty cubes and material reads across packets in a scanline instead of retracing them at every boundary. The 4-pixel hierarchy stripes drop sharply without changing textured pixels.
---
The Render Lab row cache is shared by all packets of one scanline and keys the data by physical coordinates, including when the major axis changes. It preserves whether an empty cube was unknown so it cannot bypass Unknown as Fog. Entries are row-scoped, collision-checked and bounded to about 88 KiB of WASM memory. The 128-lane paths already use one packet and do not use the packet-to-packet row cache. Firmware and the device simulator keep their existing packet-local cache and memory usage.

The leftmost pixel alone also keeps a small, separate cache across scanlines and frames. Each hit rechecks the current subchunk identity: known air and unknown space are distinguished, and allocated slots get fresh revision IDs when claimed or edited. A reused occupied-slot proof still marks the slot as seen in the current frame. The other pixels only use cache entries encountered in their own scanline. This extra history applies at all six widths, including 128; it adds approximately 43 KiB of browser-only cache and slot metadata.

## Benchmark

Same frozen Riverlands seed 0 camera, 63×4×63 subchunks, 296/300 occupied slots, 1,024-step budget, 128×112 viewport and Unknown as Fog. WASM with the same compiler before and after, alternating order, median of eleven five-frame samples per configuration. `tools/benchmarks/plane_row_cache_bench.js` reproduces the comparison. Values are milliseconds per frame, before → after (lower is better).

| Lanes | SoA RGB565 | AoS RGB565 | SoA hierarchy diagnostic | AoS hierarchy diagnostic |
|---:|---:|---:|---:|---:|
| 4 | 9.45 → 10.05 | 10.07 → 10.38 | 11.56 → 11.21 | 12.41 → 11.50 |
| 8 | 9.20 → 10.05 | 9.51 → 9.59 | 10.56 → 10.56 | 10.64 → 10.90 |
| 16 | 9.19 → 9.27 | 8.54 → 8.93 | 9.96 → 10.76 | 10.24 → 10.23 |
| 32 | 9.11 → 9.17 | 8.57 → 9.55 | 10.75 → 11.20 | 9.62 → 9.86 |
| 64 | 10.00 → 10.73 | 9.39 → 9.18 | 12.42 → 12.53 | 10.17 → 11.31 |
| 128 | 10.19 → 9.45 | 9.23 → 9.58 | 11.33 → 10.76 | 10.76 → 10.27 |

For packet-to-packet reuse alone, the four-lane hierarchy count fell from 82,025 to 34,955 (57%). The mean boundary excess went from +9.88 to −0.18 hierarchy visits per pixel. This is real reuse, not altered coloring. Larger packets already share more within the packet and show diminishing returns. Fewer probes do not guarantee lower latency: measured timings were mixed, and the variation in the unchanged 128-lane control helps gauge measurement noise.

## Validation

- RGB565 was byte-identical before and after for both layouts at all six widths, across five frozen views with Unknown as Fog on and off.
- The new regression compares narrow and wide outputs, checks that real hierarchy costs no longer spike every four pixels, and checks repeat frames and camera turns. No hardware validation.

With the leftmost-column history added, that column alone recorded 78 visits before this follow-up, 1 in its first frame, and 0 when warm, at all six widths in both layouts. A targeted regression warms the edge, mines the block it was looking at, and checks the new frame against the same edit in a cold renderer.

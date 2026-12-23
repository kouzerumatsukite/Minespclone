---
title: Enable exact binary, inline and full surface storage by default
summary: Default new allocations to lossless full surface and sparse exceptions, ordinary binary and zero-pool-byte inline slabs; keep independent console controls and unchanged R55 saves.
---
Requested by Kouzy, 2026-12-23 10:19–10:20 WITA (UTC+08:00), following the V64dk NoSDK benchmark.

All three exact storage tiers now default on. `/set chunks surface off|0|3|full`, `/set chunks binary true|false`, and `/set chunks inline true|false` remain runtime controls; to allocate only packed/extended, disable all three. Existing records remain readable and are not forcibly reclassified. No changes to the saved voxel format, configuration layout or capacity rules.

## V64dk NoSDK benchmark (before this change)
160 MHz CPU / 80 MHz flash; same 9×9 frozen Riverlands view after streaming, 205 pool pairs, 173 data subchunks and 21 unknown in each run. ESPemu `9cf63f4`, flash latency off for historical comparability; GCC 13.3.0, picolibc 1.8.10. End heap 10,044 B in each mode. Three scratch builds differed only in initial flags; same IRAM/IROM sizes and byte-identical IRAM. The table shows interval-average FPS and frame time (ms); one short scene, not board measurements or per-frame percentiles.

| Renderer | Packed/extended | Binary + inline | Full + binary + inline |
|---|---:|---:|---:|
| HDDA | 6.50 / 152.90 | 6.50 / 153.11 | 6.40 / 157.42 |
| Y-Sweep | 25.00 / 40.06 | 25.00 / 40.06 | 24.90 / 40.10 |
| Plane SoA | 7.40 / 135.99 | 7.40 / 136.00 | 7.30 / 137.04 |
| Plane AoS | 8.20 / 121.74 | 8.20 / 121.75 | 8.20 / 122.04 |
| H-Sweep | 5.20 / 193.06 | 5.20 / 193.11 | 5.10 / 197.62 |

Pool units occupied 392 / 371 / 333 of 410; free whole pairs 9 / 19 / 38. Full saves 7,080 occupied bytes vs packed/extended (not extra free heap), with up to 3% frame-time cost. The full run had 16 surface records, 28 exception-bearing records and zero inline records in this scene. Prior inline measurements on varied terrain remain in `docs/LIVE_INLINE_SLABS.md`.

## Validation
- Default flags and five-renderer exact codec parity tested in native and Render Lab regression fixtures; historical single-format tests explicitly select their required modes.
- Physical boards remain untested.

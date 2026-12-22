---
title: Restore H-Sweep horizontal packet renderer
summary: Bring back shared Y-slab horizontal packet tracing as renderer 4, with current storage and diagnostics and fixed 16 lanes.
---
H-Sweep is available alongside HDDA, Y-Sweep and both Plane layouts in firmware Renderer settings, Render Lab and remote controls. The historical V27 traversal uses a shared Y slab, per-lane XZ event ordering, aligned 8/4/2 square proofs and directional line masks gathered from live occupancy. The 16-lane AoS allocation is reused, so no extra directional-mask pool or per-frame allocation is needed. Existing IDs 0–3 and Y-Sweep widths remain unchanged. EEPROM marker 0xB4 and portable scene renderer value 4,16 select H-Sweep.

Modern texture/glass, cloud, fog, residency and binary/inline accessors are used. Debug views report native hit and lane metrics; the ray slice inspector uses its labeled HDDA reference when following H-Sweep. Direct old SPI-register output and directional storage duplication are not restored.

## Validation
- 124 native comparison frames with narrow-index ASan/UBSan, exact Plane AoS parity across terrain, fog/Air, interlace, clouds, above-world camera and binary/inline storage.
- Added H-Sweep to existing glass/cactus, binary/inline pool and unknown Fog regression tests, and WASM UI, normal map and wide-window tests.
- ESP8266 actual NoSDK compile and emulator comparison reported in the PR; physical board untested.

### NoSDK espemu comparison (22 Dec 2026, WITA)
160 MHz CPU / 80 MHz flash, TFT, Riverlands 9×9 / 212 pairs, 16-lane H-Sweep. In a frozen scene (173 data residents, 392 occupied 120 B units, 16 free whole pairs, 9,164 B free heap), the virtual frame-time averages from four FPS intervals were:

| Renderer | FPS | ms/frame |
| --- | ---: | ---: |
| HDDA | 6.70 | 149.79 |
| Y-Sweep | 25.40 | 39.35 |
| Plane SoA | 7.50 | 134.21 |
| Plane AoS | 8.50 | 118.23 |
| H-Sweep | 4.30 | 232.70 |

The restored renderer is slower in this scene, not a proposed replacement/default. In the shorter streaming run H-Sweep averaged 3.20 FPS. The NoSDK build used 29,772 B IRAM, 11,968 B static DRAM, 374,828 B IROM. These are emulator results; no physical timing or per-frame p95 claims. Reproduce using the normal NoSDK build plus `tools/espemu_renderer_bench.py OUTDIR --emu=... --downs=5 --seg=7 --tp=26.5,21,14.5 --yaw=3142 --pitch=-300 --hsweep --freeze`.

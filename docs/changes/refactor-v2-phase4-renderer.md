---
title: Refactor v2 Phase 4, renderer.h split into six pieces
summary: renderer.h (2,594 lines) now includes atlas.h, sky.h, palette.h, hdda.h, vertical_sweep.h and plane_sweep.h in the original order and keeps engineRenderViewport. Pure move; nosdk8266 loadable sections identical to the base build.
---
Refactor v2 Phase 4, first header (see docs/REFACTOR_V2.md). The text of the six new files in `firmware/minespclone/src/render/`, expanded in place of their `#include` lines, equals the old `renderer.h` line for line, so code order, `static`, `IRAM_*`, `PROGMEM` and `volatile` are untouched.

- `atlas.h`: atlas tables, palette LUT, texel cache. `sky.h`: sky colour and clouds. `palette.h`: strip buffer, RGB565 palette, `initTexturesAndPalette` (the plan folded this into the sky piece; it is its own small file here). `hdda.h`: HDDA tracer and strips. `vertical_sweep.h`. `plane_sweep.h`: SoA and AoS.
- `renderer.h` keeps the profiling macros, the `render_output.h` and `renderer_hsweep.h` includes and `engineRenderViewport`.
- `tools/gen_code_map.py` lists the new files.

## Validation
- source: moved only.
- nosdk8266 build, same compiler and timestamp: `tools/fw_compare.py --require-identical` reports every loadable section identical.
- host tests: `bash tests/ui/run.sh` passes. Native desktop build and `scripts/build-wasm.sh` compile.
- Arduino, nonos8266, nosdk32, ESP32 builds and hardware: not run.

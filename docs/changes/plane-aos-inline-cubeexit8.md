---
title: Plane Sweep inlines cubeExit8 (about 4 to 8 % faster frames in espemu)
summary: cubeExit8 is always_inline, so the Plane Sweep call sites no longer build and read back three small arrays per empty-cube jump. Same pictures (WASM parity tests pass); nosdk8266 164.4 -> 157.8 ms, Arduino 203.4 -> 187.7 ms per frame in espemu; Arduino IRAM unchanged, flash +1,648 B, nosdk8266 IRAM +164 B.
---
The espemu line profiler (`prof lines`, `scripts/line_profile_src.py`) showed that about 20 % of the executed
instructions in a Plane AoS frame belong to the 8-cube jump: `cubeExit8()` itself, plus three arrays (`p`,
`t`, `d`, and `sign`) that the call site fills from the lane and `cubeExit8` reads back. Making it
`always_inline` lets the compiler keep those values in registers.

Measured in espemu on the same scene and camera (new world, 160 MHz, last 8 `[FPS]` lines):

| Build | before | after |
|---|---|---|
| nosdk8266 | 164.4 ms (6.1 fps) | 157.8 ms (6.3 fps) |
| Arduino, 40 MHz flash (`tools/espemu_renderer_bench.py`) | 203.4 ms (4.89 fps) | 187.7 ms (5.30 fps) |

Sizes: Arduino IRAM 32,627 B before and after (the function is `IRAM_TIER2`, so it stays in flash there), Arduino
flash 869,224 -> 870,872 B, nosdk8266 IRAM 28,864 -> 29,028 B.

## Validation
- WASM build and `tests/javascript/run.sh` against a base engine built from main: the 51 tests that run pass (cross-version, dual, native plane trace, Plane cache tests included); `sim_look_controls_test.js` needs `web/sim.js` (Emscripten) and is not run here.
- Firmware compile: Arduino (core 3.1.2) and nosdk8266.
- espemu only, not run on hardware. nonos8266 not compiled.

---
title: Renderer camera set-up in integer maths, no float in the render path
summary: engineRenderViewport(), V-Sweep, cloud drift and the residency turn timer use fixed point (CORDIC sin/cos, float inputs read by their bits), so a frame runs no FPU instruction on the ESP32 and no soft-float helper on the ESP8266; player, physics, UI, logs and the server still use float.
---
The renderer was the only per-frame user of float maths in the render path: the camera set-up in
`engineRenderViewport()` (four libm calls and about 30 float multiplies), `tanf()` and the step maths at the top of
`renderVerticalSweep()`, the float time step of `cloudDriftStep()`, and the yaw difference in the residency
frame-end hook (`resFrameEnd()`, turn timer). All of it is integer now:

- `src/core/float_bits.h`: `floatBitsToFixed()` reads a float by its IEEE 754 bits into fixed point (truncated
  toward zero, like the old `(int32_t)(f * 2^n)` casts), `fixedWrapAngle()` wraps an angle to [-pi, pi] without a
  64-bit divide.
- `src/render/camera_fixed.h`: `RenderCamera` and `renderCameraFromPlayer()`. sin and cos are Q30 from a 30-step
  CORDIC (15-entry arctangent table, 60 B); eye position Q20, bit-exact with the old float forms (the
  `player.y + 1.62f` add is rounded the way a float add rounds); ray directions and per-pixel steps Q16.
  `renderVerticalSweep()` takes the `RenderCamera` instead of six floats (the render lab's
  `labSweepTraceSlice()` calls it the same way).
- `cloudDriftStep()` takes the step in microseconds; `engineStepPhysics()` converts its float `dt`.
- The residency turn timer keeps its reference yaw as Q16 radians.

Player position, yaw, pitch and velocity stay float, and so do physics, input, the HUD and log prints, the web
server and the OLED demo.

Visible change: sin and cos differ from libm `sinf`/`cosf` by about 3e-8, so a ray direction or step sometimes
lands one Q16 step (1/65536) away from the old value. A host comparison of 400,000 random cameras: eye
position and V-Sweep slope step identical in every case, each direction or step value within 1/65536, and off
by that one step in 0.001 % to 0.2 % of cases (most often `fwd`, when the exact value sits on a step boundary).
In espemu (nosdk8266, Riverlands, fixed camera) the final frame differs in 2 pixels of the 3D view; the other
differences are the HUD text.

## Validation
- host tests: `bash tests/ui/run.sh` pass, `bash tests/cpp/run.sh` pass.
- WASM build: `sh scripts/build-wasm.sh` ok; JavaScript tests (all but the `sim_*` ones, which need
  Emscripten) pass against the main engine as base; render hashes unchanged; the V-Sweep slice trace counts
  2 fewer events and 1 fewer hit out of 5,760 rays.
- firmware compile: Arduino ESP8266 core 3.1.2 (d1_mini, 160 MHz): IRAM 32,631 / 32,768 B, 4 B more than main
  (compiler noise in OLED functions; the 64-bit shifts are built from 32-bit ones so libgcc's `__ashldi3` /
  `__lshrdi3` stay out of IRAM), IROM about +1.3 KB. nosdk8266 (160 MHz): IRAM 28,812 B (+4 B), DRAM unchanged.
  nosdk32 (esp-14.2.0 toolchain, 240 MHz): code +1.2 KB.
- FPU check (nosdk32, compiler assembly output): `engineRenderViewport()` and the 233 functions it reaches hold
  no FPU instruction (main: 141 in `engineRenderViewport()`, the only render-path function that had any). The rest of the image still uses the FPU (fonts,
  physics, UI, logs), so nosdk32 still needs CPENABLE set at boot.
- espemu (nosdk8266, 160 MHz): HDDA 6.34, V-Sweep 22.4, Plane SoA 6.40, Plane AoS 7.00 fps, same as main
  within noise. Emulator only, not hardware.

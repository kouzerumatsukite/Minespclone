# Plane Sweep SoA experiment (V60j baseline)

Apply renderer.h and engine.wasm over V60j. Default PLANE_SOA=1; set PLANE_SOA=0 at compile time for original AoS. No UI changes. The layout uses one typed array allocation sized to packet width, with contiguous field arrays and runtime pointer view. Payload is still 32 bytes per lane; pointer view and code size are additional overhead. Scheduling, cache, skip and shading logic are unchanged.

WASM baseline reproduced SHA256 59a14fe251a21e3b2eb3d7aa60b2a6e019f048fec57c32f587c53585f4d4b561. SoA build 146735 bytes vs 145916. AoS switch rebuild byte-identical to baseline. Four-preset parity: 1024 chunks, 344064 rendered pixels, saved files and reload passed. Native Plane trace: 11520 rays, 465554 events, 6548 hits passed. Y-Sweep: 5760 rays, 574958 events passed.

Host benchmark: Node WASM, Riverlands seed 123456, full frames, FOV 72, fog on, crosshair off, 7 alternating samples of 10 frames after warmup, median ms/frame. HDDA 3.989 -> 4.088; Plane4 4.585 -> 4.826; Plane8 4.324 -> 4.268; Plane16 4.229 -> 3.859; Plane32 3.618 -> 3.768. Single scene/host run; not evidence of ESP8266 speed. Build uses existing profiling configuration. ESP8266 compile, timing, stack usage and browser graphical testing not performed. No repository changes made.

Optional benchmark: node plane_soa_bench.js path/to/original/engine.wasm engine.wasm (requires existing lab.js and scene.js). To rebuild AoS, add -DPLANE_SOA=0 to compiler flags in build.sh or device build.

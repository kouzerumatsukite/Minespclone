# V63hl — Sky clouds (prototype)

**Timestamp:** 2026-12-16 14:25 WITA (UTC+08:00)
**Based on:** V63hk (main after PR 23)

## What changed

- `renderer.h`: a flat cloud layer `CLOUD_GAP` (6) blocks above the world top, seen from below. A ray that leaves the world going up gets the layer colour where it crosses the layer and the cloud map is set; otherwise the old sky.
- The ray parameter to the layer is `height / dy`. Every renderer already has the reciprocal of the Y slope per screen row (no camera roll): `deltaDistY` (HDDA), `sweepDelta(dy)` (plane sweeps, Newton reciprocal without division), `sweep_inv_slope` (V-Sweep). So `cloudRayT` is one 32-bit multiply, and `cloudSky` is two multiply-adds and a bit test per sky pixel. No 64-bit products (the ESP8266 has no high-word multiply): the height is kept to 1/16 block and the parameter to 1/256 block, which moves a far cloud edge by well under a block.
- Cloud map: 32x32 bits built at compile time (two octaves of value noise, about a third covered), `ENGINE_FLASH`, 128 B. 4x4-block cells, repeating every 128 blocks.
- Fade: clouds blend into the sky colour in 8 steps between ray parameter 48 and 112 blocks (`cloud_fade[2][8]`, 32 B RAM, filled with the palette), and stop past 112. This also hides shimmer near the horizon; rays flatter than 1/112 never get clouds.
- Where: HDDA per-ray miss (row value in `cloud_row_t`) and whole-sky rows; V-Sweep's sky pre-fill; both plane sweeps' whole-sky rows and lane pre-fill. `cloudSky`, `cloudSkyRow` and `cloudRayT` are single `ENGINE_IRAM` functions shared by all renderer copies. Single rays (crosshair, lab `traceRay`) get the same clouds as the frame.
- Only the textured output (`RS_TEXTURE`); diagnostic and edge styles are unchanged. `sky_clouds` (default on) switches it off; it is not saved in the config.
- Render lab: "Sky clouds" checkbox under Enable fog (`labSkyClouds`, `lab.skyClouds()`); `lab.js` loaded with a version query.

## Not done

- No device menu row yet (needs a config field and menu entries); clouds are always on in firmware.
- Clouds don't move; no drift with time.
- The cloud block id 11 is still not placed anywhere, so it is free to reuse.
- V-Sweep and the plane sweeps fill the sky before tracing, so they also compute clouds for upward pixels that terrain later covers. V-Sweep computes the ray parameter per pixel (one multiply) because a per-row table would cost 224 B of RAM.
- `sim.wasm` (device simulator) not rebuilt: no Emscripten here.
- Not built for ESP8266/ESP32 here (no toolchain).

## Cost

Estimates, not device measurements:
- **Code:** about 1.7 KB more (RISC-V rv32imc `-O2` build of the engine as a stand-in, since no Xtensa compiler is available): 300 B for the three shared functions, about 85 B in each of the 12 row-loop copies (6 HDDA, 6 plane sweep), about 55 B in each HDDA ray miss copy. On ESP8266 this is IRAM. **RAM:** 37 B. **Flash data:** 128 B.
- **Per sky pixel:** `cloudSky` is 16 instructions when the map bit is clear and 34 when a cloud is drawn (RISC-V), plus the call; V-Sweep adds `cloudRayT` per pixel. Roughly 20–45 cycles per upward sky pixel, so about 1–2 ms per full 128x112 frame with half the view looking up at 160 MHz, less on the OLED's 48-row crop. V-Sweep's sky fill is already counted in the OLED gameplay profile (`sky`), so a flash shows the real number there.
- **Host (wasm in Node, same scene, median of 15):** +0.01 to +0.10 ms on 3.5–5 ms HDDA and plane frames; +0.05 to +0.08 ms on V-Sweep's 0.1–0.6 ms frames.

## Tests

- `tests/ui/run.sh`: pass.
- JavaScript suite: same pass/fail set as V63hk. `ray_test` and `test_hierarchy` compare single traced rays with the frame; single rays now get the row's clouds too.

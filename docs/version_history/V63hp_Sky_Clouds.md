# V63hp — Sky clouds: lighter 32-bit Fast / Fancy

**Timestamp:** 2026-12-16 19:45 WITA (UTC+08:00)
**Based on:** V63ho (main after PR 25). Replaces the V63hn cloud renderer; the setting, menu row and `sky_cloud_mode` / `CLOUD_*` names stay the same, so `tests/cpp/sky_clouds_bench.cpp` still builds.

## What changed

- `renderer.h`: clouds in the sky, `CLOUD_GAP` (6) blocks above the world top, seen from below. A ray that leaves the world going up gets cloud colour where it meets a cloud; otherwise the old sky. Three modes in `sky_cloud_mode`:
  - **Off:** plain sky, as before V63hl.
  - **Fast** (default): one flat layer. Per sky pixel: two multiply-adds and one bit test.
  - **Fancy:** blocky 3D clouds, a slab `CLOUD_THICK` (4) blocks thick. The ray walks the 4x4-block cells it crosses inside the slab (at most 8 steps); the first cloud cell shows its underside (darker) or the X / Z side the ray came through (two lighter shades).
- The ray parameter to the layer is `height / dy`. Every renderer already has the reciprocal of the Y slope per screen row (no camera roll): `deltaDistY` (HDDA), `sweepDelta(dy)` (plane sweeps, Newton reciprocal without division), `sweep_inv_slope` (V-Sweep). So `cloudRayT` is one 32-bit multiply. Nothing in the cloud code uses a 64-bit product (the ESP8266 has no high-word multiply, so those are library calls): height is kept to 1/16 block, the parameter to 1/256 block, and Fancy walks the cells in 1/256 block.
- V-Sweep builds the per-row ray parameter once per frame (`cloud_t[VIEW_H]`, 224 B of stack in `renderVerticalSweep`) instead of once per pixel in every column.
- Cloud map: 32x32 bits built at compile time (two octaves of value noise, about a third covered), `ENGINE_FLASH`, 128 B. 4x4-block cells, repeating every 128 blocks. The map is anchored to world coordinates (`stream_offset_x/z`), so clouds stay put when the streaming window recentres.
- Colours: 4 faces x 2 sky colours x 8 fade steps, built at compile time from the palette (`cloud_fade`, 256 B in flash, no RAM). Clouds blend into the sky between ray parameter 48 and 112 blocks and stop past 112; this also hides shimmer near the horizon.
- Where: HDDA per-ray miss and whole-sky rows; V-Sweep's sky pre-fill; both plane sweeps' whole-sky rows and lane pre-fill. `cloudSky`, `cloudSkyFancy`, `cloudSkyRow`, `cloudSkyRowFancy` and `cloudRayT` are single functions shared by all renderer copies; `cloudSky` and `cloudSkyRow` are `ENGINE_IRAM`. Single rays (crosshair, lab `traceRay`) see the same clouds as the frame.
- Drift: the clouds move east (+X) at 0.64 blocks per second, like V63hn. `cloudDriftStep(dt)` is called from `engineStepPhysics`, so the drift follows game time (not the clock): it stops while the game is paused, a frame and the single rays traced for it agree, and render-only tests stay repeatable. The offset is Q20 and wraps at the map's 128-block period; one step is capped at 0.25 s so a long hitch doesn't jump the sky.
- Rows step with adds: on a sky row the ray parameter is the same for every pixel, so `cloudSkyRow` moves across the cloud map by `(stepX >> 4) * t` per pixel plus `t` when the low four bits of the step carry. That is exactly the per-pixel value, so frames are pixel-identical to the multiply version and a traced ray still matches its pixel. Fast also keeps the row's colour and the map word until the walk leaves that map row. The plane sweeps now fill each row's sky once with it before the lanes (before: one cloud call per lane pixel). V-Sweep's columns don't share t between pixels, so V-Sweep Fast is done in line there (no call per pixel).
- Only the textured output (`RS_TEXTURE`); diagnostic and edge styles are unchanged.
- Device: **Render > Clouds** row (Off / Fast / Fancy) after Fog, TFT and OLED menus. Saved in the settings at byte `sizeof(EngineConfig) + 23` with marker `0xF0` (default Fast when unset). V63hn saved it at +21; +21 and +22 are left free for open PR 11 (V64), which uses them, so a V63hn setting is not carried over (it goes back to Fast once).
- Render lab: "Sky clouds" is a select (Off / Fast / Fancy); `lab.skyClouds(mode)` (`true` / `false` still work).

## Not done

- No view from above the layer (a ray only sees clouds on its way up).
- The cloud block id 11 is still not placed anywhere.
- V-Sweep and the plane sweeps fill the sky before tracing, so they also compute clouds for upward pixels that terrain later covers.
- `sim.wasm` (device simulator) not rebuilt: no Emscripten here, so the simulator still shows V63hn's clouds.
- Not run on an ESP8266 or ESP32. The bare-metal ESP8266 target (`nosdk8266`) builds; the Arduino firmware build was not tried here.

## Cost

Estimates, not device measurements:
- **ESP8266 build** (`nosdk8266`, `MAIN_MHZ=160`, `-Os`, Ubuntu `gcc-xtensa-lx106` 13.2; linking needs the `__umulsidi3` ROM trampoline from PR 26), compared with V63ho on main (V63hn clouds):

  | | V63ho (main) | V63hp | Change |
  |---|---|---|---|
  | IRAM `.text` | 3,388 B | 3,940 B | +552 B |
  | IROM `.irom0.text` | 352,000 B | 350,424 B | −1,576 B |
  | `.bss` | 8,576 B | 8,024 B | −552 B |
  | 64-bit multiply call sites (`__umulsidi3` / `__muldi3`) | 298 | 277 | −21 |

  Only the per-pixel Fast code is in IRAM: `cloudSkyRow` 342 B and `cloudSky` 172 B. The Fancy cell walk (`cloudSkyFancy` 439 B, `cloudSkyRowFancy` 127 B) and the once-per-row `cloudRayT` (74 B) are in flash, to leave IRAM for the Arduino core build, where it is tighter. No cloud function calls a 64-bit multiply. V63hn's cloud code is in flash (`skyCloudMakeRow` 741 B with 10 64-bit multiply calls, `skyCloudTraceFancy` 498 B with 4, the row samplers, plus extra arguments in every `traceRaySpecialized` copy). `cloudCell`, `cloudShade` and `cloudSetThick` are forced inline: under `-Os` GCC left them as calls into flash from the IRAM pixel code. The Fast row loop is about 25 instructions per pixel in IRAM, with the map word read only when the row crosses into another map row; V63hn's Fast sampler is about 35 instructions plus a call to its cell test, in flash. **Flash data:** 384 B (map 128 B, colours 256 B). **Stack:** 224 B in V-Sweep.
- **Host instruction counts** (native build under callgrind, 128x112 textured frames, extra instructions per frame over Off): Fast +0.3 to +0.6 M, Fancy +0.9 to +1.8 M, depending on renderer and how much sky is in view. Fancy costs about 2.5 to 3.5 times Fast per sky pixel.
- **ESP8266 guess:** Fast about 1–2 ms per full frame with half the view looking up at 160 MHz, Fancy about 3–5 ms; less on the OLED's 48-row crop. V-Sweep's sky fill is counted in the OLED gameplay profile (`sky`), so a flash shows the real number there.

## Tests

- `tests/ui/run.sh`: pass (menu snapshots updated for the Clouds row).
- JavaScript suite: same pass/fail set as V63hk.
- Native frame hashes are the same before and after the V-Sweep per-row table, in every renderer and mode, and again before and after the row stepping (16 renderer / mode / pitch cases).
- Drift: after 10 steps of 0.1 s the offset is 0.64 blocks and the frame changes; after 200 s of steps it has wrapped to the start and the frame is identical.

## Compared with V63hn (main before this change)

Same world, 128x112 textured frames, native build under callgrind, extra million instructions per frame over Off:

| Pitch | Renderer | V63hn Fast | V63hp Fast | V63hn Fancy | V63hp Fancy |
|---|---|---|---|---|---|
| 0.72 (mostly sky) | HDDA | 0.35 | 0.47 | 1.52 | 1.64 |
| | V-Sweep | 0.48 | 0.31 | 2.15 | 1.96 |
| | Plane SoA / AoS | 0.34 | 0.40 | 1.57 | 1.57 |
| 0.3 (horizon) | HDDA | 0.23 | 0.30 | 1.05 | 1.01 |
| | V-Sweep | 0.33 | 0.21 | 1.60 | 1.18 |
| | Plane SoA / AoS | 0.22 | 0.25 | 1.09 | 0.97 |

64-bit multiplies executed per frame on top of Off: V63hn about 360–560 in Fast and 11,000–15,000 in Fancy in HDDA and the plane sweeps, and in V-Sweep at the horizon about 19,000 (Fast) and 48,000 (Fancy); V63hp none. On the PC the two are close (V63hn's rows step with adds too); on the ESP8266 each 64-bit multiply is a library call of roughly 30–40 cycles, a guess not yet measured on the board.

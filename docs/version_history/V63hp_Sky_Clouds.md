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
- Where: HDDA per-ray miss and whole-sky rows; V-Sweep's sky pre-fill; both plane sweeps' whole-sky rows and lane pre-fill. `cloudSky`, `cloudSkyFancy`, `cloudSkyRow` and `cloudRayT` are single `ENGINE_IRAM` functions shared by all renderer copies. Single rays (crosshair, lab `traceRay`) see the same clouds as the frame.
- Only the textured output (`RS_TEXTURE`); diagnostic and edge styles are unchanged.
- Device: **Render > Clouds** row (Off / Fast / Fancy) after Fog, TFT and OLED menus. Saved in the settings at byte `sizeof(EngineConfig) + 23` with marker `0xF0` (default Fast when unset). V63hn saved it at +21; +21 and +22 are left free for open PR 11 (V64), which uses them, so a V63hn setting is not carried over (it goes back to Fast once).
- Render lab: "Sky clouds" is a select (Off / Fast / Fancy); `lab.skyClouds(mode)` (`true` / `false` still work).

## Not done

- Clouds don't move (V63hn's drift is dropped: it moved the map with the clock, which makes frames differ run to run). No view from above the layer (a ray only sees clouds on its way up).
- The cloud block id 11 is still not placed anywhere.
- V-Sweep and the plane sweeps fill the sky before tracing, so they also compute clouds for upward pixels that terrain later covers.
- `sim.wasm` (device simulator) not rebuilt: no Emscripten here, so the simulator still shows V63hn's clouds.
- Not built for ESP8266/ESP32 here (no toolchain).

## Cost

Estimates, not device measurements:
- **Code:** about 2.6 KB more, RISC-V rv32imc `-O2` build of the engine as a stand-in (no Xtensa compiler here): `cloudSkyFancy` 408 B, `cloudSky` 140 B, `cloudSkyRow` 120 B, `cloudRayT` 88 B, the rest in the renderer copies and the menu row. On ESP8266 the cloud functions are IRAM. **RAM:** 17 B. **Flash data:** 384 B (map 128 B, colours 256 B). **Stack:** 224 B in V-Sweep.
- **Host instruction counts** (native build under callgrind, 128x112 textured frames, extra instructions per frame over Off): Fast +0.3 to +0.6 M, Fancy +0.9 to +1.8 M, depending on renderer and how much sky is in view. Fancy costs about 2.5 to 3.5 times Fast per sky pixel.
- **ESP8266 guess:** Fast about 1–2 ms per full frame with half the view looking up at 160 MHz, Fancy about 3–5 ms; less on the OLED's 48-row crop. V-Sweep's sky fill is counted in the OLED gameplay profile (`sky`), so a flash shows the real number there.

## Tests

- `tests/ui/run.sh`: pass (menu snapshots updated for the Clouds row).
- JavaScript suite: same pass/fail set as V63hk.
- Native frame hashes are the same before and after the V-Sweep per-row table, in every renderer and mode.

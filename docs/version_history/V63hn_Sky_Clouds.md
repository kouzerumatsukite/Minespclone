# V63hn — Sky clouds with Fast/Fancy toggle and horizon fade

**Timestamp:** 2026-12-16 03:40 WITA (UTC+08:00)

## Summary
Added a sky cloud layer rendered directly on the sky plane (reusing each renderer's per-row Y reciprocal instead of per-pixel divides) with a 3-way **Clouds** setting (**Off**, **Fast**, **Fancy**) in **Render Settings**, persisted in EEPROM, and smoothed near the horizon with a 16-step RGB565 fade to avoid shimmer on grazing rays.

## What Changed
- **Renderer (`firmware/minespclone/renderer.h`):**
  - Added 3-way `skyCloudMode` (`0 = Off`, `1 = Fast` flat cloud plane, `2 = Fancy` extruded 3D block-like clouds with shaded underside/sides).
  - Reuses per-row reciprocal (`deltaDistY` in HDDA / Plane SoA / Plane AoS and `sweep_inv_slope` in V-Sweep) via `skyCloudMakeRow`, `SkyCloudRow`, and `skyCloudTraceFancy`.
  - Added 16-step per-row RGB565 horizon fading (`skyCloudHorizonAlpha` + `skyCloudLerp565`) so clouds dissolve cleanly into the sky colour near the horizon.
- **Menu & Persistence (`device_session.h`, `device_ui.h`, `menu_database.h`, `menu_pages.h`, `menu_tft_descriptions.h`):**
  - Wired **Clouds** (`Off` / `Fast` / `Fancy`) into **Render Settings** and EEPROM save/load.
  - Updated UI snapshot goldens (`tests/ui/golden/menu_snapshot.txt`, `tests/ui/golden/menu_snapshot_oled.txt`).
- **Benchmark & Web Simulator (`tests/cpp/sky_clouds_bench.cpp`, `web/sim.js`, `web/sim.wasm`):**
  - Added host benchmark (`g++ -O3`, 500 frames, 128×112, with 16-step horizon fade):
    - Horizon (`0.30`): HDDA `2068.8 / 2094.3 / 2179.0`, V-Sweep `220.4 / 242.6 / 303.9`, Plane SoA `2052.9 / 2076.7 / 2155.4`, Plane AoS `1788.8 / 1796.7 / 1895.9` us/f (`Off / Fast / Fancy`).
    - Looking up (`0.72`): HDDA `1588.0 / 1634.8 / 1751.3`, V-Sweep `70.2 / 101.9 / 146.4`, Plane SoA `1768.5 / 1806.5 / 1916.9`, Plane AoS `1555.3 / 1559.6 / 1669.5` us/f.
  - Rebuilt `web/sim.js` + `web/sim.wasm` (`em++ 3.1.6`) and verified Render Settings -> Clouds toggle live in headless Chromium.

## Verification Status
- **Host tests & benchmark:** UI snapshot tests and `tests/cpp/sky_clouds_bench.cpp` built and passed.
- **WASM simulator build:** `web/sim.js` + `web/sim.wasm` compiled and verified in browser (`web/simulator.html`).
- **Hardware:** Not yet flashed or timed on real ESP8266/ESP32 hardware.

# V61p.5 follow-up — Stateless save-map renderer

Base: `Minespclone_V61p5_show_log_full.zip`

## Install
1. Back up the current project.
2. Extract this patch over the existing project, preserving directory paths.
3. Rebuild firmware and upload to the ESP8266.

## Changes
- Removes both 3,456-byte static save-map buffers (6,912 bytes total).
- Computes chunk-column map rectangles from world coordinates and draws status directly to the TFT.
- Keeps the existing adaptive map geometry, lifecycle colors, progress title/bar, and file formats.
- Updates the simulator adapter and native save-progress tests for direct drawing callbacks.

## Validation
- All native C++ tests under `tests/cpp/` passed with the host compiler.
- WASM build passed.
- Static source scan confirms both old map arrays are absent.
- ESP8266 target compilation and physical LCD/watchdog validation remain pending.

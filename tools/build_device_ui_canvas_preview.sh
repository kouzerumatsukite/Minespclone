#!/usr/bin/env bash
set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

c++ -std=c++17 -O2 \
    -I"$ROOT" \
    "$ROOT/tools/device_ui_canvas_preview.cpp" \
    -o "$ROOT/tools/device_ui_canvas_preview"

# Execute the binary immediately after building
"$ROOT/tools/device_ui_canvas_preview.exe"

for ppm in "$ROOT"/tools/preview/*.ppm; do
    [ -f "$ppm" ] || continue
    magick "$ppm" "${ppm%.ppm}.png"
done
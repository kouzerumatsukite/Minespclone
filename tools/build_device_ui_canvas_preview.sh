#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/tools/preview"
BIN="$ROOT/tools/device_ui_canvas_preview.exe"

mkdir -p "$OUT"
c++ -std=c++17 -O2 -I"$ROOT" \
    "$ROOT/tools/device_ui_canvas_preview.cpp" \
    -o "$BIN"

"$BIN" "$OUT"

if ! command -v magick >/dev/null 2>&1; then
    echo "ImageMagick (magick) was not found in PATH; PPM files were generated." >&2
    exit 1
fi

for ppm in "$OUT"/*.ppm; do
    [ -f "$ppm" ] || continue
    magick "$ppm" "${ppm%.ppm}.png"
done

echo "Preview build, render, and PNG conversion complete: $OUT"

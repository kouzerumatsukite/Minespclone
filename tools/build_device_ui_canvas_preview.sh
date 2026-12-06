#!/usr/bin/env sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
c++ -std=c++17 -O2 -I"$ROOT" "$ROOT/tools/device_ui_canvas_preview.cpp" -o "$ROOT/tools/device_ui_canvas_preview"

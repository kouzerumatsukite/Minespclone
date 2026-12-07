#!/usr/bin/env bash
# sh tools/ui_capture.sh [outdir=ui_shots] [scale=4]
# Builds tools/ui_capture.cpp against tests/ui/mock, writes one PPM per menu page and cursor, then
# converts them to PNG and builds a contact sheet (tools/ppm2png.py, needs Python 3 only).
set -eu
cd "$(dirname "$0")/.."
OUT="${1:-ui_shots}"; SCALE="${2:-4}"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tools/ui_capture.cpp -o "${TMPDIR:-/tmp}/minespclone_ui_capture"
"${TMPDIR:-/tmp}/minespclone_ui_capture" "$OUT" "$SCALE"
python3 -I tools/ppm2png.py "$OUT"

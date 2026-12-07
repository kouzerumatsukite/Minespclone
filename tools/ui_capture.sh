#!/usr/bin/env bash
# sh tools/ui_capture.sh [--oled] [outdir=ui_shots] [scale=4]
# Builds tools/ui_capture.cpp against tests/ui/mock, writes one PPM per menu page and cursor, then
# converts them to PNG and builds a contact sheet (tools/ppm2png.py, needs Python 3 only).
# --oled captures the 128x64 OLED menu (shared descriptions + marquee start/end frames) instead of the TFT.
set -eu
cd "$(dirname "$0")/.."
FLAGS=""
if [ "${1:-}" = "--oled" ]; then FLAGS="-DUI_CAPTURE_OLED=1 -DMINESPCLONE_OLED_MENU_PREVIEW=1"; shift; OUT_DEFAULT=ui_shots_oled; else OUT_DEFAULT=ui_shots; fi
OUT="${1:-$OUT_DEFAULT}"; SCALE="${2:-4}"
g++ -std=gnu++17 -w -O0 $FLAGS -Itests/ui/mock -I. tools/ui_capture.cpp -o "${TMPDIR:-/tmp}/minespclone_ui_capture"
"${TMPDIR:-/tmp}/minespclone_ui_capture" "$OUT" "$SCALE"
python3 -I tools/ppm2png.py "$OUT"

#!/usr/bin/env bash
# sh tools/oled_gameplay_check.sh [outdir]   Host check of the OLED-only gameplay path (ESP8266 flags, no TFT).
set -eu
cd "$(dirname "$0")/.."
g++ -std=gnu++17 -w -O1 -DMINESPCLONE_SSD1306_MENU_ONLY=1 -DMINESPCLONE_OLED_MENU_PREVIEW=1 -Itests/ui/mock -I. tools/oled_gameplay_check.cpp -o "${TMPDIR:-/tmp}/oled_gameplay_check" -lm
"${TMPDIR:-/tmp}/oled_gameplay_check" "${1:-ui_shots_oled_game}" 2>&1 | grep -E "^\[GAME\]|failed|error"

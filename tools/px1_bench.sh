#!/usr/bin/env bash
# sh tools/px1_bench.sh [log files...]   PX1 encode/decode time relative to one engine frame (host, -O2).
set -eu
cd "$(dirname "$0")/.."
g++ -std=gnu++17 -w -O2 -DMINESPCLONE_SSD1306_MENU_ONLY=1 -DMINESPCLONE_OLED_MENU_PREVIEW=1 -Itests/ui/mock -I. tools/px1_bench.cpp -o "${TMPDIR:-/tmp}/px1_bench" -lm
"${TMPDIR:-/tmp}/px1_bench" "$@" 2>&1 | grep "^\[BENCH\]"

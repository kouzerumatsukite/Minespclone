#!/usr/bin/env bash
# Host UI characterization test. Run from the project root:   sh tests/ui/run.sh [--update]
#   compiles the real ESP8266 firmware headers against tests/ui/mock/* and compares the menu snapshot
#   with tests/ui/golden/menu_snapshot.txt. --update rewrites the golden file (review the diff first).
set -eu
cd "$(dirname "$0")/../.."
OUT="${TMPDIR:-/tmp}/minespclone_ui_harness"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/ui_harness.cpp -o "$OUT"
if [ "${1:-}" = "--update" ]; then "$OUT" > tests/ui/golden/menu_snapshot.txt; echo "golden updated"; exit 0; fi
"$OUT" --check tests/ui/golden/menu_snapshot.txt

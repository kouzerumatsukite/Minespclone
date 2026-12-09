#!/usr/bin/env bash
# Host UI characterization test. Run from the project root:   sh tests/ui/run.sh [--update]
#   Builds the real ESP8266 firmware headers against tests/ui/mock/* twice and compares:
#     TFT menu  -> tests/ui/golden/menu_snapshot.txt
#     OLED menu -> tests/ui/golden/menu_snapshot_oled.txt  (shared descriptions, 2-row marquee, framebuffer hashes)
#     web routes -> tests/ui/web_routes_test.cpp (real initWifiAndWebSocket(), one router handler)
#   --update rewrites both golden files (review the diff first).
set -eu
cd "$(dirname "$0")/../.."
T="${TMPDIR:-/tmp}"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/ui_harness.cpp -o "$T/minespclone_ui_harness"
g++ -std=gnu++17 -w -O0 -DMINESPCLONE_OLED_MENU_PREVIEW=1 -Itests/ui/mock -I. tests/ui/ui_harness.cpp -o "$T/minespclone_ui_harness_oled"
if [ "${1:-}" = "--update" ]; then
  "$T/minespclone_ui_harness" > tests/ui/golden/menu_snapshot.txt
  "$T/minespclone_ui_harness_oled" > tests/ui/golden/menu_snapshot_oled.txt
  echo "golden updated"; exit 0
fi
"$T/minespclone_ui_harness" --check tests/ui/golden/menu_snapshot.txt
"$T/minespclone_ui_harness_oled" --check tests/ui/golden/menu_snapshot_oled.txt
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/web_routes_test.cpp -o "$T/minespclone_web_routes"
"$T/minespclone_web_routes"
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/ui/oled_direct_test.cpp -o "$T/minespclone_oled_direct"
"$T/minespclone_oled_direct"
g++ -std=gnu++17 -w -O1 tests/ui/log_filter_test.cpp -o "$T/minespclone_log_filter" && "$T/minespclone_log_filter"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/log_limit_test.cpp -o "$T/minespclone_log_limit" && "$T/minespclone_log_limit"
for m in 0 1 2 3; do   # V63bs boot display detection, auto and each forced build mode
  g++ -std=gnu++17 -w -O1 -DMINESPCLONE_DISPLAY=$m -Itests/ui/mock -I. tests/cpp/display_detect_test.cpp -o "$T/minespclone_display_detect_$m" -lm
  "$T/minespclone_display_detect_$m" | tail -1
done
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/keyboard_layout_test.cpp -o "$T/minespclone_keyboard_layout" -lm   # V63bv/bw
"$T/minespclone_keyboard_layout" | tail -1

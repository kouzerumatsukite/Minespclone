#!/usr/bin/env bash
# Host UI characterization test. Run from the project root:   bash tests/ui/run.sh [--update]
#   Builds the real ESP8266 firmware headers against tests/ui/mock/* twice and compares:
#     TFT menu  -> tests/ui/golden/menu_snapshot.txt
#     OLED menu -> tests/ui/golden/menu_snapshot_oled.txt  (shared descriptions, 2-row marquee, framebuffer hashes)
#     web routes -> tests/ui/web_routes_test.cpp (real initWifiAndWebSocket(), one router handler)
#   --update rewrites both golden files (review the diff first).
set -euo pipefail   # V63dk: pipefail, so a failing test piped into tail stops the run
cd "$(dirname "$0")/../.."
VERSION_H=$(python3 tools/paths.py)
# Phase 3: firmware headers live in firmware/minespclone/src/<area>/ (fonts/ glyph tables excluded, as the old flat glob did).
FW_SRC=$(find firmware/minespclone -name '*.h' -not -path '*/fonts/*' | sort; echo firmware/minespclone/minespclone.ino)
# V63ck: docs/DEVELOPMENT.md must name the current firmware version in its header (it once said V63br for 20 versions).
VER=$(sed -n 's/.*#define MINESPCLONE_VERSION "\(V[0-9a-z]*\)".*/\1/p' "$VERSION_H")
if ! head -6 docs/DEVELOPMENT.md | grep -q "\*\*$VER\*\*"; then
  echo "[DOCS] docs/DEVELOPMENT.md header does not name $VER ($VERSION_H)"; exit 1
fi
# V64j: changelog fragments (docs/changes/*.md) must parse; the version is assigned on merge (tools/release_bump.py)
python3 tools/release_bump.py --check
# V63du: device_files.h messages stay in flash (plain literals here cost DRAM on the ESP8266)
if grep -n 'u\.fail("\|what = "\|s->printf("' firmware/minespclone/src/net/device_files.h; then
  echo "[UI] device_files.h: use platformFlashP / platformStreamPrintf for these literals"; exit 1
fi
# V63cd: 16-bit flash reads must be two pgm_read_byte calls; pgm_read_word faulted on the ESP8266 (V63aq boot loop,
# V63bx keyboard icons, V63bq OLED splash). Fail on any use outside #define fallbacks and comments.
if grep -rn "pgm_read_word *(" firmware/minespclone/ | grep -v "#define" | grep -v "^[^:]*:[0-9]*: *//" ; then
  echo "[PGM] pgm_read_word used in firmware: use two pgm_read_byte reads"; exit 1
fi
# V63ey: a string literal can be merged into the tail of a longer one at an odd address, and GCC expands a copy of a
# literal (snprintf without format arguments, strcpy, strcat, strncpy, memcpy) into 16/32-bit loads: Exception (9) in
# V63ew's tuning HUD. Use textCopy / textAppend (text_copy.h) for literal copies.
if grep -rnE '\bsnprintf\([^;]*, *"[^"%]*"\)|\b(strcpy|strcat|strncpy|memcpy)\([^;]*"[^"]+"' $FW_SRC 2>/dev/null \
   | grep -v "^[^:]*:[0-9]*: *//" | grep -v "text_copy.h" ; then
  echo "[TEXT] literal copied with snprintf/strcpy/strcat/strncpy/memcpy: use textCopy / textAppend"; exit 1
fi
# V63gb: the drawing code reads its text from RAM; a flash string (platformFlashP / PSTR) handed straight to it is a
# byte read from flash on the ESP8266: Exception (3) in V63ga's Memory diag. Copy it first (platformFlashCopy, OLED_P).
if grep -rnE '\b(titleBand|drawText[A-Za-z]*|blitString|menuFontText[A-Za-z]*|menuFontDrawTft|menuFontWidth|menuTftHeader|textWidth[A-Za-z]*)\([^;]*(platformFlashP|PSTR)\(' \
     $FW_SRC 2>/dev/null | grep -v "^[^:]*:[0-9]*: *//" | grep -v "OLED_P(" ; then
  echo "[PGM] flash string passed to a RAM text function: copy it with platformFlashCopy first"; exit 1
fi
if grep -rnE '(const char\* *(const)? *[a-z_]+\[[0-9]*\] *= *\{ *platformFlashP)' $FW_SRC 2>/dev/null; then
  echo "[PGM] table of flash strings used as RAM text: copy each with platformFlashCopy"; exit 1
fi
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
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/ui/view_distance_test.cpp -o "$T/minespclone_view_distance"
"$T/minespclone_view_distance"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/fixed_plane_test.cpp -o "$T/minespclone_fixed_plane"
"$T/minespclone_fixed_plane"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/web_routes_test.cpp -o "$T/minespclone_web_routes"
"$T/minespclone_web_routes"
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/ui/oled_direct_test.cpp -o "$T/minespclone_oled_direct"
"$T/minespclone_oled_direct"
g++ -std=gnu++17 -w -O1 tests/ui/log_filter_test.cpp -o "$T/minespclone_log_filter"
"$T/minespclone_log_filter"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/log_limit_test.cpp -o "$T/minespclone_log_limit"
"$T/minespclone_log_limit"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/log_convert_test.cpp -o "$T/minespclone_log_convert"   # V63gf
"$T/minespclone_log_convert" > "$T/log_convert.out" 2>&1 || { grep -v "^\[LOG\]\|^\[UI\]" "$T/log_convert.out" | tail -20; exit 1; }
grep "LOG-CONVERT\]" "$T/log_convert.out"
for m in 0 1 2 3; do   # V63bs boot display detection, auto and each forced build mode
  g++ -std=gnu++17 -w -O1 -DMINESPCLONE_DISPLAY=$m -Itests/ui/mock -I. tests/cpp/display_detect_test.cpp -o "$T/minespclone_display_detect_$m" -lm
  "$T/minespclone_display_detect_$m" | tail -1
done
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/keyboard_layout_test.cpp -o "$T/minespclone_keyboard_layout" -lm   # V63bv/bw
"$T/minespclone_keyboard_layout" | tail -1
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/bayer42_test.cpp -o "$T/minespclone_bayer42"   # V63dx 4x2 Bayer
"$T/minespclone_bayer42" | tail -1
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/oled2_stream_test.cpp -o "$T/minespclone_oled2_stream"   # V63dz 2-bit stream
"$T/minespclone_oled2_stream" | tail -1
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/oled2_i2s_test.cpp -o "$T/minespclone_oled2_i2s"   # V64ab I2S transport
"$T/minespclone_oled2_i2s" | tail -1
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/oled2_menu_test.cpp -o "$T/minespclone_oled2_menu"   # V63dz OLED Special Mode
"$T/minespclone_oled2_menu"
g++ -std=gnu++17 -w -O0 -fsanitize=address,undefined -Itests/ui/mock -I. tests/ui/oled2_settings_menu_test.cpp -o "$T/minespclone_oled2_settings"   # V63ia Grey Settings page
"$T/minespclone_oled2_settings" > "$T/oled2_settings.log" 2>&1 || { cat "$T/oled2_settings.log"; exit 1; }
tail -1 "$T/oled2_settings.log"
g++ -std=gnu++17 -w -O1 -fsanitize=address,undefined tests/cpp/px1_codec_test.cpp -o "$T/minespclone_px1_codec"   # V63cr PX1-K
"$T/minespclone_px1_codec" > "$T/px1_codec.log" 2>&1 || { cat "$T/px1_codec.log"; exit 1; }
grep "^\[PX1\] \(ok\|encoder\|table\)" "$T/px1_codec.log"
# V63dg: a stream per window through the Python and JS decoders (V63do: 256-1024 B are the near layout, 2048 B the far).
for w in 256 512 1024 2048; do
  python3 -I tools/px1log.py /tmp/px1_codec_w$w.px1 "$T/w$w.txt" 2>/dev/null && cmp -s "$T/w$w.txt" /tmp/px1_codec_test.txt \
    || { echo "[PX1-PY] FAIL: $w B window stream"; exit 1; }
  if command -v node >/dev/null 2>&1; then node tests/files/px1_window_js_test.js /tmp/px1_codec_w$w.px1 /tmp/px1_codec_test.txt > "$T/pxjs.log" \
    || { cat "$T/pxjs.log"; exit 1; }; fi
done
echo "[PX1-PY] ok (256 / 512 / 1024 / 2048 B windows)"
if command -v node >/dev/null 2>&1; then echo "[PX1-JS] ok (256 / 512 / 1024 / 2048 B windows)"; fi
# V63cr: /files handlers (PX1 downloads/uploads/bundles) and the page's JS PX1 codec (byte-for-byte vs the firmware).
rm -rf "$T/files_root" && cp -r tests/files/fixtures "$T/files_root"
g++ -std=gnu++17 -w -O1 -Itests/files -DTESTS_FILES_DIR="\"$PWD/tests/files\"" tests/files/handlers_test.cpp -o "$T/minespclone_files_handlers"
"$T/minespclone_files_handlers" "$T/files_root" > "$T/files_handlers.log" 2>&1 || { cat "$T/files_handlers.log"; exit 1; }
tail -1 "$T/files_handlers.log"
if command -v node >/dev/null 2>&1; then node tests/files/page_test.js | tail -1; else echo "[files page] node not found: page_test.js skipped"; fi
g++ -std=gnu++17 -w -O1 -pthread tests/cpp/gen_jobs_test.cpp -o "$T/minespclone_gen_jobs" -lm   # V63fn generation worker jobs
mkdir -p "$T/gen_jobs" && (cd "$T/gen_jobs" && ../minespclone_gen_jobs > gen_jobs.log 2> gen_jobs.err) || { cat "$T/gen_jobs/gen_jobs.err"; exit 1; }
grep "^\[G\]" "$T/gen_jobs/gen_jobs.err"
g++ -std=gnu++17 -w -O1 tests/cpp/spawn_pool_retry_test.cpp -o "$T/minespclone_spawn_pool_retry" -lm   # V63cp
mkdir -p "$T/spawn_pool"
(cd "$T/spawn_pool" && ../minespclone_spawn_pool_retry) > "$T/spawn_pool.log" 2>&1 || { cat "$T/spawn_pool.log"; exit 1; }
grep "^\[SPAWN-POOL\]" "$T/spawn_pool.log"
g++ -std=gnu++17 -w -O1 tests/cpp/residency_path_test.cpp -o "$T/minespclone_residency_path" -lm   # V64a (R0) benchmark path
mkdir -p "$T/residency_path" && (cd "$T/residency_path" && ../minespclone_residency_path > path.log 2> path.err) || { cat "$T/residency_path/path.err"; exit 1; }
grep "^\[RESPATH\] pool=\|^\[RESPATH\] fog\|^\[RESPATH\] predict\|^\[RESPATH\] PASS" "$T/residency_path/path.err"
g++ -std=gnu++17 -w -O1 tests/cpp/residency_predict_test.cpp -o "$T/minespclone_residency_predict" -lm   # V64c (R2) prediction vs generator
"$T/minespclone_residency_predict" 2> "$T/residency_predict.err" > /dev/null || { cat "$T/residency_predict.err"; exit 1; }
tail -3 "$T/residency_predict.err"
g++ -std=gnu++17 -w -O1 tests/cpp/packed_subchunk_test.cpp -o "$T/minespclone_packed_subchunk" -lm   # packed pool slots
mkdir -p "$T/packed" && (cd "$T/packed" && ../minespclone_packed_subchunk > packed.log 2> packed.err) || { cat "$T/packed/packed.err"; exit 1; }
grep "^\[PACK\]" "$T/packed/packed.err"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/others_menu_test.cpp -o "$T/minespclone_others"   # V63ct
"$T/minespclone_others" > "$T/others.log" 2>&1 || { cat "$T/others.log"; exit 1; }   # V63dk: a failure stops the run
tail -1 "$T/others.log"
g++ -std=gnu++17 -Wall -Wextra -Werror -O0 -fsanitize=address,undefined -I. tests/ui/usb_ls_test.cpp -o "$T/minespclone_usb_ls"   # V63gm
"$T/minespclone_usb_ls" > "$T/usb_ls.log" 2>&1 || { cat "$T/usb_ls.log"; exit 1; }
tail -2 "$T/usb_ls.log"
g++ -std=gnu++17 -w -O0 -fsanitize=address,undefined -Itests/ui/mock -I. tests/ui/usb_menu_test.cpp -o "$T/minespclone_usb_menu"   # V63gm
"$T/minespclone_usb_menu" > "$T/usb_menu.log" 2>&1 || { cat "$T/usb_menu.log"; exit 1; }
tail -1 "$T/usb_menu.log"
g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/ui/device_host_test.cpp -o "$T/minespclone_device_host"   # V63gn
for m in 0 1 2; do
  "$T/minespclone_device_host" $m "$T/device_host_$m" > "$T/device_host_$m.log" 2>&1 || { cat "$T/device_host_$m.log"; exit 1; }
  tail -1 "$T/device_host_$m.log"
done
g++ -std=gnu++17 -w -O0 -Itests/ui/sdl_stub -Itests/ui/mock -I. -c desktop/device_sdl.cpp -o "$T/device_sdl.o"   # V63gn: compile check
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. -c web/sim_main.cpp -o "$T/sim_main.o"                              # V63gn: compile check
echo "[DEVICE-HOST] device_sdl.cpp and sim_main.cpp compile"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/shade_mode_test.cpp -o "$T/minespclone_shade"   # V63go
"$T/minespclone_shade" > "$T/shade.log" 2>&1 || { cat "$T/shade.log"; exit 1; }
tail -1 "$T/shade.log"
g++ -std=gnu++17 -w -O0 -fsanitize=address,undefined -Itests/ui/mock -I. tests/ui/px1_bench_test.cpp -o "$T/minespclone_px1_bench"   # V63dk
"$T/minespclone_px1_bench" > "$T/px1_bench.log" 2>&1 || { cat "$T/px1_bench.log"; exit 1; }
tail -1 "$T/px1_bench.log"
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/menu_back_center_test.cpp -o "$T/minespclone_menu_back"   # V63cs
"$T/minespclone_menu_back" | tail -1
g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/wifi_menu_test.cpp -o "$T/minespclone_wifi_menu"   # V63cg
"$T/minespclone_wifi_menu" | tail -1
g++ -std=gnu++17 -w -O0 -DMINESPCLONE_AP_SSID='"Rename-Test-AP"' -DMINESPCLONE_HOSTNAME='"voxelbox"' -DMINESPCLONE_HTTP_USER='"kouzy"' -DADMIN_PASSWORD='"old-name-still-works"' -Itests/ui/mock -I. tests/ui/wifi_menu_test.cpp -o "$T/minespclone_wifi_menu_renamed"   # V63ci
"$T/minespclone_wifi_menu_renamed" | tail -2
g++ -std=gnu++17 -w -O1 -DTEXEL_CACHE_STATS=1 tests/cpp/texel_cache_test.cpp -o "$T/minespclone_texel_cache"   # V63ht
mkdir -p "$T/texel_cache"
(cd "$T/texel_cache" && ../minespclone_texel_cache) > "$T/texel_cache.log" 2>&1 || { grep -v "^\[" "$T/texel_cache.log" | tail -20; exit 1; }
grep "all views\|texel_cache_test" "$T/texel_cache.log"
g++ -std=gnu++17 -w -O1 tests/cpp/glass_cactus_test.cpp -o "$T/minespclone_glass_cactus" -lm   # V64aj
mkdir -p "$T/glass_cactus" && (cd "$T/glass_cactus" && "$T/minespclone_glass_cactus" > "$T/glass_cactus.log" 2>&1) || { cat "$T/glass_cactus.log"; exit 1; }
grep "^\[GLASS-CACTUS\]" "$T/glass_cactus.log"

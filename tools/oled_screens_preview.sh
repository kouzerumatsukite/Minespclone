#!/usr/bin/env bash
# sh tools/oled_screens_preview.sh [outdir=ui_shots_oled_screens] [scale=4]
set -eu
cd "$(dirname "$0")/.."
OUT="${1:-ui_shots_oled_screens}"; SCALE="${2:-4}"
g++ -std=gnu++17 -w -O1 -DMINESPCLONE_OLED_MENU_PREVIEW=1 -Itests/ui/mock -I. tools/oled_screens_preview.cpp -o "${TMPDIR:-/tmp}/oled_screens_preview" -lm
mkdir -p saves
"${TMPDIR:-/tmp}/oled_screens_preview" "$OUT" "$SCALE"
python3 -I - "$OUT" <<'PY'
import sys,glob
from PIL import Image, ImageDraw
d=sys.argv[1]
order=["0_splash","1_scan_list","2_scan_list_end","3_scanning","8_connecting","4_keyboard_abc","5_keyboard_shift_visible","6_keyboard_123","7_keyboard_join","7b_keyboard_show_selected","9_log_live","10_log_file_scrolled","11_gameplay","12_gameplay_low_heap","13_gameplay_flash_full"]
ims=[(n,Image.open(f"{d}/{n}.ppm").convert("RGB")) for n in order]
w,h=ims[0][1].size
sh=Image.new("RGB",(w*2+30,(h+22)*7+10),(40,40,50)); dr=ImageDraw.Draw(sh)
for i,(n,im) in enumerate(ims):
    x=10+(i%2)*(w+10); y=10+(i//2)*(h+22); dr.text((x,y),n,fill=(200,200,200)); sh.paste(im,(x,y+11)); im.save(f"{d}/{n}.png")
sh.save(f"{d}/contact_sheet.png")
PY

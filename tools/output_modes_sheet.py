#!/usr/bin/env python3
# python3 tools/output_modes_sheet.py <tft_dir> <oled_dir> <out.png>
# One picture with every TFT output mode (tft_mode_N.ppm) and every OLED output mode (game_N.ppm).
import sys
from PIL import Image, ImageDraw
tft_dir, oled_dir, out = sys.argv[1:4]
TFT = ["Normal", "Grid", "Block ID", "1x1x1 Shaded", "Raysteps", "Depth", "Face Axis", "Voxel Bounds", "Voxel Edges"]
OLED = ["Blue Noise", "8x8 Bayer", "4x4 Bayer", "2x2 Bayer", "Threshold", "Block ID", "Shade", "Grid", "Silhouette",
        "Vox Bounds", "Vox Edges", "FS Dither", "Distance", "4x2 Bayer"]
COLS, PAD, LAB = 3, 10, 14
tw, th = 3 * 128, 3 * 112
ow, oh = 3 * 128, 3 * 64
rows_t = (len(TFT) + COLS - 1) // COLS
rows_o = (len(OLED) + COLS - 1) // COLS
W = PAD + COLS * (tw + PAD)
H = PAD + 24 + rows_t * (th + LAB + PAD) + 24 + rows_o * (oh + LAB + PAD)
img = Image.new("RGB", (W, H), (32, 33, 42)); d = ImageDraw.Draw(img)
y = PAD
d.text((PAD, y + 4), "TFT output modes (128x112 view)", fill=(255, 218, 72)); y += 24
for i, n in enumerate(TFT):
    x = PAD + (i % COLS) * (tw + PAD); yy = y + (i // COLS) * (th + LAB + PAD)
    d.text((x, yy), f"{i}  {n}", fill=(220, 220, 220))
    img.paste(Image.open(f"{tft_dir}/tft_mode_{i}.ppm").convert("RGB").resize((tw, th), Image.NEAREST), (x, yy + LAB))
y += rows_t * (th + LAB + PAD)
d.text((PAD, y + 4), "OLED output modes (128x64, yellow band = HUD)", fill=(255, 218, 72)); y += 24
for i, n in enumerate(OLED):
    x = PAD + (i % COLS) * (tw + PAD); yy = y + (i // COLS) * (oh + LAB + PAD)
    d.text((x, yy), f"{i}  {n}", fill=(220, 220, 220))
    img.paste(Image.open(f"{oled_dir}/game_{i}.ppm").convert("RGB").resize((ow, oh), Image.NEAREST), (x, yy + LAB))
img.save(out); print(out, img.size)

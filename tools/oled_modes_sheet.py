#!/usr/bin/env python3
# python3 tools/oled_modes_sheet.py <oled_dir> <out.png>   Every OLED output mode (game_N.ppm) with its label.
import sys
from PIL import Image, ImageDraw, ImageFont
d_in, out = sys.argv[1:3]
OLED = ["Blue Noise", "8x8 Bayer", "4x4 Bayer", "2x2 Bayer", "Threshold", "Block ID", "Shade", "Grid", "Silhouette",
        "Vox Bounds", "Vox Edges", "FS Dither", "Distance", "4x2 Bayer"]
COLS, PAD, LAB, S = 3, 12, 34, 3
FONT = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 24)
ow, oh = 128 * S, 64 * S
rows = (len(OLED) + COLS - 1) // COLS
img = Image.new("RGB", (PAD + COLS * (ow + PAD), PAD + rows * (oh + LAB + PAD)), (32, 33, 42))
d = ImageDraw.Draw(img)
for i, n in enumerate(OLED):
    x = PAD + (i % COLS) * (ow + PAD); y = PAD + (i // COLS) * (oh + LAB + PAD)
    d.text((x, y + 2), f"{i}  {n}", fill=(255, 218, 72), font=FONT)
    img.paste(Image.open(f"{d_in}/game_{i}.ppm").convert("RGB").resize((ow, oh), Image.NEAREST), (x, y + LAB))
img.save(out); print(out, img.size)

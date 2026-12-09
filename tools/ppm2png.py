#!/usr/bin/env python3
"""Convert every *.ppm (P6) in a folder to PNG (stdlib only) and write contact_sheet.png/.ppm grouped
by menu state (one row per state, one column per cursor position, labelled). Usage: ppm2png.py DIR"""
import sys, os, zlib, struct, glob, re

def read_ppm(p):
    d = open(p, 'rb').read(); parts = d.split(b'\n', 3)
    w, h = map(int, parts[1].split()); return w, h, parts[3]

def png(path, w, h, rgb):
    raw = b''.join(b'\0' + rgb[y*w*3:(y+1)*w*3] for y in range(h))
    def ch(t, b): c = struct.pack('>I', len(b)) + t + b; return c + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw, 9)) + ch(b'IEND', b''))

# 5x7 font for labels
F = {'-': "00000000000000011111000000000000000", **{c: r for c, r in zip("0123456789_ABCDEFGHIJKLMNOPQRSTUVWXYZc", [
 "01110100011001110101110011000101110","00100011000010000100001000010001110","01110100010000100110010001000111111","11110000010000101110000010000111110","00010001100101011111000100001000010","11111100000111100000100000100111110","01110100001000011110100011000101110","11111000010001000100010000100001000","01110100011000101110100011000101110","01110100011000101111000010000101110","00000000000000000000000000000011111",
 "01110100011000111111100011000110001","11110100011000111110100011000111110","01110100011000010000100001000101110","11110100011000110001100011000111110","11111100001000011110100001000011111","11111100001000011110100001000010000","01110100011000010111100011000101111","10001100011000111111100011000110001","01110001000010000100001000010001110","00111000100001000010000100101001100","10001100101010011000101001001010001","10000100001000010000100001000011111","10001110111010110101100011000110001","10001110011010110011100011000110001","01110100011000110001100011000101110","11110100011000111110100001000010000","01110100011000110001101011001001101","11110100011000111110101001001010001","01111100000100000111000001000011110","11111001000010000100001000010000100","10001100011000110001100011000101110","10001100011000110001100010101000100","10001100011000110001101011010101010","10001100010101000100010101000110001","10001100010101000100001000010000100","11111000010001000100010001000011111","00000000000000000000000000000000000"])}}
def text(buf, W, x, y, s, col=(255,255,255)):
    for ch in s.upper():
        g = F.get(ch)
        if g:
            for i, b in enumerate(g):
                if b == '1':
                    px, py = x + i % 5, y + i // 5
                    if 0 <= px < W:
                        o = (py * W + px) * 3; buf[o:o+3] = bytes(col)
        x += 6

d = sys.argv[1] if len(sys.argv) > 1 else 'ui_shots'
files = sorted(glob.glob(os.path.join(d, '*.ppm')))
rows = {}
for p in files:
    w, h, rgb = read_ppm(p); png(p[:-4] + '.png', w, h, rgb)
    m = re.match(r'(.+)_c(\d+)\.ppm$', os.path.basename(p))
    if m: rows.setdefault(m.group(1), {})[int(m.group(2))] = (w, h, rgb)   # other frames (e.g. WIFI_PAGE1) get a PNG only
if rows:
    # contact sheet uses native 128x128 frames (nearest-neighbour downsample of the scaled captures)
    for name in rows:
        for c, (ww, hh, rgb) in list(rows[name].items()):
            k = max(1, ww // 128)
            if k > 1:
                rgb = b''.join(rgb[((y * k) * ww + x * k) * 3:((y * k) * ww + x * k) * 3 + 3] for y in range(hh // k) for x in range(ww // k))
                rows[name][c] = (ww // k, hh // k, rgb)
    w, h, _ = next(iter(next(iter(rows.values())).values())); pad, lab = 6, 12
    cols = max(len(v) for v in rows.values()); order = list(rows)
    W = cols * (w + pad) + pad; H = len(order) * (h + pad + lab) + pad
    sheet = bytearray(b'\x30\x30\x30' * (W * H))
    for r, name in enumerate(order):
        y0 = pad + r * (h + pad + lab); text(sheet, W, pad, y0, name)
        for c, (ww, hh, rgb) in rows[name].items():
            x0 = pad + c * (w + pad)
            for y in range(hh):
                o = ((y0 + lab + y) * W + x0) * 3; sheet[o:o + ww*3] = rgb[y*ww*3:(y+1)*ww*3]
    png(os.path.join(d, 'contact_sheet.png'), W, H, bytes(sheet))
print('[PNG] %d frames converted, contact_sheet.png %dx%d' % (len(files), W if rows else 0, H if rows else 0))

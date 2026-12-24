#!/usr/bin/env python3
"""Regenerate firmware/minespclone/src/ui/about_sprites.h from the drawings in this folder (V63cy).

    python3 tools/about_sprites/gen_about_sprites.py

Each .txt is a 24x24 drawing, one character per pixel ('.' = transparent); the first line "#<chars>" lists the
characters that light up on the OLED. Colours come from PAL below (the owner's 16-colour palette plus a few).
"""
import os
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
PAL={'.':None,'Y':'FFD54D','y':'FEEA6A','O':'3A2D1F','o':'75512E','D':'C08A3D','G':'E6B85C','L':'FFD87A','C':'FFF1C4',
     'W':'FFFFFF','P':'FAD7E8','K':'000000','E':'75512E','S':'3FA968','s':'2C6B49','T':'6FCF8A','N':'1B1F3B','A':'4FB3E8','a':'2A6F9E','B':'A8DDF5','n':'163A5C','b':'4A8FE0','r':'E8708A','g':'1F4A33','M':'8B5A2B','m':'5E3A1C','H':'B07A45'}
def load(path):
    return [r for r in open(path).read().split('\n') if r and not r.startswith('#')]
def sprite(name, path, ident):
    raw=open(path).read().split('\n'); lit=set(raw[0][1:].strip())
    art=load(path); W=len(art[0]); H=len(art)
    assert W%2==0 and all(len(r)==W for r in art)
    chars=[]
    for r in art:
        for c in r:
            if c!='.' and c not in chars: chars.append(c)
    assert len(chars)<=15
    idx={c:i+1 for i,c in enumerate(chars)}
    nib=[]
    for r in art:
        for c in r: nib.append(0 if c=='.' else idx[c])
    by=[(nib[i]<<4)|nib[i+1] for i in range(0,len(nib),2)]
    pal=[]
    for c in chars:
        h=PAL[c]; r,g,b=int(h[0:2],16),int(h[2:4],16),int(h[4:6],16)
        v=((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3); pal+=[v>>8, v&255]
    mask=sum(1<<idx[c] for c in chars if c in lit)
    fmt=lambda v:'\n'.join('  '+', '.join('0x%02X'%x for x in v[i:i+16])+',' for i in range(0,len(v),16))
    art_c='\n'.join('//   '+r for r in art)
    return f'''// {name}: {W}x{H}, {len(chars)} colours, OLED lights {''.join(c for c in chars if c in lit)}
{art_c}
static const uint8_t {ident}_PX[{len(by)}] PROGMEM = {{
{fmt(by)}
}};
static const uint8_t {ident}_PAL[{len(pal)}] PROGMEM = {{ {', '.join('0x%02X'%x for x in pal)} }};   // RGB565, high byte first
''', (W,H,ident,mask,len(chars))
a,ka=sprite('Kouzy (Kouzeru Matsukite), from the owner\'s character sheet',os.path.join(HERE,'kouzy.txt'),'KOUZY')
b,cb=sprite('Claude\'s mascot: a voxel cube in a hard hat (original; not Anthropic\'s logo)',os.path.join(HERE,'cube.txt'),'CUBE')
c,cg=sprite('CutieGPT, ChatGPT\'s companion (V63cx idea; V63cy redraw from ChatGPT\'s illustration: blue-rimmed glasses, happy eyes, star scarf, tilted halo)',os.path.join(HERE,'cutie.txt'),'CUTIE')
d,cd=sprite('Claude as a furry: a beaver in the cube\'s hard hat and blue bandana, flat gridded tail (V63cz)',os.path.join(HERE,'beaver.txt'),'BEAVER')
e,ce=sprite('Gemini, UI designer: his own design (V63da), a celestial chibi with a blue-to-pink gradient, a 4-point star crest and a star emblem',os.path.join(HERE,'gemini.txt'),'GEMINI')
h='''#pragma once
// V63cw-V63cy: pictures on the About screen (generated from the drawings in each comment) (proportional fonts scramble ASCII art). Palette sprites, 4 bits per pixel,
// row-major, high nibble = left pixel, index 0 = transparent; palettes are RGB565 stored as byte pairs (ESP8266 flash
// is read a byte at a time: no pgm_read_word). The About text holds marker rows "@S<id><k>" (k = 0..rows-1); the
// viewers draw rows [k*pitch, k*pitch + pitch) of the sprite on marker row k (TFT pitch 8, OLED pitch 9), centred.
// On the OLED a pixel is lit when its palette index is set in oledMask.
#include <stdint.h>
#include "menu_database.h"

namespace aboutSprites {
'''+a+'\n'+b+'\n'+c+'\n'+d+'\n'+e+f'''
struct Sprite {{ char id; uint8_t w, h, rows, colors; const uint8_t* px; const uint8_t* pal; uint16_t oledMask; }};
static const Sprite SPRITES[] PROGMEM = {{   // V63dt: table in flash (was ~100 B of DRAM)
  {{'K', {ka[0]}, {ka[1]}, 3, {ka[4]}, KOUZY_PX, KOUZY_PAL, 0x{ka[3]:04X}}},
  {{'C', {cb[0]}, {cb[1]}, 3, {cb[4]}, CUBE_PX, CUBE_PAL, 0x{cb[3]:04X}}},
  {{'G', {cg[0]}, {cg[1]}, 3, {cg[4]}, CUTIE_PX, CUTIE_PAL, 0x{cg[3]:04X}}},
  {{'B', {cd[0]}, {cd[1]}, 3, {cd[4]}, BEAVER_PX, BEAVER_PAL, 0x{cd[3]:04X}}},
  {{'M', {ce[0]}, {ce[1]}, 3, {ce[4]}, GEMINI_PX, GEMINI_PAL, 0x{ce[3]:04X}}},
}};
static constexpr unsigned COUNT = sizeof(SPRITES) / sizeof(SPRITES[0]);
static inline uint8_t readByte(const uint8_t* p, size_t i) {{ return (uint8_t)menuDatabaseReadChar((const char*)p, i); }}
// Marker "@S<id><k>": copies the sprite into out (and k into slice); false for ordinary text. V63dt: the table is in
// flash, so callers get a copy instead of a pointer.
static inline bool marker(const char* line, int& slice, Sprite& out) {{
  if (!line || line[0] != '@' || line[1] != 'S' || !line[2] || line[4] != '\\0') return false;
  const int k = line[3] - '0';
  for (unsigned i = 0; i < COUNT; ++i) {{
    Sprite s; memcpy_P(&s, &SPRITES[i], sizeof s);
    if (s.id == line[2] && k >= 0 && k < s.rows) {{ slice = k; out = s; return true; }}
  }}
  return false;
}}
// Palette index of pixel (x, y); 0 outside the sprite or transparent.
static inline uint8_t pixelIndex(const Sprite& s, int x, int y) {{
  if (x < 0 || y < 0 || x >= s.w || y >= s.h) return 0;
  const size_t n = (size_t)y * s.w + (size_t)x;
  const uint8_t b = readByte(s.px, n >> 1);
  return (n & 1U) ? (uint8_t)(b & 0x0F) : (uint8_t)(b >> 4);
}}
static inline uint16_t color(const Sprite& s, uint8_t i) {{
  return (uint16_t)(((uint16_t)readByte(s.pal, (size_t)(i - 1) * 2) << 8) | readByte(s.pal, (size_t)(i - 1) * 2 + 1));
}}
static inline bool oledLit(const Sprite& s, uint8_t i) {{ return i && ((s.oledMask >> i) & 1U); }}
}}  // namespace aboutSprites
'''
open(os.path.join(ROOT,'firmware/minespclone/src/ui/about_sprites.h'),'w').write(h)
print('ok', ka, cb)

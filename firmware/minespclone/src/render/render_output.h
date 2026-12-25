#pragma once
// Output modes: alternative ways to colour a ray hit (and the sky). The ray tracers call renderStyleHit() at their
// single shading point and renderSky() for misses, each guarded by one `g_output.render_style != RS_TEXTURE` compare, so the
// default path costs one predictable branch per hit and nothing else. Dither/brightness/invert for the 1-bit OLED live
// in device_oled_screens.h; this header only decides what colour each pixel gets.
#include <stdint.h>
#include "display_mode.h"
#ifndef PROGMEM
#define PROGMEM   // host/native builds keep tables in ordinary memory
#endif
#ifndef MINESPCLONE_SSD1306_MENU_ONLY
#define MINESPCLONE_SSD1306_MENU_ONLY 0
#endif

enum RenderStyle : uint8_t {
  RS_TEXTURE = 0,    // normal textured, face-shaded, fogged
  RS_GRID,           // voxel face borders in the block colour on black (TFT)
  RS_GRID_MONO,      // voxel face borders, white on black (OLED)
  RS_BLOCK_ID,       // flat unique colour per block, no face shading (TFT)
  RS_BLOCK_GRAY,     // unique gray level per block, same on every face (OLED)
  RS_SHADED,         // flat block colour with per-face shading ("1x1x1 shaded")
  RS_SHADE_GRAY,     // untextured white surfaces, shaded per face (OLED)
  RS_STEPS,          // heat map of traversal steps
  RS_DEPTH,          // gray ramp, near = bright
  RS_AXIS,           // face axis colour: X red, Y green, Z blue
  RS_SILHOUETTE,     // sky black, any material white
  RS_VBOUND,         // voxel boundaries: line wherever the hit voxel/face changes between neighbouring pixels
  RS_VEDGE           // voxel edges: line only where the supporting plane changes (coplanar faces merge)
};
// DITHER_BAYER42 is the 4x2 matrix (4 wide, 2 tall) for HDDA and the plane renderers; DITHER_BAYER24 is the same
// matrix transposed (2 wide, 4 tall), used instead while V-Sweep renders. Only DITHER_BAYER42 is an output mode.
// The 8x8 Bayer is gone (owner); its value 1 stays unused so the numbers keep matching ditherPixelMode.
enum OledDither : uint8_t { DITHER_BLUE = 0, DITHER_BAYER4 = 2, DITHER_BAYER2, DITHER_THRESHOLD, DITHER_FS,
                            DITHER_BAYER42, DITHER_BAYER24 };

// g_display.output_on_oled lives in display_mode.h (decided at boot; host tools still pick it at build time).
#define OUTPUT_ON_OLED (g_display.output_on_oled)
#define OUTPUT_MODE_COUNT ((uint8_t)(g_display.output_on_oled ? 13 : 9))
#define OUTPUT_MODE_DEFAULT ((uint8_t)(g_display.output_on_oled ? 1 : 0))   // OLED default: 4x4 Bayer (index 1)
// OLED mode index saved before 8x8 Bayer was removed (EEPROM marker 0x5D) -> the list below (marker 0x5E).
static inline uint8_t outputModeFromV1(uint8_t old) { return old == 0 ? 0 : old == 1 ? 1 : (uint8_t)(old - 1); }

struct OutputState {
  uint8_t render_style = RS_TEXTURE;
  uint8_t oled_dither = DITHER_BAYER4;
  uint8_t output_mode = OUTPUT_MODE_DEFAULT;   // index into the TFT or OLED list, persisted in EEPROM
  uint8_t output_mode_saved_oled = 0xFF, output_mode_saved_tft = 0xFF;   // One saved mode per display kind
  int8_t  oled_brightness = 0;                 // -4..+4 (16 luma levels per step)
  bool    oled_invert = false;
};
static OutputState g_output;

static const char output_names_tft[9][13] PROGMEM = {
  "Normal", "Grid", "Block ID", "1x1x1 Shaded", "Raysteps", "Depth", "Face Axis", "Voxel Bounds", "Voxel Edges"};
// "4x2 Bayer" was appended. "8x8 Bayer" (was index 1) removed; saved indexes are converted on load.
static const char output_names_oled[13][11] PROGMEM = {
  "Blue Noise", "4x4 Bayer", "2x2 Bayer", "Threshold", "Block ID", "Shade", "Grid", "Silhouette", "Vox Bounds", "Vox Edges", "FS Dither", "Distance",
  "4x2 Bayer"};

static void outputModeName(uint8_t mode, char* out, unsigned cap) {
  if (!cap) return;
  const char* src = nullptr;
  unsigned len = 0;
  if (OUTPUT_ON_OLED) { if (mode < 13) { src = output_names_oled[mode]; len = 11; } }
  else if (mode < 9) { src = output_names_tft[mode]; len = 13; }
  unsigned i = 0;
  if (src) for (; i < len && i + 1 < cap; ++i) { const char c = (char)platformReadByte((const uint8_t*)src + i); if (!c) break; out[i] = c; }
  out[i] = '\0';
}

// Floyd-Steinberg error rows (OLED, two rows of 130 int16 = 520 B), allocated only while that dither is selected.
static int16_t* fs_err = nullptr;
static int fs_last_y = 1 << 20;
static void fsRelease() { if (fs_err) { free(fs_err); fs_err = nullptr; } fs_last_y = 1 << 20; }
static void edgeRelease();   // frees the pixel-neighbour rows used by the edge styles

// Map the persisted menu index to the style the tracer uses and (OLED) the dither the 1-bit sink uses.
static void applyOutputMode() {
  if (g_output.output_mode >= OUTPUT_MODE_COUNT) g_output.output_mode = OUTPUT_MODE_DEFAULT;
  if (OUTPUT_ON_OLED) {
    // Block ID, Shade and Distance used the 8x8 Bayer; they use the 4x4 now.
    // Shade uses the 4x2 Bayer (2x4 while V-Sweep renders, as the 4x2 output mode), with exact face levels.
    static const uint8_t style[13]  = {RS_TEXTURE, RS_TEXTURE, RS_TEXTURE, RS_TEXTURE,
                                       RS_BLOCK_GRAY, RS_SHADE_GRAY, RS_GRID_MONO, RS_SILHOUETTE, RS_VBOUND, RS_VEDGE,
                                       RS_TEXTURE, RS_DEPTH, RS_TEXTURE};
    static const uint8_t dither[13] = {DITHER_BLUE, DITHER_BAYER4, DITHER_BAYER2, DITHER_THRESHOLD,
                                       DITHER_BAYER4, DITHER_BAYER42, DITHER_THRESHOLD, DITHER_THRESHOLD,
                                       DITHER_THRESHOLD, DITHER_THRESHOLD, DITHER_FS, DITHER_BAYER4, DITHER_BAYER42};
    g_output.render_style = style[g_output.output_mode];
    g_output.oled_dither = dither[g_output.output_mode];
  } else {
    static const uint8_t style[9] = {RS_TEXTURE, RS_GRID, RS_BLOCK_ID, RS_SHADED, RS_STEPS, RS_DEPTH, RS_AXIS, RS_VBOUND, RS_VEDGE};
    g_output.render_style = style[g_output.output_mode];
  }
  if (g_output.render_style < RS_VBOUND) edgeRelease();
  if (!(OUTPUT_ON_OLED && g_output.oled_dither == DITHER_FS)) fsRelease();
}

// Pick the saved mode of the display kind in use (after loadConfig and again after display detection).
static void outputModeSelectForDisplay() {
  const uint8_t saved = g_display.output_on_oled ? g_output.output_mode_saved_oled : g_output.output_mode_saved_tft;
  g_output.output_mode = saved < OUTPUT_MODE_COUNT ? saved : OUTPUT_MODE_DEFAULT;
  applyOutputMode();
}

static inline uint16_t styleRgb565(unsigned r, unsigned g, unsigned b) {
  return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
static inline uint16_t styleGray565(unsigned g) { return styleRgb565(g, g, g); }

// The render lab Chunk inspector's block colours (map.html's palette), indexed by block id; the browser lab's
// diagnostic outputs (engine/simulator.cpp) use the same 16-entry list.
static const uint8_t style_block_rgb[16][3] PROGMEM = {
  {23,43,69}, {67,71,78}, {129,134,139}, {151,108,69}, {113,165,77}, {215,195,140}, {67,140,194},
  {150,100,49}, {78,139,67}, {162,162,162}, {189,149,100}, {232,95,15}, {238,247,255}, {163,216,238},
  {196,230,232}, {52,110,70}};   // 14 glass, 15 cactus
static const uint8_t style_face_mul[4] = {255, 210, 174, 134};   // top, X side, Z side, bottom (Axis style)
static const uint8_t style_block_mul[4] = {255, 199, 230, 140};  // Inspector face shades 1, .78, .9, .55
// OLED Shade, one 4x2 Bayer level per face (of 0, 2, 4, 6, 8 dots in 8): top 8 (solid), X side 6, Z side 4,
// bottom 2; the sky stays black (renderSky). Each grey is the centre of its level's tone band after the dither's
// mild gamma, so the level holds at brightness -1..+1 (top and X side also at +2).
static const uint8_t style_shade_oled[4] = {255, 200, 152, 88};

static inline uint16_t styleBlockColor(uint8_t block, unsigned mul) {
  const uint8_t* c = style_block_rgb[block & 15];
  return styleRgb565(platformReadByte(c) * mul / 255U, platformReadByte(c + 1) * mul / 255U, platformReadByte(c + 2) * mul / 255U);
}
// Unique gray per block id (1..13 -> 13 distinct levels 40..220, stepped by 5 mod 13 so neighbouring ids differ clearly;
// 14 glass and 15 cactus take the two levels above, 235 and 250).
static inline unsigned styleBlockGray(uint8_t block) {
  return block >= 14 ? 235U + ((unsigned)block - 14U) * 15U : 40U + (((unsigned)block * 5U) % 13U) * 15U;
}

// 0..255 -> blue / cyan / green / yellow / red.
static inline uint16_t styleHeat(unsigned u) {
  static const uint8_t stops[5][3] = {{30,70,255},{0,220,255},{30,220,70},{255,220,0},{255,40,20}};
  if (u > 255) u = 255;
  const unsigned a = u * 4U, j = a >> 8, f = a & 255U;
  const unsigned k = j >= 4 ? 4 : j + 1, jj = j >= 4 ? 3 : j, ff = j >= 4 ? 255 : f;
  return styleRgb565(stops[jj][0] + ((int)stops[k][0] - (int)stops[jj][0]) * (int)ff / 255,
                     stops[jj][1] + ((int)stops[k][1] - (int)stops[jj][1]) * (int)ff / 255,
                     stops[jj][2] + ((int)stops[k][2] - (int)stops[jj][2]) * (int)ff / 255);
}

// shade: 0 top, 1 X side, 2 Z side, 3 bottom (the tracer's existing face index). tu/tv: 0..15 texel on the face.
static inline uint16_t renderStyleHit(uint8_t block, uint8_t shade, int axis, int32_t dist_fp, unsigned tu, unsigned tv,
                                      int steps, int maxSteps) {
  switch (g_output.render_style) {
    case RS_GRID: {
      const bool edge = tu == 0 || tu == 15 || tv == 0 || tv == 15;     // 1/16 of a voxel face, as faceWireEdge()
      return edge ? styleBlockColor(block, style_block_mul[shade & 3]) : (uint16_t)0;
    }
    case RS_GRID_MONO: return (tu == 0 || tu == 15 || tv == 0 || tv == 15) ? (uint16_t)0xFFFF : (uint16_t)0;
    case RS_BLOCK_ID: return styleBlockColor(block, 255);
    case RS_BLOCK_GRAY: return styleGray565(styleBlockGray(block));
    case RS_SHADED: return styleBlockColor(block, style_block_mul[shade & 3]);
    case RS_SHADE_GRAY: return styleGray565(style_shade_oled[shade & 3]);
    case RS_STEPS: return styleHeat(maxSteps > 0 ? (unsigned)steps * 255U / (unsigned)maxSteps : 0U);
    case RS_DEPTH: {
      const unsigned cells = (unsigned)(dist_fp >> 20);   // dist_fp is Q12.20 cells
      const unsigned span = maxSteps > 0 ? (unsigned)maxSteps : 1U;
      return styleGray565(cells * 2U >= span ? 0U : 255U - cells * 510U / span);   // ramp reaches black at half the ray budget
    }
    case RS_AXIS: {
      const unsigned m = style_face_mul[shade & 3];
      return axis == 0 ? styleRgb565(m, 40, 40) : axis == 1 ? styleRgb565(40, m, 40) : styleRgb565(40, 40, m);
    }
    case RS_SILHOUETTE: return 0xFFFF;
    case RS_VBOUND: case RS_VEDGE:   // edge styles need the classic ray renderer; other renderers show flat shaded blocks
      return OUTPUT_ON_OLED ? (uint16_t)0xFFFF : styleBlockColor(block, style_block_mul[shade & 3]);
    default: return 0;
  }
}

// ---- Edge styles (RS_VBOUND / RS_VEDGE) --------------------------------------------------------------------
// The tracer records which voxel face each ray hit (style_hit_key, 0 = sky) and how far (style_hit_dist); the strip
// loop compares each pixel with its left neighbour and with the pixel above (one row of state, malloc'd only while an
// edge style is active: 512 B keys + 256 B distances). A line is drawn on the nearer pixel of a differing pair; for the
// pixel above, the current pixel is marked because that row was already sent. Interior pixels are black.
static uint32_t style_hit_key = 0;
static uint16_t style_hit_dist = 0xFFFF;
static uint32_t* edge_key = nullptr;
static uint16_t* edge_dist = nullptr;
static bool edge_have_prev = false;

static inline uint32_t styleFaceKey(int vx, int vy, int vz, int axis, int sign) {
  return 1U | ((uint32_t)(vx & 255) << 1) | ((uint32_t)(vz & 255) << 9) | ((uint32_t)(vy & 31) << 17) |
         ((uint32_t)axis << 22) | ((uint32_t)(sign < 0) << 24);
}
// Supporting plane of a face key: axis, side and the voxel coordinate along that axis (coplanar neighbours match).
static inline uint32_t stylePlaneOf(uint32_t key) {
  if (!key) return 0;
  const uint32_t axis = (key >> 22) & 3U;
  const uint32_t coord = axis == 0 ? (key >> 1) & 255U : axis == 1 ? (key >> 17) & 31U : (key >> 9) & 255U;
  return 1U | (axis << 1) | (((key >> 24) & 1U) << 3) | (coord << 4);
}
static inline uint16_t styleEdgeHit(uint8_t block, uint8_t shade, int axis, int sign, int vx, int vy, int vz, int32_t dist_fp) {
  style_hit_key = styleFaceKey(vx, vy, vz, axis, sign);
  const uint32_t d = (uint32_t)dist_fp >> 13;                 // Q7 cells, saturated
  style_hit_dist = d > 0xFFFEU ? 0xFFFEU : (uint16_t)d;
  return OUTPUT_ON_OLED ? (uint16_t)0xFFFF : styleBlockColor(block, style_block_mul[shade & 3]);
}
static inline bool edgeDiffers(uint32_t a, uint32_t b) {
  return g_output.render_style == RS_VBOUND ? a != b : stylePlaneOf(a) != stylePlaneOf(b);
}
static void edgeRelease() {
  if (edge_key) { free(edge_key); edge_key = nullptr; }
  if (edge_dist) { free(edge_dist); edge_dist = nullptr; }
}
// Called once per frame by the strip renderer. Falls back to a plain grid if the rows cannot be allocated.
static bool edgeBegin() {
  if (!edge_key) edge_key = (uint32_t*)malloc(128 * sizeof(uint32_t));
  if (!edge_dist) edge_dist = (uint16_t*)malloc(128 * sizeof(uint16_t));
  if (!edge_key || !edge_dist) { edgeRelease(); g_output.render_style = RS_GRID; return false; }
  edge_have_prev = false;
  return true;
}
struct EdgeLeft { uint32_t key; uint16_t dist; uint16_t line; };
// `row` is the strip start; `line` the colour the tracer returned for pixel px (0 for sky).
static inline void edgePixel(EdgeLeft& left, uint16_t* row, int px, uint16_t line) {
  const uint32_t k = style_hit_key; const uint16_t d = style_hit_dist;
  bool mark = false;
  if (px > 0 && edgeDiffers(k, left.key)) { if (d <= left.dist) mark = true; else row[px - 1] = left.line; }
  if (edge_have_prev && edgeDiffers(k, edge_key[px])) mark = true;
  row[px] = mark ? line : (uint16_t)0;
  edge_key[px] = k; edge_dist[px] = d;
  left.key = k; left.dist = d; left.line = line;
}
static inline void edgeSkyRow() { for (int i = 0; i < 128; ++i) { edge_key[i] = 0; edge_dist[i] = 0xFFFF; } edge_have_prev = true; }


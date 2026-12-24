#pragma once
// Vertical sweep renderer (split from renderer.h, Refactor v2 Phase 4).
// Included only by renderer.h, in order; do not include elsewhere.

// ============================================================================
// Experimental fixed-point vertical sweep. Q12.20 positions/depth,
// Q16.16 directions. One XZ DDA per screen column.
// Intersect each unresolved ray's Y interval with a 32-bit occupancy mask.
// No floating point or division in the inner traversal loop.
// ============================================================================
static int32_t sweep_slope[VIEW_H];
static uint32_t sweep_inv_slope[VIEW_H]; // unsigned Q16.16 reciprocal

// Inclusive bit interval, clipped to the 32-bit world column.
static inline __attribute__((always_inline)) uint32_t sweepRange(int lo, int hi) {
  if (lo > hi || hi < 0 || lo > 31) return 0;
  if (lo < 0) lo = 0;
  if (hi > 31) hi = 31;
  return (~0U << lo) & (~0U >> (31 - hi));
}

// A bank is 32 Y rows. Keep one-word specialization for legacy worlds;
// taller worlds use the same sweep with two/four words and absolute Y hits.
template<unsigned N> struct SweepRows {
  uint32_t w[N]={};
  explicit operator bool() const {for(unsigned i=0;i<N;++i)if(w[i])return true;return false;}
  SweepRows operator&(const SweepRows& other) const {SweepRows r;for(unsigned i=0;i<N;++i)r.w[i]=w[i]&other.w[i];return r;}
  SweepRows operator|(const SweepRows& other) const {SweepRows r;for(unsigned i=0;i<N;++i)r.w[i]=w[i]|other.w[i];return r;}
  bool has(unsigned y) const {return y<N*32 && ((w[y>>5]>>(y&31))&1U);}
  void clear(unsigned y) {w[y>>5]&=~(1U<<(y&31));}
  int nearest(bool down) const {
    if(down){for(int i=N-1;i>=0;--i)if(w[i])return 32*i+31-__builtin_clz(w[i]);}
    else{for(unsigned i=0;i<N;++i)if(w[i])return 32*i+__builtin_ctz(w[i]);}
    return -1;
  }
  // Legacy inspector carries one 32-bit field. Fold upper banks for the
  // diagnostic visualization only; the traversal uses all words.
  uint32_t diagnostic() const {uint32_t m=0;for(unsigned i=0;i<N;++i)m|=w[i];return m;}
};
template<unsigned N> static inline SweepRows<N> sweepBankRange(int lo,int hi) {
  SweepRows<N> r;for(unsigned i=0;i<N;++i)r.w[i]=sweepRange(lo-int(i*32),hi-int(i*32));return r;
}
template<unsigned N> static inline SweepRows<N> sweepOccupancy(const ChunkColumn &col,int lx,int lz) {
  SweepRows<N> r;for(unsigned i=0;i<N;++i){unsigned bits=(&col)[i].nonempty_mask;while(bits){int sy=__builtin_ctz(bits);bits&=bits-1;
    r.w[i]|=uint32_t(chunkVertical(col,4*i+sy,lx,lz))<<(sy*8);}}return r;
}
template<unsigned N> static inline SweepRows<N> sweepUnknown(const ChunkColumn& col) {
  SweepRows<N> r;for(unsigned i=0;i<N*4;++i)if(resColumnUnknown(col,i))r.w[i/4]|=0xffU<<((i&3)*8);return r;
}

// V48: normalized reciprocal lower bounds, 128 buckets in flash (512 bytes).
// For normalized n in [2^31,2^32), seed = floor(2^62 / bucket_upper).
#if FAST_SWEEP_RECIPROCAL == 2
static const uint32_t reciprocalSeed[128] ENGINE_FLASH = {
  0x7f01fc07U, 0x7e07e07eU, 0x7d119679U, 0x7c1f07c1U, 0x7b301eccU, 0x7a44c6afU, 0x795ceb24U, 0x78787878U,
  0x77975b8fU, 0x76b981daU, 0x75ded952U, 0x75075075U, 0x7432d63dU, 0x73615a24U, 0x7292cc15U, 0x71c71c71U,
  0x70fe3c07U, 0x70381c0eU, 0x6f74ae26U, 0x6eb3e453U, 0x6df5b0f7U, 0x6d3a06d3U, 0x6c80d901U, 0x6bca1af2U,
  0x6b15c06bU, 0x6a63bd81U, 0x69b4069bU, 0x69069069U, 0x685b4fe5U, 0x67b23a54U, 0x670b453bU, 0x66666666U,
  0x65c393e0U, 0x6522c3f3U, 0x6483ed27U, 0x63e7063eU, 0x634c0634U, 0x62b2e43dU, 0x621b97c2U, 0x61861861U,
  0x60f25deaU, 0x60606060U, 0x5fd017f4U, 0x5f417d05U, 0x5eb48823U, 0x5e293205U, 0x5d9f7390U, 0x5d1745d1U,
  0x5c90a1fdU, 0x5c0b8170U, 0x5b87ddadU, 0x5b05b05bU, 0x5a84f345U, 0x5a05a05aU, 0x5987b1a9U, 0x590b2164U,
  0x588fe9dcU, 0x58160581U, 0x579d6ee3U, 0x572620aeU, 0x56b015acU, 0x563b48c2U, 0x55c7b4f1U, 0x55555555U,
  0x54e42523U, 0x54741fabU, 0x54054054U, 0x5397829cU, 0x532ae21cU, 0x52bf5a81U, 0x5254e78eU, 0x51eb851eU,
  0x51832f1fU, 0x511be195U, 0x50b59897U, 0x50505050U, 0x4fec04feU, 0x4f88b2f3U, 0x4f265691U, 0x4ec4ec4eU,
  0x4e6470b0U, 0x4e04e04eU, 0x4da637cfU, 0x4d4873ecU, 0x4ceb916dU, 0x4c8f8d28U, 0x4c346404U, 0x4bda12f6U,
  0x4b809701U, 0x4b27ed36U, 0x4ad012b4U, 0x4a7904a7U, 0x4a22c04aU, 0x49cd42e2U, 0x497889c2U, 0x49249249U,
  0x48d159e2U, 0x487ede04U, 0x482d1c31U, 0x47dc11f7U, 0x478bbcecU, 0x473c1ab6U, 0x46ed2901U, 0x469ee584U,
  0x46514e02U, 0x46046046U, 0x45b81a25U, 0x456c797dU, 0x45217c38U, 0x44d72044U, 0x448d639dU, 0x44444444U,
  0x43fbc043U, 0x43b3d5afU, 0x436c82a2U, 0x4325c53eU, 0x42df9bb0U, 0x429a0429U, 0x4254fce4U, 0x42108421U,
  0x41cc9829U, 0x4189374bU, 0x41465fdfU, 0x41041041U, 0x40c246d4U, 0x40810204U, 0x40404040U, 0x40000000U
};

static inline uint32_t reciprocalRefine(uint32_t n, uint32_t r) {
  // Round the product UP so the Newton update remains a lower bound.
  const uint32_t product = (uint32_t)(((uint64_t)n*r + 0x7fffffffULL) >> 31);
  const uint32_t error = 0x80000000U - product;
  return r + (uint32_t)(((uint64_t)r*error) >> 31);
}

static inline uint32_t reciprocalNoDiv(uint32_t a) {
  // Caller guarantees 65 <= a <= 2^31; shift is 0..25.
  const unsigned shift = __builtin_clz(a);
  const uint32_t n = a << shift;
  uint32_t r = platformReadWord(&reciprocalSeed[(n >> 24) - 128]);
  r = reciprocalRefine(n,r);
  r = reciprocalRefine(n,r);
  uint32_t q = r >> (26-shift);
  // q is a lower bound. Correct the residual exactly, without division.
  uint64_t residual = (1ULL << 36) - (uint64_t)q*a;
  while(residual >= a) { residual -= a; ++q; }
  return q;
}
#endif

// Exact floor(2^36 / a), with saturation.
// The unsigned remainder is always < a <= 2^31, so doubling cannot overflow.
static inline int32_t IRAM_TIER2 sweepDelta(int32_t d) {
  const uint32_t a = d < 0 ? 0U - uint32_t(d) : uint32_t(d);
  if (a <= 64U) return 0x3fffffff;
#if FAST_SWEEP_RECIPROCAL == 2
  return (int32_t)reciprocalNoDiv(a);
#elif FAST_SWEEP_RECIPROCAL == 1
  uint32_t q = 0x80000000U / a;
  uint32_t r = 0x80000000U - q*a;
  // Extend the quotient of 2^31 by five bits. Unroll to remove loop overhead.
  #define RECIP_BIT() do { r <<= 1; q <<= 1; if(r >= a) { r -= a; ++q; } } while(0)
  RECIP_BIT(); RECIP_BIT(); RECIP_BIT(); RECIP_BIT(); RECIP_BIT();
  #undef RECIP_BIT
  return (int32_t)q;
#else
  const uint64_t q = (1ULL << 36) / a;
  return (int32_t)q;
#endif
}

static inline uint16_t IRAM_TIER2 sweepShadePal(uint8_t block, uint8_t pal, int axis, int32_t slope,
                                     int32_t t, int tu, int tv, bool fog) {
  const bool top = axis == 1 && slope < 0;
  const int shade = axis == 1 ? (top ? 0 : 3) : (axis == 0 ? 1 : 2);
  if (render_style != RS_TEXTURE)
    return renderStyleHit(block, (uint8_t)shade, axis, t, (unsigned)tu, (unsigned)tv, 0, cfg.max_ray_steps);
  const uint16_t color = palette_lut[shade][pal];
  return fog ? blendSkyFog(color, t, slope) : color;
}

static inline uint16_t IRAM_TIER2 sweepShade(uint8_t block, int axis, int32_t slope,
                                  int32_t t, int32_t u, int32_t v, bool fog) {
  const int tu = (u >> (FP_SHIFT - 4)) & 15;
  const int tv = 15 - ((v >> (FP_SHIFT - 4)) & 15);
  const bool top = axis == 1 && slope < 0;
  const uint8_t pal = texelRead(block, top, (unsigned)((tv << 4) | tu));
  return sweepShadePal(block, pal, axis, slope, t, tu, tv, fog);
}

// Saturating advance of a boundary event sequence. No signed overflow.
static inline int32_t sweepAdvance(int32_t t, int32_t delta, int n) {
  const int64_t v = (int64_t)t + (int64_t)delta*n;
  return v >= 0x3fffffff ? 0x3fffffff : (int32_t)v;
}

#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
#include "renderer_ysweep_region.h"
#endif

template<unsigned N> static inline SweepRows<N> sweepChunkY(const ChunkColumn &col,int size,int lx,int lz) {
  SweepRows<N> r;for(unsigned i=0;i<N;++i){unsigned bits=(&col)[i].nonempty_mask;while(bits){int sy=__builtin_ctz(bits);bits&=bits-1;
    r.w[i]|=uint32_t(chunkCoarse(col,4*i+sy,size,lx,lz))<<(sy*8);}}return r;
}

// Browser trace hooks compile away on firmware.
#ifndef LAB_SWEEP_TRACE_BEGIN
#define LAB_SWEEP_TRACE_BEGIN(...) ((void)0)
#define LAB_SWEEP_TRACE_EVENT(...) ((void)0)
#define LAB_SWEEP_TRACE_END(...) ((void)0)
#define LAB_SWEEP_TRACE_COLUMN_ENABLED(x) true
#define LAB_SWEEP_TRACE_WORD(...) ((void)0)
#define LAB_SWEEP_TRACE_END_WORD(...) ((void)0)
#endif

template<unsigned N> static __attribute__((noinline)) void sweepColumn(int32_t ox, int32_t oy, int32_t oz,
                        int32_t dx, int32_t dz, int32_t slope_step,
                        uint16_t *dst, int max_steps, bool fog, const uint16_t *cloud_t) {
  uint32_t pending[(VIEW_H + 31) / 32] = {};
  // Only rows inside the row window are resolved; rows outside never become pending, so the march
  // ends as soon as the visible rows are done (OLED gameplay shows a 48-row crop of the view).
  const int row_lo = render_row_lo, row_hi = render_row_hi;
  int remaining = row_hi - row_lo;
  RPROF_T0(rp_sky);
  // V63hr: per-row ray parameter, built once per frame. A column has one direction, so Fast is done here in
  // line: one 32-bit multiply-add per axis and a bit test; Fancy goes through cloudSky.
  const bool fancy = sky_cloud_mode == CLOUD_FANCY;
  const int32_t cx0 = ox + cloud_origin_x, cz0 = oz + cloud_origin_z, dx12 = dx >> 4, dz12 = dz >> 4;
  const int csh = FP_SHIFT + CLOUD_CELL_SHIFT;
  for (int py = row_lo; py < row_hi; ++py) {
    pending[py >> 5] |= 1U << (py & 31);
    const uint16_t sky = renderSky(sweep_slope[py]);
    const int32_t ct = cloud_t ? cloud_t[py] : 0;
    if (!ct) dst[py] = sky;
    else if (fancy) { cloudSetThick(sweep_inv_slope[py] >> 4); dst[py] = cloudSky(sky, ct, sweep_slope[py], ox, oz, dx, dz); }
    else dst[py] = cloudCell((cx0 + dx12 * ct) >> csh, (cz0 + dz12 * ct) >> csh) ? cloudShade(CLOUD_FACE_FLAT, ct, sweep_slope[py]) : sky;
  }
  RPROF_ADD(rp_sky, sky_cyc);
  LAB_SWEEP_TRACE_BEGIN(ox,oy,oz,dx,dz,sweep_slope);
  int vx = ox >> FP_SHIFT, vz = oz >> FP_SHIFT;
  const int ey = oy >> FP_SHIFT;
  if (ey < 0) return;//if ((unsigned)ey >= (unsigned)active_world_h) return;
  const int sx = dx >= 0 ? 1 : -1, sz = dz >= 0 ? 1 : -1;
  const int32_t ddx = sweepDelta(dx), ddz = sweepDelta(dz);
  const int32_t fx = ox & (FP_ONE - 1), fz = oz & (FP_ONE - 1);
  int32_t tx = !dx ? 0x3fffffff : (int32_t)(((int64_t)(sx > 0 ? FP_ONE-fx : fx)*ddx)>>FP_SHIFT);
  int32_t tz = !dz ? 0x3fffffff : (int32_t)(((int64_t)(sz > 0 ? FP_ONE-fz : fz)*ddz)>>FP_SHIFT);
  int32_t enter = 0;
  int axis = 0;
  const int64_t eye36 = (int64_t)oy * 65536;
  const int64_t ceiling36 = (int64_t)active_world_h << 36;
  const int64_t floor36 = 0;
  int first = row_lo, last = row_hi - 1;
  const int32_t depthLimit = max_steps * FP_ONE;
  int cachedX[3] = {-1,-1,-1}, cachedZ[3] = {-1,-1,-1};
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  int cachedRegionX=-2,cachedRegionZ=-2;
#endif
  uint8_t yieldCounter = 0;
  bool res_hole = false;   // V64a (R0): this screen column already counted as a hole
  while (enter < depthLimit && remaining &&
       (unsigned)vx < (unsigned)active_world_w &&
       (unsigned)vz < (unsigned)active_world_d) {
    if (++yieldCounter == 0U) {
      platformYield();
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
      if(ysweep_regions.afterYield())cachedRegionX=cachedRegionZ=-2;
#endif
    }
    const int32_t next = tx < tz ? tx : tz;
    const int32_t exit = next > depthLimit ? depthLimit : next;
    if (exit > enter) {
      // Slopes decrease monotonically down the screen. Retire only rays
      // already outside the finite world at the ENTRY of this slab, so
      // intersections in the preceding slab cannot be lost.
      // The eye starts inside the world; an escaped ray cannot re-enter.
      if (enter > 0) {
        while (first <= last) {
          const uint32_t bit = 1U << (first & 31);
          uint32_t &word = pending[first >> 5];
          if (word & bit) {
            const int32_t slope = sweep_slope[first];
            if (slope <= 0 || (eye36 < ceiling36 && eye36 + (int64_t)slope * enter < ceiling36)) break;
            word &= ~bit;
            --remaining;
          }
          ++first;
        }
        while (last >= first) {
          const uint32_t bit = 1U << (last & 31);
          uint32_t &word = pending[last >> 5];
          if (word & bit) {
            const int32_t slope = sweep_slope[last];
            if (slope >= 0 || eye36 + (int64_t)slope * enter > floor36) break;
            word &= ~bit;
            --remaining;
          }
          --last;
        }
        if (!remaining) break;
      }
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
      if(ysweep_regions.cells){
        const int rx=(vx-ysweep_regions.firstX)>>5,rz=(vz-ysweep_regions.firstZ)>>5;
        if(rx!=cachedRegionX||rz!=cachedRegionZ){
          cachedRegionX=rx;cachedRegionZ=rz;
          const uint8_t proof=ysweep_regions.get(rx,rz);
          if(proof&15U){
            const int lx=vx-ysweep_regions.firstX-32*rx,lz=vz-ysweep_regions.firstZ-32*rz;
            const int nx=sx>0?32-lx:lx+1,nz=sz>0?32-lz:lz+1;
            const int32_t bx=sweepAdvance(tx,ddx,nx-1),bz=sweepAdvance(tz,ddz,nz-1);
            const bool xWins=bx<bz;const int32_t boundary=xWins?bx:bz;
            const int32_t end=boundary<depthLimit?boundary:depthLimit;
            const int64_t lowA=eye36+(int64_t)sweep_slope[last]*enter,lowB=eye36+(int64_t)sweep_slope[last]*end;
            const int64_t highA=eye36+(int64_t)sweep_slope[first]*enter,highB=eye36+(int64_t)sweep_slope[first]*end;
            const int lo=(int)(((lowA<lowB?lowA:lowB)-1)>>36),hi=(int)((highA>highB?highA:highB)>>36);
            unsigned needed=0;
            for(unsigned b=0;b<N;b++)if(lo<int((b+1)*32)&&hi>=int(b*32))needed|=1U<<b;
            // The entire interval for all unresolved rays is in proven
            // empty banks. No other-bank data/unknown can intersect it.
            if(!(needed&~proof)){
              ++ysweep_region_stats.jumps;
              if(proof&YSweepRegionTable::hasData)ysweepRegionTouch(vx,vz,sx,sz,tx,tz,ddx,ddz,enter,end);
              if(boundary>=depthLimit)return;
              int ax=0,az=0;
              if(xWins){ax=nx;if(tz<=boundary)az=1+(boundary-tz)/ddz;}
              else {az=nz;if(tx<boundary)ax=1+(boundary-1-tx)/ddx;}
              ysweep_region_stats.cells+=ax+az;
              if(sweep_diagnostics)sweep_stats.skipped_cells+=ax+az;
              vx+=sx*ax;vz+=sz*az;tx=sweepAdvance(tx,ddx,ax);tz=sweepAdvance(tz,ddz,az);
              enter=boundary;axis=xWins?0:2;
              continue;
            }
          }
        }
      }
#endif
      const ChunkColumn &col = getRingColumn(vx >> 3, vz >> 3);
      // V64b (R1): rows of unloaded subchunks; with Unknown Chunks = Fog they behave as solid and draw the sky colour.
      const auto unknownRows = sweepUnknown<N>(col);
      const auto fogRows = unknown_fog ? unknownRows : SweepRows<N>{};
      {
        bool jumped = false;
        constexpr int levels = 3;
        for (int level = 0; level < levels; ++level) {
          const int shift = 3-level, size = 1 << shift;
          const int cx = vx >> shift, cz = vz >> shift;
          if (cx == cachedX[level] && cz == cachedZ[level]) continue;
          cachedX[level] = cx; cachedZ[level] = cz;
          LAB_SWEEP_PENDING(pending,3-level,1);
          if(level)LAB_SWEEP_PENDING(pending,4,1);
          const auto chunkY = sweepChunkY<N>(col,size,vx&7,vz&7) | fogRows;   // V64b: Fog stops rays in unknown space
          if (sweep_diagnostics) ++sweep_stats.chunk_tests;
          const int nx = sx > 0 ? size-(vx&(size-1)) : (vx&(size-1))+1;
          const int nz = sz > 0 ? size-(vz&(size-1)) : (vz&(size-1))+1;
          const int32_t bx = sweepAdvance(tx,ddx,nx-1);
          const int32_t bz = sweepAdvance(tz,ddz,nz-1);
          const bool xWins = bx < bz;
          const int32_t boundary = xWins ? bx : bz;
          const int32_t end = boundary < depthLimit ? boundary : depthLimit;
          if (level == 0) {   // V64a (R0): a new 8x8 column; count a hole when a pending ray crosses unknown space
            resTouchColumn(col);
            const auto bits = res_hole ? SweepRows<N>{} : unknownRows;
            if (bits) {
              const int64_t lowA = eye36 + (int64_t)sweep_slope[last]*enter, lowB = eye36 + (int64_t)sweep_slope[last]*end;
              const int64_t highA = eye36 + (int64_t)sweep_slope[first]*enter, highB = eye36 + (int64_t)sweep_slope[first]*end;
              const int lo = (int)(((lowA < lowB ? lowA : lowB)-1)>>36);
              const int hi = (int)((highA > highB ? highA : highB)>>36);
              const auto met = bits & sweepBankRange<N>(lo,hi);
              if (met) {   // V64b (R1): the column's first unknown subchunks for R3
                res_hole = true; resNoteHole();
                for (unsigned u = 0; u < N*4; ++u) if (met.w[u/4] & (0xFFUL << ((u&3)*8))) resNoteFirstUnknown(vx >> 3, vz >> 3, u);
              }
            }
          }
          bool reject = !chunkY;
          if (!reject) {
            const int64_t lowA = eye36 + (int64_t)sweep_slope[last]*enter;
            const int64_t lowB = eye36 + (int64_t)sweep_slope[last]*end;
            const int64_t highA = eye36 + (int64_t)sweep_slope[first]*enter;
            const int64_t highB = eye36 + (int64_t)sweep_slope[first]*end;
            const int lo = (int)(((lowA < lowB ? lowA : lowB)-1)>>36);
            const int hi = (int)((highA > highB ? highA : highB)>>36);
            reject = !(chunkY & sweepBankRange<N>(lo,hi));
          }
          LAB_SWEEP_TRACE_EVENT(pending,4+(int)reject,vx,0,vz,enter,size,end,chunkY.diagnostic());
          if (!reject) continue;
          LAB_SWEEP_TRACE_END(pending,end);
          if (sweep_diagnostics) ++sweep_stats.chunk_rejects;
          LAB_SWEEP_PENDING(pending,7,1);
          if (boundary >= depthLimit) return;
          int ax = 0, az = 0;
          if (xWins) {
            ax = nx;
            if (tz <= boundary) az = 1 + (boundary-tz)/ddz;
          } else {
            az = nz;
            if (tx < boundary) ax = 1 + (boundary-1-tx)/ddx;
          }
          LAB_SWEEP_TRACE_EVENT(pending,2,vx,0,vz,boundary,size,boundary,0);
          LAB_SWEEP_PENDING(pending,6,1);LAB_SWEEP_PENDING(pending,-1,ax+az);
          if (sweep_diagnostics) sweep_stats.skipped_cells += ax + az;
          vx += sx*ax; vz += sz*az;
          tx = sweepAdvance(tx,ddx,ax); tz = sweepAdvance(tz,ddz,az);
          enter = boundary; axis = xWins ? 0 : 2;
          jumped = true;
          break;
        }
        if (jumped) continue;
      }
      if (sweep_diagnostics) ++sweep_stats.fine_cells;
      LAB_SWEEP_PENDING(pending,12,1);
      const auto occ = sweepOccupancy<N>(col, vx & 7, vz & 7) | fogRows;
      LAB_SWEEP_TRACE_EVENT(pending,10,vx,0,vz,enter,1,exit,occ.diagnostic());
      if (occ) {
        // Exact Q36 endpoint numerators. Linear across screen rows.
        const int64_t baseA = eye36 + (int64_t)sweep_slope[0]*enter;
        const int64_t baseB = eye36 + (int64_t)sweep_slope[0]*exit;
        const int64_t stepA = (int64_t)slope_step*enter;
        const int64_t stepB = (int64_t)slope_step*exit;
        const int32_t sideU = axis == 0 ? oz + (int32_t)(((int64_t)dz*enter)>>16)
                                       : ox + (int32_t)(((int64_t)dx*enter)>>16);
        for (int base = (first/plane_width)*plane_width; base <= last; base += plane_width) {
          const int endPy = base+plane_width < VIEW_H ? base+plane_width : VIEW_H;
          uint32_t packet[4]={}; int lo_py=VIEW_H,hi_py=-1;
          for(int word=base>>5;word<=((endPy-1)>>5);++word){
            const int lo=base>word*32?base-word*32:0, hi=endPy<word*32+32?endPy-word*32:32;
            uint32_t mask=(0xffffffffu<<lo)&(hi==32?0xffffffffu:((1u<<hi)-1));
            uint32_t bits=packet[word]=pending[word]&mask;
            if(bits){int l=word*32+__builtin_ctz(bits),h=word*32+31-__builtin_clz(bits);if(l<lo_py)lo_py=l;if(h>hi_py)hi_py=h;}
          }
          if(hi_py<0)continue;
          int prev=lo_py;
          int64_t ya=baseA-stepA*prev,yb=baseB-stepB*prev;
          const int64_t endA=ya-stepA*(hi_py-lo_py),endB=yb-stepB*(hi_py-lo_py);
          const int lowY=(int)(((endA<endB?endA:endB)-1)>>36),highY=(int)((ya>yb?ya:yb)>>36);
          const bool reject=!(occ&sweepBankRange<N>(lowY,highY));
          if(sweep_diagnostics){++sweep_stats.packet_tests;if(reject)++sweep_stats.packet_rejects;}
          for(int word=base>>5;word<=((endPy-1)>>5);++word){
            uint32_t candidates=packet[word];if(!candidates)continue;
            LAB_SWEEP_TRACE_WORD(word,candidates,6,vx,lowY,vz,enter,highY,exit,occ.diagnostic());
            LAB_SWEEP_WORD(word,candidates,10,1);
            if(reject){LAB_SWEEP_TRACE_WORD(word,candidates,7,vx,lowY,vz,enter,highY,exit,occ.diagnostic());LAB_SWEEP_WORD(word,candidates,11,1);continue;}
          if (sweep_diagnostics) sweep_stats.pixel_tests += __builtin_popcount(candidates);
          while (candidates) {
            const int bit = __builtin_ctz(candidates);
            candidates &= candidates-1;
            const int py = word*32+bit, gap = py-prev;
            if (gap == 1) { ya -= stepA; yb -= stepB; }
            else if (gap) { ya -= stepA*gap; yb -= stepB*gap; }
            prev = py;
            const int32_t slope = sweep_slope[py];
            // Half-open depth slab [enter,exit). Falling rays at an exact
            // entry boundary enter the lower voxel, except at the eye.
            const int a = (int)((ya - (slope < 0 && enter > 0 ? 1 : 0)) >> 36);
            const int b = (int)((yb - (slope > 0 ? 1 : 0)) >> 36);
            LAB_SWEEP_PIXEL(py,0,1);
            auto hit = occ & (slope < 0 ? sweepBankRange<N>(b,a) : sweepBankRange<N>(a,b));
            LAB_SWEEP_TRACE_WORD(word,1U<<bit,8,vx,a,vz,enter,b,exit,hit.diagnostic());
            while (hit) {
              const int vy=hit.nearest(slope<0);
              hit.clear(vy);
              int hitAxis = axis;
              int32_t t = enter, u = sideU, v = (int32_t)(ya >> 16);
              if (vy != a) {
                if (!slope) break;
                const int32_t boundary = (vy + (slope < 0 ? 1 : 0))*FP_ONE;
                const uint32_t distance = slope < 0 ? oy-boundary : boundary-oy;
                const uint64_t tt = ((uint64_t)distance*sweep_inv_slope[py]) >> 16;
                if (tt >= (uint32_t)exit) break;
                t = tt < (uint32_t)enter ? enter : (int32_t)tt;
                hitAxis = 1;
                u = ox + (int32_t)(((int64_t)dx*t)>>16);
                v = oz + (int32_t)(((int64_t)dz*t)>>16);
              }
              if (fogRows.has(vy)) {   // V64b (R1): reached unloaded space with Fog on
                dst[py] = renderSky(slope);
                pending[word] &= ~(1U<<bit);
                --remaining;
                break;
              }
              const uint8_t block = chunkVoxel(col,vy>>3,vx&7,vy&7,vz&7);
              const bool glass_cutout = (block == BLOCK_GLASS && render_style == RS_TEXTURE);
              if (glass_cutout) {
                const int dir_sign = hitAxis == 0 ? sx : (hitAxis == 1 ? (slope < 0 ? -1 : 1) : sz);
                if (glassFaceHidden(vx, vy, vz, hitAxis, dir_sign, enter == 0 && vy == a)) continue;
              }
              const int tu = (u >> (FP_SHIFT - 4)) & 15;
              const int tv = 15 - ((v >> (FP_SHIFT - 4)) & 15);
              const uint8_t pal = texelRead(block, hitAxis == 1 && slope < 0, (unsigned)((tv << 4) | tu));
              if (glass_cutout && pal == GLASS_PANE_PAL) continue;
              LAB_SWEEP_TRACE_WORD(word,1U<<bit,3,vx,vy,vz,t,block,t,0);
              LAB_SWEEP_TRACE_END_WORD(word,1U<<bit,t);
              LAB_SWEEP_PIXEL(py,5,1);LAB_SWEEP_HIT(py,block,hitAxis,slope,t,u,v,dx,dz);
              { RPROF_T0(rp_sh); dst[py] = sweepShadePal(block,pal,hitAxis,slope,t,tu,tv,fog); RPROF_ADD(rp_sh, shade_cyc); }
              pending[word] &= ~(1U<<bit);
              --remaining;
              break;
            }
          }
          }
        }
      }
    }
    LAB_SWEEP_TRACE_END(pending,exit);
    if (exit >= depthLimit) break;
    LAB_SWEEP_TRACE_EVENT(pending,2,vx,0,vz,exit,1,exit,0);
    LAB_SWEEP_PENDING(pending,-1,1);
    enter = exit;
    if (tx < tz) { tx = tx > 0x3fffffff-ddx ? 0x3fffffff : tx+ddx; vx += sx; axis=0; }
    else         { tz = tz > 0x3fffffff-ddz ? 0x3fffffff : tz+ddz; vz += sz; axis=2; }
  }
}

static void IRAM_TIER3 renderVerticalSweep(int32_t ex, int32_t ey, int32_t ez, float cy, float sy,
                                float pitch, float fov, float aspect) {
  static_assert(VIEW_H <= SCREEN_W * STRIP_LINES, "Column must fit strip buffer");
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  ysweep_region_stats={};ysweep_regions.begin();
#endif
  const int32_t slope_step = (int32_t)(2.0f*fov/VIEW_H*65536.0f + 0.5f);
  const int32_t slope0 = (int32_t)(tanf(pitch)*65536.0f) + (VIEW_H/2)*slope_step;
  for (int y=0; y<VIEW_H; ++y) {
    const int32_t d = slope0-y*slope_step;
    sweep_slope[y] = d;
    const uint32_t a = d < 0 ? -d : d;
    sweep_inv_slope[y] = a > 1 ? (uint32_t)((1ULL<<32)/a) : (a ? 0xffffffffU : 0);
  }
  // V63hr: the ray parameter to the cloud layer depends only on the row, so build it once per frame (224 B of
  // stack, fits uint16: below CLOUD_FAR << 8) instead of once per pixel in every column.
  uint16_t cloud_t[VIEW_H];
  const bool clouds = cloudsActive();
  if (clouds)
    for (int y=0; y<VIEW_H; ++y) cloud_t[y] = (uint16_t)cloudRayT(ey, sweep_slope[y], sweep_inv_slope[y], 16);
  const int step = cfg.interlaced_lcd ? 2 : 1;
  const int start = cfg.interlaced_lcd ? (lcd_interlace_phase & 1) : 0;
  const int32_t rightX = (int32_t)(-sy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  const int32_t rightZ = (int32_t)( cy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  int32_t dx = (int32_t)(cy*65536.0f)+(start-SCREEN_W/2)*rightX;
  int32_t dz = (int32_t)(sy*65536.0f)+(start-SCREEN_W/2)*rightZ;
  for (int x=start; x<SCREEN_W; x+=step,dx+=rightX*step,dz+=rightZ*step) {
    if (!LAB_SWEEP_TRACE_COLUMN_ENABLED(x)) continue;
    LAB_SWEEP_COLUMN(x);
    if(active_world_h==32) sweepColumn<1>(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled,clouds?cloud_t:nullptr);
    else if(active_world_h==64) sweepColumn<2>(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled,clouds?cloud_t:nullptr);
    else sweepColumn<4>(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled,clouds?cloud_t:nullptr);
    if (cfg.show_crosshair) {
      if (x == SCREEN_W/2) {
        for (int y=VIEW_H/2-3; y<=VIEW_H/2+3; ++y) strip_buf[y]=0xFFFF;
      } else if (abs(x-SCREEN_W/2)<=3) strip_buf[VIEW_H/2]=0xFFFF;
    }
    renderPixels(x,0,1,VIEW_H,strip_buf);
    if (((x-start)&7)==0) { renderPixelsClose(); RPROF_T0(rp_y); platformYield(); RPROF_ADD(rp_y, yield_cyc);
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
      ysweep_regions.afterYield();
#endif
    }
  }
  renderPixelsClose();
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  ysweep_regions.end();
#endif
}



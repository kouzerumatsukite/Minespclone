#pragma once
// HDDA ray tracer and strip renderer (split from renderer.h, Refactor v2 Phase 4).
// Included only by renderer.h, in order; do not include elsewhere.
// ============================================================================
// 6. SPECIALIZED HIERARCHICAL 3D DDA RAYCASTERS IN IRAM (H=16, H=24, H=32)
// ============================================================================
// Step 2 optimization (2D XZ Slab Inner Loop):
// Because rdy, stepY, deltaDistY, and initSideDistY are constant per scanline, the
// ray traverses horizontal Y-slabs (vy = const) from sideDistY - deltaDistY up to
// sideDistY. Inside each Y-slab, the inner loop performs a pure 2D XZ DDA (eliminating
// the 3-way X/Y/Z comparison on every step) while sampling the active sub-chunk directly.
// Return the largest proven-empty aligned XYZ cube containing this voxel.
// The existing vertical summaries encode exact occupancy at each Y level.
#ifndef LAB_COUNT
#define LAB_COUNT(i) ((void)0)
#endif
#ifndef LAB_CUBE_EXIT
#define LAB_CUBE_EXIT(...) ((void)0)
#endif
#ifndef LAB_NATIVE_SELECT
#define LAB_NATIVE_SELECT(...) ((void)0)
#define LAB_NATIVE_STEPS(...) ((void)0)
#define LAB_NATIVE_HIT(...) ((void)0)
#define LAB_SWEEP_COLUMN(...) ((void)0)
#define LAB_SWEEP_PENDING(...) ((void)0)
#define LAB_SWEEP_WORD(...) ((void)0)
#define LAB_SWEEP_PIXEL(...) ((void)0)
#define LAB_SWEEP_HIT(...) ((void)0)
#endif

static inline int IRAM_TIER2 hddaEmptySize(const SubChunk &sc, int x, int y, int z) {
  if (!sc.y_summary) return 8;
  LAB_COUNT(2); LAB_COUNT(4);
  if (!(sc.y4[((z >> 2) << 1) | (x >> 2)] & (0x0FU << (y & 4)))) return 4;
  LAB_COUNT(1); LAB_COUNT(4);
  if (!(sc.y2[((z >> 1) << 2) | (x >> 1)] & (0x03U << (y & 6)))) return 2;
  LAB_COUNT(0); LAB_COUNT(4);
  if (!(sc.vertical_mask[(z << 3) | x] & (1U << y))) return 1;
  return 0;
}

static inline int hddaChunkEmptySize(const ChunkColumn &col,int sy,int x,int y,int z) {
  if(chunkFlashRef(col,sy)) {   // flash-resident record: the generic accessors read it through the flash window
    if(!chunkYMask(col,sy))return 8;
    if(!(chunkCoarse(col,sy,4,x,z)&(0x0FU<<(y&4))))return 4;
    if(!(chunkCoarse(col,sy,2,x,z)&(0x03U<<(y&6))))return 2;
    return (chunkVertical(col,sy,x,z)&(1U<<y))?0:1;
  }
  if(chunkInline(col,sy)) {
    const uint8_t mask=inlineSlabMask((uint8_t)chunkSlot(col,sy));
    LAB_COUNT(2);LAB_COUNT(4);if(!(mask&(0x0FU<<(y&4))))return 4;
    LAB_COUNT(1);LAB_COUNT(4);if(!(mask&(0x03U<<(y&6))))return 2;
    LAB_COUNT(0);LAB_COUNT(4);return (mask&(1U<<y))?0:1;
  }
  if(!chunkBinaryTag(col,sy))return hddaEmptySize(chunkFull(col,sy),x,y,z);
  const auto &sc=chunkBinary(col,sy);
  if(!sc.y_summary)return 8;
  LAB_COUNT(2); LAB_COUNT(4);
  if(!(sc.y4[((z>>2)<<1)|(x>>2)]&(0x0FU<<(y&4))))return 4;
  LAB_COUNT(1); LAB_COUNT(4);
  if(!(sc.y2[((z>>1)<<2)|(x>>1)]&(0x03U<<(y&6))))return 2;
  LAB_COUNT(0); LAB_COUNT(4);
  return (binaryVertical(sc,x,z)&(1U<<y))?0:1;
}

// V41: merged 8-cube fast path. All arithmetic is bounded 32-bit.
struct CubeExit { int count[3]; int axis; int32_t dist; };
static inline int IRAM_TIER2 cubeCount8(int32_t t,int32_t d,int32_t limit) {
  if(t>limit) return 0;
  int n=0;
  if(t+(d<<2)<=limit) { t+=d<<2; n+=4; }
  if(t+(d<<1)<=limit) { t+=d<<1; n+=2; }
  if(t+d<=limit) ++n;
  return n+1;
}
static inline __attribute__((always_inline)) bool IRAM_TIER2 cubeExit8(const int p[3],const int step[3],
    const int32_t t[3],const int32_t d[3],int budget,CubeExit &out) {
  // Reject infinity and extreme values; guarantee t + 8*d fits int32.
  for(int a=0;a<3;++a)
    if(uint32_t(t[a])>0x3fffffffU || d[a]<=0 || d[a]>0x07ffffff) return false;
  const int cx=step[0]>0?8-(p[0]&7):(p[0]&7)+1;
  const int cy=step[1]>0?8-(p[1]&7):(p[1]&7)+1;
  const int cz=step[2]>0?8-(p[2]&7):(p[2]&7)+1;
  const int32_t ex=t[0]+d[0]*(cx-1), ey=t[1]+d[1]*(cy-1), ez=t[2]+d[2]*(cz-1);
  const int axis=(ey<=ex && ey<=ez)?1:(ex<ez?0:2);
  const int32_t end=axis==1?ey:axis==0?ex:ez;
  // Y, Z, X tie priority. The exit axis count is known already.
  out.count[0]=axis==0?cx:cubeCount8(t[0],d[0],end-1);
  out.count[1]=axis==1?cy:cubeCount8(t[1],d[1],end);
  out.count[2]=axis==2?cz:cubeCount8(t[2],d[2],end-(axis==1));
  if(out.count[0]+out.count[1]+out.count[2]>budget) return false;
  out.axis=axis;out.dist=end;return true;
}
static inline int32_t cubeAdvance(int32_t t,int32_t d,int n) {
  return t+d*n; // bounded by cubeExit8 guards
}

// Advance a proven-empty cube. No voxel/slot lookup inside this loop.
// Tie priority Y, Z, X matches the original slab renderer. Count every
// boundary event so HDDA retains the classic ray-step limit.
static void IRAM_TIER2 hddaSkipCube(int size, int32_t &vx, int32_t &vy, int32_t &vz,
    int32_t &tx, int32_t &ty, int32_t &tz,
    int32_t dx, int32_t dy, int32_t dz, int32_t sx, int32_t sy, int32_t sz,
    int &steps, int max_steps, int &axis, int32_t &dist) {
  if (size == 1) {
    if (ty <= tx && ty <= tz) {
      dist = ty; ty = (ty > INT32_MAX - dy) ? INT32_MAX : ty + dy; vy += sy; axis = 1;
    } else if (tx < tz) {
      dist = tx; tx = (tx > INT32_MAX - dx) ? INT32_MAX : tx + dx; vx += sx; axis = 0;
    } else {
      dist = tz; tz = (tz > INT32_MAX - dz) ? INT32_MAX : tz + dz; vz += sz; axis = 2;
    }
    ++steps;
    return;
  }
  if (size == 8) {
    if (uint32_t(tx) <= 0x3fffffffU && dx > 0 && dx <= 0x07ffffff &&
        uint32_t(ty) <= 0x3fffffffU && dy > 0 && dy <= 0x07ffffff &&
        uint32_t(tz) <= 0x3fffffffU && dz > 0 && dz <= 0x07ffffff) {
      const int cx = sx > 0 ? 8 - (vx & 7) : (vx & 7) + 1;
      const int cy = sy > 0 ? 8 - (vy & 7) : (vy & 7) + 1;
      const int cz = sz > 0 ? 8 - (vz & 7) : (vz & 7) + 1;
      const int32_t ex = tx + dx * (cx - 1), ey = ty + dy * (cy - 1), ez = tz + dz * (cz - 1);
      const int ax = (ey <= ex && ey <= ez) ? 1 : (ex < ez ? 0 : 2);
      const int32_t end = ax == 1 ? ey : (ax == 0 ? ex : ez);
      const int c0 = ax == 0 ? cx : cubeCount8(tx, dx, end - 1);
      const int c1 = ax == 1 ? cy : cubeCount8(ty, dy, end);
      const int c2 = ax == 2 ? cz : cubeCount8(tz, dz, end - (ax == 1));
      const int total = c0 + c1 + c2;
      if (total <= max_steps - steps) {
        vx += sx * c0; vy += sy * c1; vz += sz * c2;
        tx += dx * c0; ty += dy * c1; tz += dz * c2;
        steps += total; axis = ax; dist = end;
        return;
      }
    }
  }
  const int mask = ~(size - 1);
  const int x0 = vx & mask, y0 = vy & mask, z0 = vz & mask;
  do {
    if (ty <= tx && ty <= tz) {
      dist = ty; ty = (ty > INT32_MAX - dy) ? INT32_MAX : ty + dy; vy += sy; axis = 1;
    } else if (tx < tz) {
      dist = tx; tx = (tx > INT32_MAX - dx) ? INT32_MAX : tx + dx; vx += sx; axis = 0;
    } else {
      dist = tz; tz = (tz > INT32_MAX - dz) ? INT32_MAX : tz + dz; vz += sz; axis = 2;
    }
    ++steps;
  } while (steps < max_steps && (vx & mask) == x0 &&
           (vy & mask) == y0 && (vz & mask) == z0);
}

#ifndef LAB_RAY_RESULT
#define LAB_RAY_RESULT(...) ((void)0)
#endif
#ifndef LAB_RAY_EVENT
#define LAB_RAY_EVENT(...) ((void)0)
#endif
// Distance fog: blend RGB565 channels toward the same sky color as a ray miss.
// Scale the fog distance with the configured traversal budget. The budget
// is a distance proxy, not a geometric clipping plane. Quantize into eight
// blend levels using comparisons (no per-hit division).
static inline uint16_t IRAM_TIER2 blendSkyFog(uint16_t color, int32_t t, int32_t slope) {
  const int32_t end = cfg.max_ray_steps ? cfg.max_ray_steps : 1;
  const int32_t start = end >> 2;
  const int32_t d = t >> FP_SHIFT;
  if (d <= start) return color;
  const uint16_t sky = skyColor(slope);
  if (d >= end) return sky;
  const unsigned span = (unsigned)(end - start);
  const unsigned progress = (unsigned)(d - start) << 3;
  unsigned a = 0;
  if (progress >= (span << 2)) a = 4;
  if (progress >= span * (a + 2)) a += 2;
  if (progress >= span * (a + 1)) ++a;
  const unsigned b = 8 - a;
  const unsigned r = (((color >> 11) * b + (sky >> 11) * a + 4) >> 3);
  const unsigned g = ((((color >> 5) & 63) * b + ((sky >> 5) & 63) * a + 4) >> 3);
  const unsigned bl = (((color & 31) * b + (sky & 31) * a + 4) >> 3);
  return (uint16_t)((r << 11) | (g << 5) | bl);
}
#ifndef LAB_RAY_TEXTURE
#define LAB_RAY_TEXTURE(...) ((void)0)
#endif
// Skip interior faces between adjacent glass blocks and the eye's own voxel (noclip).
static __attribute__((noinline)) bool glassFaceHidden(int vx, int vy, int vz, int axis, int dir_sign, bool at_eye) {
  if (at_eye) return true;
  const int nx = axis == 0 ? vx - dir_sign : vx;
  const int ny = axis == 1 ? vy - dir_sign : vy;
  const int nz = axis == 2 ? vz - dir_sign : vz;
  return worldGetVoxel(nx, ny, nz) == BLOCK_GLASS;
}

// Long browser rays use real near-parallel boundary distances instead of the
// legacy 128-block sentinel. Firmware and shorter budgets keep their math.
static inline __attribute__((always_inline)) bool labLongRays() {
return cfg.max_ray_steps > 255;
}
static inline __attribute__((always_inline)) int32_t rayAxisDelta(uint32_t a,bool hdda) {
  if(labLongRays()) {
    if(!a) return INT32_MAX;
    const uint64_t d=(1ULL<<36)/a;
    return d >= INT32_MAX ? INT32_MAX : (int32_t)d;
  }
  return (a<16 || (hdda && a<512)) ? 0x07FFFFFFL : (int32_t)((1ULL<<36)/a);
}
static inline __attribute__((always_inline)) int32_t rayAxisStart(int32_t frac,int32_t delta,uint32_t a) {
  if(labLongRays()) {
    if(!a) return INT32_MAX;
    const uint64_t d=((uint64_t)frac<<16)/a;
    return d >= INT32_MAX ? INT32_MAX : (int32_t)d;
  }
  return (int32_t)(((int64_t)frac*delta)>>FP_SHIFT);
}
static inline __attribute__((always_inline)) int32_t rayAxisNext(int32_t t,int32_t delta) {
  return labLongRays() && t>INT32_MAX-delta ? INT32_MAX : t+delta;
}

template <bool FOG_ENABLED>
static uint16_t ENGINE_IRAM traceRaySpecialized(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    int32_t stepY, int32_t deltaDistY, int32_t initSideDistY,
    int max_steps,
    RayHit *out_hit = nullptr)
{
  const int32_t stepX = (rdx >= 0) ? 1 : -1;
  const int32_t stepZ = (rdz >= 0) ? 1 : -1;

  const uint32_t absX = (uint32_t)(rdx >= 0 ? rdx : -rdx);
  const uint32_t absZ = (uint32_t)(rdz >= 0 ? rdz : -rdz);
  const bool use_hdda = (renderer_mode == 0);

  const int32_t deltaDistX = rayAxisDelta(absX, use_hdda);
  const int32_t deltaDistZ = rayAxisDelta(absZ, use_hdda);

  int32_t vx = eyeX >> FP_SHIFT;
  int32_t vy = eyeY >> FP_SHIFT;
  int32_t vz = eyeZ >> FP_SHIFT;

  const int32_t fracX = eyeX & (FP_ONE - 1);
  const int32_t fracZ = eyeZ & (FP_ONE - 1);

  int32_t sideDistX = rayAxisStart(stepX > 0 ? FP_ONE - fracX : fracX, deltaDistX, absX);
  int32_t sideDistY = initSideDistY;
  int32_t sideDistZ = rayAxisStart(stepZ > 0 ? FP_ONE - fracZ : fracZ, deltaDistZ, absZ);

  const uint32_t boundW = (uint32_t)active_world_w;
  const uint32_t boundD = (uint32_t)active_world_d;

  int hit_axis = 0;
  int32_t dist_fp = 0;
  int steps_used = 0;

  const int worldH = active_world_h;
  const int ylo = (!out_hit && stepY<0) ? render_ylo : 0;
  const int yhi = (!out_hit && stepY>0) ? render_yhi : (vy > worldH-1 ? vy : worldH-1);
  // R0 residency metrics: one hole per ray, not for the crosshair ray (its slots count as touched).
  bool res_hole = out_hit != nullptr;
  PoolSlot res_last = INVALID_SLOT;
  LAB_RAY_EVENT(0, vx, vy, vz, 0, 0);
  // Outer loop: advance one horizontal Y-layer (vy = const) at a time
  while (steps_used < max_steps &&
         (uint32_t)(vy-ylo) <= (uint32_t)(yhi-ylo) &&
         (uint32_t)vx < boundW &&
         (uint32_t)vz < boundD)
  {
    const int sy = vy >> 3;
    const int ly = vy & 7;
    const int32_t t_slab_end = sideDistY;

    // Inner loop: pure 2D XZ DDA inside fixed Y-slab (no Y comparisons!)
    while (steps_used < max_steps) {
      const int cx = vx >> 3;
      const int cz = vz >> 3;
      const ChunkColumn &col = getRingColumn(cx, cz);

      if (use_hdda) {
        LAB_COUNT(3);
        int size = 8;
        if(sy<active_sub_y && chunkNonempty(col,sy)) {
          const PoolSlot slot = chunkSlot(col,sy);
          if (!chunkInline(col,sy) && slot != res_last) { res_last = slot; resTouchSlot(slot); }
          size = hddaChunkEmptySize(col,sy,vx&7,ly,vz&7);
        } else if (resColumnUnknown(col, sy)) {   // R1: Unloaded space
          if (!res_hole) { res_hole = true; resNoteHole(); resNoteFirstUnknown(cx, cz, sy); }
          if (unknown_fog && !out_hit) goto ray_miss;   // Fog: stop here, sky / fog colour
        }
        PROF(if(!out_hit) {++prof.visits; ++prof.size[size];});
        if (sweep_diagnostics && !out_hit) ++sweep_stats.chunk_tests;
        LAB_RAY_EVENT(1, vx, vy, vz, dist_fp, size);
        if (size) {
          const int before = steps_used;
#ifdef ENGINE_BROWSER_LIMITS
          const int oldX=vx,oldY=vy,oldZ=vz;
#endif
          hddaSkipCube(size, vx, vy, vz, sideDistX, sideDistY, sideDistZ,
                       deltaDistX, deltaDistY, deltaDistZ, stepX, stepY, stepZ,
                       steps_used, max_steps, hit_axis, dist_fp);
          PROF(if(!out_hit) prof.iterativeEvents+=steps_used-before);
          if (sweep_diagnostics && !out_hit) {
            if (size > 1) ++sweep_stats.chunk_rejects;
            sweep_stats.skipped_cells += steps_used - before;
          }
          LAB_COUNT(7);
          LAB_CUBE_EXIT(size,oldX,oldY,oldZ,vx,vy,vz);
          LAB_RAY_EVENT(2, vx, vy, vz, dist_fp, size);
          goto next_hdda_region;
        }
        if (sweep_diagnostics && !out_hit) ++sweep_stats.fine_cells;
      }

      if (sy>=active_sub_y || !chunkNonempty(col,sy)) {
        // Fast 8x8 2D macro-skip across empty sub-chunk within current Y-slab
        while ((vx >> 3) == cx && (vz >> 3) == cz) {
          if (labLongRays() && steps_used >= max_steps) goto ray_miss;
          if (sideDistX < sideDistZ) {
            if (sideDistX >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistX; sideDistX = rayAxisNext(sideDistX, deltaDistX); vx += stepX; hit_axis = 0;
          } else {
            if (sideDistZ >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistZ; sideDistZ = rayAxisNext(sideDistZ, deltaDistZ); vz += stepZ; hit_axis = 2;
          }
          if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
          steps_used++;
        }
        continue;
      }

      LAB_COUNT(5);
      const uint8_t block = chunkVoxel(col,sy,vx&7,ly,vz&7);

      if (block != BLOCK_AIR) {
        const bool glass_cutout = (!out_hit && block == BLOCK_GLASS && g_output.render_style == RS_TEXTURE);
        if (glass_cutout) {
          const int dir_sign = hit_axis == 0 ? stepX : (hit_axis == 1 ? stepY : stepZ);
          if (glassFaceHidden(vx, vy, vz, hit_axis, dir_sign, steps_used == 0)) goto advance_ray_step;
        }

        int32_t u_fp = 0, v_fp = 0;
        if (hit_axis == 0) {
          u_fp = eyeZ + (int32_t)(((int64_t)dist_fp * rdz) >> 16);
          v_fp = eyeY + (int32_t)(((int64_t)dist_fp * rdy) >> 16);
        } else if (hit_axis == 1) {
          u_fp = eyeX + (int32_t)(((int64_t)dist_fp * rdx) >> 16);
          v_fp = eyeZ + (int32_t)(((int64_t)dist_fp * rdz) >> 16);
        } else {
          u_fp = eyeX + (int32_t)(((int64_t)dist_fp * rdx) >> 16);
          v_fp = eyeY + (int32_t)(((int64_t)dist_fp * rdy) >> 16);
        }

        const uint8_t tex_u = (uint8_t)((u_fp >> (FP_SHIFT - 4)) & 15);
        const uint8_t tex_v = (uint8_t)(15 - ((v_fp >> (FP_SHIFT - 4)) & 15));
        const uint8_t pal_idx = texelRead(block, hit_axis == 1 && stepY < 0, (unsigned)((tex_v << 4) | tex_u));
        if (glass_cutout && pal_idx == GLASS_PANE_PAL) goto advance_ray_step;

        LAB_RAY_EVENT(3, vx, vy, vz, dist_fp, block);
        LAB_RAY_RESULT(steps_used, hit_axis);
        PROF(if(!out_hit) ++prof.hits);
        if (out_hit) {
          out_hit->hit      = true;
          out_hit->block_id = block;
          out_hit->vx       = (int16_t)vx;
          out_hit->vy       = (int16_t)vy;
          out_hit->vz       = (int16_t)vz;
          out_hit->nx       = (hit_axis == 0) ? (int8_t)(-stepX) : 0;
          out_hit->ny       = (hit_axis == 1) ? (int8_t)(-stepY) : 0;
          out_hit->nz       = (hit_axis == 2) ? (int8_t)(-stepZ) : 0;
        }

        uint8_t shade = (hit_axis == 1) ? (stepY < 0 ? 0 : 3) : (hit_axis == 0 ? 1 : 2);
        LAB_RAY_TEXTURE(pal_idx);
        if (g_output.render_style != RS_TEXTURE) {
          if (g_output.render_style >= RS_VBOUND)
            return styleEdgeHit(block, shade, hit_axis, hit_axis == 0 ? stepX : hit_axis == 1 ? stepY : stepZ, vx, vy, vz, dist_fp);
          return renderStyleHit(block, shade, hit_axis, dist_fp, tex_u, tex_v, steps_used, max_steps);
        }
        const uint16_t color = palette_lut[shade][pal_idx];
        return FOG_ENABLED ? blendSkyFog(color, dist_fp, rdy) : color;
      }

    advance_ray_step:
      // Advance 1 step in 2D XZ until next crossing hits the Y-slab ceiling/floor
      if (sideDistX < sideDistZ) {
        if (sideDistX >= t_slab_end) break;
        dist_fp = sideDistX; sideDistX = rayAxisNext(sideDistX, deltaDistX); vx += stepX; hit_axis = 0;
      } else {
        if (sideDistZ >= t_slab_end) break;
        dist_fp = sideDistZ; sideDistZ = rayAxisNext(sideDistZ, deltaDistZ); vz += stepZ; hit_axis = 2;
      }
      if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
      steps_used++;
    }

  advance_y_slab:
    if (labLongRays() && steps_used >= max_steps) goto ray_miss;
    dist_fp = sideDistY;
    sideDistY = rayAxisNext(sideDistY, deltaDistY);
    vy += stepY;
    hit_axis = 1;
    steps_used++;
  next_hdda_region:;
  }

ray_miss:
  LAB_RAY_EVENT(4, vx, vy, vz, dist_fp, 0);
  LAB_RAY_RESULT(steps_used, hit_axis);
  if (out_hit) {
    out_hit->hit = false;
    out_hit->block_id = BLOCK_AIR;
  }

  const uint16_t sky = renderSky(rdy);
  return cloud_row_t ? cloudSky(sky, cloud_row_t, rdy, eyeX, eyeZ, rdx, rdz) : sky;
}

static uint16_t traceCrosshairRay(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    RayHit *out_hit)
{
  const int32_t stepY = (rdy >= 0) ? 1 : -1;
  const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
  const bool use_hdda = (renderer_mode == 0);
  const int32_t deltaDistY = rayAxisDelta(absY, use_hdda);
  const int32_t fracY = eyeY & (FP_ONE - 1);
  const int32_t initSideDistY = rayAxisStart(stepY > 0 ? FP_ONE - fracY : fracY, deltaDistY, absY);
  // A single ray sees the same clouds as the frame's row for that direction.
  cloudFrameSetup();
  cloud_row_t = cloudsActive() && deltaDistY != 0x07FFFFFFL && (!labLongRays() || deltaDistY != INT32_MAX) ? cloudRayT(eyeY, rdy, (uint32_t)deltaDistY, 20) : 0;
  uint16_t color = cfg.fog_enabled
    ? traceRaySpecialized<true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
    : traceRaySpecialized<false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  cloud_row_t = 0;
  return color;
}

// Rows [render_row_lo, render_row_hi) of the VIEW_H frame that reach the screen. The projection is
// unchanged (still VIEW_H rows); rows outside the window are simply not traced. Row-based renderers only
// (HDDA, V-Sweep and both plane sweeps).
static int render_row_lo = 0;
static int render_row_hi = VIEW_H;
static inline int renderRowStart(int stride_start, int stride) {
  int y = render_row_lo;
  if (stride > 1) { y = (y & ~(stride - 1)) + (stride_start & (stride - 1)); if (y < render_row_lo) y += stride; }
  return y > stride_start ? y : stride_start;
}

// Noinline so each instance keeps its own section (iram_tier3.ld places them on nosdk8266); inlined, they
// sat in engineRenderViewport(). ENGINE_IRAM is ignored by GCC on templates.
template <bool FOG_ENABLED>
static void __attribute__((noinline)) ENGINE_IRAM renderStripsSpecialized(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t fwdX, int32_t fwdY, int32_t fwdZ,
    int32_t rightStepX, int32_t rightStepZ,
    int32_t upStepX, int32_t upStepY, int32_t upStepZ,
    int max_steps, bool draw_xhair, bool interlaced, uint8_t field_phase)
{
  const int y_step = interlaced ? 2 : 1;
  const int y_start = interlaced ? (field_phase & 1) : 0;
  const int32_t fracY = eyeY & (FP_ONE - 1);
  const bool edgeStyle = g_output.render_style >= RS_VBOUND && edgeBegin() && g_output.render_style >= RS_VBOUND;
  const bool clouds = cloudsActive();
  const int worldH = active_world_h;

  // Edge styles compare each row with the one above; trace one row above the window so the first visible row keeps its edge.
  int first_row = renderRowStart(y_start, y_step);
  if (edgeStyle && y_step == 1 && first_row > 0) --first_row;
  for (int strip_y = first_row; strip_y < render_row_hi; strip_y += y_step) {
    uint16_t *dst = strip_buf;

    int py = strip_y;
    int32_t ny = (VIEW_H / 2) - py;

    int32_t rdx = fwdX + ny * upStepX - (SCREEN_W / 2) * rightStepX;
    int32_t rdy = fwdY + ny * upStepY;
    int32_t rdz = fwdZ + ny * upStepZ - (SCREEN_W / 2) * rightStepZ;

    // Every ray in this row shares the same Y direction (no camera roll).
    const int eyeCellY=eyeY>>FP_SHIFT;
    const int rowLo=rdy<0?render_ylo:0;
    const int rowHi=rdy>=0?render_yhi:(eyeCellY>=worldH?eyeCellY:worldH-1);
    PROF(++prof.rows);
    // Shared Y-axis DDA setup computed once per scanline (saves 127 64-bit divisions per row)
    const int32_t stepY = (rdy >= 0) ? 1 : -1;
    const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
    const bool use_hdda = (renderer_mode == 0);
    const int32_t deltaDistY = rayAxisDelta(absY, use_hdda);
    cloud_row_t = clouds && deltaDistY != 0x07FFFFFFL && (!labLongRays() || deltaDistY != INT32_MAX) ? cloudRayT(eyeY, rdy, (uint32_t)deltaDistY, 20) : 0;
    if((unsigned)(eyeCellY-rowLo)>(unsigned)(rowHi-rowLo)) {
      PROF(++prof.rejectedRows);
      const uint16_t sky=renderSky(rdy);
      if (cloud_row_t) { cloudSkyRow(dst,SCREEN_W,sky,cloud_row_t,rdy,eyeX,eyeZ,rdx,rdz,rightStepX,rightStepZ); dst+=SCREEN_W; }
      else for(int px=0;px<SCREEN_W;++px) *dst++=sky;
      if (edgeStyle) edgeSkyRow();
    } else {
    const int32_t initSideDistY = rayAxisStart(stepY > 0 ? FP_ONE - fracY : fracY, deltaDistY, absY);

    PROF(prof.rays+=SCREEN_W);
    EdgeLeft edgeLeft = {0, 0xFFFF, 0};
    for (int px = 0; px < SCREEN_W; px++) {
      if (edgeStyle) { style_hit_key = 0; style_hit_dist = 0xFFFF; }
      const uint16_t traced = traceRaySpecialized<FOG_ENABLED>(
          eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, max_steps, nullptr);
      if (edgeStyle) edgePixel(edgeLeft, strip_buf, px, traced);
      else *dst = traced;
      ++dst;
      rdx += rightStepX;
      rdz += rightStepZ;
    }
    if (edgeStyle) edge_have_prev = true;
    }

    if (draw_xhair) {
      if (strip_y == (VIEW_H / 2)) {
        for (int dx = -3; dx <= 3; dx++) {
          strip_buf[(SCREEN_W / 2) + dx] = 0xFFFF;
        }
      } else if (strip_y >= (VIEW_H / 2 - 3) && strip_y <= (VIEW_H / 2 + 3)) {
        strip_buf[SCREEN_W / 2] = 0xFFFF;
      }
    }

    renderPixels(0, strip_y, SCREEN_W, 1, strip_buf);
    if ((strip_y & 7) == 0) { renderPixelsClose(); platformYield(); }
  }
  renderPixelsClose();
  cloud_row_t = 0;
}


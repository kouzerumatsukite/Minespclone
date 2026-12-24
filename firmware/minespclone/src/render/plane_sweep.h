#pragma once
// Plane sweep renderer, SoA and AoS (split from renderer.h, Refactor v2 Phase 4).
// Included only by renderer.h, in order; do not include elsewhere.
// V42: one resizable workspace shared by both Plane Sweep specializations.
// Only the main loop owns this buffer; WebSocket callbacks never resize it.
// Experimental layout switch: 0 = original AoS, 1 = contiguous SoA.
// Allocate each layout as one typed allocation. SoA fields occupy contiguous
// arrays, with no aliasing or alignment assumptions.
// Render Lab can address 2,040 blocks per axis; retain the original cache and
// lane footprint on firmware and other targets.
#if defined(ENGINE_BROWSER_LIMITS)
using PlaneResume = uint16_t;
using PlaneCacheWord = uint64_t;
static constexpr unsigned PLANE_COORD_BITS = 16;
static constexpr PlaneCacheWord PLANE_MATERIAL_MASK=255;
#else
using PlaneResume = uint16_t;
using PlaneCacheWord = uint32_t;
static constexpr unsigned PLANE_COORD_BITS = 9;
static constexpr PlaneCacheWord PLANE_MATERIAL_MASK=15;
#endif
static_assert(MAX_COLS_XZ*CHUNK_W <= (1U << PLANE_COORD_BITS) &&
              MAX_WORLD_SUB_Y*8 <= 128, "packed cache coordinates exceed range");
static inline __attribute__((always_inline)) PlaneCacheWord planeVoxelKey(int m,int n,int y) {
#if defined(ENGINE_BROWSER_LIMITS)
  return (PlaneCacheWord(m) << (8 + 2*PLANE_COORD_BITS)) |
         (PlaneCacheWord(n) << (8 + PLANE_COORD_BITS)) | (PlaneCacheWord(y) << 8);
#else
  // 9 + 9 horizontal bits, 7 vertical bits, 4 material bits.
  return (PlaneCacheWord(m) << 20) | (PlaneCacheWord(n) << 11) | (PlaneCacheWord(y) << 4);
#endif
}

#if defined(ENGINE_BROWSER_LIMITS)
// Render Lab only: reuse actual empty-cube proofs and material reads across
// packets in this screen row. Physical coordinates work across axis groups.
// The firmware retains its existing packet-local cache and RAM footprint.
template<unsigned N> struct PlaneScopedCarry {
  static constexpr unsigned BLOCK_ENTRIES = N;
  static constexpr unsigned PROOF_ENTRIES = N;
  static constexpr unsigned CHUNK_BITS = 21;
  static constexpr unsigned HORIZONTAL_BITS = 11;
  static_assert(MAX_COLS_XZ*MAX_COLS_XZ*MAX_WORLD_SUB_Y <= (1u<<CHUNK_BITS),"Plane row cache chunk packing");
  static constexpr unsigned UNKNOWN = 16;
  struct SubchunkProofs {
    uint64_t empty2;      // 64 aligned 2-cubes
    uint8_t empty1[64];   // each byte describes the voxels of a 2-cube
    uint32_t key;
    uint8_t empty4, whole;
  };
  uint32_t row = 0;
  SubchunkProofs proofs[PROOF_ENTRIES] = {};
  uint64_t blocks[BLOCK_ENTRIES] = {};

  static uint32_t pos(int x,int y,int z) {
    return uint32_t(x) | (uint32_t(z)<<HORIZONTAL_BITS) | (uint32_t(y)<<(2*HORIZONTAL_BITS));
  }
  static unsigned blockIndex(unsigned x,unsigned y,unsigned z) {
    return ((x*293U)^(z*179U)^(y*109U))&(BLOCK_ENTRIES-1);
  }
  static unsigned chunkIndex(unsigned x,unsigned y,unsigned z) {
    // Preserve cache hashing for existing narrow scenes. Wide scenes use
    // the full stride; keys are never shared across window layouts.
    const unsigned stride = active_cols_xz>63 ? MAX_COLS_XZ : 63;
    return ((y>>3)*stride+(z>>3))*stride+(x>>3)
           + (active_cols_xz>63 ? (1u<<20) : 0);
  }
  static unsigned proofIndex(unsigned chunk) {return (chunk^(chunk>>5))&(PROOF_ENTRIES-1);}
  static unsigned octant(unsigned x,unsigned y,unsigned z) {return ((x&4)>>2)|((z&4)>>1)|(y&4);}
  static unsigned cube2(unsigned x,unsigned y,unsigned z) {return ((x&6)>>1)|((z&6)<<1)|((y&6)<<3);}
  static unsigned voxel(unsigned x,unsigned y,unsigned z) {return (x&1)|((z&1)<<1)|((y&1)<<2);}
  void begin() {
    constexpr uint32_t rowMask=UINT32_MAX>>CHUNK_BITS;
    row=(row+1)&rowMask;
    if(!row) {
      memset(blocks,0,sizeof(blocks));
      for(auto &p:proofs) p.key=0;
      row=1;
    }
  }
  uint64_t blockKey(int x,int y,int z) const {
    return (uint64_t(row)<<38)|(uint64_t(pos(x,y,z))<<8);
  }
  uint8_t material(int x,int y,int z) const {
    const uint64_t e=blocks[blockIndex(x,y,z)];
    return (e&~uint64_t(255))==blockKey(x,y,z) ? uint8_t(e) : 0;
  }
  void rememberMaterial(int x,int y,int z,uint8_t block) {
    blocks[blockIndex(x,y,z)]=blockKey(x,y,z)|block;
  }
  uint8_t empty(int x,int y,int z) const {
    if(unsigned(y)>=unsigned(active_world_h)) return 8; // above the world, not unknown
    const unsigned chunk=chunkIndex(x,y,z);
    const auto &p=proofs[proofIndex(chunk)];
    if(p.key!=((row<<CHUNK_BITS)|chunk)) return 0;
    if(p.whole) return p.whole;
    if((p.empty4>>octant(x,y,z))&1) return 4;
    const unsigned cell=cube2(x,y,z);
    if((p.empty2>>cell)&1) return 2;
    return (p.empty1[cell]>>voxel(x,y,z))&1;
  }
  void rememberEmpty(int x,int y,int z,int size,bool unknown) {
    if(unsigned(y)>=unsigned(active_world_h)) return;
    const unsigned chunk=chunkIndex(x,y,z), key=(row<<CHUNK_BITS)|chunk;
    auto &p=proofs[proofIndex(chunk)];
    if(p.key!=key) {
      p.key=key;p.whole=0;
      if(size!=8) {p.empty4=0;p.empty2=0;memset(p.empty1,0,sizeof(p.empty1));}
    }
    if(size==8) p.whole=8|(unknown?UNKNOWN:0);
    else if(size==4) p.empty4|=uint8_t(1u<<octant(x,y,z));
    else if(size==2) p.empty2|=uint64_t(1)<<cube2(x,y,z);
    else p.empty1[cube2(x,y,z)]|=uint8_t(1u<<voxel(x,y,z));
  }
};
static_assert(MAX_COLS_XZ*CHUNK_W<=(1u<<PlaneScopedCarry<128>::HORIZONTAL_BITS) &&
              MAX_COLS_XZ*CHUNK_W<=INT32_MAX/FP_ONE,"Plane row cache and ray coordinate packing");
using PlaneRowCarry = PlaneScopedCarry<1024>;
static PlaneRowCarry planeRowCarry;

// Only screen column zero sees this history. A coordinate match alone is
// not enough across frames: the ring may shift or a slot may be rewritten.
struct PlaneEdgeHistory {
  using Cache = PlaneScopedCarry<128>;
  Cache cache;
  uint64_t proofRevision[Cache::PROOF_ENTRIES] = {};
  uint64_t blockRevision[Cache::BLOCK_ENTRIES] = {};

  uint8_t empty(int x,int y,int z,uint64_t revision) const {
    if(unsigned(y)>=unsigned(active_world_h)) return 8;
    const unsigned i=Cache::proofIndex(Cache::chunkIndex(x,y,z));
    return proofRevision[i]==revision ? cache.empty(x,y,z) : 0;
  }
  uint8_t material(int x,int y,int z,uint64_t revision) const {
    const unsigned i=Cache::blockIndex(x,y,z);
    return blockRevision[i]==revision ? cache.material(x,y,z) : 0;
  }
  void rememberEmpty(int x,int y,int z,int size,bool unknown,uint64_t revision) {
    if(unsigned(y)>=unsigned(active_world_h)) return;
    const unsigned i=Cache::proofIndex(Cache::chunkIndex(x,y,z));
    if(proofRevision[i]!=revision) {
      proofRevision[i]=revision;
      cache.proofs[i].key=UINT32_MAX;
    }
    cache.rememberEmpty(x,y,z,size,unknown);
  }
  void rememberMaterial(int x,int y,int z,uint8_t block,uint64_t revision) {
    blockRevision[Cache::blockIndex(x,y,z)]=revision;
    cache.rememberMaterial(x,y,z,block);
  }
};
static PlaneEdgeHistory planeEdgeHistory;
// Browser-only comparison: uncached, packet-local (fixed 16 lanes in the
// lab UI), or shared row + revision-checked persistent left edge (default).
static uint8_t planeHostCacheMode=2;

static inline uint64_t planeEdgeRevision(int x,int y,int z,PoolSlot &resLast) {
  if(unsigned(y)>=unsigned(active_world_h)) return 2;
  const auto &col=getRingColumn(x>>3,z>>3);
  const int sy=y>>3;
  if(!(chunkNonempty(col,sy))) return resColumnUnknown(col,sy)?1:2;
  if(chunkInline(col,sy))return (UINT64_C(1)<<63)|chunkSlot(col,sy);
  const PoolSlot slot=chunkSlot(col,sy);
  // A proof reused across frames must still keep the current slot marked seen.
  if(slot!=resLast) {resLast=slot;resTouchSlot(slot);}
  // Binary siblings share one slot revision but hold different voxels.
  // After a ring remap they can occupy the same local proof key. Include
  // the format/half tag, leaving the high bit for inline references.
  const uint64_t revision=planeSlotRevision[slot];
  return revision && revision<(UINT64_C(1)<<61) ? (revision<<2)|chunkBinaryTag(col,sy) : 0;
}
#endif

template<unsigned W> struct PlaneLaneStorage {
  int32_t tm[W], tn[W], ty[W], dm[W], dn[W], t[W];
  int16_t n[W], y[W];
  int8_t sn[W];
  uint8_t axis[W];
  RayStepCount steps[W];
  PlaneResume resume[W];
};
static_assert(sizeof(PlaneLaneStorage<4>)==(30+sizeof(RayStepCount)+sizeof(PlaneResume))*4, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<8>)==(30+sizeof(RayStepCount)+sizeof(PlaneResume))*8, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<16>)==(30+sizeof(RayStepCount)+sizeof(PlaneResume))*16, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<32>)==(30+sizeof(RayStepCount)+sizeof(PlaneResume))*32, "unexpected SoA layout");
struct PlaneLaneView {
  int32_t *tm, *tn, *ty, *dm, *dn, *t;
  int16_t *n, *y;
  int8_t *sn;
  uint8_t *axis;
  RayStepCount *steps;
  PlaneResume *resume;
};
static void *plane_lanesSoA=nullptr;
static unsigned plane_lane_capacitySoA=0;
template<unsigned W> static PlaneLaneView planeLaneView(void *storage) {
  auto &a=*static_cast<PlaneLaneStorage<W>*>(storage);
  return {a.tm,a.tn,a.ty,a.dm,a.dn,a.t,a.n,a.y,a.sn,a.axis,a.steps,a.resume};
}
static PlaneLaneView planeLaneView(unsigned width) {
  switch(width) {
    case 4: return planeLaneView<4>(plane_lanesSoA);
    case 8: return planeLaneView<8>(plane_lanesSoA);
    case 16: return planeLaneView<16>(plane_lanesSoA);
    case 32: return planeLaneView<32>(plane_lanesSoA);
    case 64: return planeLaneView<64>(plane_lanesSoA);
    case 128: return planeLaneView<128>(plane_lanesSoA);
    default: return {};
  }
}
static void releasePlaneLanesSoA() {
  if(!plane_lanesSoA) return;
  switch(plane_lane_capacitySoA) {
    case 4: delete[] static_cast<PlaneLaneStorage<4>*>(plane_lanesSoA); break;
    case 8: delete[] static_cast<PlaneLaneStorage<8>*>(plane_lanesSoA); break;
    case 16: delete[] static_cast<PlaneLaneStorage<16>*>(plane_lanesSoA); break;
    case 32: delete[] static_cast<PlaneLaneStorage<32>*>(plane_lanesSoA); break;
    case 64: delete[] static_cast<PlaneLaneStorage<64>*>(plane_lanesSoA); break;
    case 128: delete[] static_cast<PlaneLaneStorage<128>*>(plane_lanesSoA); break;
  }
  plane_lanesSoA=nullptr;
  plane_lane_capacitySoA=0;
}
static bool preparePlaneLanesSoA(unsigned width) {
  if(plane_lanesSoA && plane_lane_capacitySoA==width) return true;
  if(!validPlaneWidth(width)) return false;
  releasePlaneLanesSoA();
  switch(width) {
    case 4: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<4>[1]; break;
    case 8: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<8>[1]; break;
    case 16: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<16>[1]; break;
    case 32: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<32>[1]; break;
    case 64: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<64>[1]; break;
    case 128: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<128>[1]; break;
  }
  if(!plane_lanesSoA) return false;
  plane_lane_capacitySoA=width;
  return true;
}
struct PlaneLane {
  int32_t tm,tn,ty,dm,dn,t;
  int16_t n,y;
  int8_t sn;
  uint8_t axis;
  RayStepCount steps;
  PlaneResume resume;
};
static_assert(sizeof(PlaneLane)<=36, "unexpected lane layout");
static_assert(MAX_COLS_XZ*CHUNK_W<32767 && MAX_WORLD_SUB_Y*8<32767, "lane coordinates exceed range");
static PlaneLane *plane_lanesAoS=nullptr;
static unsigned plane_lane_capacityAoS=0;

static void releasePlaneLanesAoS() {
  if(!plane_lanesAoS) return;
  delete[] plane_lanesAoS;
  plane_lanesAoS=nullptr;
  plane_lane_capacityAoS=0;
}

static bool preparePlaneLanesAoS(unsigned width) {
  if(plane_lanesAoS && plane_lane_capacityAoS==width) return true;
  if(!validPlaneWidth(width)) return false;
  // Release first: resizing must not require two simultaneous allocations.
  releasePlaneLanesAoS();
  plane_lanesAoS=new(std::nothrow) PlaneLane[width];
  if(!plane_lanesAoS) return false;
  plane_lane_capacityAoS=width;
  return true;
}

static void releasePlaneLanes(){releasePlaneLanesSoA();releasePlaneLanesAoS();}
static bool preparePlaneLanes(unsigned w){if(renderer_mode==3 || renderer_mode==4){releasePlaneLanesSoA();return preparePlaneLanesAoS(w);}releasePlaneLanesAoS();return preparePlaneLanesSoA(w);}
// Multiword scheduler; one word for <=32 lanes.
template<unsigned N> struct PlaneMask {
 uint32_t w[N]={};
 inline __attribute__((always_inline)) explicit operator bool() const {for(unsigned j=0;j<N;++j)if(w[j])return true;return false;}
 inline __attribute__((always_inline)) void set(unsigned i){w[i>>5]|=1u<<(i&31);}
 inline __attribute__((always_inline)) void clear(unsigned i){w[i>>5]&=~(1u<<(i&31));}
 inline __attribute__((always_inline)) bool test(unsigned i)const{return w[i>>5]&(1u<<(i&31));}
 inline __attribute__((always_inline)) int pop(){for(unsigned j=0;j<N;++j)if(w[j]){int i=__builtin_ctz(w[j]);w[j]&=w[j]-1;return j*32+i;}return -1;}
};

// V25: packets split into X+/X-/Z+/Z- groups. Each group shares its
// dominant voxel coordinate; minor-axis boundary events retain DDA ordering.
// Event IDs: 0=major, 1=Y, 2=minor, 3=no finite event.
// Ties must remain Y, Z, X in world coordinates.
static inline uint8_t planeSelectAxis(int32_t tm,int32_t tn,int32_t ty,bool xm) {
  const bool minor=xm ? tn<=tm : tn<tm;
  const int32_t h=minor?tn:tm;
  const bool vertical=ty<=h;
  const int32_t nearest=vertical?ty:h;
  return nearest==INT32_MAX?3:(vertical?1:(minor?2:0));
}

#ifndef LAB_PLANE_TRACE_ROW
#define LAB_PLANE_TRACE_ROW(...) ((void)0)
#define LAB_PLANE_TRACE_EVENT(...) ((void)0)
#define LAB_PLANE_TRACE_DEPTH(...) ((void)0)
#endif

template<bool Jump,unsigned N>
static void PLANE_ATTR renderPlaneSweepSoA(int32_t ox,int32_t oy,int32_t oz,
    int32_t fx,int32_t fy,int32_t fz,int32_t rx,int32_t rz,
    int32_t ux,int32_t uy,int32_t uz) {
  const int width=plane_width;
  if(!plane_lanesSoA || plane_lane_capacitySoA!=(unsigned)width) {bench_render_failed=true; return;}
  const PlaneLaneView lanes=planeLaneView(width);

  PlaneCacheWord cache[8];
#if defined(ENGINE_BROWSER_LIMITS)
  const bool localCache=planeHostCacheMode!=0;
  const bool sharedCache=planeHostCacheMode==2;
  const bool carry=sharedCache && N<4 && width<SCREEN_W;
#endif
#if PLANE_CACHE_STATS
  uint32_t hits=0, misses=0;
#endif
  const int stride=cfg.interlaced_lcd?2:1, start=cfg.interlaced_lcd?(lcd_interlace_phase&1):0;
  const int budget=cfg.max_ray_steps;
  const int32_t inf=INT32_MAX;
  auto first=[&](int32_t o,int32_t d,int32_t delta)->int32_t {
    if(!d) return inf;
    const int32_t frac=o&(FP_ONE-1);
    return (int32_t)(((int64_t)(d>0?FP_ONE-frac:frac)*delta)>>FP_SHIFT);
  };
  auto advance=[&](int32_t t,int32_t delta)->int32_t {
    return t>=inf-delta?inf:t+delta;
  };
  const bool clouds=cloudsActive();
  for(int py=renderRowStart(start,stride);py<render_row_hi;py+=stride) {
    uint32_t res_hole_lanes[(SCREEN_W+31)/32]={};   // V64a (R0): lanes of this row that met unknown space
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    LAB_PLANE_TRACE_ROW(py,ox,oy,oz,bx,dy,bz,rx,rz);
    const int sy=dy<0?-1:1;
    const int ylo=dy<0?render_ylo:0;
    const int yhi=dy>0?render_yhi:((oy>>FP_SHIFT)>=active_world_h?(oy>>FP_SHIFT):active_world_h-1);
    PROF(++prof.rows);
    const int32_t ddy=sweepDelta(dy);
    const int32_t cloudT=clouds&&ddy!=0x3fffffff?cloudRayT(oy,dy,(uint32_t)ddy,20):0;
    if((unsigned)((oy>>FP_SHIFT)-ylo)>(unsigned)(yhi-ylo)) {
      PROF(++prof.rejectedRows);
      const uint16_t sky=renderSky(dy);
      if(cloudT) cloudSkyRow(strip_buf,SCREEN_W,sky,cloudT,dy,ox,oz,bx,bz,rx,rz);
      else for(int px=0;px<SCREEN_W;++px) strip_buf[px]=sky;
    } else {
    const int32_t firstY=first(oy,dy,ddy);
    const uint16_t rowSky=renderSky(dy);
    // V63hr: the sky under the row is filled once, before the lanes (hits overwrite it); clouds step along the row
    if(cloudT) cloudSkyRow(strip_buf,SCREEN_W,rowSky,cloudT,dy,ox,oz,bx,bz,rx,rz);
    else for(int px=0;px<SCREEN_W;++px) strip_buf[px]=rowSky;
#if defined(ENGINE_BROWSER_LIMITS)
    if(carry) planeRowCarry.begin();
#endif
    for(int base=0;base<SCREEN_W;base+=width) {
      const int count=SCREEN_W-base<width?SCREEN_W-base:width;
#if TRAVERSAL_PROFILE
      const uint32_t initStart=platformMicros();
#endif
      PROF(prof.rays+=count);
      PlaneMask<N> groups[4];
      for(int i=0;i<count;++i) {
        
        const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
        const bool xmajor=abs(dx)>=abs(dz);
        const int32_t major=xmajor?dx:dz, minor=xmajor?dz:dx;
        const unsigned group=(xmajor?0:2)+(major<0?1:0);
        groups[group].set(i);
        lanes.dm[i]=sweepDelta(major); lanes.dn[i]=sweepDelta(minor);
        lanes.tm[i]=first(xmajor?ox:oz,major,lanes.dm[i]); lanes.tn[i]=first(xmajor?oz:ox,minor,lanes.dn[i]);
        lanes.ty[i]=firstY;
        lanes.n[i]=(xmajor?oz:ox)>>FP_SHIFT; lanes.y[i]=oy>>FP_SHIFT;
        lanes.sn[i]=minor<0?-1:1; lanes.t[i]=0; lanes.axis[i]=0; lanes.steps[i]=0;
        lanes.resume[i]=(PlaneResume)((xmajor?ox:oz)>>FP_SHIFT);
      }
#if TRAVERSAL_PROFILE
      const uint32_t traversalStart=platformMicros();
      PROF(prof.initUs+=traversalStart-initStart);
#endif
      for(unsigned g=0;g<4;++g) {
        auto pending=groups[g]; if(!pending) continue;
        const bool xm=g<2; const int sm=(g&1)?-1:1;
        int m=(xm?ox:oz)>>FP_SHIFT;
        const unsigned boundM=xm?active_world_w:active_world_d;
        const unsigned boundN=xm?active_world_d:active_world_w;
        // Cache the last visited aligned XZ chunk across lanes and planes.
        int cachedX=-1,cachedZ=-1; const ChunkColumn *col=nullptr;
        // A cached proven-empty 3D region can be reused across lanes.
        int emptyX=-1,emptyY=-1,emptyZ=-1,emptySize=0;
        bool emptyUnknown=false; PoolSlot resLast=INVALID_SLOT;   // V64a: the cached empty cube is unloaded space
        // Major/minor orientation is group-local; reset before any group reuse.
#if defined(ENGINE_BROWSER_LIMITS)
        if(localCache)
#endif
        memset(cache,0xff,sizeof(cache));
        uint8_t yieldCounter=0;
        while(pending && (unsigned)m<boundM) {
          if((++yieldCounter&7U)==0U) platformYield();
          PROF(++prof.planeIterations);
          int nextM=sm>0?(int)boundM:-1;
          auto todo=pending;
          while(todo) {
            const int i=todo.pop();
            
            if(Jump && lanes.resume[i]!=m) {
              if(sm>0 ? lanes.resume[i]<nextM : lanes.resume[i]>nextM) nextM=lanes.resume[i];
              continue;
            }
            LAB_NATIVE_SELECT(base+i,py);
#if defined(ENGINE_BROWSER_LIMITS)
            const bool firstColumn=sharedCache && base+i==0;
#endif
            int laneM=m;
            LAB_PLANE_TRACE_EVENT(14,xm?m:lanes.n[i],lanes.y[i],xm?lanes.n[i]:m,lanes.t[i],m,lanes.t[i],g);
            while(lanes.steps[i]<budget && (unsigned)lanes.n[i]<boundN && (unsigned)(lanes.y[i]-ylo)<=(unsigned)(yhi-ylo)) {
              const int x=xm?m:lanes.n[i],z=xm?lanes.n[i]:m,y=lanes.y[i];
              const int lx=x&7,ly=y&7,lz=z&7;
              uint8_t block=0;
              const PlaneCacheWord key=planeVoxelKey(m,lanes.n[i],y);
              const unsigned index=(unsigned(lanes.n[i])*5U+unsigned(y))&7U;
#if defined(ENGINE_BROWSER_LIMITS)
              // Off still computes an aligned cube and jumps over it, but
              // does not retain that proof for another occupancy query.
              if(!localCache) emptySize=0;
              PlaneCacheWord entry=localCache?cache[index]:0;
              bool hit=localCache && (entry & ~PLANE_MATERIAL_MASK)==key;
              bool empty=false;
              uint64_t edgeRevision=0;
              if(!hit) {
                empty=emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ;
                if(!empty && (firstColumn || (carry && base))) {
                  if(firstColumn) edgeRevision=planeEdgeRevision(x,y,z,resLast);
                  const uint8_t proof=firstColumn ? (edgeRevision?planeEdgeHistory.empty(x,y,z,edgeRevision):0)
                                                  : planeRowCarry.empty(x,y,z);
                  if(proof) {
                    emptySize=proof&15;emptyUnknown=(proof&PlaneRowCarry::UNKNOWN)!=0;
                    const int align=~(emptySize-1);
                    emptyX=x&align;emptyY=y&align;emptyZ=z&align;empty=true;
                    // Only insert what the first ray actually used in this row.
                    if(firstColumn && carry) planeRowCarry.rememberEmpty(x,y,z,emptySize,emptyUnknown);
                  } else {
                    const uint8_t found=firstColumn ? (edgeRevision?planeEdgeHistory.material(x,y,z,edgeRevision):0)
                                                    : planeRowCarry.material(x,y,z);
                    if(found) {
                      entry=key|found;cache[index]=entry;hit=true;
                      if(firstColumn && carry) planeRowCarry.rememberMaterial(x,y,z,found);
                    }
                  }
                }
              }
#else
              const PlaneCacheWord entry=cache[index];
              const bool hit=(entry & ~PLANE_MATERIAL_MASK)==key;
#endif
              PROF(++prof.visits; if(hit) ++prof.cacheHits; else ++prof.cacheMisses);
              if(hit) {LAB_COUNT(8);block=uint8_t(entry&PLANE_MATERIAL_MASK);LAB_PLANE_TRACE_EVENT(11,x,y,z,lanes.t[i],block,lanes.t[i],0);}
#if PLANE_CACHE_STATS
              if(sweep_diagnostics) { if(hit) ++hits; else ++misses; }
#endif
              if(!hit) {
#if !defined(ENGINE_BROWSER_LIMITS)
                bool empty=(emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ);
#endif
                PROF(if(empty) ++prof.emptyReuse);
                if(empty){LAB_COUNT(9);LAB_PLANE_TRACE_EVENT(12,x,y,z,lanes.t[i],emptySize,lanes.t[i],0);}
                bool residentRecord=false;
                if(!empty) {
#if defined(ENGINE_BROWSER_LIMITS)
                  if(!localCache) col=&getRingColumn(x>>3,z>>3);
                  else
#endif
                  if(cachedX!=(x>>3)||cachedZ!=(z>>3)) {cachedX=x>>3;cachedZ=z>>3;col=&getRingColumn(cachedX,cachedZ);}
                  residentRecord=unsigned(y)<unsigned(active_world_h)&&chunkNonempty(*col,y>>3);
                  LAB_COUNT(3);
                  if(residentRecord && !chunkInline(*col,y>>3) && chunkSlot(*col,y>>3)!=resLast) {resLast=chunkSlot(*col,y>>3); resTouchSlot(resLast);}
                  const int size=residentRecord?hddaChunkEmptySize(*col,y>>3,lx,ly,lz):8;
                  LAB_PLANE_TRACE_EVENT(13,x,y,z,lanes.t[i],size,lanes.t[i],0);
                  PROF(++prof.size[size]);
                  if(size) {emptySize=size;emptyX=x&~(size-1);emptyY=y&~(size-1);emptyZ=z&~(size-1);empty=true;emptyUnknown=!residentRecord && resColumnUnknown(*col,y>>3);}
#if defined(ENGINE_BROWSER_LIMITS)
                  if(size && carry) planeRowCarry.rememberEmpty(x,y,z,size,emptyUnknown);
                  if(size && edgeRevision) planeEdgeHistory.rememberEmpty(x,y,z,size,emptyUnknown,edgeRevision);
#endif
                  if(sweep_diagnostics) {++sweep_stats.chunk_tests;if(size>1)++sweep_stats.chunk_rejects;}
                }
                // hddaEmptySize()==0 already proves this voxel occupied.
                if(!empty && residentRecord) {
                  LAB_COUNT(5);block=chunkVoxel(*col,y>>3,lx,ly,lz);
#if defined(ENGINE_BROWSER_LIMITS)
                  if(block && carry) planeRowCarry.rememberMaterial(x,y,z,block);
                  if(block && edgeRevision) planeEdgeHistory.rememberMaterial(x,y,z,block,edgeRevision);
#endif
                }
                if(sweep_diagnostics && !empty && !block) ++sweep_stats.fine_cells;
#if defined(ENGINE_BROWSER_LIMITS)
                if(localCache)
#endif
                cache[index]=key|block;
              }
              if(block) {
                const int axis=lanes.axis[i];
                const bool glass_cutout=(block==BLOCK_GLASS && render_style==RS_TEXTURE);
                bool skipGlass=false;
                if(glass_cutout) {
                  const int dir_sign=axis==1?sy:((axis==0)==xm?sm:lanes.sn[i]);
                  if(glassFaceHidden(x,y,z,axis,dir_sign,lanes.steps[i]==0)) skipGlass=true;
                }
                if(!skipGlass) {
                  const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
                  const int32_t px=ox+(int32_t)(((int64_t)lanes.t[i]*dx)>>16);
                  const int32_t pz=oz+(int32_t)(((int64_t)lanes.t[i]*dz)>>16);
                  const int32_t yy=oy+(int32_t)(((int64_t)lanes.t[i]*dy)>>16);
                  const int32_t u=axis==0?pz:px, v=axis==1?pz:yy;
                  const int tu=(u>>(FP_SHIFT-4))&15, tv=15-((v>>(FP_SHIFT-4))&15);
                  const uint8_t pal=texelRead(block,axis==1&&dy<0,(unsigned)((tv<<4)|tu));
                  if(!(glass_cutout && pal==GLASS_PANE_PAL)) {
                    PROF(++prof.hits);
                    LAB_PLANE_TRACE_EVENT(3,x,y,z,lanes.t[i],block,lanes.t[i],0);
                    LAB_NATIVE_HIT(base+i,py,block,axis,dy,lanes.t[i],u,v,dx,dz);
                    LAB_NATIVE_STEPS(lanes.steps[i]);
                    strip_buf[base+i]=sweepShadePal(block,pal,axis,dy,lanes.t[i],tu,tv,cfg.fog_enabled);
                    pending.clear(i); break;
                  }
                }
              }
              // A proven-empty aligned cube permits a per-lane jump.
              // Preserve the exact event order, saturation and step budget;
              // no occupancy/cache accesses inside this bounded event loop.
              if(Jump && emptySize>1 && (x&~(emptySize-1))==emptyX &&
                 (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ) {
                LAB_COUNT(7);
                if(emptyUnknown) {   // V64b (R1): first unknown subchunk of this lane; Fog stops the lane here
                  const uint32_t laneBit=1U<<((base+i)&31); uint32_t &laneWord=res_hole_lanes[(base+i)>>5];
                  if(!(laneWord&laneBit)) {laneWord|=laneBit; resNoteFirstUnknown(x>>3,z>>3,y>>3);}
                  if(unknown_fog) {pending.clear(i); break;}   // strip_buf already holds the sky colour
                }
                LAB_PLANE_TRACE_EVENT(1,x,y,z,lanes.t[i],emptySize,lanes.t[i],0);
                const int em=xm?emptyX:emptyZ, en=xm?emptyZ:emptyX;
                bool batched=false;
                if(emptySize==8) {
                  const int p[3]={x,y,z}, sign[3]={xm?sm:lanes.sn[i],sy,xm?lanes.sn[i]:sm};
                  const int32_t t[3]={xm?lanes.tm[i]:lanes.tn[i],lanes.ty[i],xm?lanes.tn[i]:lanes.tm[i]};
                  const int32_t d[3]={xm?lanes.dm[i]:lanes.dn[i],ddy,xm?lanes.dn[i]:lanes.dm[i]}; CubeExit e;
                  if(cubeExit8(p,sign,t,d,budget-lanes.steps[i],e)) {
                    const int cm=e.count[xm?0:2],cn=e.count[xm?2:0],cy=e.count[1];
                    laneM+=sm*cm; lanes.n[i]+=lanes.sn[i]*cn; lanes.y[i]+=sy*cy;
                    lanes.tm[i]=cubeAdvance(lanes.tm[i],lanes.dm[i],cm); lanes.tn[i]=cubeAdvance(lanes.tn[i],lanes.dn[i],cn); lanes.ty[i]=cubeAdvance(lanes.ty[i],ddy,cy);
                    PROF(++prof.fast8; prof.batchedEvents+=cm+cn+cy);
                    lanes.steps[i]+=cm+cn+cy; lanes.axis[i]=e.axis; lanes.t[i]=e.dist;batched=true;
                  }
                }
                PROF(if(emptySize==8 && !batched) ++prof.fallback8);
                if(!batched) {
#if TRAVERSAL_PROFILE
                const unsigned histStart=lanes.steps[i];
#endif
                do {
#if PLANE_FAST_AXIS
                  const uint8_t event=planeSelectAxis(lanes.tm[i],lanes.tn[i],lanes.ty[i],xm);
                  if(event==1) {
#else
                  if(lanes.ty[i]<=lanes.tm[i] && lanes.ty[i]<=lanes.tn[i] && lanes.ty[i]!=inf) {
#endif
                    lanes.t[i]=lanes.ty[i]; lanes.ty[i]=advance(lanes.ty[i],ddy); lanes.y[i]+=sy; lanes.axis[i]=1;
#if PLANE_FAST_AXIS
                  } else if(event==2) {
#else
                  } else if(lanes.tn[i]!=inf && (lanes.tn[i]<lanes.tm[i] || (xm && lanes.tn[i]==lanes.tm[i]))) {
#endif
                    lanes.t[i]=lanes.tn[i]; lanes.tn[i]=advance(lanes.tn[i],lanes.dn[i]); lanes.n[i]+=lanes.sn[i]; lanes.axis[i]=xm?2:0;
#if PLANE_FAST_AXIS
                  } else if(event==0) {
#else
                  } else if(lanes.tm[i]!=inf) {
#endif
                    lanes.t[i]=lanes.tm[i]; lanes.tm[i]=advance(lanes.tm[i],lanes.dm[i]); laneM+=sm; lanes.axis[i]=xm?0:2;
                  } else {pending.clear(i); break;}
                  ++lanes.steps[i]; PROF(++prof.iterativeEvents);
                } while(lanes.steps[i]<budget && (unsigned)laneM<boundM &&
                        (unsigned)lanes.n[i]<boundN && (unsigned)(lanes.y[i]-ylo)<=(unsigned)(yhi-ylo) &&
                        (laneM&~(emptySize-1))==em && (lanes.n[i]&~(emptySize-1))==en &&
                        (lanes.y[i]&~(emptySize-1))==emptyY);
#if TRAVERSAL_PROFILE
                PROF(++cubeHistogram[emptySize][lanes.steps[i]-histStart]);
#endif
                }
                LAB_CUBE_EXIT(emptySize,x,y,z,xm?laneM:lanes.n[i],lanes.y[i],xm?lanes.n[i]:laneM);
                if((x&~(emptySize-1))!=((xm?laneM:lanes.n[i])&~(emptySize-1)) || (y&~(emptySize-1))!=(lanes.y[i]&~(emptySize-1)) || (z&~(emptySize-1))!=((xm?lanes.n[i]:laneM)&~(emptySize-1))) {
                  LAB_PLANE_TRACE_EVENT(2,x,y,z,lanes.t[i],emptySize,lanes.t[i],0);
                }
                if(!pending.test(i) || lanes.steps[i]>=budget || (unsigned)laneM>=boundM ||
                   (unsigned)lanes.n[i]>=boundN || (unsigned)(lanes.y[i]-ylo)>(unsigned)(yhi-ylo)) {
                  pending.clear(i); break;
                }
                if(laneM!=m) break; // sleep until the cube's exit plane
                continue; // minor-axis exit within this same plane
              }
              // Tie order: Y, Z, X, matching original traversal.
              PROF(if(lanes.ty[i]!=inf || lanes.tn[i]!=inf || lanes.tm[i]!=inf) ++prof.iterativeEvents);
#if PLANE_FAST_AXIS
              const uint8_t event=planeSelectAxis(lanes.tm[i],lanes.tn[i],lanes.ty[i],xm);
              if(event==1) {
#else
              if(lanes.ty[i]<=lanes.tm[i] && lanes.ty[i]<=lanes.tn[i] && lanes.ty[i]!=inf) {
#endif
                lanes.t[i]=lanes.ty[i]; lanes.ty[i]=advance(lanes.ty[i],ddy); lanes.y[i]+=sy; lanes.axis[i]=1; ++lanes.steps[i]; LAB_PLANE_TRACE_EVENT(15,x,y,z,lanes.t[i],1,lanes.t[i],0);
#if PLANE_FAST_AXIS
              } else if(event==2) {
#else
              } else if(lanes.tn[i]!=inf && (lanes.tn[i]<lanes.tm[i] || (xm && lanes.tn[i]==lanes.tm[i]))) {
#endif
                lanes.t[i]=lanes.tn[i]; lanes.tn[i]=advance(lanes.tn[i],lanes.dn[i]); lanes.n[i]+=lanes.sn[i]; lanes.axis[i]=xm?2:0; ++lanes.steps[i]; LAB_PLANE_TRACE_EVENT(15,x,y,z,lanes.t[i],1,lanes.t[i],0);
#if PLANE_FAST_AXIS
              } else if(event==0) {
#else
              } else if(lanes.tm[i]!=inf) {
#endif
                lanes.t[i]=lanes.tm[i]; lanes.tm[i]=advance(lanes.tm[i],lanes.dm[i]); lanes.axis[i]=xm?0:2; ++lanes.steps[i]; LAB_PLANE_TRACE_EVENT(15,x,y,z,lanes.t[i],1,lanes.t[i],0); if(Jump) laneM+=sm; break;
              } else {pending.clear(i);break;}
            }
            LAB_PLANE_TRACE_DEPTH(lanes.t[i]);
            LAB_NATIVE_STEPS(lanes.steps[i]);
            if(lanes.steps[i]>=budget || (unsigned)lanes.n[i]>=boundN || (unsigned)(lanes.y[i]-ylo)>(unsigned)(yhi-ylo)) pending.clear(i);
            if(Jump && pending.test(i)) {
              if((unsigned)laneM>=boundM) pending.clear(i);
              else {
                lanes.resume[i]=(PlaneResume)laneM;
                if(sm>0 ? laneM<nextM : laneM>nextM) nextM=laneM;
              }
            }
          }
          PROF(if(pending && (unsigned)nextM<boundM && abs(nextM-m)>1) prof.planesSkipped+=abs(nextM-m)-1);
          if(Jump) m=nextM; else m+=sm;
        }
      }
#if TRAVERSAL_PROFILE
      PROF(prof.traverseUs+=platformMicros()-traversalStart);
#endif
    }
    }
    if(cfg.show_crosshair) {
      if(py==VIEW_H/2) for(int x=-3;x<=3;++x) strip_buf[SCREEN_W/2+x]=0xffff;
      else if(abs(py-VIEW_H/2)<=3) strip_buf[SCREEN_W/2]=0xffff;
    }
#if TRAVERSAL_PROFILE
    const uint32_t lcdStart=platformMicros();
#endif
    for(unsigned w=0;w<(SCREEN_W+31)/32;++w) if(res_hole_lanes[w]) resAddHoles((unsigned)__builtin_popcount(res_hole_lanes[w]));
    renderPixels(0,py,SCREEN_W,1,strip_buf);
    PROF(prof.lcdUs+=platformMicros()-lcdStart);
    if(((py-start)&7)==0) { renderPixelsClose(); platformYield(); }
  }
  renderPixelsClose();
#if PLANE_CACHE_STATS
  if(sweep_diagnostics) platformLog("[Plane cache] hits=%lu misses=%lu\n", (unsigned long)hits, (unsigned long)misses);
#endif
}

template<bool Jump,unsigned N>
static void PLANE_ATTR renderPlaneSweepAoS(int32_t ox,int32_t oy,int32_t oz,
    int32_t fx,int32_t fy,int32_t fz,int32_t rx,int32_t rz,
    int32_t ux,int32_t uy,int32_t uz) {
  const int width=plane_width;
  if(!plane_lanesAoS || plane_lane_capacityAoS!=(unsigned)width) {bench_render_failed=true; return;}
  PlaneLane *lanes=plane_lanesAoS;

  PlaneCacheWord cache[8];
#if defined(ENGINE_BROWSER_LIMITS)
  const bool localCache=planeHostCacheMode!=0;
  const bool sharedCache=planeHostCacheMode==2;
  const bool carry=sharedCache && N<4 && width<SCREEN_W;
#endif
#if PLANE_CACHE_STATS
  uint32_t hits=0, misses=0;
#endif
  const int stride=cfg.interlaced_lcd?2:1, start=cfg.interlaced_lcd?(lcd_interlace_phase&1):0;
  const int budget=cfg.max_ray_steps;
  const int32_t inf=INT32_MAX;
  auto first=[&](int32_t o,int32_t d,int32_t delta)->int32_t {
    if(!d) return inf;
    const int32_t frac=o&(FP_ONE-1);
    return (int32_t)(((int64_t)(d>0?FP_ONE-frac:frac)*delta)>>FP_SHIFT);
  };
  auto advance=[&](int32_t t,int32_t delta)->int32_t {
    return t>=inf-delta?inf:t+delta;
  };
  const bool clouds=cloudsActive();
  for(int py=renderRowStart(start,stride);py<render_row_hi;py+=stride) {
    uint32_t res_hole_lanes[(SCREEN_W+31)/32]={};   // V64a (R0): lanes of this row that met unknown space
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    LAB_PLANE_TRACE_ROW(py,ox,oy,oz,bx,dy,bz,rx,rz);
    const int sy=dy<0?-1:1;
    const int ylo=dy<0?render_ylo:0;
    const int yhi=dy>0?render_yhi:((oy>>FP_SHIFT)>=active_world_h?(oy>>FP_SHIFT):active_world_h-1);
    PROF(++prof.rows);
    const int32_t ddy=sweepDelta(dy);
    const int32_t cloudT=clouds&&ddy!=0x3fffffff?cloudRayT(oy,dy,(uint32_t)ddy,20):0;
    if((unsigned)((oy>>FP_SHIFT)-ylo)>(unsigned)(yhi-ylo)) {
      PROF(++prof.rejectedRows);
      const uint16_t sky=renderSky(dy);
      if(cloudT) cloudSkyRow(strip_buf,SCREEN_W,sky,cloudT,dy,ox,oz,bx,bz,rx,rz);
      else for(int px=0;px<SCREEN_W;++px) strip_buf[px]=sky;
    } else {
    const int32_t firstY=first(oy,dy,ddy);
    const uint16_t rowSky=renderSky(dy);
    // V63hr: the sky under the row is filled once, before the lanes (hits overwrite it); clouds step along the row
    if(cloudT) cloudSkyRow(strip_buf,SCREEN_W,rowSky,cloudT,dy,ox,oz,bx,bz,rx,rz);
    else for(int px=0;px<SCREEN_W;++px) strip_buf[px]=rowSky;
#if defined(ENGINE_BROWSER_LIMITS)
    if(carry) planeRowCarry.begin();
#endif
    for(int base=0;base<SCREEN_W;base+=width) {
      const int count=SCREEN_W-base<width?SCREEN_W-base:width;
#if TRAVERSAL_PROFILE
      const uint32_t initStart=platformMicros();
#endif
      PROF(prof.rays+=count);
      PlaneMask<N> groups[4];
      for(int i=0;i<count;++i) {
                PlaneLane &a=lanes[i];

        const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
        const bool xmajor=abs(dx)>=abs(dz);
        const int32_t major=xmajor?dx:dz, minor=xmajor?dz:dx;
        const unsigned group=(xmajor?0:2)+(major<0?1:0);
        groups[group].set(i);
        a.dm=sweepDelta(major); a.dn=sweepDelta(minor);
        a.tm=first(xmajor?ox:oz,major,a.dm); a.tn=first(xmajor?oz:ox,minor,a.dn);
        a.ty=firstY;
        a.n=(xmajor?oz:ox)>>FP_SHIFT; a.y=oy>>FP_SHIFT;
        a.sn=minor<0?-1:1; a.t=0; a.axis=0; a.steps=0;
        a.resume=(PlaneResume)((xmajor?ox:oz)>>FP_SHIFT);
      }
#if TRAVERSAL_PROFILE
      const uint32_t traversalStart=platformMicros();
      PROF(prof.initUs+=traversalStart-initStart);
#endif
      for(unsigned g=0;g<4;++g) {
        auto pending=groups[g]; if(!pending) continue;
        const bool xm=g<2; const int sm=(g&1)?-1:1;
        int m=(xm?ox:oz)>>FP_SHIFT;
        const unsigned boundM=xm?active_world_w:active_world_d;
        const unsigned boundN=xm?active_world_d:active_world_w;
        // Cache the last visited aligned XZ chunk across lanes and planes.
        int cachedX=-1,cachedZ=-1; const ChunkColumn *col=nullptr;
        // A cached proven-empty 3D region can be reused across lanes.
        int emptyX=-1,emptyY=-1,emptyZ=-1,emptySize=0;
        bool emptyUnknown=false; PoolSlot resLast=INVALID_SLOT;   // V64a: the cached empty cube is unloaded space
        // Major/minor orientation is group-local; reset before any group reuse.
#if defined(ENGINE_BROWSER_LIMITS)
        if(localCache)
#endif
        memset(cache,0xff,sizeof(cache));
        uint8_t yieldCounter=0;
        while(pending && (unsigned)m<boundM) {
          if((++yieldCounter&7U)==0U) platformYield();
          PROF(++prof.planeIterations);
          int nextM=sm>0?(int)boundM:-1;
          auto todo=pending;
          while(todo) {
            const int i=todo.pop();
                    PlaneLane &a=lanes[i];

            if(Jump && a.resume!=m) {
              if(sm>0 ? a.resume<nextM : a.resume>nextM) nextM=a.resume;
              continue;
            }
            LAB_NATIVE_SELECT(base+i,py);
#if defined(ENGINE_BROWSER_LIMITS)
            const bool firstColumn=sharedCache && base+i==0;
#endif
            int laneM=m;
            LAB_PLANE_TRACE_EVENT(14,xm?m:a.n,a.y,xm?a.n:m,a.t,m,a.t,g);
            while(a.steps<budget && (unsigned)a.n<boundN && (unsigned)(a.y-ylo)<=(unsigned)(yhi-ylo)) {
              const int x=xm?m:a.n,z=xm?a.n:m,y=a.y;
              const int lx=x&7,ly=y&7,lz=z&7;
              uint8_t block=0;
              const PlaneCacheWord key=planeVoxelKey(m,a.n,y);
              const unsigned index=(unsigned(a.n)*5U+unsigned(y))&7U;
#if defined(ENGINE_BROWSER_LIMITS)
              // Off still computes an aligned cube and jumps over it, but
              // does not retain that proof for another occupancy query.
              if(!localCache) emptySize=0;
              PlaneCacheWord entry=localCache?cache[index]:0;
              bool hit=localCache && (entry & ~PLANE_MATERIAL_MASK)==key;
              bool empty=false;
              uint64_t edgeRevision=0;
              if(!hit) {
                empty=emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ;
                if(!empty && (firstColumn || (carry && base))) {
                  if(firstColumn) edgeRevision=planeEdgeRevision(x,y,z,resLast);
                  const uint8_t proof=firstColumn ? (edgeRevision?planeEdgeHistory.empty(x,y,z,edgeRevision):0)
                                                  : planeRowCarry.empty(x,y,z);
                  if(proof) {
                    emptySize=proof&15;emptyUnknown=(proof&PlaneRowCarry::UNKNOWN)!=0;
                    const int align=~(emptySize-1);
                    emptyX=x&align;emptyY=y&align;emptyZ=z&align;empty=true;
                    // Only insert what the first ray actually used in this row.
                    if(firstColumn && carry) planeRowCarry.rememberEmpty(x,y,z,emptySize,emptyUnknown);
                  } else {
                    const uint8_t found=firstColumn ? (edgeRevision?planeEdgeHistory.material(x,y,z,edgeRevision):0)
                                                    : planeRowCarry.material(x,y,z);
                    if(found) {
                      entry=key|found;cache[index]=entry;hit=true;
                      if(firstColumn && carry) planeRowCarry.rememberMaterial(x,y,z,found);
                    }
                  }
                }
              }
#else
              const PlaneCacheWord entry=cache[index];
              const bool hit=(entry & ~PLANE_MATERIAL_MASK)==key;
#endif
              PROF(++prof.visits; if(hit) ++prof.cacheHits; else ++prof.cacheMisses);
              if(hit) {LAB_COUNT(8);block=uint8_t(entry&PLANE_MATERIAL_MASK);LAB_PLANE_TRACE_EVENT(11,x,y,z,a.t,block,a.t,0);}
#if PLANE_CACHE_STATS
              if(sweep_diagnostics) { if(hit) ++hits; else ++misses; }
#endif
              if(!hit) {
#if !defined(ENGINE_BROWSER_LIMITS)
                bool empty=(emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ);
#endif
                PROF(if(empty) ++prof.emptyReuse);
                if(empty){LAB_COUNT(9);LAB_PLANE_TRACE_EVENT(12,x,y,z,a.t,emptySize,a.t,0);}
                bool residentRecord=false;
                if(!empty) {
#if defined(ENGINE_BROWSER_LIMITS)
                  if(!localCache) col=&getRingColumn(x>>3,z>>3);
                  else
#endif
                  if(cachedX!=(x>>3)||cachedZ!=(z>>3)) {cachedX=x>>3;cachedZ=z>>3;col=&getRingColumn(cachedX,cachedZ);}
                  residentRecord=unsigned(y)<unsigned(active_world_h)&&chunkNonempty(*col,y>>3);
                  LAB_COUNT(3);
                  if(residentRecord && !chunkInline(*col,y>>3) && chunkSlot(*col,y>>3)!=resLast) {resLast=chunkSlot(*col,y>>3); resTouchSlot(resLast);}
                  const int size=residentRecord?hddaChunkEmptySize(*col,y>>3,lx,ly,lz):8;
                  LAB_PLANE_TRACE_EVENT(13,x,y,z,a.t,size,a.t,0);
                  PROF(++prof.size[size]);
                  if(size) {emptySize=size;emptyX=x&~(size-1);emptyY=y&~(size-1);emptyZ=z&~(size-1);empty=true;emptyUnknown=!residentRecord && resColumnUnknown(*col,y>>3);}
#if defined(ENGINE_BROWSER_LIMITS)
                  if(size && carry) planeRowCarry.rememberEmpty(x,y,z,size,emptyUnknown);
                  if(size && edgeRevision) planeEdgeHistory.rememberEmpty(x,y,z,size,emptyUnknown,edgeRevision);
#endif
                  if(sweep_diagnostics) {++sweep_stats.chunk_tests;if(size>1)++sweep_stats.chunk_rejects;}
                }
                // hddaEmptySize()==0 already proves this voxel occupied.
                if(!empty && residentRecord) {
                  LAB_COUNT(5);block=chunkVoxel(*col,y>>3,lx,ly,lz);
#if defined(ENGINE_BROWSER_LIMITS)
                  if(block && carry) planeRowCarry.rememberMaterial(x,y,z,block);
                  if(block && edgeRevision) planeEdgeHistory.rememberMaterial(x,y,z,block,edgeRevision);
#endif
                }
                if(sweep_diagnostics && !empty && !block) ++sweep_stats.fine_cells;
#if defined(ENGINE_BROWSER_LIMITS)
                if(localCache)
#endif
                cache[index]=key|block;
              }
              if(block) {
                const int axis=a.axis;
                const bool glass_cutout=(block==BLOCK_GLASS && render_style==RS_TEXTURE);
                bool skipGlass=false;
                if(glass_cutout) {
                  const int dir_sign=axis==1?sy:((axis==0)==xm?sm:a.sn);
                  if(glassFaceHidden(x,y,z,axis,dir_sign,a.steps==0)) skipGlass=true;
                }
                if(!skipGlass) {
                  const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
                  const int32_t px=ox+(int32_t)(((int64_t)a.t*dx)>>16);
                  const int32_t pz=oz+(int32_t)(((int64_t)a.t*dz)>>16);
                  const int32_t yy=oy+(int32_t)(((int64_t)a.t*dy)>>16);
                  const int32_t u=axis==0?pz:px, v=axis==1?pz:yy;
                  const int tu=(u>>(FP_SHIFT-4))&15, tv=15-((v>>(FP_SHIFT-4))&15);
                  const uint8_t pal=texelRead(block,axis==1&&dy<0,(unsigned)((tv<<4)|tu));
                  if(!(glass_cutout && pal==GLASS_PANE_PAL)) {
                    PROF(++prof.hits);
                    LAB_PLANE_TRACE_EVENT(3,x,y,z,a.t,block,a.t,0);
                    LAB_NATIVE_HIT(base+i,py,block,axis,dy,a.t,u,v,dx,dz);
                    LAB_NATIVE_STEPS(a.steps);
                    strip_buf[base+i]=sweepShadePal(block,pal,axis,dy,a.t,tu,tv,cfg.fog_enabled);
                    pending.clear(i); break;
                  }
                }
              }
              // A proven-empty aligned cube permits a per-lane jump.
              // Preserve the exact event order, saturation and step budget;
              // no occupancy/cache accesses inside this bounded event loop.
              if(Jump && emptySize>1 && (x&~(emptySize-1))==emptyX &&
                 (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ) {
                LAB_COUNT(7);
                if(emptyUnknown) {   // V64b (R1): first unknown subchunk of this lane; Fog stops the lane here
                  const uint32_t laneBit=1U<<((base+i)&31); uint32_t &laneWord=res_hole_lanes[(base+i)>>5];
                  if(!(laneWord&laneBit)) {laneWord|=laneBit; resNoteFirstUnknown(x>>3,z>>3,y>>3);}
                  if(unknown_fog) {pending.clear(i); break;}   // strip_buf already holds the sky colour
                }
                LAB_PLANE_TRACE_EVENT(1,x,y,z,a.t,emptySize,a.t,0);
                const int em=xm?emptyX:emptyZ, en=xm?emptyZ:emptyX;
                bool batched=false;
                if(emptySize==8) {
                  const int p[3]={x,y,z}, sign[3]={xm?sm:a.sn,sy,xm?a.sn:sm};
                  const int32_t t[3]={xm?a.tm:a.tn,a.ty,xm?a.tn:a.tm};
                  const int32_t d[3]={xm?a.dm:a.dn,ddy,xm?a.dn:a.dm}; CubeExit e;
                  if(cubeExit8(p,sign,t,d,budget-a.steps,e)) {
                    const int cm=e.count[xm?0:2],cn=e.count[xm?2:0],cy=e.count[1];
                    laneM+=sm*cm; a.n+=a.sn*cn; a.y+=sy*cy;
                    a.tm=cubeAdvance(a.tm,a.dm,cm); a.tn=cubeAdvance(a.tn,a.dn,cn); a.ty=cubeAdvance(a.ty,ddy,cy);
                    PROF(++prof.fast8; prof.batchedEvents+=cm+cn+cy);
                    a.steps+=cm+cn+cy; a.axis=e.axis; a.t=e.dist;batched=true;
                  }
                }
                PROF(if(emptySize==8 && !batched) ++prof.fallback8);
                if(!batched) {
#if TRAVERSAL_PROFILE
                const unsigned histStart=a.steps;
#endif
                do {
#if PLANE_FAST_AXIS
                  const uint8_t event=planeSelectAxis(a.tm,a.tn,a.ty,xm);
                  if(event==1) {
#else
                  if(a.ty<=a.tm && a.ty<=a.tn && a.ty!=inf) {
#endif
                    a.t=a.ty; a.ty=advance(a.ty,ddy); a.y+=sy; a.axis=1;
#if PLANE_FAST_AXIS
                  } else if(event==2) {
#else
                  } else if(a.tn!=inf && (a.tn<a.tm || (xm && a.tn==a.tm))) {
#endif
                    a.t=a.tn; a.tn=advance(a.tn,a.dn); a.n+=a.sn; a.axis=xm?2:0;
#if PLANE_FAST_AXIS
                  } else if(event==0) {
#else
                  } else if(a.tm!=inf) {
#endif
                    a.t=a.tm; a.tm=advance(a.tm,a.dm); laneM+=sm; a.axis=xm?0:2;
                  } else {pending.clear(i); break;}
                  ++a.steps; PROF(++prof.iterativeEvents);
                } while(a.steps<budget && (unsigned)laneM<boundM &&
                        (unsigned)a.n<boundN && (unsigned)(a.y-ylo)<=(unsigned)(yhi-ylo) &&
                        (laneM&~(emptySize-1))==em && (a.n&~(emptySize-1))==en &&
                        (a.y&~(emptySize-1))==emptyY);
#if TRAVERSAL_PROFILE
                PROF(++cubeHistogram[emptySize][a.steps-histStart]);
#endif
                }
                LAB_CUBE_EXIT(emptySize,x,y,z,xm?laneM:a.n,a.y,xm?a.n:laneM);
                if((x&~(emptySize-1))!=((xm?laneM:a.n)&~(emptySize-1)) || (y&~(emptySize-1))!=(a.y&~(emptySize-1)) || (z&~(emptySize-1))!=((xm?a.n:laneM)&~(emptySize-1))) {
                  LAB_PLANE_TRACE_EVENT(2,x,y,z,a.t,emptySize,a.t,0);
                }
                if(!pending.test(i) || a.steps>=budget || (unsigned)laneM>=boundM ||
                   (unsigned)a.n>=boundN || (unsigned)(a.y-ylo)>(unsigned)(yhi-ylo)) {
                  pending.clear(i); break;
                }
                if(laneM!=m) break; // sleep until the cube's exit plane
                continue; // minor-axis exit within this same plane
              }
              // Tie order: Y, Z, X, matching original traversal.
              PROF(if(a.ty!=inf || a.tn!=inf || a.tm!=inf) ++prof.iterativeEvents);
#if PLANE_FAST_AXIS
              const uint8_t event=planeSelectAxis(a.tm,a.tn,a.ty,xm);
              if(event==1) {
#else
              if(a.ty<=a.tm && a.ty<=a.tn && a.ty!=inf) {
#endif
                a.t=a.ty; a.ty=advance(a.ty,ddy); a.y+=sy; a.axis=1; ++a.steps; LAB_PLANE_TRACE_EVENT(15,x,y,z,a.t,1,a.t,0);
#if PLANE_FAST_AXIS
              } else if(event==2) {
#else
              } else if(a.tn!=inf && (a.tn<a.tm || (xm && a.tn==a.tm))) {
#endif
                a.t=a.tn; a.tn=advance(a.tn,a.dn); a.n+=a.sn; a.axis=xm?2:0; ++a.steps; LAB_PLANE_TRACE_EVENT(15,x,y,z,a.t,1,a.t,0);
#if PLANE_FAST_AXIS
              } else if(event==0) {
#else
              } else if(a.tm!=inf) {
#endif
                a.t=a.tm; a.tm=advance(a.tm,a.dm); a.axis=xm?0:2; ++a.steps; LAB_PLANE_TRACE_EVENT(15,x,y,z,a.t,1,a.t,0); if(Jump) laneM+=sm; break;
              } else {pending.clear(i);break;}
            }
            LAB_PLANE_TRACE_DEPTH(a.t);
            LAB_NATIVE_STEPS(a.steps);
            if(a.steps>=budget || (unsigned)a.n>=boundN || (unsigned)(a.y-ylo)>(unsigned)(yhi-ylo)) pending.clear(i);
            if(Jump && pending.test(i)) {
              if((unsigned)laneM>=boundM) pending.clear(i);
              else {
                a.resume=(PlaneResume)laneM;
                if(sm>0 ? laneM<nextM : laneM>nextM) nextM=laneM;
              }
            }
          }
          PROF(if(pending && (unsigned)nextM<boundM && abs(nextM-m)>1) prof.planesSkipped+=abs(nextM-m)-1);
          if(Jump) m=nextM; else m+=sm;
        }
      }
#if TRAVERSAL_PROFILE
      PROF(prof.traverseUs+=platformMicros()-traversalStart);
#endif
    }
    }
    if(cfg.show_crosshair) {
      if(py==VIEW_H/2) for(int x=-3;x<=3;++x) strip_buf[SCREEN_W/2+x]=0xffff;
      else if(abs(py-VIEW_H/2)<=3) strip_buf[SCREEN_W/2]=0xffff;
    }
#if TRAVERSAL_PROFILE
    const uint32_t lcdStart=platformMicros();
#endif
    for(unsigned w=0;w<(SCREEN_W+31)/32;++w) if(res_hole_lanes[w]) resAddHoles((unsigned)__builtin_popcount(res_hole_lanes[w]));
    renderPixels(0,py,SCREEN_W,1,strip_buf);
    PROF(prof.lcdUs+=platformMicros()-lcdStart);
    if(((py-start)&7)==0) { renderPixelsClose(); platformYield(); }
  }
  renderPixelsClose();
#if PLANE_CACHE_STATS
  if(sweep_diagnostics) platformLog("[Plane cache] hits=%lu misses=%lu\n", (unsigned long)hits, (unsigned long)misses);
#endif
}


#pragma once
// H-Sweep (V27): packets share the current Y slab and its boundary
// depth; independent X/Z crossing order per lane, Y > Z > X ties.
// Modern world accessors preserve binary/inline residents and unknown Fog.
// Reuse the AoS lane allocation (n/y are X/Z here; tm/tn are X/Z events).
// A tiny scanline-local occupancy slice cache avoids repeated ring lookup
// and directional mask gathers. No duplicated world/pool storage.
// All event times are nonnegative, d is positive and n is at most 8.
// Fast path avoids 64-bit multiply; extreme deltas use bounded uint32 adds.
static inline int32_t hsweepAdvance(int32_t t,int32_t d,int n) {
  if(!n)return t;
  if(n==1)return t>INT32_MAX-d?INT32_MAX:t+d;
  if(d<=0x0fffffff) {
    const int32_t inc=d*n;
    return t>INT32_MAX-inc?INT32_MAX:t+inc;
  }
  while(n--) {if(t>INT32_MAX-d)return INT32_MAX;t+=d;}
  return t;
}
static inline int hsweepRunCount(int32_t t,int32_t d,int32_t limit,int cap) {
  if(t==INT32_MAX || t>limit || cap<=0)return 0;
  const int32_t left=limit-t;
  if(cap==1 || left<d)return 1;
  // For ordinary rays d*(cap-1) fits int32; only partial runs need division.
  if(d<=0x0fffffff) {
    if(left>=d*(cap-1))return cap;
    int32_t rem=left;int n=1;
    if(rem>=(d<<2)){rem-=d<<2;n+=4;}
    if(rem>=(d<<1)){rem-=d<<1;n+=2;}
    if(rem>=d)++n;
    return n;
  }
  const int32_t n=1+left/d;
  return n<cap?n:cap;
}

// Each cached tile is an exact 8x8 horizontal occupancy slice at one Y.
// Device: eight row entries and 64 shared packet-start entries. Larger
// configurations are host research build options, never device options.
#if defined(ENGINE_BROWSER_LIMITS)
#ifndef HSWEEP_ROW_TILES
#define HSWEEP_ROW_TILES 8
#endif
#ifndef HSWEEP_EDGE_TILES
#define HSWEEP_EDGE_TILES 64
#endif
#ifndef HSWEEP_EDGE_BANKS
#define HSWEEP_EDGE_BANKS 1
#endif
#ifndef HSWEEP_FIRST_COLUMN_ONLY
#define HSWEEP_FIRST_COLUMN_ONLY 0
#endif
static constexpr unsigned HSWEEP_TILE_COUNT=HSWEEP_ROW_TILES;
static constexpr unsigned HS_HISTORY_COUNT=HSWEEP_EDGE_TILES;
static constexpr unsigned HS_HISTORY_BANKS=HSWEEP_EDGE_BANKS;
static uint8_t hsHostCacheMode=2; // 0 off, 1 row, 2 shared
#else
static constexpr unsigned HSWEEP_TILE_COUNT=8;
static constexpr unsigned HS_HISTORY_COUNT=64;
static constexpr unsigned HS_HISTORY_BANKS=1;
#endif
static_assert(HSWEEP_TILE_COUNT>=2 && !(HSWEEP_TILE_COUNT&(HSWEEP_TILE_COUNT-1)),"slice cache size must be a power of two");
static_assert(MAX_COLS_XZ<=256,"slice cache key uses byte XZ column coordinates");
struct HSTile {
  uint32_t key;
  const ChunkColumn *col;
  uint32_t rows[2];
};
static constexpr uint32_t HS_UNKNOWN=0x80000000U,HS_OCCUPIED=0x40000000U,HS_KEY=0x3fffffffU;
static inline unsigned hsGather4(uint32_t v,unsigned bit) {
  return (((v>>bit)&0x01010101U)*0x01020408U)>>24;
}
static inline unsigned hsRowMask(const HSTile &e,int z) {
  return (e.rows[z>>2]>>((z&3)*8))&255U;
}
static inline unsigned hsColMask(const HSTile &e,int x) {
  return hsGather4(e.rows[0],x)|(hsGather4(e.rows[1],x)<<4);
}
static_assert(__builtin_offsetof(SubChunk,vertical_mask)%4==0 && alignof(SubChunk)>=4,"aligned occupancy words");
static void __attribute__((noinline)) hsBuildTile(HSTile &e,uint32_t key,int cx,int cz,int y) {
  e.key=key;e.rows[0]=e.rows[1]=0;
  const auto &c=getRingColumn(cx,cz);
  e.col=&c;
  const int layer=y>>3,ly=y&7;
  if(layer>=active_sub_y || !chunkNonempty(c,layer)) {
    if(resColumnUnknown(c,layer))e.key|=HS_UNKNOWN;
    return;
  }
  if(!chunkInline(c,layer))resTouchSlot(chunkSlot(c,layer));
  if(!(chunkYMask(c,layer)&(1U<<ly)))return;
  e.key|=HS_OCCUPIED;
  if(chunkFlashRef(c,layer)) {
    for(int z=0;z<8;++z)for(int x=0;x<8;++x)
      e.rows[z>>2]|=uint32_t((chunkVertical(c,layer,x,z)>>ly)&1U)<<(8*(z&3)+x);
    return;
  }
  if(chunkInline(c,layer)){e.rows[0]=e.rows[1]=UINT32_MAX;return;}
  if(!chunkBinaryTag(c,layer)) {
    // The pool and vertical-mask offset are 4-byte aligned. GNU/Clang
    // may_alias word reads avoid unaligned loads and strict-alias violations.
    // All supported firmware, WASM and desktop targets are little-endian.
    using AliasWord=uint32_t __attribute__((may_alias));
    const auto *mask=reinterpret_cast<const AliasWord*>(chunkFull(c,layer).vertical_mask);
    for(int z=0;z<8;++z) {
      const uint32_t lo=mask[z*2],hi=mask[z*2+1];
      const unsigned row=hsGather4(lo,ly)|(hsGather4(hi,ly)<<4);
      e.rows[z>>2]|=row<<((z&3)*8);
    }
  } else {
    // Generic exact binary accessor also supports future binary layouts.
    const auto &record=chunkBinary(c,layer);
    for(int z=0;z<8;++z)for(int x=0;x<8;++x)
      e.rows[z>>2]|=uint32_t((binaryVertical(record,x,z)>>ly)&1U)<<(8*(z&3)+x);
  }
}

// The exact shared history retains no pointer or material. Record identity
// is checked against the current ring column and the affected slot is eagerly
// invalidated on allocation/store. A conservative slot bitmap makes unrelated
// streaming mutations O(1); there is no per-slot revision array on the device.
struct HSEdgeTile {
  uint32_t identity; // record and local-Y key plus HS_UNKNOWN/HS_OCCUPIED
  uint32_t rows[2];
};
static_assert(sizeof(HSEdgeTile)==12,"H-Sweep shared entry budget");
static constexpr uint32_t HS_RESIDENT_ID=0x10000000U,HS_INLINE_ID=0x20000000U;
// The persistent proof is keyed by the physical record, sibling tag and local
// Y, not by its window position. Confirm the current column's identity on
// every history lookup; a ring shift may move the same exact record.
#if defined(ENGINE_BROWSER_LIMITS)
#ifndef HSWEEP_EDGE_WAYS
#define HSWEEP_EDGE_WAYS 4
#endif
static constexpr unsigned HS_EDGE_WAYS=HSWEEP_EDGE_WAYS;
#else
static constexpr unsigned HS_EDGE_WAYS=4;
#endif
static_assert(HS_EDGE_WAYS>0 && !(HS_EDGE_WAYS&(HS_EDGE_WAYS-1)),"edge ways must be a power of two");
static constexpr unsigned HS_EDGE_SETS=HS_HISTORY_COUNT/HS_EDGE_WAYS;
static_assert(HS_HISTORY_COUNT%HS_EDGE_WAYS==0 && HS_EDGE_SETS>0 &&
              !(HS_EDGE_SETS&(HS_EDGE_SETS-1)),"edge cache sets must be a power of two");
static_assert(HS_HISTORY_BANKS==1 || HS_HISTORY_BANKS>=(SCREEN_W+15)/16,"one bank per packet");
static HSEdgeTile hsEdgeTiles[HS_HISTORY_BANKS][HS_EDGE_SETS][HS_EDGE_WAYS]={};
static uint8_t hsEdgeVictim[HS_HISTORY_BANKS][HS_EDGE_SETS]={};
static uint32_t hsTouchedSlots[(MAX_POOL_SLOTS+31)/32]={};
static bool hsHistoryUsed=false;
static uint8_t hsCanonicalSeen=0; // known air and unresolved proofs are singleton slices

static void hsInvalidateAll() {
  if(!hsHistoryUsed)return;
  memset(hsEdgeTiles,0,sizeof(hsEdgeTiles));
  memset(hsEdgeVictim,0,sizeof(hsEdgeVictim));
  memset(hsTouchedSlots,0,sizeof(hsTouchedSlots));hsCanonicalSeen=0;hsHistoryUsed=false;
}
static void __attribute__((noinline)) hsInvalidateSlot(PoolSlot slot) {
  if(slot>=MAX_POOL_SLOTS || !(hsTouchedSlots[slot>>5]&(1U<<(slot&31))))return;
  const uint32_t identity=HS_RESIDENT_ID|(uint32_t(slot)<<5);
  for(auto &bank:hsEdgeTiles)for(auto &set:bank)for(auto &entry:set)
    if((entry.identity&(HS_KEY&~31U))==identity)entry.identity=0;
  hsTouchedSlots[slot>>5]&=~(1U<<(slot&31));
}
#if defined(ENGINE_BROWSER_LIMITS)
static HSTile hsRowTiles[HSWEEP_TILE_COUNT];
static void hsSetHostCacheMode(unsigned mode) {
  if(mode<=2 && hsHostCacheMode!=mode){hsHostCacheMode=mode;hsInvalidateAll();}
}
#endif
static inline unsigned hsTileIndex(uint32_t key,unsigned count) {
  // Physical slot/half/Y identity: mix slot and slice bits cheaply.
  return ((key>>5)^key)&(count-1);
}
static inline uint32_t hsEdgeIdentity(const ChunkColumn &c,int layer) {
  if(layer>=active_sub_y)return 2; // known air above world
  if(!chunkNonempty(c,layer))return resColumnUnknown(c,layer)?1:2;
  return chunkInline(c,layer)?HS_INLINE_ID|(uint32_t(chunkSlot(c,layer))<<3):
    HS_RESIDENT_ID|(uint32_t(chunkSlot(c,layer))<<5)|(uint32_t(chunkBinaryTag(c,layer))<<3);
}
// Every packet's first ray checks the shared exact slice history. A resident
// hit re-resolves the live pointer, touches the slot, and keeps hole handling
// and the actual voxel/material access on the normal renderer path.
static bool __attribute__((noinline)) hsReuseEdge(HSTile &tile,uint32_t key,int cx,int cz,int y,unsigned packet=0) {
  const auto &c=getRingColumn(cx,cz);
  const int layer=y>>3;
  uint32_t identity=hsEdgeIdentity(c,layer);
  // Empty Y and inline masks are literally one metadata lookup; avoid the
  // shared-table lookup for those cheap proofs too.
  if((identity&(HS_RESIDENT_ID|HS_INLINE_ID)) &&
      !(chunkYMask(c,layer)&(1U<<(unsigned(y)&7U)))) {
    if(identity&HS_RESIDENT_ID)resTouchSlot(chunkSlot(c,layer));
    identity=2;
  }
  // The current column state is already a complete exact proof of air or
  // unknown. These two canonical entries do not need hashing, scanning a
  // set, or rebuilding 64 occupancy bits. They are still revalidated here.
  if(identity<=2){
    const uint8_t bit=uint8_t(1U<<identity);
    const bool reused=(hsCanonicalSeen&bit)!=0;
    hsCanonicalSeen|=bit;hsHistoryUsed=true;
    tile.key=key|(identity==1?HS_UNKNOWN:0U);tile.col=&c;tile.rows[0]=tile.rows[1]=0;
    return reused;
  }
  identity|=unsigned(y)&7U;
  const unsigned set=hsTileIndex(identity,HS_EDGE_SETS),bank=HS_HISTORY_BANKS==1?0:packet;
  auto &entries=hsEdgeTiles[bank][set];
  HSEdgeTile *replace=nullptr;
  for(auto &old:entries) {
    if(old.identity && (old.identity&HS_KEY)==identity) {
      tile.key=key|(old.identity&~HS_KEY);tile.rows[0]=old.rows[0];tile.rows[1]=old.rows[1];tile.col=&c;
      if(identity&HS_RESIDENT_ID)resTouchSlot(chunkSlot(c,layer));
      return true;
    }
    if(!old.identity&&!replace)replace=&old;
  }
  if(!replace){
    if(HS_EDGE_WAYS==1)replace=&entries[0];
    else {replace=&entries[hsEdgeVictim[bank][set]];hsEdgeVictim[bank][set]=(hsEdgeVictim[bank][set]+1)&(HS_EDGE_WAYS-1);}
  }
  hsBuildTile(tile,key,cx,cz,y);
  replace->identity=identity|(tile.key&~HS_KEY);replace->rows[0]=tile.rows[0];replace->rows[1]=tile.rows[1];hsHistoryUsed=true;
  if(identity&HS_RESIDENT_ID){const PoolSlot slot=chunkSlot(c,layer);hsTouchedSlots[slot>>5]|=1U<<(slot&31);}
  return false;
}

static void renderHorizontalSweep(int32_t ox,int32_t oy,int32_t oz,
    int32_t fx,int32_t fy,int32_t fz,int32_t rx,int32_t rz,
    int32_t ux,int32_t uy,int32_t uz) {
  constexpr int width=16;
  if(!plane_lanesAoS || plane_lane_capacityAoS!=width) {g_bench.render_failed=true;return;}
  auto *lanes=plane_lanesAoS;
  const int stride=cfg.interlaced_lcd?2:1,start=cfg.interlaced_lcd?(lcd_interlace_phase&1):0;
  const int budget=cfg.max_ray_steps;
  const unsigned bw=active_world_w,bd=active_world_d;
  const bool clouds=cloudsActive();
#if defined(ENGINE_BROWSER_LIMITS)
  auto &tiles=hsRowTiles;
#else
  HSTile tiles[HSWEEP_TILE_COUNT];
#endif
  auto first=[](int32_t o,int32_t d,int32_t delta)->int32_t {
    if(!d)return INT32_MAX;
    const int32_t frac=o&(FP_ONE-1);
    return int32_t((int64_t(d>0?FP_ONE-frac:frac)*delta)>>FP_SHIFT);
  };
  for(int py=renderRowStart(start,stride);py<render_row_hi;py+=stride) {
    for(auto &e:tiles)e.key=UINT32_MAX;
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy,bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    const int sy=dy<0?-1:1;
    const int ylo=dy<0?render_ylo:0;
    const int yhi=dy>0?render_yhi:((oy>>FP_SHIFT)>=active_world_h?(oy>>FP_SHIFT):active_world_h-1);
    const int32_t ddy=sweepDelta(dy),firstY=first(oy,dy,ddy);
    const uint16_t sky=renderSky(dy);
    const int32_t cloudT=clouds&&ddy!=0x3fffffff?cloudRayT(oy,dy,(uint32_t)ddy,20):0;
    if(cloudT)cloudSkyRow(strip_buf,SCREEN_W,sky,cloudT,dy,ox,oz,bx,bz,rx,rz);
    else for(int x=0;x<SCREEN_W;++x)strip_buf[x]=sky;
    PROF(++prof.rows);
    const int eyeY=oy>>FP_SHIFT;
    if((unsigned)(eyeY-ylo)<=(unsigned)(yhi-ylo)) {
      for(int base=0;base<SCREEN_W;base+=width) {
        const int count=SCREEN_W-base<width?SCREEN_W-base:width;
        uint32_t pending=(1U<<count)-1,holes=0;
        PROF(prof.rays+=count);
        for(int i=0;i<count;++i) {
          auto &a=lanes[i];const int32_t dx=bx+(base+i)*rx,dz=bz+(base+i)*rz;
          a.dm=sweepDelta(dx);a.dn=sweepDelta(dz);
          a.tm=first(ox,dx,a.dm);a.tn=first(oz,dz,a.dn);
          a.n=ox>>FP_SHIFT;a.y=oz>>FP_SHIFT;a.steps=0;a.axis=0;a.t=0;
          LAB_NATIVE_SELECT(base+i,py);LAB_NATIVE_STEPS(0);
        }
        int y=eyeY;int32_t ty=firstY;
        while(pending && (unsigned)(y-ylo)<=(unsigned)(yhi-ylo)) {
          uint32_t todo=pending;
          while(todo) {
            const int i=__builtin_ctz(todo);const uint32_t bit=1U<<i;todo&=todo-1;
            auto &a=lanes[i];
            const int32_t dx=bx+(base+i)*rx,dz=bz+(base+i)*rz;
            const int sx=dx<0?-1:1,sz=dz<0?-1:1;
            LAB_NATIVE_SELECT(base+i,py);
            while(a.steps<budget && (unsigned)a.n<bw && (unsigned)a.y<bd) {
              const int x=a.n,z=a.y,lx=x&7,lz=z&7,ly=y&7,layer=y>>3;
              const bool alongX=a.tm<a.tn;
              const int pos=alongX?lx:lz,dir=alongX?sx:sz;
              int emptySize=0,run=1;
              uint8_t block=0;
              PROF(++prof.visits);
              const unsigned cx=unsigned(x)>>3,cz=unsigned(z)>>3;
              const uint32_t key=(uint32_t(y)<<16)|(cz<<8)|cx;
              // The original eight-entry hash wins for the small table;
              // multiplicative high bits are useful for larger host probes.
              auto &tile=tiles[HSWEEP_TILE_COUNT<=64?
                (cx+3U*cz+5U*unsigned(y))&(HSWEEP_TILE_COUNT-1):
                (key*0x9e3779b1U)>>(32-__builtin_ctz(HSWEEP_TILE_COUNT))];
#if defined(ENGINE_BROWSER_LIMITS)
              const bool rowEnabled=hsHostCacheMode!=0;
              const bool useHistory=hsHostCacheMode==2 &&
                (HSWEEP_FIRST_COLUMN_ONLY?base+i==0:i==0);
#else
              constexpr bool rowEnabled=true;
              const bool useHistory=i==0;
#endif
              if(!rowEnabled || (tile.key&HS_KEY)!=key) {
                bool reused=false;
                if(useHistory)reused=hsReuseEdge(tile,key,cx,cz,y,unsigned(base)/width);
                else hsBuildTile(tile,key,cx,cz,y);
                if(reused){LAB_COUNT(8);PROF(++prof.cacheHits);}
                else {
                  LAB_COUNT(3);PROF(++prof.cacheMisses);
                  if(sweep_diagnostics)++sweep_stats.chunk_tests;
                }
              } else {LAB_COUNT(8);PROF(++prof.cacheHits);}
              if(tile.key&HS_UNKNOWN) {
                if(!(holes&bit)) {holes|=bit;resNoteFirstUnknown(cx,cz,layer);}
                if(unknown_fog) {pending&=~bit;break;}
                emptySize=8;
              } else if(!(tile.key&HS_OCCUPIED)) {
                emptySize=8;LAB_COUNT(9);PROF(++prof.emptyReuse);
              } else {
                const unsigned row=hsRowMask(tile,lz);
                LAB_COUNT(0);LAB_COUNT(4);
                if(row&(1U<<lx)) {
                  LAB_COUNT(5);block=chunkVoxel(*tile.col,layer,lx,ly,lz);
                } else {
                  // Exact directional run across this Y slice. 4x4/2x2
                  // square rejection is redundant when the entire line is known.
                  const unsigned occ=alongX?row:hsColMask(tile,lx);
                  const unsigned ahead=occ&(dir>0?(0xffU<<(pos+1)):((1U<<pos)-1));
                  const int target=ahead?(dir>0?__builtin_ctz(ahead):31-__builtin_clz(ahead)):(dir>0?8:-1);
                  run=dir>0?target-pos:pos-target;
                }
                if(sweep_diagnostics)++sweep_stats.fine_cells;
              }
              if(block) {
                const int axis=a.axis;
                const bool glass=block==BLOCK_GLASS && g_output.render_style==RS_TEXTURE;
                const int sign=axis==0?sx:axis==1?sy:sz;
                if(!glass || !glassFaceHidden(x,y,z,axis,sign,a.steps==0)) {
                  const int32_t px=ox+int32_t((int64_t(a.t)*dx)>>16);
                  const int32_t pz=oz+int32_t((int64_t(a.t)*dz)>>16);
                  const int32_t yy=oy+int32_t((int64_t(a.t)*dy)>>16);
                  const int32_t u=axis==0?pz:px,v=axis==1?pz:yy;
                  const int tu=(u>>(FP_SHIFT-4))&15,tv=15-((v>>(FP_SHIFT-4))&15);
                  const uint8_t pal=texelRead(block,axis==1&&dy<0,(tv<<4)|tu);
                  if(!glass || pal!=GLASS_PANE_PAL) {
                    LAB_NATIVE_HIT(base+i,py,block,axis,dy,a.t,u,v,dx,dz);
                    PROF(++prof.hits);
                    strip_buf[base+i]=sweepShadePal(block,pal,axis,dy,a.t,tu,tv,cfg.fog_enabled);
                    pending&=~bit;break;
                  }
                }
              }
              if(a.tm>=ty && a.tn>=ty) {
                if(ty==INT32_MAX) {pending&=~bit;break;}
                a.t=ty;a.axis=1;++a.steps;PROF(++prof.iterativeEvents);break;
              }
              if(emptySize==8) {
                // Skip a known-empty square until the first square or Y-slab
                // exit, accounting for both axes and the exact DDA tie order.
                // Unknown Air is also empty for rendering, but its hole was
                // recorded before entering this path. Never jump across Y.
                const int nx=sx>0?8-lx:lx+1,nz=sz>0?8-lz:lz+1;
                const int32_t ex=hsweepAdvance(a.tm,a.dm,nx-1),ez=hsweepAdvance(a.tn,a.dn,nz-1);
                const int axis=ty<=ex&&ty<=ez?1:ex<ez?0:2;
                const int32_t end=axis==1?ty:axis==0?ex:ez;
                if(end!=INT32_MAX) {
                  const int cxn=axis==0?nx:hsweepRunCount(a.tm,a.dm,end-1,nx);
                  const int czn=axis==2?nz:hsweepRunCount(a.tn,a.dn,end-(axis==1),nz);
                  const int cy=axis==1;
                  const int crossed=cxn+czn+cy;
                  if(crossed<=budget-a.steps) {
                    a.n+=sx*cxn;a.y+=sz*czn;
                    a.tm=hsweepAdvance(a.tm,a.dm,cxn);a.tn=hsweepAdvance(a.tn,a.dn,czn);
                    a.t=end;a.axis=axis;a.steps+=crossed;
                    PROF(prof.batchedEvents+=crossed;prof.iterativeEvents+=crossed);
                    if(crossed>1){LAB_COUNT(7);if(sweep_diagnostics)sweep_stats.skipped_cells+=crossed-1;}
                    if(cy)break;
                    continue;
                  }
                }
              }
              if(emptySize) {
                const int local=pos&(emptySize-1);
                run=dir>0?emptySize-local:local+1;
              }
              const int cap=run<budget-a.steps?run:budget-a.steps;
              const int32_t limit=alongX?(a.tn<ty?a.tn:ty)-1:(a.tm<ty?a.tm:ty-1);
              const int32_t event=alongX?a.tm:a.tn,delta=alongX?a.dm:a.dn;
              const int n=hsweepRunCount(event,delta,limit,cap);
              if(!n) {pending&=~bit;break;}
              a.t=hsweepAdvance(event,delta,n-1);
              if(alongX) {a.tm=hsweepAdvance(event,delta,n);a.n+=sx*n;a.axis=0;}
              else {a.tn=hsweepAdvance(event,delta,n);a.y+=sz*n;a.axis=2;}
              a.steps+=n;PROF(prof.iterativeEvents+=n);
              if(n>1) {LAB_COUNT(7);if(sweep_diagnostics)sweep_stats.skipped_cells+=n-1;}
            }
            LAB_NATIVE_STEPS(a.steps);
            if(a.steps>=budget || (unsigned)a.n>=bw || (unsigned)a.y>=bd)pending&=~bit;
          }
          y+=sy;ty=hsweepAdvance(ty,ddy,1);
        }
        if(holes)resAddHoles(__builtin_popcount(holes));
      }
    } else {PROF(++prof.rejectedRows);}
    if(cfg.show_crosshair) {
      if(py==VIEW_H/2)for(int x=-3;x<=3;++x)strip_buf[SCREEN_W/2+x]=0xffff;
      else if(abs(py-VIEW_H/2)<=3)strip_buf[SCREEN_W/2]=0xffff;
    }
    renderPixels(0,py,SCREEN_W,1,strip_buf);
    if(((py-start)&7)==0) {renderPixelsClose();platformYield();}
  }
  renderPixelsClose();
}

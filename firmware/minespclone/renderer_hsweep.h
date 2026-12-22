#pragma once
// H-Sweep (V27): packets share the current Y slab and its boundary
// depth; independent X/Z crossing order per lane, Y > Z > X ties.
// Modern world accessors preserve binary/inline residents and unknown Fog.
// Reuse the AoS lane allocation (n/y are X/Z here; tm/tn are X/Z events).
// No duplicated directional-mask storage or direct display-register writes.
static int32_t hsweepAdvance(int32_t t,int32_t d,int n) {
  const int64_t v=int64_t(t)+int64_t(d)*n;
  return v>=INT32_MAX?INT32_MAX:int32_t(v);
}
static int hsweepRunCount(int32_t t,int32_t d,int32_t limit,int cap) {
  if(t==INT32_MAX || t>limit || cap<=0)return 0;
  if(cap==1)return 1;
  const int32_t n=1+(limit-t)/d;
  return n<cap?n:cap;
}

static void renderHorizontalSweep(int32_t ox,int32_t oy,int32_t oz,
    int32_t fx,int32_t fy,int32_t fz,int32_t rx,int32_t rz,
    int32_t ux,int32_t uy,int32_t uz) {
  constexpr int width=16;
  if(!plane_lanesAoS || plane_lane_capacityAoS!=width) {bench_render_failed=true;return;}
  auto *lanes=plane_lanesAoS;
  const int stride=cfg.interlaced_lcd?2:1,start=cfg.interlaced_lcd?(lcd_interlace_phase&1):0;
  const int budget=cfg.max_ray_steps;
  const unsigned bw=active_world_w,bd=active_world_d;
  const bool clouds=cloudsActive();
  auto first=[](int32_t o,int32_t d,int32_t delta)->int32_t {
    if(!d)return INT32_MAX;
    const int32_t frac=o&(FP_ONE-1);
    return int32_t((int64_t(d>0?FP_ONE-frac:frac)*delta)>>FP_SHIFT);
  };
  for(int py=renderRowStart(start,stride);py<render_row_hi;py+=stride) {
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
        PoolSlot lastSlot=INVALID_SLOT;
        while(pending && (unsigned)(y-ylo)<=(unsigned)(yhi-ylo)) {
          // A slab-local proven-empty aligned XZ square can be shared
          // across packet lanes; the proof never crosses a Y boundary.
          int ex=-1,ez=-1,es=0;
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
              if(es && (x&~(es-1))==ex && (z&~(es-1))==ez) {
                emptySize=es;PROF(++prof.emptyReuse);
              } else {
                const auto &col=getRingColumn(x>>3,z>>3);
                LAB_COUNT(3);
                const bool resident=layer<active_sub_y && (col.nonempty_mask&(1U<<layer));
                if(!resident) {
                  const bool unknown=resColumnUnknown(col,layer);
                  if(unknown) {
                    if(!(holes&bit)) {holes|=bit;resNoteFirstUnknown(x>>3,z>>3,layer);}
                    if(unknown_fog) {pending&=~bit;break;}
                    // Unknown Air may be traversed, but don't cache its proof:
                    // every lane must record its own first missing region.
                    emptySize=8;
                  } else emptySize=es=8;
                } else {
                  if(!chunkInline(col,layer) && col.slot_idx[layer]!=lastSlot) {
                    lastSlot=col.slot_idx[layer];resTouchSlot(lastSlot);
                  }
                  for(int size=8;size>=2;size>>=1) {
                    if(size!=8) {LAB_COUNT(size==4?2:1);LAB_COUNT(4);}
                    if(sweep_diagnostics)++sweep_stats.chunk_tests;
                    if(!(chunkCoarse(col,layer,size,lx,lz)&(1U<<ly))) {
                      emptySize=es=size;
                      if(sweep_diagnostics)++sweep_stats.chunk_rejects;
                      break;
                    }
                  }
                  if(!emptySize) {
                    LAB_COUNT(0);LAB_COUNT(4);
                    if(chunkVertical(col,layer,lx,lz)&(1U<<ly)) {LAB_COUNT(5);block=chunkVoxel(col,layer,lx,ly,lz);}
                    else {
                      // Gather just the requested X or Z line from the
                      // existing vertical masks, no extra pool bytes.
                      unsigned occ=0;
                      for(int k=0;k<8;++k)occ|=((chunkVertical(col,layer,alongX?k:lx,alongX?lz:k)>>ly)&1U)<<k;
                      const unsigned ahead=occ & (dir>0?(0xffU<<(pos+1)):((1U<<pos)-1));
                      const int target=ahead?(dir>0?__builtin_ctz(ahead):31-__builtin_clz(ahead)):(dir>0?8:-1);
                      run=dir>0?target-pos:pos-target;
                    }
                    if(sweep_diagnostics)++sweep_stats.fine_cells;
                  }
                }
                if(es) { // Update alignment only when this cell supplied a proof.
                  if(emptySize==es && !(layer<active_sub_y && resColumnUnknown(col,layer)))
                    {ex=x&~(es-1);ez=z&~(es-1);}
                }
              }
              if(block) {
                const int axis=a.axis;
                const bool glass=block==BLOCK_GLASS && render_style==RS_TEXTURE;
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

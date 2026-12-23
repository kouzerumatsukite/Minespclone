#pragma once
// #137 experimental build only. Unknown is deliberately open for the
// certificate even with rendering Fog: crosshair rays may cross unknown.
#if MINESPCLONE_VISIBILITY_LIVE
static bool vis_requested=false;  // Set before allocating a new window.
static bool vis_enabled=false;    // Enable only after authoritative world start.
static uint8_t *vis_meta=nullptr; // 0x80 approximate + bits 0..5 modified faces.
static uint8_t vis_restore_limit=2;
static constexpr unsigned VIS_QUEUE_CAP=16,VIS_CHECK_CAP=96;
enum VisReason:uint8_t { VIS_APPROACH,VIS_SHIFT,VIS_EVICT,VIS_EDIT,VIS_SELECT,VIS_N_REASON };
struct VisCoord { int32_t x,z;int sy; };
static inline bool visEq(VisCoord a,VisCoord b){return a.x==b.x&&a.z==b.z&&a.sy==b.sy;}
struct VisPending { int32_t x,z;uint32_t first,last;uint8_t sy,mask; };
struct VisEvent { int32_t x,z;uint16_t cursor;uint8_t variant;bool active;uint32_t seen; };
struct VisStats {
  uint32_t frame,checks,reads,restores,failRead,failAlloc,classified,approxLoads,canceled,peakQueue,maxWait,overruns,blocked,pressureEvicts,loadAttempts;
  unsigned stepChecks,stepReads,stepRestores,stepWork,peakChecks,peakReads,peakRestores,peakWork;
};
static VisPending vis_queue[VIS_QUEUE_CAP]={};
static VisEvent vis_events[VIS_N_REASON]={};
static VisStats vis_stats={};
static bool vis_frame=false,vis_in_shift=false,vis_need_space=false,vis_unload_deferred=false;
static bool vis_budget_control=false; // benchmark control: cap exact acquisition attempts too
static unsigned vis_approx_count=0;
static unsigned vis_allowance=4;
static uint32_t vis_started=0,vis_budget_us=0;
static const int8_t vis_dirs[6][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
static bool visLive(){return vis_enabled&&vis_meta;}
static bool visBudgeted(){return visLive()||vis_budget_control;}
static bool visInside(int cx,int sy,int cz){return (unsigned)cx<(unsigned)active_cols_xz&&(unsigned)cz<(unsigned)active_cols_xz&&(unsigned)sy<(unsigned)active_sub_y;}
static VisCoord visGlobal(int cx,int sy,int cz){return {(stream_offset_x>>3)+cx,(stream_offset_z>>3)+cz,sy};}
static bool visResolve(VisCoord k,int &cx,int &cz){cx=k.x-(stream_offset_x>>3);cz=k.z-(stream_offset_z>>3);return visInside(cx,k.sy,cz);}
static uint8_t &visMark(ChunkColumn&c,int sy){return vis_meta[(size_t)(&c-world_cols)*MAX_SUB_Y+sy];}
static bool visApprox(int cx,int sy,int cz){return visLive()&&visInside(cx,sy,cz)&&(visMark(getRingColumn(cx,cz),sy)&128);}
static bool visApproxCol(const ChunkColumn&c,int sy){return visLive()&&(vis_meta[(size_t)(&c-world_cols)*MAX_SUB_Y+sy]&128);}
static unsigned visQueueCount(){unsigned n=0;for(auto&e:vis_queue)n+=!!e.mask;return n;}
static void visCancel(VisReason r){
  uint8_t bit=1U<<r;for(auto&e:vis_queue)if(e.mask&bit){e.mask&=~bit;if(!e.mask)++vis_stats.canceled;}
  vis_events[r]={};if(!visQueueCount())vis_need_space=false;
}
static void visForget(VisCoord k){
  for(auto&e:vis_queue)if(e.mask&&e.x==k.x&&e.z==k.z&&e.sy==k.sy){e.mask=0;++vis_stats.canceled;}
}
static void visReset(){
  memset(vis_events,0,sizeof vis_events);memset(vis_queue,0,sizeof vis_queue);
  vis_frame=false;vis_need_space=false;vis_in_shift=false;vis_approx_count=0;
}
static void visBeginFrame(unsigned allowance,uint32_t us=0){
  if(!visBudgeted())return;
  ++vis_stats.frame;vis_stats.stepChecks=vis_stats.stepReads=vis_stats.stepRestores=vis_stats.stepWork=0;
  vis_frame=true;vis_allowance=allowance;vis_started=platformMicros();vis_budget_us=us;
}
static void visEndFrame(){
  if(!visBudgeted()||!vis_frame)return;
  for(int i=0;i<VIS_N_REASON;++i)if(vis_events[i].active&&vis_events[i].seen!=vis_stats.frame)visCancel((VisReason)i);
  if(!visQueueCount())vis_need_space=false;
  vis_stats.peakChecks=vis_stats.stepChecks>vis_stats.peakChecks?vis_stats.stepChecks:vis_stats.peakChecks;
  vis_stats.peakReads=vis_stats.stepReads>vis_stats.peakReads?vis_stats.stepReads:vis_stats.peakReads;
  vis_stats.peakRestores=vis_stats.stepRestores>vis_stats.peakRestores?vis_stats.stepRestores:vis_stats.peakRestores;
  vis_stats.peakWork=vis_stats.stepWork>vis_stats.peakWork?vis_stats.stepWork:vis_stats.peakWork;
  if(vis_budget_us&&platformMicros()-vis_started>vis_budget_us)++vis_stats.overruns;
  vis_frame=false;
}
static bool visWorkAvailable(){
  return vis_frame&&vis_stats.stepWork<vis_allowance&&
    (!vis_stats.stepWork||!vis_budget_us||platformMicros()-vis_started<vis_budget_us);
}
static bool visChargeLoad(){
  if(!visBudgeted()||!vis_frame)return true;
  if(!visWorkAvailable())return false;
  ++vis_stats.stepWork;++vis_stats.loadAttempts;return true;
}
static bool visPendingFor(VisReason r){for(auto&e:vis_queue)if(e.mask&(1U<<r))return true;return false;}
static bool visEnqueue(VisCoord k,VisReason r){
  VisPending *free=nullptr;
  for(auto&e:vis_queue){
    if(e.mask&&e.x==k.x&&e.z==k.z&&e.sy==k.sy){e.mask|=1U<<r;return true;}
    if(!e.mask&&!free)free=&e;
  }
  if(!free)return false;
  *free={k.x,k.z,vis_stats.frame,UINT32_MAX,(uint8_t)k.sy,(uint8_t)(1U<<r)};
  unsigned n=visQueueCount();if(n>vis_stats.peakQueue)vis_stats.peakQueue=n;return true;
}
static inline bool visOpaque(uint8_t b){return b!=BLOCK_AIR&&b!=BLOCK_GLASS&&b!=BLOCK_WATER;}
static inline bool visProtected(uint8_t b){return !visOpaque(b)||b==BLOCK_BEDROCK;}
static int visCost(const uint8_t*raw){
  uint8_t ref,pal[4]={};
  if(world_inline_pool_enabled&&inlineSlabFind(raw,ref))return 0;
  const int k=rawKinds(raw,pal);return world_binary_pool_enabled&&k<=2?1:k<=4?2:3;
}
static bool visNear(int cx,int cz){int px=(int)floorf(player.x)>>3,pz=(int)floorf(player.z)>>3;return abs(cx-px)<=1&&abs(cz-pz)<=1;}
static uint8_t visVoxelRaw(const uint8_t*raw,int x,int y,int z){return rawVoxelAt(raw,(y*8+z)*8+x);}
static void visSetRaw(uint8_t*raw,int i,uint8_t b){unsigned sh=(i&1)*4;raw[i>>1]=(uint8_t)((raw[i>>1]&~(15U<<sh))|(b<<sh));}
// Candidate calculation only at genuine load commit; no oracle/cache or
// per-frame scan. Unknown interior and top/bottom are open; only outward XZ
// faces may close while the camera is inside this window.
static bool visTake(ChunkColumn&c,int cx,int sy,int cz,const uint8_t*raw,bool reconstructible,int reserve){
  if(!visLive())return chunkTakeRecord(c,sy,raw,reserve);
  visMark(c,sy)=0;
  bool event=false;for(auto&e:vis_events)event|=e.active;
  if(!reconstructible||event||visNear(cx,cz)||!visInside((int)floorf(player.x)>>3,sy,(int)floorf(player.z)>>3)||visCost(raw)==0)
    return chunkTakeRecord(c,sy,raw,reserve);
  ++vis_stats.classified;
  uint8_t hidden[64]={};unsigned ids=0;
  for(int y=0;y<8;++y)for(int z=0;z<8;++z)for(int x=0;x<8;++x){
    int i=(y*8+z)*8+x;uint8_t b=visVoxelRaw(raw,x,y,z);bool covered=!visProtected(b);
    for(int d=0;covered&&d<6;++d){
      int a=x+vis_dirs[d][0],h=y+vis_dirs[d][1],t=z+vis_dirs[d][2];
      if((unsigned)a<8&&(unsigned)h<8&&(unsigned)t<8){covered=visOpaque(visVoxelRaw(raw,a,h,t));continue;}
      int nc=cx+vis_dirs[d][0],ny=sy+vis_dirs[d][1],nz=cz+vis_dirs[d][2];
      if((unsigned)ny>=(unsigned)active_sub_y){covered=false;continue;}
      if(!visInside(nc,ny,nz))continue; // closed horizontal edge
      auto&n=getRingColumn(nc,nz);
      covered=chunkSubChunkResidency(n,ny)==SUBCHUNK_RESIDENT_DATA&&
        (n.nonempty_mask&(1U<<ny))&&visOpaque(chunkVoxel(n,ny,a&7,h&7,t&7));
    }
    if(covered)hidden[i>>3]|=1U<<(i&7);else ids|=1U<<b;
  }
  if(__builtin_popcount(ids)<=2){
    uint8_t fill=0;
    for(int id=1;id<BLOCK_COUNT;++id)if((ids&(1U<<id))&&!visProtected(id)){fill=(uint8_t)id;break;}
    if(!fill&&__builtin_popcount(ids)<2)fill=BLOCK_STONE;
    if(fill){
      uint8_t trial[256];memcpy(trial,raw,256);uint8_t mask=0;
      for(int i=0;i<512;++i)if((hidden[i>>3]&(1U<<(i&7)))&&rawVoxelAt(raw,i)!=fill){
        visSetRaw(trial,i,fill);int x=i&7,y=i>>6,z=(i>>3)&7;
        mask|=128|(x==0?1:0)|(x==7?2:0)|(y==0?4:0)|(y==7?8:0)|(z==0?16:0)|(z==7?32:0);
      }
      if(mask&&visCost(trial)<visCost(raw)&&chunkTakeRecord(c,sy,trial,reserve)){
        visMark(c,sy)=mask;++vis_approx_count;++vis_stats.approxLoads;return true;
      }
    }
  }
  return chunkTakeRecord(c,sy,raw,reserve);
}
// Defined after storage.h, before the runtime loading/eviction paths.
static bool visRestore(VisCoord k,int reserve);
static void visService(VisReason r){
  if(!visLive()||!vis_frame)return;
  for(auto&e:vis_queue){
    if(!(e.mask&(1U<<r))||e.last==vis_stats.frame)continue;
    int cx,cz;VisCoord k{e.x,e.z,e.sy};
    if(!visResolve(k,cx,cz)||!visApprox(cx,k.sy,cz)){e.mask=0;++vis_stats.canceled;continue;}
    if(vis_stats.stepReads>=vis_restore_limit||!visWorkAvailable())break;
    const uint32_t wait=vis_stats.frame-e.first;
    e.last=vis_stats.frame;++vis_stats.stepReads;++vis_stats.stepWork;++vis_stats.reads;
    if(visRestore(k,r==VIS_EDIT?0:RESERVED_EDIT_SLOTS)){
      e.mask=0;++vis_stats.restores;++vis_stats.stepRestores;
      if(wait>vis_stats.maxWait)vis_stats.maxWait=wait;
    }
  }
}
// Each event has a persistent bounded cursor. No restore is serviced solely
// because an old request exists: the same event must be attempted again.
template<class At> static bool visGate(VisReason reason,int32_t x,int32_t z,uint8_t variant,unsigned count,At at){
  if(!visLive()||!vis_approx_count){visCancel(reason);return true;}
  if(!vis_frame)return false;
  auto&e=vis_events[reason];
  if(!e.active||e.x!=x||e.z!=z||e.variant!=variant){visCancel(reason);e={x,z,0,variant,true,vis_stats.frame};}
  e.seen=vis_stats.frame;visService(reason);
  while(e.cursor<count&&vis_stats.stepChecks<VIS_CHECK_CAP){
    VisCoord target={};uint8_t faces=0;
    if(at(e.cursor,target,faces)){
      ++vis_stats.stepChecks;++vis_stats.checks;
      int cx,cz;
      if(visResolve(target,cx,cz)&&visApprox(cx,target.sy,cz)&&
          (!faces||(visMark(getRingColumn(cx,cz),target.sy)&faces))){
        if(!visEnqueue(target,reason))break;
      }
    }
    ++e.cursor;
  }
  visService(reason);
  if(e.cursor==count&&!visPendingFor(reason)){visCancel(reason);return true;}
  ++vis_stats.blocked;return false;
}
static bool visApproach(int cx,int cz,int oldCx,int oldCz){
  if(!visLive())return true;
  if(!visInside(cx,0,cz))return false;
  auto center=visGlobal(cx,0,cz);
  return visGate(VIS_APPROACH,center.x,center.z,0,9*active_sub_y,[&](unsigned i,VisCoord&k,uint8_t&){
    const int nx=cx+int(i/active_sub_y%3)-1,nz=cz+int(i/active_sub_y/3)-1;
    // The overlap of the old and prospective 3x3 protected rings is
    // already exact. Only scan the newly entered strip(s).
    if(abs(nx-oldCx)<=1&&abs(nz-oldCz)<=1)return false;
    k=visGlobal(nx,i%active_sub_y,nz);return true;});
}
static bool visShift(int dx,int dz){
  if(!visLive())return true;if(abs(dx)+abs(dz)!=1)return false;
  uint8_t face=dx<0?0:dx>0?1:dz<0?4:5;
  return visGate(VIS_SHIFT,stream_offset_x>>3,stream_offset_z>>3,face,active_cols_xz*active_sub_y,[&](unsigned i,VisCoord&k,uint8_t&faces){
    int row=i/active_sub_y,cx=dx?(dx>0?active_cols_xz-1:0):row,cz=dz?(dz>0?active_cols_xz-1:0):row;
    k=visGlobal(cx,i%active_sub_y,cz);faces=1U<<face;return true;});
}
static bool visUnload(int cx,int sy,int cz){
  if(!visLive()||vis_in_shift||!visInside(cx,sy,cz))return true;
  if(!(getRingColumn(cx,cz).nonempty_mask&(1U<<sy)))return true;
  auto base=visGlobal(cx,sy,cz);
  return visGate(VIS_EVICT,base.x,base.z,sy,6,[&](unsigned i,VisCoord&k,uint8_t&faces){
    k={base.x+vis_dirs[i][0],base.z+vis_dirs[i][2],sy+vis_dirs[i][1]};faces=1U<<(i^1);return true;});
}
static bool visMaterial(int cx,int sy,int cz,bool edit=false){
  if(!visLive()||!visApprox(cx,sy,cz))return true;
  auto k=visGlobal(cx,sy,cz);
  return visGate(edit?VIS_EDIT:VIS_SELECT,k.x,k.z,(uint8_t)(sy|0x80),1,[&](unsigned,VisCoord&out,uint8_t&){out=k;return true;});
}
static bool visEdit(int x,int y,int z,uint8_t id){
  if(!visLive())return true;
  auto k=visGlobal(x>>3,y>>3,z>>3);
  // Event identity includes exact local voxel and new opacity; the cursor is
  // reusable only for the same attempted edit, not a subsequent block.
  const uint8_t variant=(uint8_t)((y&31)|(!visOpaque(id)?32:0));
  const int32_t gx=(stream_offset_x+x),gz=(stream_offset_z+z);
  return visGate(VIS_EDIT,gx,gz,variant,7,[&](unsigned i,VisCoord&out,uint8_t&faces){
    if(!i){out=k;return true;}--i;if(visOpaque(id))return false;
    int a=x&7,b=y&7,c=z&7;
    if((i==0&&a!=0)||(i==1&&a!=7)||(i==2&&b!=0)||(i==3&&b!=7)||(i==4&&c!=0)||(i==5&&c!=7))return false;
    out={k.x+vis_dirs[i][0],k.z+vis_dirs[i][2],k.sy+vis_dirs[i][1]};faces=1U<<(i^1);return true;});
}
#endif

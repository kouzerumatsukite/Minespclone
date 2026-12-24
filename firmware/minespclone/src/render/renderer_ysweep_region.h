#pragma once
// Research-only region proof tier. No flash I/O, no persistent proof, no
// assumption that an unloaded subchunk is air. Include in renderer.h after
// sweepAdvance; ordinary Y-Sweep is compiled identically when flag is absent.
struct YSweepRegionStats {
  uint32_t lookups=0, proofs=0, jumps=0, cells=0, touches=0;
  uint32_t tableBytes=0, heapBytes=0;
};
static bool ysweep_region_enabled=false;
static YSweepRegionStats ysweep_region_stats={};
struct YSweepRegionTable {
  uint8_t* cells=nullptr;
  int firstX=0,firstZ=0,width=0,depth=0;
  int32_t ox=0,oz=0;
  int cols=0,layers=0,ringX=0,ringZ=0;
  const ChunkColumn* window=nullptr;
  uint32_t revision=0;
  enum { hasData=16 };
  uint8_t prove(int x,int z){
    ++ysweep_region_stats.proofs;
    int cx=(firstX>>3)+4*x,cz=(firstZ>>3)+4*z;
    const unsigned banks=unsigned(active_sub_y)/4;
    const uint8_t empty=uint8_t(SUBCHUNK_RESIDENT_EMPTY*0x55U);
    uint8_t mask=uint8_t((1U<<banks)-1);
    for(int dz=0;dz<4;++dz)for(int dx=0;dx<4;++dx){
      const ChunkColumn& c=getRingColumn(cx+dx,cz+dz);
      for(unsigned b=0;b<banks;++b){
        const auto& col=(&c)[b];
        if(col.nonempty_mask)mask|=hasData;
        if(col.nonempty_mask||col.residency!=empty)mask&=uint8_t(~(1U<<b));
      }
    }
    return mask;
  }
  void fill(){
    bool any=false;revision=ysweep_region_revision;
    for(int z=0;z<depth;++z)for(int x=0;x<width;++x){
      uint8_t mask=prove(x,z);cells[z*width+x]=mask;
      any|=bool(mask&15U);
    }
    // Counterexample-heavy scenes take the ordinary inner loop.
    if(!any)end();
  }
  void begin(){
    if(!ysweep_region_enabled)return;
    firstX=int((0U-uint32_t(stream_offset_x))&31);
    firstZ=int((0U-uint32_t(stream_offset_z))&31);
    width=(active_world_w-firstX)/32;depth=(active_world_d-firstZ)/32;
    if(width<=0||depth<=0)return;
    size_t count=size_t(width)*depth;
    const uint32_t before=worldFreeHeap();
    if(before<EMERGENCY_FREE_HEAP_BYTES+count+16U)return;
    cells=static_cast<uint8_t*>(malloc(count));if(!cells)return;
    ysweep_region_stats.tableBytes=count;
    const uint32_t after=worldFreeHeap();
    ysweep_region_stats.heapBytes=before>=after?before-after:0;
    ox=stream_offset_x;oz=stream_offset_z;cols=active_cols_xz;layers=active_sub_y;
    ringX=ring_origin_cx;ringZ=ring_origin_cz;window=world_cols;
    fill();
  }
  bool afterYield(){
    if(!cells)return false;
    if(ox!=stream_offset_x||oz!=stream_offset_z||cols!=active_cols_xz||layers!=active_sub_y||
       ringX!=ring_origin_cx||ringZ!=ring_origin_cz||window!=world_cols){end();return true;}
    if(revision!=ysweep_region_revision){fill();return true;}
    return false;
  }
  void end(){free(cells);cells=nullptr;}
  uint8_t get(int x,int z){
    if(!cells||x<0||z<0||x>=width||z>=depth)return 0;
    ++ysweep_region_stats.lookups;return cells[z*width+x];
  }
};
static YSweepRegionTable ysweep_regions;

// Existing Y-Sweep marks every resident data slot in a traversed 8x8
// column, even when the rays only cross an empty upper bank. Preserve that
// conservative residency behavior without calling voxel/occupancy traversal.
// Zero-width tie cells are not touched. If all rays leave vertical bounds
// during the jump, this can conservatively touch additional columns.
static void ysweepRegionTouch(int vx,int vz,int sx,int sz,int32_t tx,int32_t tz,
                            int32_t ddx,int32_t ddz,int32_t enter,int32_t end){
  while(enter<end){
    int nx=sx>0?8-(vx&7):(vx&7)+1;
    int nz=sz>0?8-(vz&7):(vz&7)+1;
    int32_t bx=sweepAdvance(tx,ddx,nx-1),bz=sweepAdvance(tz,ddz,nz-1);
    bool xWins=bx<bz;int32_t boundary=xWins?bx:bz;
    if(boundary>enter){resTouchColumn(getRingColumn(vx>>3,vz>>3));++ysweep_region_stats.touches;}
    if(boundary>=end)break;
    int ax=0,az=0;
    if(xWins){ax=nx;if(tz<=boundary)az=1+(boundary-tz)/ddz;}
    else {az=nz;if(tx<boundary)ax=1+(boundary-1-tx)/ddx;}
    vx+=sx*ax;vz+=sz*az;tx=sweepAdvance(tx,ddx,ax);tz=sweepAdvance(tz,ddz,az);
    enter=boundary;
  }
}

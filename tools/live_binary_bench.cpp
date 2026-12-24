// Host engine benchmark: same full RAM budget, including added column tags.
// Run in scratch directories. Both modes use the same generator and route;
// the first mode's effective pool budget represents the untagged old window.
#define MINESPCLONE_TEST_HOOKS 1
#include "desktop/native_platform.h"
#include "firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <vector>

int main() {
  constexpr int frames=150;
  for(int width : {9,12}) for(int preset : {2,4,6}) {
    const int oldSlots=width==9?76:212;
    const size_t extra=width*width*(sizeof(ChunkColumn)-(2+MAX_SUB_Y*sizeof(PoolSlot)));
    const int binarySlots=oldSlots-(extra+sizeof(SubChunk)-1)/sizeof(SubChunk);
#ifdef BASELINE_BINARY_BENCH
    const int mode=0;
#else
    const int mode=1;
#endif
    releaseWorldMemoryAfterSave(); std::filesystem::remove_all("saves");
    setDefaultConfig();initTexturesAndPalette();fs_ready=true;
    applyWorldPreset(preset);worldSeed=1;cfg.cols_xz=width;
    cfg.max_pool_slots=mode?binarySlots:oldSlots;world_requested_pool_slots=-1;
world_binary_pool_enabled=mode!=0;world_inline_pool_enabled=false;world_surface_cap=-1;
    unknown_fog=1;stream_order_view=1;res_features=RES_F_ALL;
    cfg.max_ray_steps=128;cfg.interlaced_lcd=false;renderer_mode=3;vertical_sweep=false;
    assert(initNewWorld());assert(preparePlaneLanes(16));
    const size_t budget=worldWindowBytes(width)+(size_t)active_pool_slots*sizeof(SubChunk);
    // Warm at identical position, then turn twice and return.
    uint64_t total=0,binary=0,holes=0;std::vector<double> ms;
    for(int frame=0;frame<frames;++frame) {
      if(frame==50)player.yaw+=3.14159265f;
      player.x+=frame<75?.17f:-.17f;
      if(player.x>=worldShiftLineHi()){assert(shiftWorldRing(1,0));player.x-=8;}
      if(player.x<worldShiftLineLo()){assert(shiftWorldRing(-1,0));player.x+=8;}
      player.y=terrainHeight(stream_offset_x+(int)player.x,stream_offset_z+(int)player.z)+1.0f;
      player.pitch=-.12f;
      if(frame==100)player.yaw-=3.14159265f;
      auto start=std::chrono::steady_clock::now();
      update3DChunkStreaming(4);engineRenderViewport();
      if(frame<25)continue;
      ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
      holes+=res_metrics.last_holes;
      for(int z=0;z<width;++z)for(int x=0;x<width;++x){
        auto &c=getRingColumn(x,z);
        total+=__builtin_popcount(c.nonempty_mask);
#ifndef BASELINE_BINARY_BENCH
        for(int sy=0;sy<active_sub_y;++sy)if((c.nonempty_mask&(1U<<sy))&&chunkBinaryTag(c,sy))++binary;
#endif
      }
    }
    std::sort(ms.begin(),ms.end());
    std::fprintf(stderr,"[LIVEBINARY] mode=%d width=%d preset=%d slots=%d metadata=%zu budget=%zu committed_bytes=%zu resident/frame=%.2f binary/frame=%.2f holes/frame=%.2f p95_ms=%.3f worst_ms=%.3f\n",
      mode,width,preset,active_pool_slots,worldWindowBytes(width),worldWindowBytes(width)-extra+oldSlots*sizeof(SubChunk),budget,(double)total/ms.size(),(double)binary/ms.size(),(double)holes/ms.size(),ms[(ms.size()*95+99)/100-1],ms.back());
  }
}

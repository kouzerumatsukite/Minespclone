// Real streaming and rendered Plane AoS terrain hits, not the shadow survey.
// Build -DENGINE_SMALL_POOL for the narrow index layout; run in disposable cwd.
#define MINESPCLONE_TEST_HOOKS 1
#include <cstdint>
static uint64_t terrainHits=0;
#define LAB_PLANE_TRACE_ROW(...) ((void)0)
#define LAB_PLANE_TRACE_DEPTH(...) ((void)0)
#define LAB_PLANE_TRACE_EVENT(kind,x,y,z,t,block,dist,g) do {if((kind)==3)++terrainHits;}while(0)
#include "desktop/native_platform.h"
#include "firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <vector>

int main() {
  constexpr int frames=150,warmup=25,scratchCharge=240;
  std::fprintf(stderr,"cap,width,preset,seed,slots,window_bytes,guard_bytes,lane_bytes,budget_bytes,codec_stack_charge,frames,residents,half_records,surface_records,exception_records,free_pairs,holes,terrain_hits,p95_ms,worst_ms\n");
  for(int width : {9,12}) for(int preset : {2,4,6}) for(int seed : {1,42}) for(int cap : {-1,0,3,14}) {
    const int slots=(width==9?75:210)-(cap>=0); // conservative extra pair charged to codec call stack
    releaseWorldMemoryAfterSave();std::filesystem::remove_all("saves");
    setDefaultConfig();initTexturesAndPalette();fs_ready=true;applyWorldPreset(preset);worldSeed=seed;
    cfg.cols_xz=width;cfg.max_pool_slots=slots;world_requested_pool_slots=-1;
    world_binary_pool_enabled=true;world_inline_pool_enabled=true;world_surface_cap=cap;
    unknown_fog=1;stream_order_view=1;res_features=RES_F_ALL;
    cfg.max_ray_steps=128;cfg.interlaced_lcd=false;renderer_mode=3;vertical_sweep=false;plane_width=16;
    assert(initNewWorld());assert(preparePlaneLanes(16));
    const size_t laneBytes=plane_lane_capacityAoS*sizeof(PlaneLane);
    const size_t budget=worldWindowBytes(width)+res_guard_bytes+laneBytes+(size_t)allocated_pool_capacity*sizeof(SubChunk)+(cap>=0?scratchCharge:0);
    assert(allocated_pool_capacity==active_pool_slots);
    uint64_t total=0,half=0,surface=0,exceptions=0,freePairs=0,holes=0,hits=0;
    std::vector<double> ms;
    for(int frame=0;frame<frames;++frame) {
      if(frame==50)player.yaw+=3.14159265f;
      player.x+=frame<75?.17f:-.17f;
      if(player.x>=worldShiftLineHi()){assert(shiftWorldRing(1,0));player.x-=8;}
      if(player.x<worldShiftLineLo()){assert(shiftWorldRing(-1,0));player.x+=8;}
      player.y=terrainHeight(stream_offset_x+(int)player.x,stream_offset_z+(int)player.z)+1.0f;
      player.pitch=-.12f;
      if(frame==100)player.yaw-=3.14159265f;
      terrainHits=0;g_bench.render_failed=false;auto start=std::chrono::steady_clock::now();
      update3DChunkStreaming(4);engineRenderViewport();assert(!g_bench.render_failed);
      double dt=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
      if(frame<warmup)continue;
      ms.push_back(dt);holes+=res_metrics.last_holes;hits+=terrainHits;freePairs+=poolFreeCount();
      for(int z=0;z<width;++z)for(int x=0;x<width;++x){
        auto &c=getRingColumn(x,z);total+=__builtin_popcount(c.nonempty_mask);
        for(int sy=0;sy<active_sub_y;++sy)if((c.nonempty_mask&(1U<<sy))&&!chunkInline(c,sy)&&chunkBinaryTag(c,sy)){
          ++half;auto &b=chunkBinary(c,sy);if(b.mode&128)++surface;if(surfacePoolCount(b))++exceptions;
        }
      }
    }
    assert(hits>0);std::sort(ms.begin(),ms.end());double n=ms.size();
    std::fprintf(stderr,"%d,%d,%d,%d,%d,%zu,%zu,%zu,%zu,%d,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f\n",
      cap,width,preset,seed,active_pool_slots,worldWindowBytes(width),res_guard_bytes,laneBytes,budget,cap>=0?scratchCharge:0,ms.size(),
      total/n,half/n,surface/n,exceptions/n,freePairs/n,holes/n,hits/n,ms[(ms.size()*95+99)/100-1],ms.back());
  }
}

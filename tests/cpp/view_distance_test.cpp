// Engine-only view distance regression and deterministic host rendering benchmark.
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <chrono>
#include <algorithm>
#include <cstdio>

static void emptyWindow(int n, int slots) {
  setDefaultConfig();
  cfg.cols_xz=n; cfg.max_pool_slots=0; cfg.world_h=32;
#ifndef BASELINE_BENCH
  WorldViewDistance request={120,(uint8_t)n,(uint16_t)slots,true,true,true,WORLD_POOL_INTERNAL};
  assert(worldApplyViewDistance(request,true));
#else
  cfg.max_pool_slots=(uint8_t)slots;
#endif
  cfg.max_ray_steps=120;
  assert(resetPoolAndGrid());
  stream_offset_x=stream_offset_z=ring_origin_cx=ring_origin_cz=0;
  fs_ready=false; world_ignore_stored_regions=true;
  for(int z=0;z<n;++z) for(int x=0;x<n;++x)
    for(int y=0;y<MAX_SUB_Y;++y)
      chunkSetSubChunkResidency(getRingColumn(x,z),y,SUBCHUNK_RESIDENT_EMPTY);
  initTexturesAndPalette();
  cfg.fog_enabled=false; cfg.interlaced_lcd=false;
  player.x=4.5f; player.y=10; player.z=36.5f; player.yaw=0; player.pitch=-0.08f;
}
// A ridge with a tunnel, with the same geometry and camera for every build.
static void scene() {
  for(int x=0;x<70;++x) for(int z=0;z<72;++z) {
    int h=8+(x>40 ? (x-40)/4 : 0);
    for(int y=0;y<=h;++y) {
      if(x>12 && x<34 && z>26 && z<46 && y>=4 && y<=7) continue;
      assert(worldSetVoxel(x,y,z,y==h?BLOCK_GRASS:BLOCK_STONE));
    }
  }
  for(int z=0;z<active_cols_xz;++z) for(int x=0;x<active_cols_xz;++x) getRingColumn(x,z).dirty=0;
  rebuildRenderYBounds();
}
static void benchmark() {
  emptyWindow(9,200); scene();
  for(int mode=0;mode<4;++mode) {
    renderer_mode=mode; vertical_sweep=mode==1; plane_width=8;
    if(mode>=2) assert(preparePlaneLanes(plane_width));
    double times[9]; uint64_t holes=0;
    for(int i=0;i<9;++i) {
      auto start=std::chrono::steady_clock::now();
      engineRenderViewport();
      times[i]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
      holes+=res_metrics.last_holes;
    }
    std::sort(times,times+9);
    std::fprintf(stderr,"[VIEWBENCH] width=9 slots=%d steps=%u mode=%d median_ms=%.3f p95_ms=%.3f holes=%llu metadata=%zu\n",
      active_pool_slots,(unsigned)cfg.max_ray_steps,mode,times[4],times[8],(unsigned long long)holes,
#ifndef BASELINE_BENCH
      worldWindowBytes(9)
#else
      (size_t)0
#endif
    );
  }
}
#ifndef BASELINE_BENCH
static void wideTests() {
  for(int n: {17,31,32,33,63}) {
    emptyWindow(n,80);
    assert(window_columns==(size_t)n*n);
    assert(window_bitmap_bytes==((size_t)n*n*4+7)/8);
    const int x=n*8>264 ? 256 : n*8-16;
    assert(worldSetVoxel(x,10,4,BLOCK_STONE));
    assert(worldSetVoxel(480,10,4,BLOCK_STONE)==(n>=61));
    if(n<61) {} // out-of-window access is rejected
    assert(planeVoxelKey(0,256,3)!=planeVoxelKey(0,0,3));
    assert(planeVoxelKey(256,0,3)!=planeVoxelKey(0,0,3));
    assert(shiftWorldRing(-1,0));
    assert(stream_offset_x==-8);
    assert(worldGetVoxel(x+8,10,4)==BLOCK_STONE);
    assert(getRingColumn((x+8)/8,0).dirty);
    std::fprintf(stderr,"[VIEWTEST] width=%d metadata=%zu B\n",n,worldWindowBytes(n));
    // Clear test edits before reinitializing the next window.
  }
  emptyWindow(63,80);
  assert(worldSetVoxel(256,10,4,BLOCK_STONE));
  assert(worldSetVoxel(480,10,4,BLOCK_STONE));
  renderer_mode=0;
  for(int steps: {255,256,512}) {
    RayHit hit={};
    cfg.max_ray_steps=steps;
    traceRaySpecialized<false>(FP_ONE,10*FP_ONE,4*FP_ONE,65536,0,0,1,INT32_MAX,INT32_MAX,steps,&hit);
    assert(hit.hit==(steps>=256));
  }
  assert(worldSetVoxel(256,10,4,BLOCK_AIR));
  RayHit farHit={};
  traceRaySpecialized<false>(FP_ONE,10*FP_ONE,4*FP_ONE,65536,0,0,1,INT32_MAX,INT32_MAX,512,&farHit);
  assert(farHit.hit && farHit.vx==480);
  // A failed metadata allocation must leave the old grid and dirty edit intact.
  auto old=world_window_memory; auto oldcols=active_cols_xz;
  cfg.cols_xz=33;
  g_test_heap_hook=+[]()->uint32_t { return 0; };
  assert(!resetPoolAndGrid());
  assert(world_window_memory==old && active_cols_xz==oldcols && worldGetVoxel(480,10,4)==BLOCK_STONE);
  assert(getRingColumn(60,0).dirty);
  g_test_heap_hook=nullptr;
  EngineConfig decoded={};
  auto legacy=encodeDeviceConfig(cfg);
  decodeDeviceConfig(legacy,decoded);
  assert(decoded.max_ray_steps==255 && decoded.cols_xz==33);
  WorldViewDistance invalid={513,9,80,true,true,true,WORLD_POOL_INTERNAL};
  assert(!worldApplyViewDistance(invalid,true));
  WorldViewDistance planRequest={512,63,200,true,true,true,WORLD_POOL_PREFER_PSRAM};
  auto plan=worldPlanViewDistance(planRequest,100000,70000,100000,10000);
  assert(plan.cols==63 && plan.slots==200 && !plan.width_limited && !plan.pool_limited);
  plan=worldPlanViewDistance(planRequest,30000,20000,0,10000);
  assert(plan.cols<63 && plan.cols>=4 && plan.width_limited && plan.pool_limited);
  assert(!worldPoolUsesPsram());
  worldReleaseWindow();
  releaseWorldMemoryAfterSave();
  releaseWorldMemoryAfterSave(); // Repeated cleanup is safe after metadata is released.
}
#endif
// Optional streaming comparison with fixed seed, camera and slot budget.
// The turn is followed by a window shift; edits are covered by wideTests.
static void streamBenchmark() {
  for(int view=0;view<2;++view) {
    emptyWindow(9,80);
    worldSeed=1; applyWorldPreset(0);
    player.x=36.5f; player.z=36.5f; player.y=terrainHeight(36,36)+1;
    player.yaw=0; player.pitch=-0.12f;
    stream_order_view=view; unknown_fog=1; res_features=RES_F_ALL;
    renderer_mode=0; vertical_sweep=false;
    for(int z=0;z<active_cols_xz;++z) for(int x=0;x<active_cols_xz;++x)
      for(int y=0;y<MAX_SUB_Y;++y) chunkSetSubChunkResidency(getRingColumn(x,z),y,SUBCHUNK_UNLOADED);
    g_pool_diag.loads=g_pool_diag.evictions=0;
    unsigned holes=0;
    double worst=0,total=0;
    for(int frame=0;frame<36;++frame) {
      if(frame==20) player.yaw=3.14159265f;
      if(frame==28) assert(shiftWorldRing(-1,0));
      auto start=std::chrono::steady_clock::now();
      update3DChunkStreaming(4,"bench");
      engineRenderViewport();
      double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
      total+=ms; if(ms>worst) worst=ms;
      holes+=res_metrics.last_holes;
      if(frame==19 || frame==27 || frame==35)
        std::fprintf(stderr,"[STREAMBENCH] view=%d frame=%d loads=%u evictions=%u holes=%u avg_ms=%.3f worst_ms=%.3f\n",
          view,frame,(unsigned)g_pool_diag.loads,(unsigned)g_pool_diag.evictions,holes,total/(frame+1),worst);
    }
  }
}
int main(int argc,char **) {
  if(argc>1) { streamBenchmark(); return 0; }
  benchmark();
#ifndef BASELINE_BENCH
  wideTests();
#endif
}

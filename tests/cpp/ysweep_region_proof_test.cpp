#define MINESPCLONE_YSWEEP_REGION_PROOF 1
#define main old_native_test_main
#include "native_test.cpp"
#undef main
#include "../shared/ysweep_region_fixture.h"
static uint16_t reference[SCREEN_W*VIEW_H];
static unsigned frames=0,jumps=0,extraTouches=0;
static void compare(){
  uint16_t baselineHoles=0;std::vector<uint8_t> demand(window_bitmap_bytes),touched(sizeof(res_touched));
  for(bool enabled:{false,true}){
    ysweep_region_enabled=enabled;lcd_interlace_phase=0;
    memset(framebuffer,0,sizeof framebuffer);engineRenderViewport();if(cfg.interlaced_lcd)engineRenderViewport();
    if(!enabled){
      memcpy(reference,framebuffer,sizeof(reference));
      baselineHoles=res_metrics.frame_holes;
      memcpy(demand.data(),res_first_unknown,demand.size());
      memcpy(touched.data(),res_touched,touched.size());
    } else {
      unsigned diffs=0;for(unsigned i=0;i<SCREEN_W*VIEW_H;++i)diffs+=reference[i]!=framebuffer[i];
      if(diffs)fprintf(stderr,"diff:%u h:%d yaw:%f pitch:%f eye:%f fog:%d offset:%ld\n",diffs,active_world_h,player.yaw,player.pitch,player.y+1.62f,unknown_fog,(long)stream_offset_x);
      assert(!diffs);assert(baselineHoles==res_metrics.frame_holes);
      assert(!memcmp(demand.data(),res_first_unknown,demand.size()));
      for(unsigned i=0;i<touched.size();++i){assert((touched[i]&~res_touched[i])==0);extraTouches+=__builtin_popcount(res_touched[i]&~touched[i]);}
      jumps+=ysweep_region_stats.jumps;++frames;
    }
  }
}
int main(){
  fs_ready=true;initTexturesAndPalette();
  for(unsigned h:{32u,64u,128u})for(int offset:{-32,-24})for(bool sparse:{false,true}){
    assert(ysweepRegionFixture(h,offset,sparse));const float originalY=player.y;
    for(float yaw:{0.f,.78539816f,1.5707963f,3.1415926f,4.712389f})for(float pitch:{-.4f,0.f,.37f}){
      player.yaw=yaw;player.pitch=pitch;player.y=originalY;
      for(bool fog:{false,true}){unknown_fog=fog;cfg.fog_enabled=fog;cfg.interlaced_lcd=fog;sky_cloud_mode=fog?CLOUD_FANCY:CLOUD_OFF;compare();}
    }
    // Edit a voxel in the proposed empty bank: next frame must reject the proof.
    player.yaw=0;player.pitch=0;player.y=originalY;unknown_fog=false;cfg.fog_enabled=false;cfg.interlaced_lcd=false;
    assert(worldSetVoxel(24,int(player.y+1.62f),48,BLOCK_STONE));compare();
    assert(worldSetVoxel(24,int(player.y+1.62f),48,BLOCK_AIR));compare();
    player.y=float(h)+4;player.pitch=-.5f;compare();
  }
  // Exact globally aligned boundary and one-before-boundary voxels.
  for(int off:{-32,-24}) {
    assert(ysweepRegionFixture(32,off));
    const int boundary=32+int((0U-uint32_t(off))&31U);
    const int y=16;unknown_fog=false;
    for(int d:{-1,1})for(int adjacent:{-1,0}){
      player.x=float(boundary-12*d)+.5f;player.z=48.5f;
      player.yaw=d>0?0.f:3.1415926535f;player.pitch=0;compare();
      const auto old=framebuffer[56*SCREEN_W+64];
      assert(worldSetVoxel(boundary+adjacent,y,48,BLOCK_STONE));compare();
      assert(framebuffer[56*SCREEN_W+64]!=old);
      assert(worldSetVoxel(boundary+adjacent,y,48,BLOCK_AIR));compare();
    }
    player.x=player.z=float(boundary-12)+.5f;player.yaw=.7853981634f;
    for(int dx:{-1,0})for(int dz:{-1,0}){
      assert(worldSetVoxel(boundary+dx,y,boundary+dz,BLOCK_GLASS));compare();
      assert(worldSetVoxel(boundary+dx,y,boundary+dz,BLOCK_AIR));compare();
    }
  }
  // Recompute a frame-local proof when a yielding mutation changes residency.
  assert(ysweepRegionFixture(32));ysweep_region_enabled=true;ysweep_regions.begin();
  assert(ysweep_regions.get(0,1)&1U);
  assert(worldSetVoxel(12,16,48,BLOCK_STONE));
  assert(ysweep_regions.afterYield());assert(!(ysweep_regions.get(0,1)&1U));
  assert(worldSetVoxel(12,16,48,BLOCK_AIR));assert(ysweep_regions.afterYield());
  assert(ysweep_regions.get(0,1)&1U);ysweep_regions.end();
  testHeap=EMERGENCY_FREE_HEAP_BYTES;ysweep_regions.begin();assert(!ysweep_regions.cells);testHeap=1000000;
  // Empty gap cannot hide a distant wall.
  assert(ysweepRegionFixture(32));unknown_fog=false;compare();assert(ysweep_region_stats.jumps>0);
  assert(framebuffer[56*SCREEN_W+64]!=renderSky(0));
  releaseWorldMemoryAfterSave();
  printf("Y-Sweep region parity: %u frames, %u jumps, %u conservative extra touches\n",frames,jumps,extraTouches);
}

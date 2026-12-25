// Compare horizontal shared-slab traversal against Plane AoS (same event
// order, budget, texture atlas, cloud/fog and world storage accessors).
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
static uint16_t reference[SCREEN_W*VIEW_H];
static unsigned frames=0;
static void compare() {
  for(int mode:{3,4}) {
    renderer_mode=mode;vertical_sweep=false;plane_width=16;
    assert(preparePlaneLanes(16));assert(plane_lane_capacityAoS==16 && !plane_lanesSoA);
    g_bench.render_failed=false;lcd_interlace_phase=0;
    memset(native_framebuffer,0,sizeof(native_framebuffer));
    engineRenderViewport();if(cfg.interlaced_lcd)engineRenderViewport();
    assert(!g_bench.render_failed);
    if(mode==3)memcpy(reference,native_framebuffer,sizeof(reference));
    else {
      unsigned diff=0;for(unsigned i=0;i<SCREEN_W*VIEW_H;++i)diff+=reference[i]!=native_framebuffer[i];
      if(diff)fprintf(stderr,"H-Sweep mismatch %u at yaw %.3f pitch %.3f eye %.2f steps %d fog %d unknown %d\n",diff,player.yaw,player.pitch,player.y+1.62f,(int)cfg.max_ray_steps,(int)cfg.fog_enabled,(int)unknown_fog);
      assert(!diff);++frames;
    }
  }
}
static void testHelpers(){
  for(unsigned bit=0;bit<8;++bit)for(unsigned pattern=0;pattern<16;++pattern){
    uint32_t word=0xa5c37e19U & ~(0x01010101U<<bit);
    for(unsigned i=0;i<4;++i)word|=((pattern>>i)&1U)<<(8*i+bit);
    assert(hsGather4(word,bit)==pattern);
  }
  for(int32_t t:{0,1,100,0x3fffffff,INT32_MAX-8,INT32_MAX})
    for(int32_t d:{1,17,65536,0x0fffffff,0x10000000,0x3fffffff})
      for(int n=0;n<=8;++n){
        const int64_t sum=int64_t(t)+int64_t(n)*d;
        assert(hsweepAdvance(t,d,n)==(sum>=INT32_MAX?INT32_MAX:int32_t(sum)));
        for(int32_t lim:{-1,0,99,0x3fffffff,INT32_MAX-1,INT32_MAX}){
          int expected=0;int64_t at=t;
          while(expected<n && at<INT32_MAX && at<=lim){++expected;at+=d;}
          // In the renderer INT32_MAX is a sentinel; valid competing event
          // limits never permit an infinite event, including saturated runs.
          assert(hsweepRunCount(t,d,lim==INT32_MAX?INT32_MAX-1:lim,n)==expected);
        }
      }
}
int main() {
  testHelpers();
  for(int preset:{2,3,4,6}) {
    releaseWorldMemoryAfterSave();std::filesystem::remove_all("saves");
    setDefaultConfig();initTexturesAndPalette();fs_ready=true;
    applyWorldPreset(preset);worldSeed=42;cfg.cols_xz=9;cfg.max_pool_slots=160;
    world_binary_pool_enabled=true;world_inline_pool_enabled=true;
    cfg.fov_pct=72;cfg.show_crosshair=false;cfg.interlaced_lcd=false;
    assert(initNewWorld());
    for(int i=0;i<100;++i)update3DChunkStreaming(4);
    const float y=player.y;
    for(float yaw:{0.0f,0.78539816f,1.5707963f,3.1415926f,4.712389f})for(float pitch:{-.4f,0.f,.37f}) {
      player.y=y;player.yaw=yaw;player.pitch=pitch;
      for(int steps:{24,128}) {
        cfg.max_ray_steps=steps;cfg.fog_enabled=steps==128;unknown_fog=steps==24;
        sky_cloud_mode=steps==128?CLOUD_FANCY:CLOUD_OFF;
        cfg.interlaced_lcd=steps==24;
        compare();
      }
    }
    player.y=active_world_h+4;player.pitch=-.5f;compare();
  }
  releasePlaneLanes();releaseWorldMemoryAfterSave();
  printf("[H-SWEEP] exact Plane AoS parity %u frames, both fog policies, interlace, cloud, world above and binary/inline\n",frames);
}

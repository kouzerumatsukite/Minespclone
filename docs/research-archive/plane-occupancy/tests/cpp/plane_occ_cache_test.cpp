// EXPERIMENT (#153): Plane AoS occupancy cache on vs off must give identical pixels, including after
// edits, streaming slot reuse and world resets. Native host evidence only.
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/engine.h"
#include <cassert>
#include <filesystem>
#include <cstdio>
static uint16_t ref[SCREEN_W*VIEW_H];
static unsigned frames=0, edits=0;
static void renderMode(bool cache){
  plane_occ_cache_on=cache;renderer_mode=3;vertical_sweep=false;plane_width=16;
  assert(preparePlaneLanes(16));
  bench_render_failed=false;lcd_interlace_phase=0;
  memset(native_framebuffer,0,sizeof(native_framebuffer));
  engineRenderViewport();if(cfg.interlaced_lcd)engineRenderViewport();
  assert(!bench_render_failed);
}
static void compare(const char*what){
  renderMode(false);memcpy(ref,native_framebuffer,sizeof(ref));
  renderMode(true);
  unsigned diff=0;for(unsigned i=0;i<SCREEN_W*VIEW_H;++i)diff+=ref[i]!=native_framebuffer[i];
  if(diff){printf("DIFF %u px at %s\n",diff,what);assert(!diff);}
  ++frames;
}
static uint32_t rng=12345; static uint32_t rnd(){rng=rng*1664525u+1013904223u;return rng>>8;}
static void views(const char*tag){
  const float y=player.y;
  for(float yaw:{0.0f,1.5707963f,3.1415926f,4.712389f})for(float pitch:{-.4f,0.f,.37f}){
    player.y=y;player.yaw=yaw;player.pitch=pitch;
    for(int steps:{24,128}){cfg.max_ray_steps=steps;cfg.fog_enabled=steps==128;unknown_fog=steps==24;cfg.interlaced_lcd=steps==24;compare(tag);}
  }
  player.y=y;
}
int main(){
  for(int preset:{2,3,4,6}){
    releaseWorldMemoryAfterSave();std::filesystem::remove_all("saves");
    setDefaultConfig();initTexturesAndPalette();fs_ready=true;
    applyWorldPreset(preset);worldSeed=42;cfg.cols_xz=9;cfg.max_pool_slots=160;
    world_binary_pool_enabled=true;world_inline_pool_enabled=true;
    cfg.fov_pct=72;cfg.show_crosshair=false;cfg.interlaced_lcd=false;
    assert(initNewWorld());
    for(int i=0;i<100;++i)update3DChunkStreaming(4);
    views("initial");
    // edit rounds: carve and place around the player, then re-render both ways
    for(int round=0;round<4;++round){
      for(int k=0;k<150;++k){
        int x=(int)player.x+(int)(rnd()%25)-12, z=(int)player.z+(int)(rnd()%25)-12, y=(int)player.y+(int)(rnd()%17)-10;
        uint8_t id=(rnd()&1)?BLOCK_AIR:(uint8_t)(1+rnd()%4);
        if(worldSetVoxel(x,y,z,id,false))++edits;
      }
      views("after edits");
    }
    // move so that slots are evicted and reused, then compare again
    for(int hop=0;hop<3;++hop){
      player.x+=40;player.z-=24;
      for(int i=0;i<150;++i)update3DChunkStreaming(4);
      views("after slot reuse");
    }
  }
  // world reset with reused slot numbers: same seed, different preset, no memory release in between
  applyWorldPreset(2);worldSeed=7;assert(initNewWorld());for(int i=0;i<100;++i)update3DChunkStreaming(4);views("reset 1");
  applyWorldPreset(4);worldSeed=7;assert(initNewWorld());for(int i=0;i<100;++i)update3DChunkStreaming(4);views("reset 2");
  releasePlaneLanes();releaseWorldMemoryAfterSave();
  printf("[PLANE-OCC] AoS cache on/off identical: %u frames, %u accepted edits\n",frames,edits);
}

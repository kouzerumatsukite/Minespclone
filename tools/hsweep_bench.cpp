// Counter-only native comparison; instrumented timings are not speed claims.
// Build -DENGINE_SMALL_POOL -O2 -I. Run in disposable directories.
#define TRAVERSAL_PROFILE 1
#include "desktop/native_platform.h"
#include "firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <filesystem>

int main(){
  fprintf(stderr,"width,preset,seed,compression,frames,visits,cache_hits,cache_misses,empty_reuse,events,hits,checksum\n");
  for(int width:{9,12})for(int preset:{2,4,6})for(int seed:{1,42})for(int compressed:{0,1}){
    releaseWorldMemoryAfterSave();std::filesystem::remove_all("saves");
    setDefaultConfig();initTexturesAndPalette();fs_ready=true;
    applyWorldPreset(preset);worldSeed=seed;cfg.cols_xz=width;cfg.max_pool_slots=width==9?160:212;
    world_binary_pool_enabled=compressed;world_inline_pool_enabled=compressed;world_surface_cap=-1;
    assert(initNewWorld());for(int i=0;i<100;++i)update3DChunkStreaming(4);
    const float y=player.y;
    renderer_mode=4;vertical_sweep=false;plane_width=16;cfg.fov_pct=72;cfg.show_crosshair=false;cfg.interlaced_lcd=false;cfg.max_ray_steps=128;
    assert(preparePlaneLanes(16));
    uint64_t visits=0,cacheHits=0,cacheMisses=0,reuse=0,events=0,hits=0;unsigned frames=0;uint32_t hash=2166136261u;
    for(float yaw:{0.f,.78539816f,1.5707963f,3.1415926f})for(float pitch:{-.4f,0.f,.37f}){
      player.y=y;player.yaw=yaw;player.pitch=pitch;
      for(int fog:{0,1}){
        unknown_fog=fog;cfg.fog_enabled=fog;sky_cloud_mode=fog?CLOUD_FANCY:CLOUD_OFF;
        prof={};g_bench.active=true;g_bench.warmup=false;g_bench.render_failed=false;
        engineRenderViewport();assert(!g_bench.render_failed);g_bench.active=false;
        visits+=prof.visits;cacheHits+=prof.cacheHits;cacheMisses+=prof.cacheMisses;reuse+=prof.emptyReuse;events+=prof.iterativeEvents;hits+=prof.hits;++frames;
        for(unsigned i=0;i<SCREEN_W*VIEW_H;++i)hash=(hash^native_framebuffer[i])*16777619u;
      }
    }
    fprintf(stderr,"%d,%d,%d,%d,%u,%llu,%llu,%llu,%llu,%llu,%llu,%08x\n",width,preset,seed,compressed,frames,(unsigned long long)visits,(unsigned long long)cacheHits,(unsigned long long)cacheMisses,(unsigned long long)reuse,(unsigned long long)events,(unsigned long long)hits,hash);
  }
  releasePlaneLanes();releaseWorldMemoryAfterSave();
}

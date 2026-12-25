// Shared body of hsweep_stale_device_test.cpp and hsweep_stale_browser_test.cpp (issue #160).
// Renders H-Sweep with warm shared history, clears the history, renders the same view cold and
// requires identical pixels, first-unknown bits, touched slots and hole counts; the cold frame must
// also match Plane AoS or HDDA pixel for pixel. Between frames it edits, rewrites whole subchunks
// (binary / inline / packed transitions), unloads, streams, shifts the window, turns and toggles
// binary/inline storage. Worlds run back to back with small pools so slot
// numbers are reused, with no manual history clear between worlds. Each world height the build
// supports (32, plus 64/128 once taller worlds exist) is covered; unsupported heights are reported.
#include "../../desktop/native_platform.h"
#if defined(ENGINE_BROWSER_LIMITS)
static void *browserWindowAllocate(size_t n){return calloc(1,n);}
static void browserWindowFree(void *p){free(p);}
static void *browserGuardAllocate(size_t n){return calloc(1,n);}
static void browserGuardFree(void *p){free(p);}
#endif
#include "../../firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <vector>

namespace hsstale {
static uint32_t rng=0x1234abcdU;
static uint32_t rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static int rndi(int lo,int hi){return lo+int(rnd()%unsigned(hi-lo+1));}

struct Snap{std::vector<uint16_t> px;std::vector<uint8_t> unk,touched;unsigned holes=0;};
static Snap renderMode(int mode){
  renderer_mode=mode;vertical_sweep=false;plane_width=16;
  assert(preparePlaneLanes(16));
  g_bench.render_failed=false;lcd_interlace_phase=0;
  memset(native_framebuffer,0,sizeof(native_framebuffer));
  if(res_first_unknown&&window_bitmap_bytes)memset(res_first_unknown,0,window_bitmap_bytes);
  memset(res_touched,0,sizeof(res_touched));res_metrics.frame_holes=0;
  engineRenderViewport();if(cfg.interlaced_lcd)engineRenderViewport();
  assert(!g_bench.render_failed);
  Snap s;s.px.assign(native_framebuffer,native_framebuffer+SCREEN_W*VIEW_H);
  if(res_first_unknown)s.unk.assign(res_first_unknown,res_first_unknown+window_bitmap_bytes);
  s.touched.assign(res_touched,res_touched+sizeof(res_touched));s.holes=res_metrics.frame_holes;
  return s;
}
static Snap renderH(){return renderMode(4);}
static unsigned checks=0,failures=0,matchedPlane=0,matchedHdda=0;
static const char *lastOp="new-world";
static void check(){
  const Snap warm=renderH();
  hsInvalidateAll();
  const Snap cold=renderH();
  // Independent references for bugs that warm and cold H-Sweep would share (e.g. tall-world
  // layers): Plane AoS (same event order, no slice caches) and HDDA. Each disagrees with H-Sweep in
  // a few known spots (Plane with Unknown chunks Fog on, HDDA on some near-vertical ties), so the
  // cold frame must match at least one of them exactly.
  const Snap plane=renderMode(3),hdda=renderMode(0);
  unsigned diff=0,dPlane=0,dHdda=0;
  for(size_t i=0;i<warm.px.size();++i){diff+=warm.px[i]!=cold.px[i];dPlane+=cold.px[i]!=plane.px[i];dHdda+=cold.px[i]!=hdda.px[i];}
  const unsigned ref=dPlane&&dHdda?(dPlane<dHdda?dPlane:dHdda):0;
  if(!dPlane)++matchedPlane;
  if(!dHdda)++matchedHdda;
  ++checks;
  const bool bad=diff||ref||warm.unk!=cold.unk||warm.touched!=cold.touched||warm.holes!=cold.holes;
  if(bad){
    ++failures;
    fprintf(stderr,"H-Sweep mismatch after %s (height %d): warm/cold %u px, cold vs nearest reference %u px, first-unknown %d, touched %d, holes %u/%u, yaw %.3f pitch %.3f at %.1f,%.1f,%.1f\n",
      lastOp,(int)active_world_h,diff,ref,warm.unk!=cold.unk,warm.touched!=cold.touched,warm.holes,cold.holes,player.yaw,player.pitch,player.x,player.y,player.z);
  }
}
static const uint8_t mats[]={BLOCK_AIR,BLOCK_STONE,BLOCK_DIRT,BLOCK_GLASS,BLOCK_AIR,BLOCK_AIR};
static void aimPoint(int &x,int &y,int &z,float dist){
  const float cy=cosf(player.pitch);
  x=int(floorf(player.x+sinf(player.yaw)*cy*dist))+rndi(-2,2);
  z=int(floorf(player.z+cosf(player.yaw)*cy*dist))+rndi(-2,2);
  y=int(floorf(player.y+1.62f+sinf(player.pitch)*dist))+rndi(-3,1);
}
static void opEdit(){lastOp="edit";int x,y,z;aimPoint(x,y,z,float(rndi(2,24)));worldSetVoxel(x,y,z,mats[rnd()%6]);}
static void opSlab(){
  // Rewrite one whole subchunk: air, uniform, two kinds or a checkerboard, so binary, inline and
  // packed records replace each other in place and in new slots.
  lastOp="slab";int x,y,z;aimPoint(x,y,z,float(rndi(4,20)));x&=~7;z&=~7;y&=~7;
  const int kind=rndi(0,3);
  for(int ly=0;ly<8;++ly)for(int lz=0;lz<8;++lz)for(int lx=0;lx<8;++lx){
    const uint8_t id=kind==0?BLOCK_AIR:kind==1?BLOCK_STONE:kind==2?(ly<4?BLOCK_STONE:BLOCK_AIR):(((lx^lz^ly)&1)?BLOCK_DIRT:BLOCK_AIR);
    worldSetVoxel(x+lx,y+ly,z+lz,id);
  }
}
static void opUnload(){
  lastOp="unload";
  const int n=rndi(1,6);
  for(int i=0;i<n;++i)unloadSubChunk(rndi(0,active_cols_xz-1),rndi(0,active_sub_y-1),rndi(0,active_cols_xz-1));
  if(rnd()&1){const int t=rndi(1,8);for(int i=0;i<t;++i)update3DChunkStreaming(4);}
}
static void opMove(){
  lastOp="move";player.x+=float(rndi(-12,12));player.z+=float(rndi(-12,12));
  const int t=rndi(1,10);for(int i=0;i<t;++i)update3DChunkStreaming(4);
}
static void opTurn(){lastOp="turn";player.yaw=float(rnd()%6283)/1000.f;player.pitch=float(rndi(-60,40))/100.f;}
static void opClimb(){ // look along tall terrain from high and low eyes; above-world rows are known air
  lastOp="climb";player.y=float(rndi(2,int(active_world_h)+6));player.pitch=float(rndi(-70,20))/100.f;
}
// Columns whose resident record sits in the shared history, so an edit there must invalidate it.
static bool historyRecord(int &cx,int &cz,int &sy,int &ly,bool wantBinary){
  std::vector<uint32_t> ids;
  for(auto &bank:hsEdgeTiles)for(auto &set:bank)for(auto &e:set)
    if(e.identity&HS_RESIDENT_ID){const uint32_t tag=(e.identity>>3)&3U;if(!wantBinary||tag)ids.push_back(e.identity&HS_KEY);}
  if(ids.empty())return false;
  const uint32_t id=ids[rnd()%ids.size()];
  const PoolSlot slot=PoolSlot((id&~HS_RESIDENT_ID)>>5);const uint32_t tag=(id>>3)&3U;ly=int(id&7U);
  for(int z=0;z<active_cols_xz;++z)for(int x=0;x<active_cols_xz;++x)for(int y=0;y<active_sub_y;++y){
    const ChunkColumn &c=getRingColumn(x,z);
    if(!hsEdgeIdentity(c,y)||(hsEdgeIdentity(c,y)&HS_KEY)!=(HS_RESIDENT_ID|(uint32_t(slot)<<5)|(tag<<3)))continue;
    cx=x;cz=z;sy=y;return true;
  }
  return false;
}
static void opBinaryEdit(){
  // Rewrite a cached binary record in place: two kinds stay two kinds in the same half slot.
  lastOp="binary-edit";int cx,cz,sy,ly;
  if(!historyRecord(cx,cz,sy,ly,true))return;
  const BinarySubChunk &b=chunkBinary(getRingColumn(cx,cz),sy);
  const uint8_t a=b.pal[0],c=b.pal[1];
  const int n=rndi(1,12);
  for(int i=0;i<n;++i)worldSetVoxel(cx*8+rndi(0,7),sy*8+ly,cz*8+rndi(0,7),(rnd()&1)?a:c);
}
static void opCachedEdit(){
  // Edit the cached Y slice of any resident record (packed, extended or binary).
  lastOp="cached-edit";int cx,cz,sy,ly;
  if(!historyRecord(cx,cz,sy,ly,false))return;
  const int n=rndi(1,6);
  for(int i=0;i<n;++i)worldSetVoxel(cx*8+rndi(0,7),sy*8+ly,cz*8+rndi(0,7),mats[rnd()%6]);
}
static void opStream(){lastOp="stream";const int t=rndi(1,20);for(int i=0;i<t;++i)update3DChunkStreaming(4);}
static void opToggles(){lastOp="toggle-formats";world_binary_pool_enabled=rnd()&1;world_inline_pool_enabled=rnd()&1;}

// Returns false when the build does not support this world height.
static bool runWorld(int height,int preset,uint32_t seed,int pool,int cols,int iters){
  cfg.world_h=(uint8_t)height;
  applyWorldPreset(preset);worldSeed=seed;cfg.cols_xz=cols;cfg.max_pool_slots=pool;
#if defined(ENGINE_BROWSER_LIMITS)
  browserPoolSlots=pool;hsSetHostCacheMode(2);
#endif
  world_requested_pool_slots=-1;world_binary_pool_enabled=true;world_inline_pool_enabled=true;
  lastOp="new-world";
  assert(initNewWorld());
  if((int)active_world_h!=height)return false;
  for(int i=0;i<60;++i)update3DChunkStreaming(4);
  player.pitch=-.15f;check();
  for(int i=0;i<iters;++i){
    switch(rnd()%13){
      case 0:case 1:case 2:opEdit();break;
      case 3:opSlab();break;
      case 4:opUnload();break;
      case 5:opMove();break;
      case 6:case 7:opTurn();break;
      case 8:opStream();break;
      case 9:opClimb();break;
      case 10:opBinaryEdit();break;
      case 11:opCachedEdit();break;
      default:opToggles();break;
    }
    cfg.max_ray_steps=(rnd()&3)?128:24;cfg.fog_enabled=rnd()&1;unknown_fog=rnd()&1;
    cfg.interlaced_lcd=(rnd()&3)==0;sky_cloud_mode=(rnd()&3)==0?CLOUD_FANCY:CLOUD_OFF;
    check();
  }
  return true;
}
static int run(const char *config,int argc,char **argv){
  const int iters=argc>1?atoi(argv[1]):120;
  std::filesystem::remove_all("saves");std::filesystem::create_directories("saves");
  setDefaultConfig();initTexturesAndPalette();fs_ready=true;world_ignore_stored_regions=false;
  cfg.fov_pct=72;cfg.show_crosshair=false;
  const int presets[]={2,4,3,6,1,5,0,7,8};
  unsigned heightsRun=0;char skipped[32]="";
  for(int height:{32,64,128}){
    bool supported=true;
    for(int r=0;r<9&&supported;++r){
      const int pool=(r%3==0?40:r%3==1?90:160)*height/32; // small pools force eviction and slot reuse
      supported=runWorld(height,presets[r],42+r*7,pool,(r&1)?9:7,height==32?iters:iters/2);
    }
    if(supported)++heightsRun;
    else snprintf(skipped+strlen(skipped),sizeof skipped-strlen(skipped),"%s%d",skipped[0]?"/":"",height);
  }
  releasePlaneLanes();releaseWorldMemoryAfterSave();cfg.world_h=32;
  printf("[H-SWEEP STALE %s] %u warm/cold + reference checks over %u world height(s), %u mismatches (cold matched Plane AoS %u, HDDA %u)%s%s\n",
    config,checks,heightsRun,failures,matchedPlane,matchedHdda,skipped[0]?"; heights not in this build: ":"",skipped);
  return failures?1:0;
}
} // namespace hsstale

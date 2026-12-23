#define MINESPCLONE_TEST_HOOKS 1
#define MINESPCLONE_VISIBILITY_LIVE 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/engine.h"
#include <cassert>
#include <filesystem>
#include <array>
#include <algorithm>
#include <vector>
using Raw137=std::array<uint8_t,256>;
static void set137(Raw137&r,int x,int y,int z,int id){visSetRaw(r.data(),(y*8+z)*8+x,id);}
static Raw137 slab137(bool interior=false){
  Raw137 r={};for(int y=0;y<8;++y)for(int z=0;z<8;++z)for(int x=0;x<8;++x)
    set137(r,x,y,z,interior&&(x==0||x==7||y==0||y==7||z==0||z==7)?BLOCK_GRASS:y==7?BLOCK_GRASS:y<5?BLOCK_STONE:BLOCK_DIRT);
  return r;
}
static Raw137 live137(int x,int y,int z){Raw137 r={};auto&c=getRingColumn(x,z);if(c.nonempty_mask&(1<<y))chunkUnpack(c,y,r.data());return r;}
static void save137(int x,int y,int z,const Raw137&r){
  char path[64];regionstore::path(path,sizeof(path),cfg.world_slot,x,z);platformMkdir("/w0");
  assert(regionstore::append(path,regionstore::key(x,y,z),r.data()));
}
static void exact137(int x,int y,int z,const Raw137&r,int reserve=0){
  if(!visInside(x,y,z))return;
  auto &c=getRingColumn(x,z);
  if(chunkSubChunkIsResident(c,y))return;
  if(std::any_of(r.begin(),r.end(),[](uint8_t b){return b;})){
    assert(chunkTakeRecord(c,y,r.data(),reserve));c.nonempty_mask|=1U<<y;chunkSetSubChunkResidency(c,y,SUBCHUNK_RESIDENT_DATA);
  }else chunkSetSubChunkResidency(c,y,SUBCHUNK_RESIDENT_EMPTY);
}
static void fresh137(int width=12,int pairs=80){
  releaseWorldMemoryAfterSave();std::filesystem::remove_all("saves");std::filesystem::create_directories("saves");regionstore::invalidateCache();pending_verify=PendingVerify{};
  setDefaultConfig();cfg.world_slot=0;cfg.cols_xz=width;cfg.max_pool_slots=pairs;world_requested_pool_slots=-1;
  applyWorldPreset(4);worldSeed=42;fs_ready=true;world_ignore_stored_regions=false;
  world_binary_pool_enabled=world_inline_pool_enabled=true;vis_requested=true;
  assert(resetPoolAndGrid());vis_enabled=true;vis_stats={};
  ring_origin_cx=ring_origin_cz=stream_offset_x=stream_offset_z=0;
  player.x=4.5f*8;player.z=4.5f*8;player.y=24;player.yaw=0;player.pitch=-.2f;
}
static void fixture137(int cx,int cz,bool interior=false){
  Raw137 stone={};stone.fill(0x22);Raw137 air={};
  // All six neighbouring faces are known, except horizontal exterior
  // where the camera starts inside the window and outgoing rays terminate.
  for(int d=0;d<6;++d){int x=cx+vis_dirs[d][0],y=1+vis_dirs[d][1],z=cz+vis_dirs[d][2];exact137(x,y,z,d==3?air:stone);}
  const auto r=slab137(interior);auto k=visGlobal(cx,1,cz);save137(k.x,1,k.z,r);
  visBeginFrame(4);assert(loadSubChunkResult(cx,1,cz,"fixture")==LOAD_OK);visEndFrame();
  assert(visApprox(cx,1,cz));assert(chunkInline(getRingColumn(cx,cz),1));
}
static void shiftFixture(int limit){
  fresh137();vis_restore_limit=limit;
  for(int z:{1,3,5,7,9})fixture137(11,z);
  fixture137(11,11,true);assert((visMark(getRingColumn(11,11),1)&63)==0);
  uint32_t initial=vis_stats.restores;bool ok=false;int frames=0;
  for(;frames<24&&!ok;++frames){visBeginFrame(4);ok=shiftWorldRing(1,0);visEndFrame();}
  assert(ok);assert(vis_stats.restores-initial==5);
  for(int z:{1,3,5,7,9}){assert(live137(10,1,z)==slab137());assert(!visApprox(10,1,z));}
  assert(visApprox(10,1,11));
  // Dig through the exact restored material after an actual ring shift;
  // save/reload must keep all untouched voxels and the edited tunnel.
  auto dug=slab137();set137(dug,3,7,3,BLOCK_AIR);set137(dug,3,6,3,BLOCK_AIR);
  visBeginFrame(4);assert(worldSetVoxel(10*8+3,15,3*8+3,BLOCK_AIR));assert(worldSetVoxel(10*8+3,14,3*8+3,BLOCK_AIR));visEndFrame();
  assert(live137(10,1,3)==dug&&saveColumnIfDirty(10,3));Raw137 reloaded={};assert(readStoredSubchunk(10,1,3,reloaded.data())==1&&reloaded==dug);
  assert(vis_stats.peakReads<=unsigned(limit)&&vis_stats.peakChecks<=VIS_CHECK_CAP&&vis_stats.peakWork<=4);
  fprintf(stderr,"[RESTORE SHIFT] limit=%d frames=%d restores=%u queue=%u wait=%u checks=%u\n",limit,frames,vis_stats.restores,vis_stats.peakQueue,vis_stats.maxWait,vis_stats.peakChecks);
}
int main(){
  initTexturesAndPalette();
  for(int limit:{1,2,4})shiftFixture(limit);
  // Reversal: never restore abandoned former edge entries after the opposite
  // move is requested, even if pool addresses are reused.
  fresh137();vis_restore_limit=1;for(int z:{1,3,5,7,9})fixture137(11,z);
  visBeginFrame(4);assert(!shiftWorldRing(1,0));unsigned first=vis_stats.stepReads,queue=visQueueCount();
  assert(!shiftWorldRing(1,0));assert(vis_stats.stepReads==first&&visQueueCount()==queue);visEndFrame();unsigned done=vis_stats.restores;
  bool ok=false;for(int i=0;i<10&&!ok;++i){visBeginFrame(4);ok=shiftWorldRing(-1,0);visEndFrame();}
  assert(ok&&vis_stats.restores==done&&visQueueCount()==0);
  // Axis-by-axis diagonal commits retain correct physical-ring metadata.
  visBeginFrame(4);bool zshift=shiftWorldRing(0,1);visEndFrame();
  for(int i=0;i<10&&!zshift;++i){visBeginFrame(4);zshift=shiftWorldRing(0,1);visEndFrame();}
  assert(zshift);
  // A protected ring transition restores a far candidate before accepting it.
  fresh137();fixture137(10,9);visBeginFrame(4);assert(visApproach(10,9,4,4));visEndFrame();assert(!visApprox(10,1,9)&&live137(10,1,9)==slab137());
  // Deduplication and fixed cap, independent of physical slot values.
  fresh137();visBeginFrame(4);
  for(unsigned i=0;i<VIS_QUEUE_CAP;++i)assert(visEnqueue({(int32_t)i,0,0},VIS_SHIFT));
  assert(visEnqueue({0,0,0},VIS_SHIFT));assert(!visEnqueue({999,0,0},VIS_SHIFT));assert(visQueueCount()==VIS_QUEUE_CAP);visCancel(VIS_SHIFT);visEndFrame();assert(visQueueCount()==0);
  // Fog can change without any restore: unknown interior was always open.
  fresh137();fixture137(10,9);done=vis_stats.restores;
  unknown_fog=0;visBeginFrame(4);visEndFrame();unknown_fog=1;assert(vis_stats.restores==done);
  // Neighbor eviction exposing a substituted face is refused on read failure.
  g_test_read_hook=+[](int32_t x,int sy,int32_t z)->int{return x==10&&sy==1&&z==9?-1:0;};
  visBeginFrame(4);assert(!unloadSubChunk(11,1,9));visEndFrame();
  assert(visApprox(10,1,9)&&worldSubChunkIsKnown(11,1,9));g_test_read_hook=nullptr;
  visBeginFrame(4);assert(unloadSubChunk(11,1,9));visEndFrame();
  assert(!visApprox(10,1,9)&&live137(10,1,9)==slab137());
  // Actual dirty overlay, failed save and retry; restore on material query
  // before digging, then expose an exact dirt layer.
  fresh137();fixture137(10,9);
  visBeginFrame(4);assert(visMaterial(10,1,9,true));assert(worldSetVoxel(10*8+3,15,9*8+3,BLOCK_AIR));visEndFrame();
  auto edited=slab137();set137(edited,3,7,3,BLOCK_AIR);assert(live137(10,1,9)==edited);
  g_test_save_fail_hook=+[](int,int){return true;};assert(!saveColumnIfDirty(10,9));assert(live137(10,1,9)==edited);
  g_test_save_fail_hook=nullptr;assert(saveColumnIfDirty(10,9));Raw137 stored={};assert(readStoredSubchunk(10,1,9,stored.data())==1&&stored==edited);
  // All pairs at reserve floor, failed non-edit promotion preserves old bits.
  fresh137(12,32);fixture137(10,9);
  Raw137 packed={};for(int i=0;i<512;++i)visSetRaw(packed.data(),i,(i%3)+1);
  int vx=-1,vy=0,vz=0;
  for(int z=0;z<12&&poolFreeCount()>4;++z)for(int x=0;x<12&&poolFreeCount()>4;++x)for(int y=0;y<4&&poolFreeCount()>4;++y)
    if(!worldSubChunkIsKnown(x,y,z)){exact137(x,y,z,packed,4);vx=x;vy=y;vz=z;}
  assert(poolFreeCount()==4&&vx>=0);Raw137 substitute=live137(10,1,9);
  visBeginFrame(4);assert(!visMaterial(10,1,9,false));visEndFrame();
  assert(visApprox(10,1,9)&&live137(10,1,9)==substitute&&poolFreeCount()==4);
  visBeginFrame(4);assert(unloadSubChunk(vx,vy,vz));visEndFrame();
  visBeginFrame(4);assert(visMaterial(10,1,9,false));visEndFrame();assert(live137(10,1,9)==slab137()&&poolFreeCount()==4);
  puts("[BOUNDED] real shift, reversal, fog, eviction, dirty save, full pool retry and budget checks passed");
}

// Exercise the browser edge cache against actual binary sibling identities,
// edits, known-air/unloaded transitions and the ring's physical mapping.
#if !defined(HS_TEST_DEVICE)
#define ENGINE_BROWSER_LIMITS 1
#endif
#include "../../desktop/native_platform.h"
#if defined(ENGINE_BROWSER_LIMITS)
static void *browserWindowAllocate(size_t n){return calloc(1,n);}
static void browserWindowFree(void *p){free(p);}
static void *browserGuardAllocate(size_t n){return calloc(1,n);}
static void browserGuardFree(void *p){free(p);}
#endif
#include "../../firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <filesystem>

static void fresh() {
  releaseWorldMemoryAfterSave();setDefaultConfig();initTexturesAndPalette();
  cfg.cols_xz=5;
#if defined(ENGINE_BROWSER_LIMITS)
  browserPoolSlots=16;
#endif
  cfg.max_pool_slots=16;world_requested_pool_slots=-1;
  world_binary_pool_enabled=true;world_inline_pool_enabled=false;fs_ready=true;
  world_ignore_stored_regions=true;worldSeed=42;applyWorldPreset(4);
  assert(resetPoolAndGrid());
  stream_offset_x=stream_offset_z=ring_origin_cx=ring_origin_cz=0;
  for(int z=0;z<active_cols_xz;++z)for(int x=0;x<active_cols_xz;++x)
    for(int sy=0;sy<active_sub_y;++sy)chunkSetSubChunkResidency(getRingColumn(x,z),sy,SUBCHUNK_RESIDENT_EMPTY);
}
static void load(int x,uint8_t rawByte) {
  RawSubChunk raw={};memset(raw.voxels,rawByte,sizeof raw.voxels);subchunkRebuildPyramid(&raw);
  assert(worldCommitGenerated(getRingColumn(x,0),x,0,0,x,0,raw,"test",platformMicros())==LOAD_OK);
}
static void verifyTile(uint32_t key,int x,int z,int y,bool expectReuse) {
  HSTile tile={},current={};
  assert(hsReuseEdge(tile,key,x,z,y)==expectReuse);
  hsBuildTile(current,key,x,z,y);
  assert(tile.key==current.key&&tile.col==current.col);
  assert(tile.rows[0]==current.rows[0]&&tile.rows[1]==current.rows[1]);
}
int main(){
  std::filesystem::create_directories("saves");fresh();
  // Opposite occupancy patterns in siblings with the exact same slot revision.
  load(0,0x01);load(1,0x20);
  auto &a=getRingColumn(0,0),&b=getRingColumn(1,0);
  assert(a.slot_idx[0]==b.slot_idx[0]&&chunkBinaryTag(a,0)!=chunkBinaryTag(b,0));
  HSTile t={};assert(!hsReuseEdge(t,0,0,0,0));assert(hsRowMask(t,0)==0x55);
  verifyTile(0,0,0,0,true);
#if defined(ENGINE_BROWSER_LIMITS)
  PoolSlot resLast=INVALID_SLOT;const uint64_t planeRev=planeEdgeRevision(0,0,0,resLast);
  planeEdgeHistory.rememberMaterial(0,0,0,1,planeRev);
#endif
  // Same local key, different sibling of same pair; a revision-only check aliases.
  ring_origin_cx=1;assert(!hsReuseEdge(t,0,0,0,0));assert(hsRowMask(t,0)==0xaa);
#if defined(ENGINE_BROWSER_LIMITS)
  const uint64_t siblingRev=planeEdgeRevision(0,0,0,resLast);
  assert(siblingRev!=planeRev&&planeEdgeHistory.material(0,0,0,siblingRev)==0);
#endif
  verifyTile(0,0,0,0,true);
  ring_origin_cx=0;verifyTile(0,0,0,0,true); // physical record identity survives the remap
  assert(worldSetVoxel(0,0,0,0));verifyTile(0,0,0,0,false);verifyTile(0,0,0,0,true);
  // Transition empty -> unknown -> known air -> resident and back.
  uint32_t key=2;auto &c=getRingColumn(2,0);
  verifyTile(key,2,0,0,false);verifyTile(key,2,0,0,true);
  chunkSetSubChunkResidency(c,0,SUBCHUNK_UNLOADED);verifyTile(key,2,0,0,false);
  assert(hsReuseEdge(t,key,2,0,0)&&(t.key&HS_UNKNOWN));
  chunkSetSubChunkResidency(c,0,SUBCHUNK_RESIDENT_EMPTY);verifyTile(key,2,0,0,true); // canonical known air
  load(2,0x30);verifyTile(key,2,0,0,false);verifyTile(key,2,0,0,true);
  assert(unloadSubChunk(2,0,0));verifyTile(key,2,0,0,true); // canonical unknown
  load(2,0x04);verifyTile(key,2,0,0,false);
  // A high freefly Y (outside bitmask range) is safe and always known air.
  const int y=1024;uint32_t high=uint32_t(y)<<16;
  verifyTile(high,0,0,y,true);verifyTile(high,0,0,y,true);
  fresh();load(0,0x10);verifyTile(0,0,0,0,false);verifyTile(0,0,0,0,true);
  releaseWorldMemoryAfterSave();
  puts("[HSWEEP EDGE] compact slot invalidation, binary sibling identity, edit, ring remap, unknown/air, high Y and new-world reuse passed");
}

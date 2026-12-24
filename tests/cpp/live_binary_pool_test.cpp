// Exercise the live binary pool rather than the standalone survey allocator.
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <vector>

static void fresh(int slots,int cols,bool binary) {
  releaseWorldMemoryAfterSave(); setDefaultConfig();
  cfg.cols_xz=cols; cfg.max_pool_slots=slots; world_requested_pool_slots=-1;
  world_binary_pool_enabled=binary; world_inline_pool_enabled=false; world_surface_cap=-1; fs_ready=true;
  world_ignore_stored_regions=true; worldSeed=42; applyWorldPreset(4);
  assert(resetPoolAndGrid());
  stream_offset_x=stream_offset_z=ring_origin_cx=ring_origin_cz=0;
  for(int z=0;z<cols;++z)for(int x=0;x<cols;++x)for(int sy=0;sy<active_sub_y;++sy)
    chunkSetSubChunkResidency(getRingColumn(x,z),sy,SUBCHUNK_RESIDENT_EMPTY);
}
static void fillRaw(uint8_t *raw,int kinds) {
  for(int i=0;i<256;++i) raw[i]=((i*2)%kinds)|(((i*2+1)%kinds)<<4);
}
static void loadRaw(int x,int sy,int z,int kinds) {
  RawSubChunk raw={};fillRaw(raw.voxels,kinds);subchunkRebuildPyramid(&raw);
  assert(worldCommitGenerated(getRingColumn(x,z),x,sy,z,x,z,raw, "test", platformMicros())==LOAD_OK);
}
static int dataCount() {
  int n=0;
  for(int z=0;z<active_cols_xz;++z)for(int x=0;x<active_cols_xz;++x)
    n+=__builtin_popcount(getRingColumn(x,z).nonempty_mask);
  return n;
}
// Independent ownership audit, including extended overflow halves.
static void owners() {
  std::vector<int> units(2*active_pool_slots);
  for(int z=0;z<active_cols_xz;++z)for(int x=0;x<active_cols_xz;++x) {
    auto &c=getRingColumn(x,z);
    for(int sy=0;sy<active_sub_y;++sy) {
      if(!(c.nonempty_mask&(1U<<sy)))continue;
      if(chunkInline(c,sy))continue;
      auto slot=c.slot_idx[sy];assert(slot<active_pool_slots);
      if(chunkBinaryTag(c,sy)){assert(++units[chunkHalf(c,sy)-1]==1);}
      else {
        assert(++units[2*slot]==1);assert(++units[2*slot+1]==1);
        if(chunkExtended(c,sy))assert(++units[chunkFull(c,sy).hi-1]==1);
      }
    }
  }
  int used=0;
  for(int slot=0;slot<active_pool_slots;++slot) {
    const auto word=slot>>5;const auto bit=1U<<(slot&31);
    const bool split=pool_split_words[word]&bit,free=pool_free_words[word]&bit;
    for(int h=0;h<2;++h){const bool allocated=!free&&(!split||(pool_half_used_words[h][word]&bit));assert(allocated==(units[2*slot+h]!=0));used+=allocated;}
  }
  assert(used==2*active_pool_slots-poolFreeHalves());
}
int main() {
  std::filesystem::create_directories("saves");initTexturesAndPalette();
  BinarySubChunk bytes={};
  binaryStoreFrom(bytes,[](int i)->uint8_t{return i&1?255:200;},200,255);
  for(int i=0;i<512;++i)assert(binaryVoxel(bytes,i&7,i>>6,(i>>3)&7)==(i&1?255:200));
  fresh(16,5,true);
  loadRaw(0,0,0,2);loadRaw(1,0,0,2);
  auto &a=getRingColumn(0,0), &b=getRingColumn(1,0);
  assert(a.slot_idx[0]==b.slot_idx[0]&&chunkHalf(a,0)!=chunkHalf(b,0));
  assert(worldGetVoxel(1,0,0)==1 && worldGetVoxel(9,0,0)==1);
  assert(worldSetVoxel(1,0,0,2));assert(!chunkBinaryTag(a,0));assert(chunkBinaryTag(b,0));
  assert(worldGetVoxel(1,0,0)==2 && worldGetVoxel(9,0,0)==1);
  assert(worldSetVoxel(2,0,0,3));assert(worldSetVoxel(3,0,0,4));assert(chunkExtended(a,0));
  uint8_t snapshot[256];chunkUnpack(a,0,snapshot);owners();
  // Flush through the live storage path, including failure preservation.
  world_ignore_stored_regions=false;g_test_save_fail_hook=+[](int,int){return true;};
  assert(!unloadSubChunk(0,0,0));assert(a.dirty&1);assert(chunkMatchesRaw(a,0,snapshot));
  g_test_save_fail_hook=nullptr;assert(unloadSubChunk(0,0,0));
  assert(loadSubChunkResult(0,0,0,"test")==LOAD_OK);assert(chunkMatchesRaw(a,0,snapshot));owners();
  // Binary itself must persist exactly through R55 and remain dirty on failure.
  assert(worldSetVoxel(10,0,0,1)); assert(chunkBinaryTag(b,0)); uint8_t binarySnapshot[256];
  chunkUnpack(b,0,binarySnapshot);
  g_test_save_fail_hook=+[](int,int){return true;};
  assert(!unloadSubChunk(1,0,0)); assert(b.dirty&1);
  assert(chunkMatchesRaw(b,0,binarySnapshot)); g_test_save_fail_hook=nullptr;
  assert(unloadSubChunk(1,0,0));assert(loadSubChunkResult(1,0,0,"test")==LOAD_OK);
  assert(chunkBinaryTag(b,0)&&chunkMatchesRaw(b,0,binarySnapshot));
  // Free a binary sibling without touching a colocated overflow/owner.
  assert(unloadSubChunk(1,0,0));owners();
  // All-air edit releases only its own half.
  assert(worldSetVoxel(8,8,8,1));assert(worldSetVoxel(8,8,8,0));
  assert(chunkSubChunkResidency(getRingColumn(1,1),1)==SUBCHUNK_RESIDENT_EMPTY);owners();
  fresh(16,5,true);
  // Fill the ordinary streaming budget with binary chunks. At most 24
  // records occupy 12 pairs; the four whole reserve pairs remain free.
  for(int i=0;i<24;++i)loadRaw((i/4)%5,i%4,(i/4)/5,2);
  assert(poolFreeCount()==4 && dataCount()==24);owners();
  RawSubChunk raw={};fillRaw(raw.voxels,2);subchunkRebuildPyramid(&raw);
  // no open half, cannot spend a reserve pair on streaming
  auto &c=getRingColumn(0,3);
  assert(worldCommitGenerated(c,0,0,3,0,3,raw,"test",platformMicros())==LOAD_POOL_FULL);
  assert(poolFreeCount()==4);
  // Spend the reserve on actual edits, then check rollback under full pressure.
  for(int i=0;i<8;++i)assert(worldSetVoxel(8*(i/4),8*(i%4),16,1));
  assert(poolFreeCount()==0);owners();
  assert(worldSetVoxel(0,0,0,1));
  uint8_t before[256]; chunkUnpack(getRingColumn(0,0),0,before);
  assert(!worldSetVoxel(1,0,0,2));assert(getRingColumn(0,0).dirty&1);assert(chunkMatchesRaw(getRingColumn(0,0),0,before));owners();
  // Fragmentation: release all but the target sibling from every pair. A
  // free half is not a packed destination; a free *own* sibling permits growth.
  for(int i=2;i<24;i+=2) {
    // These edits are clean; unload one of the two records in each pair.
    int x=(i/4)%5,z=(i/4)/5,sy=i%4;
    assert(unloadSubChunk(x,sy,z));
  }
  assert(poolFreeCount()==0 && poolFreeHalves()>0); owners();
  assert(!worldSetVoxel(1,0,0,2));assert(chunkMatchesRaw(getRingColumn(0,0),0,before));
  assert(unloadSubChunk(0,1,0)); // target sibling is now free
  assert(worldSetVoxel(1,0,0,2));assert(!chunkBinaryTag(getRingColumn(0,0),0));
  assert(worldGetVoxel(1,0,0)==2); owners();
  // Rendering parity: same exact generated geometry, sufficient pool to cover
  // the same visible snapshot. Every renderer must retain its own checksum.
  uint32_t hashes[4]={};
  for(int mode=0;mode<2;++mode) {
    fresh(100,5,mode!=0);
    for(int z=0;z<5;++z)for(int x=0;x<5;++x)loadRaw(x,0,z,2);
    player.x=20.5f;player.z=20.5f;player.y=10;player.yaw=.6f;player.pitch=-.4f;
    cfg.max_ray_steps=64;cfg.interlaced_lcd=false;
    rebuildRenderYBounds();owners();
    for(int r=0;r<5;++r) {
      renderer_mode=r;vertical_sweep=r==1;plane_width=16;
      if(r>=2)assert(preparePlaneLanes(16));
      engineRenderViewport();uint32_t h=2166136261u;
      for(auto px:native_framebuffer)h=(h^px)*16777619u;
      if(!mode)hashes[r]=h;else assert(hashes[r]==h);
    }
  }
  puts("[BINARY] exact voxel, all-air, sibling, promotion, dirty-save, reserve, rollback, renderer parity OK");
  return 0;
}

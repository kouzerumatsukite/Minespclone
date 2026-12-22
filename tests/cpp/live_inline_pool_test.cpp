// Exercise the actual engine and storage, using binary test fixtures.
#define main binary_fixture_main
#include "live_binary_pool_test.cpp"
#undef main
static RawSubChunk slab(int id,int height) {
  RawSubChunk raw={}; memset(raw.voxels,id|(id<<4),height*32);
  subchunkRebuildPyramid(&raw); return raw;
}
static void putSlab(int x,int y,int z,int id,int height) {
  auto raw=slab(id,height);
  assert(worldCommitGenerated(getRingColumn(x,z),x,y,z,x,z,raw,"test",platformMicros())==LOAD_OK);
}
int main() {
  std::filesystem::create_directories("saves");initTexturesAndPalette();
  assert(inlineSlabEncode(31,8)==255);
  for(int y=0;y<8;++y)assert(inlineSlabVoxel(255,y)==31);
  fresh(16,5,true);world_inline_pool_enabled=true;
  for(int h=1;h<=8;++h) {
    auto raw=slab(2,h);uint8_t ref=0;
    assert(inlineSlabFind(raw.voxels,ref)&&ref==inlineSlabEncode(2,h));
    int x=(h-1)%5,z=(h-1)/5;putSlab(x,0,z,2,h);
    auto &c=getRingColumn(x,z);assert(chunkInline(c,0));assert(chunkMatchesRaw(c,0,raw.voxels));
    assert(chunkYMask(c,0)==((1U<<h)-1));uint8_t copy[256];chunkUnpack(c,0,copy);assert(!memcmp(copy,raw.voxels,256));
    for(int y=0;y<8;++y)for(int vz=0;vz<8;++vz)for(int vx=0;vx<8;++vx) {
      assert(worldGetVoxel(8*x+vx,y,8*z+vz)==(y<h?2:0));
      assert(chunkVertical(c,0,vx,vz)==((1U<<h)-1));
    }
    raw.voxels[0]^=1;assert(!inlineSlabFind(raw.voxels,ref));
    raw=slab(2,h);raw.voxels[1]=0;assert(!inlineSlabFind(raw.voxels,ref));
    raw=slab(2,h);raw.voxels[(h-1)*32+3]=0x02;assert(!inlineSlabFind(raw.voxels,ref));
  }
  auto air=slab(0,0);uint8_t ref;assert(!inlineSlabFind(air.voxels,ref));
  assert(poolFreeCount()==16);owners();
  // Slot payload deliberately collides with real slot indices.
  auto &a=getRingColumn(0,0); assert(worldSetVoxel(0,0,0,0));
  assert(!chunkInline(a,0));assert(worldGetVoxel(0,0,0)==0);
  assert(worldSetVoxel(0,0,0,2));assert(chunkInline(a,0));assert(poolFreeCount()==16);owners();
  // Dirty inline saves use ordinary R55 raw representation.
  world_ignore_stored_regions=false;g_test_save_fail_hook=+[](int,int){return true;};
  assert(!unloadSubChunk(0,0,0));assert(a.dirty&1);assert(chunkInline(a,0));
  g_test_save_fail_hook=nullptr;assert(unloadSubChunk(0,0,0));assert(loadSubChunkResult(0,0,0,"test")==LOAD_OK);
  assert(chunkInline(a,0)&&worldGetVoxel(0,0,0)==2);owners();
  fresh(16,5,true);world_inline_pool_enabled=true;
  putSlab(0,0,0,3,8);
  // Fill all stream-eligible pairs, including the four-pair reserve check.
  for(int i=1;i<=24;++i)loadRaw((i/4)%5,i%4,(i/4)/5,2);
  assert(poolFreeCount()==4);putSlab(0,0,3,3,8);assert(poolFreeCount()==4);owners();
  for(int i=0;i<8;++i)assert(worldSetVoxel(8*(i/4),8*(i%4),16,1));
  assert(poolFreeCount()==0);auto &c=getRingColumn(0,0);assert(chunkInline(c,0));
  assert(!worldSetVoxel(0,0,0,0));assert(chunkInline(c,0)&&worldGetVoxel(0,0,0)==3);owners();
  fresh(100,5,true);
  uint32_t hashes[4]={};
  for(int mode=0;mode<2;++mode) {
    fresh(100,5,true);world_inline_pool_enabled=mode;
    for(int z=0;z<5;++z)for(int x=0;x<5;++x)putSlab(x,0,z,2,1+(x+z)%8);
    player.x=20.5f;player.z=20.5f;player.y=10;player.yaw=.6f;player.pitch=-.4f;
    cfg.max_ray_steps=64;cfg.interlaced_lcd=false;rebuildRenderYBounds();owners();
    for(int r=0;r<4;++r) {
      renderer_mode=r;vertical_sweep=r==1;plane_width=16;
      if(r>=2)assert(preparePlaneLanes(16));
      engineRenderViewport();uint32_t h=2166136261u;
      for(auto px:native_framebuffer)h=(h^px)*16777619u;
      if(!mode)hashes[r]=h;else assert(hashes[r]==h);
    }
  }
  // Collision uses inline material through the real physics entry point.
  fresh(16,5,true);world_inline_pool_enabled=true;putSlab(3,0,2,2,8);
  player.x=23.6f;player.y=3;player.z=20.5f;player.yaw=0;player.pitch=0;
  player.freefly=true;player.noclip=false;world_chunks_frozen=true;
  engineStepPhysics(.1f,1,1,0,false,false,false,false);
  assert(player.x==23.6f);world_chunks_frozen=false;
  // Remove all 64 voxels of a one-layer slab, then confirm known air.
  fresh(16,5,true);world_inline_pool_enabled=true;putSlab(0,0,0,2,1);
  for(int z=0;z<8;++z)for(int x=0;x<8;++x)assert(worldSetVoxel(x,0,z,0));
  assert(chunkSubChunkResidency(getRingColumn(0,0),0)==SUBCHUNK_RESIDENT_EMPTY);assert(poolFreeCount()==16);owners();
  puts("[INLINE] all heights, exact voxels, dirty reload, failed promotion, reserve, parity and known air OK");
}

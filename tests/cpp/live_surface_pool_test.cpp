// Exercises production codec, real pool transactions and all renderer paths.
#define main binary_fixture_main
#include "live_binary_pool_test.cpp"
#undef main

static void voxelSet(RawSubChunk &r,int i,uint8_t id) {subchunkSetVoxelRaw(&r,i&7,i>>6,(i>>3)&7,id);}
static RawSubChunk grass() {
  RawSubChunk r={};for(int c=0;c<64;++c){voxelSet(r,c,3);voxelSet(r,64+c,3);voxelSet(r,128+c,4);}
  subchunkRebuildPyramid(&r);return r;
}
static void put(int x,int sy,int z,RawSubChunk &r) {
  subchunkRebuildPyramid(&r);assert(worldCommitGenerated(getRingColumn(x,z),x,sy,z,x,z,r,"test",platformMicros())==LOAD_OK);
}
static void verify(const ChunkColumn &c,int sy,const RawSubChunk &r) {
  assert(chunkMatchesRaw(c,sy,r.voxels));uint8_t back[256];chunkUnpack(c,sy,back);assert(!memcmp(back,r.voxels,256));
  SubChunk expected={};subchunkRebuildPyramidRaw(&expected,r.voxels);
  assert(chunkYMask(c,sy)==expected.y_summary);
  for(int z=0;z<8;++z)for(int x=0;x<8;++x) {
    assert(chunkVertical(c,sy,x,z)==expected.vertical_mask[z*8+x]);
    assert(chunkCoarse(c,sy,4,x,z)==expected.y4[(z>>2)*2+(x>>2)]);
    assert(chunkCoarse(c,sy,2,x,z)==expected.y2[(z>>1)*4+(x>>1)]);
    for(int y=0;y<8;++y)assert(chunkVoxel(c,sy,x,y,z)==subchunkGetVoxel(&r,x,y,z));
  }
}
static void codecCheck() {
  RawSubChunk tie={};memset(tie.voxels,0x33,224);memset(tie.voxels+224,0x44,32);
  voxelSet(tie,0,7);SurfacePoolChoice tieChoice;
  assert(surfacePoolChoose(tie.voxels,14,tieChoice)&&!tieChoice.surface&&tieChoice.count==1);

  // Independent brute-force mismatch oracle over the raw material domain.
  for(int sample=0;sample<500;++sample) {
    RawSubChunk r={};uint32_t rnd=1+sample;
    auto next=[&](){return rnd=rnd*1664525U+1013904223U;};
    for(int c=0;c<64;++c) {
      int h=1+(next()>>24)%8;for(int y=0;y<h;++y)
        voxelSet(r,64*y+c,y==h-1?4:3);
    }
    for(int i=0;i<sample%22;++i)voxelSet(r,(next()>>16)&511,(next()>>24)&15);
    uint8_t pal[4];int kinds=rawKinds(r.voxels,pal);if(kinds<=2)continue;
    int best[2]={513,513}, top[64];
    for(int c=0;c<64;++c){top[c]=-1;for(int y=0;y<8;++y)if(rawVoxelAt(r.voxels,y*64+c))top[c]=y;}
    for(int a=0;a<16;++a)for(int b=a+1;b<16;++b) {
      int miss=0;bool valid=true;
      for(int i=0;i<512;++i){int id=rawVoxelAt(r.voxels,i);if(!id&&a!=0){valid=false;break;}miss+=id!=a&&id!=b;}
      if(valid&&miss<best[0])best[0]=miss;
    }
    for(int a=1;a<16;++a)for(int b=1;b<16;++b)if(a!=b){
      int miss=0;for(int i=0;i<512;++i){int id=rawVoxelAt(r.voxels,i);if(id&&id!=a&&!(id==b&&top[i&63]==i/64))++miss;}
      if(miss<best[1])best[1]=miss;
    }
    for(int cap : {0,3,14}) {
      SurfacePoolChoice q;bool ok=surfacePoolChoose(r.voxels,cap,q);
      bool ordinary=best[0]<=cap,surface=best[1]<=cap&&best[1]<=11;
      assert(ok==(ordinary||surface));
      if(ok){bool wantSurface=surface&&(!ordinary||best[1]<best[0]);assert(q.surface==wantSurface&&q.count==best[wantSurface]);
        BinarySubChunk b={};surfacePoolStore(b,r.voxels,q);
        for(int i=0;i<512;++i)assert(binaryVoxel(b,i&7,i>>6,(i>>3)&7)==rawVoxelAt(r.voxels,i));
        assert(surfacePoolCount(b)==q.count);
      }
    }
  }
}
int main() {
  assert(world_binary_pool_enabled && world_inline_pool_enabled && world_surface_cap == 14);
  std::filesystem::create_directories("saves");initTexturesAndPalette();codecCheck();
  fresh(32,5,true);world_inline_pool_enabled=true;world_surface_cap=14;
  auto raw=grass();put(0,0,0,raw);put(1,0,0,raw);
  auto &a=getRingColumn(0,0),&b=getRingColumn(1,0);
  assert(a.slot_idx[0]==b.slot_idx[0] && chunkHalf(a,0)!=chunkHalf(b,0));
  assert(chunkBinary(a,0).mode==128);verify(a,0,raw);owners();
  auto original=raw;
  assert(worldSetVoxel(0,3,0,7));voxelSet(raw,192,7);
  assert(surfacePoolCount(chunkBinary(a,0))==2);verify(a,0,raw);verify(b,0,original);
  assert(worldSetVoxel(0,3,0,0));raw=original;assert(chunkBinary(a,0).mode==128);verify(a,0,raw);
  assert(worldSetVoxel(0,1,0,0));voxelSet(raw,64,0);
  for(int y=0;y<3;++y){assert(worldSetVoxel(1,y,0,0));voxelSet(raw,y*64+1,0);}
  assert(worldSetVoxel(0,3,0,7));voxelSet(raw,192,7);
  verify(a,0,raw);owners();
  // save failure and actual R55 overlay read, then load with opt-in disabled
  world_ignore_stored_regions=false;g_test_save_fail_hook=+[](int,int){return true;};
  assert(!unloadSubChunk(0,0,0));assert(a.dirty&1);verify(a,0,raw);
  g_test_save_fail_hook=nullptr;assert(unloadSubChunk(0,0,0));
  assert(loadSubChunkResult(0,0,0,"test")==LOAD_OK);assert(surfacePoolCount(chunkBinary(a,0))>0);verify(a,0,raw);
  assert(unloadSubChunk(0,0,0));world_surface_cap=-1;
  verify(b,0,original);assert(loadSubChunkResult(0,0,0,"test")==LOAD_OK);assert(!chunkBinaryTag(a,0));verify(a,0,raw);owners();
  // Maximum surface and ordinary lists, last index and overflow fallback.
  fresh(32,5,true);world_surface_cap=14;
  auto &aa=getRingColumn(0,0),&bb=getRingColumn(1,0);
  RawSubChunk sr=grass();for(int i=0;i<11;++i)voxelSet(sr,i,7);
  put(0,0,0,sr);assert(chunkBinary(aa,0).mode&128);assert(surfacePoolCount(chunkBinary(aa,0))==11);verify(aa,0,sr);
  assert(worldSetVoxel(3,0,1,7));voxelSet(sr,11,7);assert(!chunkBinaryTag(aa,0));verify(aa,0,sr);
  RawSubChunk ordinary={};for(int i=0;i<512;++i)voxelSet(ordinary,i,i&1?2:3);
  for(int i=0;i<14;++i)voxelSet(ordinary,i==13?511:i*3,7+i%3);
  put(1,0,0,ordinary);assert(!(chunkBinary(bb,0).mode&128));assert(surfacePoolCount(chunkBinary(bb,0))==14);verify(bb,0,ordinary);
  assert(worldSetVoxel(8+7,7,6,7));voxelSet(ordinary,7*64+6*8+7,7);assert(chunkExtended(bb,0));verify(bb,0,ordinary);owners();
  // Precedence: exact air, inline and ordinary binary take no extra search/storage.
  world_inline_pool_enabled=true;
  RawSubChunk uniform={};memset(uniform.voxels,0x33,256);put(2,0,0,uniform);
  assert(chunkInline(getRingColumn(2,0),0));
  auto simple=grass();for(int i=0;i<512;++i)if(rawVoxelAt(simple.voxels,i)==4)voxelSet(simple,i,3);
  // Break uniform slab so the ordinary air/solid record is selected.
  voxelSet(simple,0,0);put(3,0,0,simple);assert(chunkBinary(getRingColumn(3,0),0).mode==0);
  RawSubChunk empty={};put(4,0,0,empty);assert(chunkSubChunkResidency(getRingColumn(4,0),0)==SUBCHUNK_RESIDENT_EMPTY);
  verify(getRingColumn(3,0),0,simple);owners();
  // Reserve and full-pressure rollback, including a sibling already in use.
  fresh(16,5,true);world_surface_cap=0;
  auto r=grass();for(int i=0;i<24;++i)put((i/4)%5,i%4,(i/4)/5,r);
  assert(poolFreeCount()==4);owners();
  assert(worldCommitGenerated(getRingColumn(0,3),0,0,3,0,3,r,"test",platformMicros())==LOAD_POOL_FULL);
  for(int i=0;i<8;++i)assert(worldSetVoxel(8*(i/4),8*(i%4),16,1));
  assert(poolFreeCount()==0);
  // A real edit within the existing surface representation, then restore its value.
  assert(worldSetVoxel(0,0,0,0));assert(worldSetVoxel(0,0,0,3));
  assert(!worldSetVoxel(0,3,0,7));verify(getRingColumn(0,0),0,r);assert(getRingColumn(0,0).dirty&1);owners();
  assert(unloadSubChunk(0,1,0));assert(worldSetVoxel(0,3,0,7));voxelSet(r,192,7);
  assert(!chunkBinaryTag(getRingColumn(0,0),0));verify(getRingColumn(0,0),0,r);owners();
  // Exact framebuffer parity with gaps and sparse exceptions; all renderers.
  uint32_t hashes[5]={};
  for(int mode : {-1,14}) {
    fresh(100,5,true);world_surface_cap=mode;
    for(int z=0;z<5;++z)for(int x=0;x<5;++x){auto t=grass();voxelSet(t,192,7);voxelSet(t,64+(x+z),0);put(x,0,z,t);verify(getRingColumn(x,z),0,t);}
    player.x=20.5f;player.z=20.5f;player.y=8;player.yaw=.6f;player.pitch=-.6f;
    cfg.max_ray_steps=128;cfg.interlaced_lcd=false;rebuildRenderYBounds();owners();
    for(int rm=0;rm<5;++rm){renderer_mode=rm;vertical_sweep=rm==1;plane_width=16;if(rm>=2)assert(preparePlaneLanes(16));
      g_bench.render_failed=false;engineRenderViewport();assert(!g_bench.render_failed);uint32_t h=2166136261u;for(auto px:native_framebuffer)h=(h^px)*16777619u;
      if(mode<0)hashes[rm]=h;else assert(hashes[rm]==h);}
  }
  puts("[SURFACE LIVE] oracle, boundaries, all voxels/summaries, sibling, reserve, save failure, promotion and renderer parity OK");
}

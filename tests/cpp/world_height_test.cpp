// Reuse the native fixture's fault-injectable in-memory LittleFS and renderer.
#define MINESPCLONE_TEST_HOOKS 1
#define main legacy_native_test_main
#include "native_test.cpp"
#undef main

static auto namespaceSnapshot(const char* prefix) {
  std::map<std::string,std::vector<uint8_t>> result;
  for(const auto& e:files)if(e.first.rfind(prefix,0)==0)result.insert(e);
  return result;
}
static void initHeight(int h,int slot) {
  setDefaultConfig(); cfg.world_h=h;cfg.world_slot=slot;cfg.cols_xz=5;cfg.max_pool_slots=96;
  worldSeed=0x12345678;generatorVersion=CURRENT_GENERATOR;
  fs_ready=true;testHeap=1000000;failAt=-1;mutation=0;regionstore::invalidateCache();
  assert(initNewWorld());assert(active_world_h==h&&active_sub_y==h/8);
  assert(cfg.world_slot==slot%3+(h==32?0:3));
}
static void loadLayer(int cx,int sy,int cz){assert(loadSingleSubChunk(cx,sy,cz));}
static void checkBankRecords(int h) {
  const int layers=h/8;
  for(int i=0;i<layers;i+=4){
    for(int x:{-5,-4,3,4}){
      char path[64];regionstore::path(path,sizeof(path),cfg.world_slot,x,-3,i);
      uint8_t data[256],actual[256];memset(data,0x11*(i/4+2),sizeof(data));
      unsigned key=regionstore::key(x,i,-3);
      assert(key<64&&regionstore::append(path,key,data));
      assert(regionstore::scan(path,key,actual)==1&&!memcmp(data,actual,256));
      int32_t rx,rz;bool dirty;int bank;
      assert(regionstore::parseRegionPath(path,rx,rz,dirty,&bank)&&bank==i/4&&!dirty);
    }
  }
  assert(regionstore::compactWorld("/t0",-1,0,nullptr));
  for(int i=0;i<layers;i+=4)for(int x:{-5,-4,3,4}){
    char path[64];regionstore::path(path,sizeof(path),cfg.world_slot,x,-3,i);
    uint8_t data[256];assert(regionstore::scan(path,regionstore::key(x,i,-3),data)==1);
    for(auto v:data)assert(v==0x11*(i/4+2));
  }
}
static void checkBankFaults(){
  // Each valid overlay remains authoritative after any mutation interruption
  // in compaction, including the two renames and overlay cleanup.
  for(int bank=0;bank<4;++bank){
    char path[64];regionstore::path(path,sizeof(path),3,-13,19,bank*4);
    unsigned k=regionstore::key(-13,bank*4,19), k2=regionstore::key(-12,bank*4,19);
    uint8_t old[256],edit[256],actual[256];memset(old,0x22,256);memset(edit,0x77,256);
    assert(regionstore::append(path,k,old));assert(regionstore::append(path,k2,old));assert(regionstore::compact(path));
    assert(regionstore::append(path,k,edit));assert(regionstore::append(path,k2,nullptr));
    const auto checkpoint=files;
    for(int fault=0;fault<20;++fault){
      files=checkpoint;regionstore::invalidateCache();failAt=fault;mutation=0;
      (void)regionstore::compact(path);failAt=-1;regionstore::invalidateCache();
      assert(regionstore::scan(path,k,actual)==1&&!memcmp(actual,edit,256));
      assert(regionstore::scan(path,k2,actual)==1);for(auto v:actual)assert(v==0);
      assert(regionstore::compact(path));
    }
    // Corrupt rather than merely torn overlay must not be read as generated air.
    char dirty[64];regionstore::variant(dirty,path,"_dirty.r55");
    files[dirty]=std::vector<uint8_t>(19,0xAA);regionstore::invalidateCache();
    assert(regionstore::scan(path,k,actual)<0);files.erase(dirty);regionstore::invalidateCache();
  }
}
static RawSubChunk generated(int x,int z,int sy,int h){
  RawSubChunk r={};
  assert(generateSubchunk(x,z,sy,h,[&](int a,int b,int c,uint8_t v){subchunkSetVoxelRaw(&r,a,b&7,c,v);return true;},
      [&](int a,int b,int c){return subchunkGetVoxel(&r,a,b&7,c);}));
  return r;
}
static void treeWitness(){
  applyWorldPreset(1);worldSeed=2;generatorVersion=CURRENT_GENERATOR;
  for(int z=-1064;z<=-1048;z+=8)for(int x=-680;x<=-664;x+=8){
    for(int sy=0;sy<4;++sy){auto a=generated(x,z,sy,32);
      for(int h:{64,128}){auto b=generated(x,z,sy,h);assert(!memcmp(a.voxels,b.voxels,256));}}
    for(int sy=4;sy<16;++sy){auto a=generated(x,z,sy,128);for(auto v:a.voxels)assert(v==0);}
  }
}
static int failUpper(int32_t,int sy,int32_t){return sy>=8?-1:0;}
static void frameAt(int y) {
  // Build a flat, opaque wall in the upper bank and view it horizontally.
  const int cx=2,cz=2,sy=y/8;
  for(int z=1;z<=3;++z)for(int x=1;x<=3;++x)for(int layer=sy>0?sy-1:sy;layer<=sy+1&&layer<active_sub_y;++layer)loadLayer(x,layer,z);
  for(int z=12;z<28;++z)for(int yy=y-2;yy<=y+2&&yy<active_world_h;++yy)
    if(yy>=0)assert(worldSetVoxel(23,yy,z,BLOCK_PLANKS));
  player.x=20.5f;player.z=20.5f;player.y=float(y)-1.62f;player.yaw=0;player.pitch=0;
  cfg.interlaced_lcd=false;cfg.fog_enabled=false;cfg.show_crosshair=false;plane_width=16;
  for(int fog:{0,1}){
    unknown_fog=fog;uint32_t h[5]={};uint16_t center[5]={};
    for(int mode=0;mode<5;++mode){
      renderer_mode=mode;vertical_sweep=mode==1;
      if(mode>=2)assert(preparePlaneLanes(16));
      memset(framebuffer,0,sizeof framebuffer);engineRenderViewport();h[mode]=checksum();center[mode]=framebuffer[56*128+64];
      // Centre sees the wall, not the sky; the two Plane layouts agree exactly.
      printf("[HEIGHT] y=%d fog=%d renderer=%d frame=%08x center=%04x\n",y,fog,mode,h[mode],framebuffer[56*128+64]);
    }
    assert(h[2]==h[3]); assert(h[0]==h[2]); assert(h[0]==h[4]);
    assert(center[0]==center[1]&&center[0]==center[2]&&center[0]==center[3]&&center[0]==center[4]);
    assert(center[0]!=renderSky(0));
  }
  unknown_fog=false;
  renderer_mode=0;vertical_sweep=false;
  RayHit hit={};traceCrosshairRay(int(20.5f*FP_ONE),y*FP_ONE,int(20.5f*FP_ONE),65536,0,0,&hit);
  assert(hit.hit&&hit.vx==23&&hit.vy==y&&hit.block_id==BLOCK_PLANKS);
  // A solid wall in this bank blocks horizontal physics movement.
  player.x=22.5f;player.z=20.5f;player.y=float(y)-1.0f;
  player.noclip=player.freefly=false;player.vy=0;world_chunks_frozen=true;
  engineStepPhysics(0.1f,worldNowMs(),1.0f,0,false,false,false,false);
  assert(player.x<23.0f);world_chunks_frozen=false;
}
static void checkTallSliceIdentity() {
  assert(active_world_h==128);
  world_binary_pool_enabled=true;world_inline_pool_enabled=true;
  const int cx=1,cz=0,x=8,z=0;
  // Same local Y in distinct banks, each with different occupancy.
  for(int layer:{4,8,12})loadLayer(cx,layer,cz);
  assert(worldSetVoxel(x,32,z,BLOCK_STONE));
  assert(worldSetVoxel(x+1,64,z,BLOCK_GLASS));
  for(int a=0;a<8;++a)for(int b=0;b<8;++b)
    assert(worldSetVoxel(x+a,96,z+b,BLOCK_PLANKS));
  auto &c=getRingColumn(cx,cz);
  assert(chunkBinaryTag(c,4)!=0&&chunkBinaryTag(c,4)!=3);
  assert(chunkBinaryTag(c,8)!=0&&chunkBinaryTag(c,8)!=3);
  assert(chunkInline(c,12));
  auto check=[&](int y,unsigned expected){
    const uint32_t key=(uint32_t(y)<<16)|(uint32_t(cz)<<8)|cx;
    HSTile a={},b={};hsBuildTile(a,key,cx,cz,y);(void)hsReuseEdge(b,key,cx,cz,y);
    assert(hsRowMask(a,0)==expected&&hsRowMask(b,0)==expected);
  };
  for(int i=0;i<2;++i){check(32,1);check(64,2);check(96,255);}
  assert(worldSetVoxel(x,32,z,BLOCK_AIR));check(32,0);check(64,2);check(96,255);
  assert(worldSetVoxel(x,96,z,BLOCK_AIR));check(96,254);check(64,2);
  // Exact surface + sparse exceptions in a nonzero bank use the bank-aware
  // slot accessor too; a fourth material remains exact after an in-place edit.
  loadLayer(cx,10,cz);
  for(int dz=0;dz<8;++dz)for(int dx=0;dx<8;++dx){
    assert(worldSetVoxel(x+dx,80,z+dz,BLOCK_STONE));
    assert(worldSetVoxel(x+dx,81,z+dz,BLOCK_GRASS));
  }
  assert(chunkBinaryTag(c,10)!=0&&chunkBinaryTag(c,10)!=3);
  assert(chunkBinary(c,10).mode&128);
  assert(worldSetVoxel(x,80,z,BLOCK_DIRT));
  assert(surfacePoolCount(chunkBinary(c,10))==1);
  for(int dz=0;dz<8;++dz)for(int dx=0;dx<8;++dx){
    assert(chunkVoxel(c,10,dx,0,dz)==(dx||dz?BLOCK_STONE:BLOCK_DIRT));
    assert(chunkVoxel(c,10,dx,1,dz)==BLOCK_GRASS);
  }
  world_binary_pool_enabled=false;world_inline_pool_enabled=false;world_surface_cap=-1;
}
static void checkPoolPressure(int h) {
  const int sy=h/8-1,x=32,z=32,cx=x/8,cz=z/8,y=sy*8;
  // An empty upper slab is known air, not a hidden allocation.
  loadLayer(cx,sy,cz);
  assert(!chunkNonempty(getRingColumn(cx,cz),sy));
  loadLayer(3,sy,3);
  assert(worldSetVoxel(24,y,24,BLOCK_GLASS));
  auto &dirty=getRingColumn(3,3);
  assert(chunkDirty(dirty,sy));
  std::vector<PoolSlot> held;
  for(PoolSlot q=poolTake();q!=INVALID_SLOT;q=poolTake())held.push_back(q);
  assert(poolFreeCount()==0 && !held.empty());
  assert(!worldSetVoxel(x,y,z,BLOCK_PLANKS));
  assert(worldGetVoxel(x,y,z)==BLOCK_AIR && !chunkDirty(getRingColumn(cx,cz),sy));
  // Fail the actual overlay mutation under full-pool pressure: a dirty slab
  // cannot be evicted and its acknowledged in-memory material must survive.
  failAt=0;mutation=0;assert(!saveColumnIfDirty(3,3));
  assert(!unloadSubChunk(3,sy,3));
  assert(chunkDirty(dirty,sy)&&worldGetVoxel(24,y,24)==BLOCK_GLASS);
  failAt=-1;save_backoff_active=false;
  poolRelease(held.back());held.pop_back();
  assert(worldSetVoxel(x,y,z,BLOCK_PLANKS));assert(poolFreeCount()==0);
  assert(saveColumnIfDirty(3,3));assert(saveColumnIfDirty(cx,cz));
  for(auto q:held)poolRelease(q);
  // Force constant-memory compaction fallback; mock heap is a policy input,
  // not a measurement of C++ process heap or LittleFS allocation peaks.
  testHeap=0;assert(regionstore::compactWorld("/t0",-1,0,nullptr));
  testHeap=1000000;
  assert(unloadSubChunk(cx,sy,cz));assert(unloadSubChunk(3,sy,3));
  loadLayer(cx,sy,cz);loadLayer(3,sy,3);
  assert(worldGetVoxel(x,y,z)==BLOCK_PLANKS);
  assert(worldGetVoxel(24,y,24)==BLOCK_GLASS);
  printf("[PRESSURE] height=%d full=0 free_after_retry=%d compact_fallback=PASS\n",h,poolFreeCount());
}
int main(){
  setDefaultConfig();initTexturesAndPalette();treeWitness();
  // 32-block layout has exactly the legacy bytes at each width.
  for(int cols:{5,12,17}){
    size_t n=cols*cols,legacy=n*(sizeof(ChunkColumn)+sizeof(ResColumnSummary)+1)+(n*4+7)/8+(n+7)/8;
    assert(worldWindowBytes(cols,32)==legacy);
    for(int h:{32,64,128})printf("[HEIGHT] slot=%zu width=%d height=%d window=%zu guard=%zu\n",sizeof(PoolSlot),cols,h,worldWindowBytes(cols,h),resGuardBytesFor(res_features,(n*(h/8)+7)/8));
  }
  initHeight(32,0);frameAt(15);assert(worldSetVoxel(20,15,20,BLOCK_GLASS));assert(saveFullWorldStateToFlash(true));
  const auto legacy=namespaceSnapshot("/w0");
  for(int h:{64,128}){
    initHeight(h,0);assert(namespaceSnapshot("/w0")==legacy);
    auto &c=getRingColumn(2,2);
    for(int sy=0;sy<active_sub_y;++sy){loadLayer(2,sy,2);assert(worldSetVoxel(16,sy*8+7,16,uint8_t(BLOCK_STONE+sy%10)));}
    for(int sy=0;sy<active_sub_y;++sy)assert(chunkDirty(c,sy)&&chunkNonempty(c,sy));
    assert(!worldSetVoxel(16,h,16,BLOCK_STONE));assert(worldGetVoxel(16,h,16)==BLOCK_AIR);
    assert(chunkColumnDirty(c)==((1u<<active_sub_y)-1));
    chunkFailSet(0,active_sub_y-1,0);assert(chunkFailed(0,active_sub_y-1,0));assert(!chunkFailed(0,0,0));chunkFailClear(0,active_sub_y-1,0);
    resNoteFirstUnknown(0,0,active_sub_y-1);assert(resFirstUnknownAt(0,0,active_sub_y-1));assert(!resFirstUnknownAt(0,0,0));
    checkBankRecords(h);if(h==128)checkBankFaults();
    // Clear then write an explicit air record in an upper bank.
    loadLayer(3,4,3);assert(worldSetVoxel(24,32,24,BLOCK_STONE));assert(worldSetVoxel(24,32,24,BLOCK_AIR));
    assert(saveColumnIfDirty(3,3));uint8_t air[256];assert(readStoredSubchunk(3,4,3,air)==1);for(auto v:air)assert(v==0);
    checkPoolPressure(h);
    for(int y:{31,32,63,64,95,96,127})if(y<h)frameAt(y);
    // Shift a dirty upper slab out of the ring and reload it at the same absolute x/z.
    loadLayer(0,h/8-1,1);assert(worldSetVoxel(0,h-1,8,BLOCK_GLASS));assert(shiftWorldRing(1,0));
    assert(shiftWorldRing(-1,0));loadLayer(0,h/8-1,1);assert(worldGetVoxel(0,h-1,8)==BLOCK_GLASS);
    player.x=20.5f;player.z=20.5f;player.y=h-3; // spawn retry must include uppermost bank
    assert(saveFullWorldStateToFlash(true));
    assert(regionstore::dirtyRegionCount("/t0")==0);const auto tall=namespaceSnapshot("/t0");assert(!tall.empty());
    assert(namespaceSnapshot("/w0")==legacy);
    // Failed allocation leaves the exact file tree intact.
    cfg.world_h=32;testHeap=1;assert(!continueSavedWorld());assert(namespaceSnapshot("/t0")==tall);
    testHeap=1000000;
    if(h==128){g_test_read_hook=failUpper;assert(!continueSavedWorld());g_test_read_hook=nullptr;assert(namespaceSnapshot("/t0")==tall);releaseWorldMemoryAfterSave();}
    cfg.world_h=32;assert(continueSavedWorld());assert(active_world_h==h&&worldSubChunkIsKnown(2,h/8-1,2));
    for(int sy=0;sy<active_sub_y;++sy){loadLayer(2,sy,2);assert(worldGetVoxel(16,sy*8+7,16)==uint8_t(BLOCK_STONE+sy%10));}
    // A 32-world backup must never be installed in the tall namespace.
    files["/t0/meta.bak"]=legacy.at("/w0/meta.bin");SavedWorldMeta m={};
    assert(readSavedWorldMeta(m)&&m.world_h==h);
    const auto validPrimary=files["/t0/meta.bin"];m.generator=CURRENT_GENERATOR+1;
    files["/t0/meta.bin"].assign((uint8_t*)&m,(uint8_t*)&m+sizeof(m));
    const auto unsupported=namespaceSnapshot("/t0");assert(!readSavedWorldMeta(m));assert(namespaceSnapshot("/t0")==unsupported);
    files["/t0/meta.bin"]=validPrimary;
    assert(saveFullWorldStateToFlash(true));
    auto before=namespaceSnapshot("/t0");
    assert(platformRename("/t0/meta.bin","/t0/meta.tmp"));const auto interrupted=namespaceSnapshot("/t0");
    testHeap=1;assert(!continueSavedWorld());assert(namespaceSnapshot("/t0")==interrupted);
    testHeap=1000000;assert(continueSavedWorld());assert(platformExists("/t0/meta.bin"));
    if(h==128)checkTallSliceIdentity();
    assert(saveFullWorldStateToFlash(true));
  }
  const auto tall=namespaceSnapshot("/t0");cfg.world_slot=0;assert(continueSavedWorld());assert(active_world_h==32);
  deleteSavedWorldSlot(0);assert(namespaceSnapshot("/t0")==tall);
  releaseWorldMemoryAfterSave();regionstore::invalidateCache();free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
  puts("PASS banked world height, legacy isolation, edits, renderers, save and retry");
}

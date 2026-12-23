// Controlled house-building trace for R55 scheduling: no mutations to normal firmware.
#define MATRIX_REQUIRE(c) do{if(!(c)){platformSerialPrintf("[R55M] FAIL line=%d\n",__LINE__);return false;}}while(0)
static uint32_t matrixClock;
static uint32_t matrixNow(){return matrixClock;}
static void matrixLocation(unsigned slabs,unsigned i,int& x,int& y,int& z){
  unsigned slab=i%slabs,j=i/slabs;
  x=int((slab&1)*8+(j&7));z=int((slab>>1)*8+(j>>3));y=31;
}
static bool debounceProbe(){
  MATRIX_REQUIRE(fs_ready);platformSerialPrintf("[R55M] COMMAND\n");
  int cmd=-1;while(!((cmd>='0'&&cmd<='7')||(cmd>='a'&&cmd<='h'))){while(!Serial.available())platformYield();cmd=Serial.read();}
  bool reboot=cmd>='a';unsigned mode=unsigned(cmd-(reboot?'a':'0'));
  unsigned slabs=(mode&4)?4:1;bool paused=mode&2;bool enabled=mode&1;
  setDefaultConfig();cfg.world_slot=2;cfg.cols_xz=5;cfg.world_h=32;cfg.max_pool_slots=40;
  stream_offset_x=stream_offset_z=0;ring_origin_cx=ring_origin_cz=0;
  matrixClock=10000;g_test_now_hook=matrixNow;dirty_save_debounce_enabled=enabled;
  MATRIX_REQUIRE(resetPoolAndGrid());
  for(unsigned s=0;s<slabs;++s)MATRIX_REQUIRE(loadSingleSubChunk(s&1,3,s>>1));
  if(reboot){
    for(unsigned i=0;i<64;++i){int x,y,z;matrixLocation(slabs,i,x,y,z);
      MATRIX_REQUIRE(worldGetVoxel(x,y,z)==BLOCK_PLANKS);}
    platformSerialPrintf("[R55M] REBOOT PASS\n");return true;
  }
  // Fixed initial fixture: all 64 distinct placement targets must be air.
  for(unsigned i=0;i<64;++i){int x,y,z;matrixLocation(slabs,i,x,y,z);MATRIX_REQUIRE(worldGetVoxel(x,y,z)==BLOCK_AIR);}
  regionstore::invalidateCache();nosdk_lfs_detail::debounceProbeCounts={};
  uint32_t elapsed=0,maxStep=0,appends=0,verifies=0,lowest=platformFreeHeap();
  auto service=[&](uint32_t t){
    matrixClock=t;bool was=pending_verify.active;uint32_t begin=platformMicros();
    serviceDirtySaveQueue(t);uint32_t delta=platformMicros()-begin;
    elapsed+=delta;if(delta>maxStep)maxStep=delta;
    if(!was&&pending_verify.active)++appends;if(was&&!pending_verify.active)++verifies;
    uint32_t heap=platformFreeHeap();if(heap<lowest)lowest=heap;platformYield();
  };
  uint32_t t=10000;
  for(unsigned i=0;i<64;++i){
    int x,y,z;matrixLocation(slabs,i,x,y,z);matrixClock=t;
    MATRIX_REQUIRE(worldGetVoxel(x,y,z)==BLOCK_AIR);
    MATRIX_REQUIRE(worldSetVoxel(x,y,z,BLOCK_PLANKS));
    MATRIX_REQUIRE(worldGetVoxel(x,y,z)==BLOCK_PLANKS);
    unsigned gap=(paused&&i%8==7)?3000:300;
    for(unsigned dt=0;dt<gap;dt+=50)service(t+dt);
    t+=gap;
  }
  for(unsigned dt=0;dt<6000;dt+=50)service(t+dt);
  MATRIX_REQUIRE(!pending_verify.active);
  auto w=nosdk_lfs_detail::debounceProbeCounts;
  unsigned bytes=0;
  for(unsigned s=0;s<slabs;++s){
    int cx=s&1,cz=s>>1;MATRIX_REQUIRE(!chunkColumnDirty(getRingColumn(cx,cz)));
    uint8_t raw[256],disk[256];char path[64],dirty[64];
    chunkUnpack(getRingColumn(cx,cz),3,raw);regionstore::path(path,sizeof(path),cfg.world_slot,cx,cz,3);
    regionstore::invalidateCache();MATRIX_REQUIRE(regionstore::scan(path,regionstore::key(cx,3,cz),disk)==1&&!memcmp(raw,disk,256));
    if(!s){regionstore::variant(dirty,path,"_dirty.r55");PlatformFile f=platformOpen(dirty,"r");MATRIX_REQUIRE(f);bytes=platformFileSize(f,dirty);platformFileClose(f,dirty);}
  }
  platformSerialPrintf("[R55M] slabs=%u paused=%u mode=%u edits=64 appends=%lu verifies=%lu us=%lu worst_us=%lu programs=%lu program_bytes=%lu erases=%lu dirty_bytes=%u lowest=%lu\n",
    slabs,paused,enabled,(unsigned long)appends,(unsigned long)verifies,(unsigned long)elapsed,(unsigned long)maxStep,
    (unsigned long)w.programs,(unsigned long)w.bytes,(unsigned long)w.erases,bytes,(unsigned long)lowest);
  platformSerialPrintf("[R55M] PASS\n");return true;
}
#undef MATRIX_REQUIRE

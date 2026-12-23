// Test-only NoSDK firmware. Use only disposable emulator flash.
#define DB_REQUIRE(c) do { if(!(c)){platformSerialPrintf("[R55D] FAIL line=%d\n",__LINE__);return false;} }while(0)
static uint32_t debounceClock;
static uint32_t debounceNow(){return debounceClock;}
static bool debounceProbe(){
  DB_REQUIRE(fs_ready); platformSerialPrintf("[R55D] COMMAND\n");
  int cmd=-1;while(cmd<'0'||cmd>'9'){while(!Serial.available())platformYield();cmd=Serial.read();}
  unsigned mode=(unsigned)(cmd-'0'); bool verifyOnly=mode>=4&&mode<=5;
  const bool idleCut=mode==6, idleVerify=mode==7;
  unsigned route=verifyOnly?mode-4:mode/2; if(idleCut||idleVerify||mode>=8)route=0;
  setDefaultConfig();cfg.world_slot=2;cfg.cols_xz=5;cfg.world_h=32;cfg.max_pool_slots=40;
  stream_offset_x=stream_offset_z=0;ring_origin_cx=ring_origin_cz=0;
  g_test_now_hook=debounceNow;debounceClock=10000;dirty_save_debounce_enabled=(mode&1)||idleCut||mode>=8;
  DB_REQUIRE(resetPoolAndGrid());
  // Four resident slabs at x=0/8, y=0/8 in one bank.
  for(int i=0;i<(route?4:1);++i) DB_REQUIRE(loadSingleSubChunk(i&1,i>>1,0));
  if(verifyOnly||idleVerify){
    for(int i=0;i<(route?4:1);++i)
      DB_REQUIRE(worldGetVoxel((i&1)*8,(i>>1)*8,0)==(idleVerify?BLOCK_DIRT:BLOCK_PLANKS));
    platformSerialPrintf("[R55D] REBOOT PASS\n");return true;
  }
  if(idleCut){
    DB_REQUIRE(worldSetVoxel(0,0,0,BLOCK_DIRT));
    DB_REQUIRE(worldSetVoxel(1,0,0,BLOCK_DIRT));DB_REQUIRE(worldSetVoxel(2,0,0,BLOCK_DIRT));
    DB_REQUIRE(saveColumnIfDirty(0,0));
    DB_REQUIRE(worldSetVoxel(0,0,0,BLOCK_GLASS));debounceClock+=1999;
    DB_REQUIRE(!serviceDirtySaveQueue(debounceClock)&&dirty_batch.count==1);
    DB_REQUIRE(worldGetVoxel(0,0,0)==BLOCK_GLASS);
    platformSerialPrintf("[R55D] IDLE RAM ONLY\n");return true;
  }
  if(mode>=8){
    DB_REQUIRE(worldGetVoxel(0,0,0)==BLOCK_DIRT);
    unsigned a=worldGetVoxel(1,0,0), b=worldGetVoxel(2,0,0);
    DB_REQUIRE((a==BLOCK_DIRT||a==BLOCK_PLANKS)&&(b==BLOCK_DIRT||b==BLOCK_GLASS));
    DB_REQUIRE(b!=BLOCK_GLASS||a==BLOCK_PLANKS);
    if(mode==9){
      platformSerialPrintf("[R55D] CUT CHECK a=%u b=%u\n",a==BLOCK_PLANKS,b==BLOCK_GLASS);
      platformSerialPrintf("[R55D] REBOOT PASS\n");return true;
    }
    DB_REQUIRE(a==BLOCK_DIRT&&b==BLOCK_DIRT);
    DB_REQUIRE(worldSetVoxel(1,0,0,BLOCK_PLANKS));
    debounceClock+=2000;DB_REQUIRE(serviceDirtySaveQueue(debounceClock));
    debounceClock+=250;DB_REQUIRE(serviceDirtySaveQueue(debounceClock)&&!dirty_batch.count);
    platformSerialPrintf("[R55D] ACK1\n");
    DB_REQUIRE(worldSetVoxel(2,0,0,BLOCK_GLASS));
    debounceClock+=2000;DB_REQUIRE(serviceDirtySaveQueue(debounceClock));
    debounceClock+=250;DB_REQUIRE(serviceDirtySaveQueue(debounceClock)&&!dirty_batch.count);
    platformSerialPrintf("[R55D] ACK2\n");
    platformSerialPrintf("[R55D] CUT PASS\n");return true;
  }
  // Seed exact same initial block values before measuring each route.
  for(int i=0;i<(route?4:1);++i){
    DB_REQUIRE(worldSetVoxel((i&1)*8,(i>>1)*8,0,BLOCK_DIRT));
    DB_REQUIRE(saveColumnIfDirty(i&1,0));
  }
  regionstore::invalidateCache();nosdk_lfs_detail::debounceProbeCounts={};
  uint32_t elapsed=0,maxStep=0,appends=0,verifyCalls=0,heap=platformFreeHeap(),minHeap=heap;
  auto service=[&](uint32_t t){
    debounceClock=t;bool was=pending_verify.active;uint32_t start=platformMicros();
    bool result=serviceDirtySaveQueue(t);uint32_t delta=platformMicros()-start;
    elapsed+=delta;if(delta>maxStep)maxStep=delta;
    if(!was&&pending_verify.active)++appends;
    if(was&&!pending_verify.active)++verifyCalls;
    uint32_t h=platformFreeHeap();if(h<minHeap)minHeap=h;
    (void)result;platformYield();
  };
  uint32_t t=10000;
  for(unsigned i=0;i<64;++i){
    unsigned slab=route?i%4:0;
    // Change the same voxel within each slab. Burst route uses alternating
    // values per slab; 8 edits every burst, then 3 s of inactivity.
    uint8_t id=((route?i/4:i)&1)?BLOCK_PLANKS:BLOCK_GLASS;
    debounceClock=t;DB_REQUIRE(worldSetVoxel((slab&1)*8,(slab>>1)*8,0,id));
    DB_REQUIRE(worldGetVoxel((slab&1)*8,(slab>>1)*8,0)==id);
    unsigned gap=(route&&i%8==7)?3000:300;
    for(unsigned dt=0;dt<gap;dt+=50)service(t+dt);
    t+=gap;
  }
  for(unsigned dt=0;dt<6000;dt+=50)service(t+dt);
  DB_REQUIRE(!pending_verify.active);
  for(int i=0;i<(route?4:1);++i)DB_REQUIRE(!chunkColumnDirty(getRingColumn(i&1,0)));
  auto counters=nosdk_lfs_detail::debounceProbeCounts;
  // Compare all 512 live voxel values against cold R55 records, not just edited block.
  unsigned bytes=0;
  for(int i=0;i<(route?4:1);++i){
    uint8_t raw[256],disk[256];char path[64],dirty[64];int cx=i&1,sy=i>>1;
    chunkUnpack(getRingColumn(cx,0),sy,raw);
    regionstore::path(path,sizeof(path),cfg.world_slot,cx,0,sy);regionstore::invalidateCache();
    DB_REQUIRE(regionstore::scan(path,regionstore::key(cx,sy,0),disk)==1&&!memcmp(raw,disk,256));
    if(i==0){regionstore::variant(dirty,path,"_dirty.r55");PlatformFile f=platformOpen(dirty,"r");DB_REQUIRE(f);bytes=platformFileSize(f,dirty);platformFileClose(f,dirty);}
  }
  platformSerialPrintf("[R55D] route=%u mode=%u edits=64 appends=%lu verifies=%lu us=%lu worst_us=%lu programs=%lu program_bytes=%lu erases=%lu dirty_bytes_including_seed=%u heap=%lu low=%lu state=%u\n",
    route,mode&1,(unsigned long)appends,(unsigned long)verifyCalls,(unsigned long)elapsed,(unsigned long)maxStep,
    (unsigned long)counters.programs,(unsigned long)counters.bytes,(unsigned long)counters.erases,bytes,
    (unsigned long)heap,(unsigned long)minHeap,(unsigned)sizeof(DirtySaveBatch));
  platformSerialPrintf("[R55D] BENCH PASS\n");return true;
}
#undef DB_REQUIRE

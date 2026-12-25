// Test actual engine mutation, dirty queue, R55 append, verify and forced saves.
#define MINESPCLONE_TEST_HOOKS 1
#define main native_baseline_main
#include "native_test.cpp"
#undef main

static uint32_t nowMs;
static uint32_t fakeNow(){return nowMs;}
static void fresh(uint32_t t=0,bool enabled=true) {
  files.clear(); regionstore::invalidateCache(); pending_verify={}; g_save.backoff_active=false;
  g_save.flash_full=false; failAt=-1; dirty_save_last_ms=0; dirty_save_cursor=0;
  setDefaultConfig(); cfg.cols_xz=5; cfg.world_h=32; cfg.max_pool_slots=40;
  stream_offset_x=stream_offset_z=0; ring_origin_cx=ring_origin_cz=0;
  fs_ready=true; nowMs=t; g_test_now_hook=fakeNow; dirty_save_debounce_enabled=enabled;
  assert(resetPoolAndGrid()); assert(!dirty_batch.count&&!pending_verify.active);
  for(int sy=0;sy<2;++sy) assert(loadSingleSubChunk(0,sy,0));
  assert(loadSingleSubChunk(1,0,0));
}
static void edit(int x,int y,int z,uint8_t id,uint32_t t) {
  nowMs=t; assert(worldSetVoxel(x,y,z,id,false)); assert(worldGetVoxel(x,y,z)==id);
}
static bool service(uint32_t t){nowMs=t;return serviceDirtySaveQueue(t);}
static unsigned recordCount() {
  unsigned n=0;
  for(const auto& f:files) if(f.first.find("_dirty.r55")!=std::string::npos) {
    const auto &v=f.second; unsigned pos=0;
    while(pos+10<=v.size()){
      assert(v[pos]=='M'&&v[pos+1]=='R');
      unsigned bytes=v[pos+4]|(unsigned(v[pos+5])<<8);
      pos+=10+bytes; assert(pos<=v.size()); ++n;
    }
    assert(pos==v.size());
  }
  return n;
}
static void checkDisk(int x,int y,int z,uint8_t expected) {
  int cx=x>>3,cz=z>>3,sy=y>>3;
  int gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;char path[64];
  regionstore::path(path,sizeof(path),cfg.world_slot,gx,gz,sy);
  regionstore::invalidateCache();uint8_t raw[256];assert(regionstore::scan(path,regionstore::key(gx,sy,gz),raw)==1);
  assert(rawVoxelAt(raw,((y&7)<<6)|((z&7)<<3)|(x&7))==expected);
}
int main(){
  static_assert(MINESPCLONE_SAVE_DEBOUNCE == 1, "idle-timeout scheduler must be default");
  assert(dirty_save_debounce_enabled);
  initTexturesAndPalette();
  fresh();
  edit(0,0,0,BLOCK_PLANKS,0);
  edit(1,0,0,BLOCK_GLASS,300);
  edit(2,0,0,BLOCK_GLASS,1200);
  // No-op should not extend the timeout.
  edit(2,0,0,BLOCK_GLASS,2500);
  assert(dirty_batch.count==1&&dirty_batch.firstMs==0&&dirty_batch.lastMs==1200);
  assert(!service(3199)&&recordCount()==0);
  assert(service(3200)&&pending_verify.active&&recordCount()==1);
  assert(dirty_batch.count==1&&!service(3449));
  assert(service(3450)&&!dirty_batch.count&&!pending_verify.active);
  checkDisk(0,0,0,BLOCK_PLANKS);checkDisk(2,0,0,BLOCK_GLASS);
  // First unsaved timestamp is independent of last edit.
  fresh(100);
  for(unsigned i=0;i<10;++i) {
    edit(0,0,0,i%2?BLOCK_PLANKS:BLOCK_GLASS,100+1000*i);
    assert(!service(nowMs));
  }
  assert(!service(10099));assert(service(10100));assert(recordCount()==1);
  assert(service(10350)&&!dirty_batch.count);
  // Multiple layers/columns, one append or verify per service call.
  fresh();
  edit(0,0,0,BLOCK_GLASS,100);edit(0,8,0,BLOCK_PLANKS,200);edit(8,0,0,BLOCK_GLASS,300);
  assert(dirty_batch.count==3&&!service(2299));assert(service(2300)&&recordCount()==1);
  edit(0,0,0,BLOCK_PLANKS,2350); // modify the pending snapshot
  assert(service(2550)&&dirty_batch.count==3);
  assert(service(2551)&&recordCount()==2&&pending_verify.sy==1);
  assert(service(2801)&&dirty_batch.count==2);
  assert(service(2802)&&recordCount()==3); assert(service(3052));
  assert(!service(3053)&&recordCount()==3); assert(!service(4349));
  assert(service(4350)&&recordCount()==4); assert(service(4600)&&!dirty_batch.count);
  checkDisk(0,0,0,BLOCK_PLANKS);checkDisk(0,8,0,BLOCK_PLANKS);checkDisk(8,0,0,BLOCK_GLASS);
  // Eviction and explicit save bypass timer, but failures retain data.
  fresh();
  edit(0,0,0,BLOCK_GLASS,10); failAt=0;mutation=0;
  assert(!unloadSubChunk(0,0,0)&&dirty_batch.count==1&&worldGetVoxel(0,0,0)==BLOCK_GLASS);
  failAt=-1;g_save.backoff_active=false;
  assert(unloadSubChunk(0,0,0)&&!dirty_batch.count);
  assert(loadSingleSubChunk(0,0,0)&&worldGetVoxel(0,0,0)==BLOCK_GLASS);
  edit(0,0,0,BLOCK_PLANKS,20);assert(saveFullWorldStateToFlash());assert(!dirty_batch.count);
  checkDisk(0,0,0,BLOCK_PLANKS);
  // Deferred verify failure preserves dirty data. Retry throttle respects interval.
  fresh();
  edit(0,0,0,BLOCK_GLASS,0);assert(service(2000));pending_verify.crc^=1;
  assert(!service(2250)&&dirty_batch.count==1&&dirty_batch.retryWait);
  assert(!service(3749));assert(!service(3750));assert(service(3751));assert(service(4001)&&!dirty_batch.count);
  // Physical ring positions remain stable if a shift moves a dirty column.
  fresh();edit(8,0,0,BLOCK_GLASS,100);edit(0,0,0,BLOCK_PLANKS,200);
  assert(service(2200)&&pending_verify.active);
  assert(shiftWorldRing(1,0));assert(dirty_batch.count==1);
  for(unsigned t=2250;t<7000;t+=50)service(t);
  assert(!dirty_batch.count);checkDisk(0,0,0,BLOCK_GLASS);
  // Tall-world upper banks use the same scheduler, without a per-layer clock.
  fresh();cfg.world_slot=3;cfg.world_h=128;assert(resetPoolAndGrid());assert(loadSingleSubChunk(0,15,0));
  edit(0,120,0,BLOCK_PLANKS,100);assert(!service(2099));assert(service(2100));
  assert(pending_verify.sy==15);assert(service(2350)&&!dirty_batch.count);checkDisk(0,120,0,BLOCK_PLANKS);
  // Timer wrap and reset during a pending write.
  fresh(UINT32_MAX-1000);
  edit(0,0,0,BLOCK_GLASS,UINT32_MAX-500);
  assert(!service(1498));assert(service(1499));assert(service(1749)&&!dirty_batch.count);
  edit(0,0,0,BLOCK_PLANKS,1750);assert(service(3750)&&pending_verify.active);
  assert(resetPoolAndGrid()&&!pending_verify.active&&!dirty_batch.count);
  // Comparison against current periodic scheduler (NOT instant per-edit saves).
  for(bool enabled:{false,true}){
    fresh(10000,enabled);
    for(unsigned i=0;i<64;++i){
      const uint32_t t=10000+i*300;
      edit(0,0,0,i%2?BLOCK_PLANKS:BLOCK_GLASS,t);
      for(unsigned ms=0;ms<300;ms+=50)service(t+ms);
    }
    for(unsigned i=0;i<100;++i)service(29200+i*50);
    assert(!chunkColumnDirty(getRingColumn(0,0)));
    checkDisk(0,0,0,BLOCK_PLANKS);
    printf("debounce=%d edits=64 records=%u\n",enabled,recordCount());
    if(enabled)assert(recordCount()<=3);
  }
  puts("PASS idle, deadline, fairness, forced saves, failure, wrap and reset");
}

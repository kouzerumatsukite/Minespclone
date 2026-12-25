#define MINESPCLONE_R55_LIVE_BATCH 1
#define MINESPCLONE_R55_BATCH_COUNTERS 1
#define MINESPCLONE_TEST_HOOKS 1
#define main old_native_test_main
#include "native_test.cpp"
#undef main
#include "../shared/r55_live_fixture.h"

struct Tick {uint32_t hash;int free;unsigned fails;};
static std::vector<Tick> run(unsigned h,bool batch,uint32_t budget,int steps=4,bool view=false){
  assert(r55LiveStart(h,batch));stream_order_view=view;std::vector<Tick> out;
  for(int i=0;i<20;++i){
    update3DChunkStreaming(steps,"r55-live",budget);
    out.push_back({r55LiveHash(),poolFreeCount(),g_world_retry.fail_count});
  }
  return out;
}
static void compare(const std::vector<Tick>& a,const std::vector<Tick>& b){
  assert(a.size()==b.size());for(unsigned i=0;i<a.size();++i)
    assert(a[i].hash==b[i].hash&&a[i].free==b[i].free&&a[i].fails==b[i].fails);
}
int main(){
 fs_ready=true;
 for(unsigned h:{32u,128u}){
   files.clear();regionstore::invalidateCache();assert(regionstore::resizeCache(2));assert(r55LiveFixture(h));
   auto before=files;
   r55probe={};auto baseline=run(h,false,0);unsigned opens=r55probe.opens;
   r55probe={};compare(baseline,run(h,true,0));assert(files==before);
   assert(r55_live_stats.attempts>0&&r55_live_stats.used>0&&r55_live_stats.successes>0);
   printf("LIVE h=%u attempts=%u success=%u used=%u discarded=%u opens=%u->%u stage=%zu\n",h,r55_live_stats.attempts,r55_live_stats.successes,r55_live_stats.used,r55_live_stats.discarded,opens,r55probe.opens,sizeof(R55LiveRecord)*2);
   // View-ranked scheduler is still re-evaluated between pair members.
   g_test_now_hook=+[]()->uint32_t{return 1000;};
   compare(run(h,false,0,4,true),run(h,true,0,4,true));g_test_now_hook=nullptr;
   assert(files==before);
   // A finite time budget never invokes the new reader.
   run(h,true,10000000);assert(r55_live_stats.attempts==0);
   compare(run(h,false,0,1),run(h,true,0,1));assert(r55_live_stats.attempts==0);
   // The same path with tiny heap and with active read fault hook skips batching.
   assert(r55LiveStart(h,true));testHeap=EMERGENCY_FREE_HEAP_BYTES+500;update3DChunkStreaming(4,"low",0);assert(r55_live_stats.attempts==0);testHeap=1000000;
   assert(r55LiveStart(h,true));g_test_read_hook=+[](int32_t,int,int32_t)->int{return regionstore::SCAN_IO_ERROR;};
   update3DChunkStreaming(4,"fault",0);assert(r55_live_stats.attempts==0&&g_world_retry.fail_count>0);g_test_read_hook=nullptr;
   // Emulate transient failures at each read/open/seek boundary of a pair.
   assert(r55LiveStart(h,true));r55probe={};{
     R55LivePair p;assert(p.prepare(2,h==32?1:5,2,2,h==32?2:6,2));
   }
   unsigned faults=r55probe.ordinal;
   for(unsigned f=0;f<faults;++f){
     assert(r55LiveStart(h,true));r55probe={};r55readFailAt=int(f);
     { R55LivePair p;bool ok=p.prepare(2,h==32?1:5,2,2,h==32?2:6,2);
       if(ok){auto* a=p.take(2,h==32?1:5,2);assert(a);uint8_t raw[256];regionstore::ScanInfo info={};
         r55readFailAt=-1;int result=readStoredSubchunk(2,h==32?1:5,2,raw,&info);
         assert(result==a->status&&info.source==a->info.source&&(result!=1||!memcmp(raw,a->raw,256)));
       } else assert(p.records==nullptr);
     }
     r55readFailAt=-1;assert(files==before);
   }
   // A later edit and ring move cannot reuse an old staged raw record.
   assert(r55LiveStart(h,true));update3DChunkStreaming(4,"edit-first",0);
   const int y=h==32?10:42,x=20,z=20,sy=y/8;
   assert(loadSingleSubChunk(x/8,sy,z/8));
   assert(worldSetVoxel(x,y,z,BLOCK_PLANKS));
   assert(saveColumnIfDirty(x/8,z/8));
   assert(unloadSubChunk(x/8,sy,z/8));
   assert(loadSingleSubChunk(x/8,sy,z/8));assert(worldGetVoxel(x,y,z)==BLOCK_PLANKS);
   assert(shiftWorldRing(1,0));update3DChunkStreaming(4,"after-shift",0);
   assert(loadSingleSubChunk((x-8)/8,sy,z/8));assert(worldGetVoxel(x-8,y,z)==BLOCK_PLANKS);
   releaseWorldMemoryAfterSave();
 }
 puts("PASS live stream parity, budget and heap gates, same-bank transient failure fallback");
}

// Test-image-only live scheduler benchmark, never flash on personal saves.
#include "../shared/r55_live_fixture.h"
extern "C" {
void* __real_malloc(size_t);
void* __real_calloc(size_t,size_t);
void* __real_realloc(void*,size_t);
void __real_free(void*);
}
static bool liveHeapActive=false;
static uint32_t liveHeapMin=0;
static void liveHeapSample(){if(liveHeapActive){uint32_t n=platformFreeHeap();if(n<liveHeapMin)liveHeapMin=n;}}
extern "C" void* __wrap_malloc(size_t n){auto p=__real_malloc(n);liveHeapSample();return p;}
extern "C" void* __wrap_calloc(size_t n,size_t s){auto p=__real_calloc(n,s);liveHeapSample();return p;}
extern "C" void* __wrap_realloc(void* p,size_t n){auto q=__real_realloc(p,n);liveHeapSample();return q;}
extern "C" void __wrap_free(void* p){liveHeapSample();__real_free(p);asm volatile("" ::: "memory");}
#define R55L_REQUIRE(c) do{if(!(c)){liveHeapActive=false;platformSerialPrintf("[R55L] FAIL line=%d\n",__LINE__);return false;}}while(0)
static bool r55LiveProbe(){
 R55L_REQUIRE(fs_ready);R55L_REQUIRE(regionstore::resizeCache(2));
 uint32_t hashes[20];int frees[20];
 for(unsigned h:{32u,128u}){
   R55L_REQUIRE(r55LiveFixture(h));
   for(unsigned rep=0;rep<2;++rep){
     // Alternate order. The first variant's hash is the comparison oracle.
     for(unsigned phase=0;phase<2;++phase){
       bool enabled=(rep^phase)!=0;
       R55L_REQUIRE(r55LiveStart(h,enabled));
       deviceSelectRenderer(1);rebuildRenderYBounds();
       cfg.interlaced_lcd=false;cfg.show_crosshair=false;
       uint32_t initial=platformFreeHeap();
       for(unsigned tick=0;tick<20;++tick){
         const auto used=r55_live_stats.used, attempted=r55_live_stats.attempts;
         const uint32_t free=platformFreeHeap();liveHeapMin=free;liveHeapActive=true;
         uint32_t start=platformMicros();update3DChunkStreaming(4,"r55-live",0);
         uint32_t stream=platformMicros()-start;
         engineRenderViewport();
         uint32_t frame=platformMicros()-start;
         liveHeapSample();liveHeapActive=false;
         uint32_t hash=r55LiveHash();int slots=poolFreeCount();
         if(!phase){hashes[tick]=hash;frees[tick]=slots;}
         else R55L_REQUIRE(hashes[tick]==hash&&frees[tick]==slots);
         R55L_REQUIRE(!g_world_retry.fail_count);
         platformSerialPrintf("[R55L] h=%u rep=%u enabled=%u tick=%u stream_us=%lu frame_us=%lu heap=%lu min=%lu after=%lu pool=%d attempts=%lu used=%lu hash=%lu\n",h,rep,enabled,tick,(unsigned long)stream,(unsigned long)frame,(unsigned long)free,(unsigned long)liveHeapMin,(unsigned long)platformFreeHeap(),slots,(unsigned long)(r55_live_stats.attempts-attempted),(unsigned long)(r55_live_stats.used-used),(unsigned long)hash);
       }
       R55L_REQUIRE(!enabled||r55_live_stats.used>0);
       platformSerialPrintf("[R55L] summary h=%u rep=%u enabled=%u used=%lu discarded=%lu attempts=%lu fallback=%lu initial=%lu stage=%u\n",h,rep,enabled,(unsigned long)r55_live_stats.used,(unsigned long)r55_live_stats.discarded,(unsigned long)r55_live_stats.attempts,(unsigned long)r55_live_stats.fallback,(unsigned long)initial,(unsigned)(sizeof(R55LiveRecord)*2));
       releaseWorldMemoryAfterSave();
     }
   }
 }
 platformSerialPrintf("[R55L] PASS\n");return true;
}
#undef R55L_REQUIRE

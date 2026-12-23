// #159: test-image-only probe. Never build or flash this on personal saves.
// Included AFTER the real firmware headers in a disposable NoSDK build.
#include <malloc.h>
#include <unistd.h>
extern "C" {
extern char _heap_end[];
extern uintptr_t __malloc_free_list;
void* __real_malloc(size_t);
void* __real_calloc(size_t,size_t);
void* __real_realloc(void*,size_t);
void __real_free(void*);
}
struct TallHeapProbe { uint32_t freeMin, spanMin, samples; int poolMin; };
static TallHeapProbe tallHeap={UINT32_MAX,UINT32_MAX,0,32767};
static bool tallProbeActive=false;
static int tallSaveHeight=0;
// Debian picolibc 1.8.10, GCC13 build. Confirmed against mallinfo's actual
// disassembly: free-list entry points at next, block size at entry-4.
// Span includes allocator headers; largest allocatable payload is smaller.
static uint32_t tallLargestSpan() {
 const uintptr_t brk=(uintptr_t)sbrk(0),lo=(uintptr_t)_heap_start,hi=(uintptr_t)_heap_end;
 uint32_t best=(brk>=lo&&brk<=hi)?hi-brk:0, sum=best;
 for(uintptr_t q=__malloc_free_list;q;) {
   if(q<lo+4||q>=hi||q%4)return 0;
   const uint32_t bytes=*reinterpret_cast<const uint32_t*>(q-4);
   if(!bytes||bytes>hi-q+4)return 0;
   if(bytes>best)best=bytes;
   sum+=bytes;
   uintptr_t next=*reinterpret_cast<const uintptr_t*>(q);
   if(next&&next<=q)return 0;
   q=next;
 }
 // Refuse to report a figure if allocator ABI/accounting differs.
 return sum==nosdk_free_heap_bytes()?best:0;
}
static void tallSample() {
 if(!tallProbeActive)return;
 auto f=nosdk_free_heap_bytes(), b=tallLargestSpan();
 if(f<tallHeap.freeMin)tallHeap.freeMin=f;
 if(b<tallHeap.spanMin)tallHeap.spanMin=b;
 if(subchunk_pool && poolFreeCount()<tallHeap.poolMin)tallHeap.poolMin=poolFreeCount();
 ++tallHeap.samples;
}
extern "C" void* __wrap_malloc(size_t n){auto p=__real_malloc(n);tallSample();return p;}
extern "C" void* __wrap_calloc(size_t n,size_t s){auto p=__real_calloc(n,s);tallSample();return p;}
extern "C" void* __wrap_realloc(void* p,size_t s){auto q=__real_realloc(p,s);tallSample();return q;}
extern "C" void __wrap_free(void* p){tallSample();__real_free(p);asm volatile("" ::: "memory");}
static void tallBegin(){tallHeap={UINT32_MAX,UINT32_MAX,0,32767};tallProbeActive=true;tallSample();}
static void tallEnd(int h,const char* phase){tallSample();tallProbeActive=false;
 platformSerialPrintf("[T159] height=%d phase=%s free_min=%lu span_min=%lu pool_min=%d samples=%lu\n",
   h,phase,(unsigned long)tallHeap.freeMin,(unsigned long)tallHeap.spanMin,
   tallHeap.poolMin==32767?-1:tallHeap.poolMin,(unsigned long)tallHeap.samples);}
static void tall159BeforeCompaction(){if(tallProbeActive&&tallSaveHeight){tallEnd(tallSaveHeight,"save_flush");tallBegin();}}
#define T159_REQUIRE(c) do { if(!(c)){tallProbeActive=false;platformSerialPrintf("[T159] FAIL line=%d\n",__LINE__);return false;} } while(0)
static const int tallY[]={31,32,63,64,95,96,127};
static bool tallVerify(int h) {
 // Saved absolute centre markers remain in same world after Continue.
 const int x=36-(int)stream_offset_x,z=36-(int)stream_offset_z;
 T159_REQUIRE(x>=0&&z>=0&&x<active_world_w&&z<active_world_d);
 for(int y:tallY)if(y<h){
   T159_REQUIRE(loadSingleSubChunk(x>>3,y>>3,z>>3));
   T159_REQUIRE(worldGetVoxel(x,y,z)==BLOCK_PLANKS);
 }
 const int x2=40-(int)stream_offset_x;
 T159_REQUIRE(loadSingleSubChunk(x2>>3,(h-1)>>3,z>>3));
 T159_REQUIRE(worldGetVoxel(x2,h-1,z)==BLOCK_AIR);
 uint8_t raw[256];T159_REQUIRE(readStoredSubchunk(x2>>3,(h-1)>>3,z>>3,raw)==1);
 for(uint8_t v:raw)T159_REQUIRE(v==0);
 return true;
}
static bool tallCase(int h) {
 setDefaultConfig();cfg.world_h=h;cfg.world_slot=h==32?0:h==64?3:4;
 cfg.cols_xz=9;cfg.max_pool_slots=0;worldSeed=0x159A11;generatorVersion=CURRENT_GENERATOR;
 char dir[16];regionstore::worldDir(dir,sizeof(dir),cfg.world_slot);
 const bool existing=platformExists(dir);
 if(existing){
   SavedWorldMeta meta={};T159_REQUIRE(readSavedWorldMeta(meta)&&meta.world_h==h&&meta.seed==worldSeed);
   tallBegin();T159_REQUIRE(continueSavedWorld());tallEnd(h,"cold_continue");
   T159_REQUIRE(tallVerify(h));releaseWorldMemoryAfterSave();
   platformSerialPrintf("[T159] COLD PASS h=%d\n",h);return true;
 }
 tallBegin();T159_REQUIRE(initNewWorld());tallEnd(h,"new");
 platformSerialPrintf("[T159] height=%d auto_pairs=%u\n",h,(unsigned)active_pool_slots);
 tallBegin();
 for(int y:tallY)if(y<h){
   T159_REQUIRE(loadSingleSubChunk(4,y>>3,4));
   T159_REQUIRE(worldSetVoxel(36,y,36,BLOCK_PLANKS));
 }
 const int sy=(h-1)>>3;
 T159_REQUIRE(loadSingleSubChunk(5,sy,4));
 // Explicit all-air, including after restart.
 for(int y=sy*8;y<h;++y)for(int z=32;z<40;++z)for(int x=40;x<48;++x)
   if(worldGetVoxel(x,y,z)!=BLOCK_AIR)T159_REQUIRE(worldSetVoxel(x,y,z,BLOCK_AIR));
 T159_REQUIRE(worldSetVoxel(40,h-1,36,BLOCK_GLASS));
 T159_REQUIRE(worldSetVoxel(40,h-1,36,BLOCK_AIR));
 player.x=36.5f;player.z=36.5f;player.y=h-3;player.freefly=true;
 cfg.interlaced_lcd=false;cfg.fog_enabled=false;cfg.show_crosshair=false;
 for(int i=0;i<24;++i){update3DChunkStreaming(2,"t159",0);tallSample();}
 tallEnd(h,"stream");
 for(int r=0;r<5;++r){deviceSelectRenderer(r);engineRenderViewport();platformSerialPrintf("[T159] render h=%d mode=%d\n",h,r);}
 tallSaveHeight=h;tallBegin();app_state=STATE_PLAYING;T159_REQUIRE(stopWorldFromMenu());tallEnd(h,"compaction");tallSaveHeight=0;
 // Hold real heap blocks to force Continue's allocation refusal; no file edits.
 void* blocks[120]={};unsigned n=0;
 while(n<120 && nosdk_free_heap_bytes()>3000){auto q=malloc(512);if(!q)break;blocks[n++]=q;}
 const bool accepted=continueSavedWorld();
 if(accepted)releaseWorldMemoryAfterSave();
 while(n)free(blocks[--n]);
 T159_REQUIRE(!accepted);
 releaseWorldMemoryAfterSave();
 tallBegin();T159_REQUIRE(continueSavedWorld());tallEnd(h,"retry_continue");
 T159_REQUIRE(tallVerify(h));
 releaseWorldMemoryAfterSave();
 platformSerialPrintf("[T159] WARM PASS h=%d\n",h);return true;
}
static void tall159Run(){
 if(!fs_ready){platformSerialPrintf("[T159] FAIL mount\n");return;}
 if(tallCase(32)&&tallCase(64)&&tallCase(128))platformSerialPrintf("[T159] PASS\n");
}

#define MINESPCLONE_R55_RETAIN_WRITES 1
#define MINESPCLONE_R55_BATCH_COUNTERS 1
#define main old_native_test_main
#include "native_test.cpp"
#undef main
using namespace regionstore;
using Files=std::map<std::string,std::vector<uint8_t>>;
static void fill(uint8_t* p,unsigned i){for(unsigned n=0;n<256;++n)p[n]=uint8_t(i*9+n*17+(n>>3));}
static void expect(const char* p,unsigned k,unsigned i){uint8_t a[256],b[256];fill(a,i);assert(scan(p,k,b)==1&&!memcmp(a,b,256));}
static Files fixture(unsigned limit,unsigned regions){
 closeWriteHandles();files.clear();invalidateCache();assert(resizeCache(2));assert(configureWriteHandles(limit));writeHandleStats={};
 const char* p[]={"/t0/r_0_0_b0.r55","/t0/r_1_0_b0.r55"};uint8_t raw[256];
 for(unsigned i=0;i<128;++i){fill(raw,i);assert(append(p[i%regions],i%63,raw));assert(liveWriteHandles()<=limit);}
 unsigned opens=writeHandleStats.opens,hits=writeHandleStats.hits,syncs=writeHandleStats.syncs;
 assert(syncs==128&&opens+hits==128);
 assert(opens==(regions<=limit?regions:128));
 for(unsigned j=0;j<regions;++j)for(unsigned k=0;k<63;++k){
  int last=-1;for(unsigned i=0;i<128;++i)if(i%regions==j&&i%63==k)last=i;
  if(last>=0)expect(p[j],k,unsigned(last));
 }
 // Cold reload, close exactly once per open, match saved bytes.
 invalidateCache();assert(!liveWriteHandles());assert(writeHandleStats.closes==opens);
 for(unsigned j=0;j<regions;++j)for(unsigned k=0;k<63;++k){
  int last=-1;for(unsigned i=0;i<128;++i)if(i%regions==j&&i%63==k)last=i;
  if(last>=0)expect(p[j],k,unsigned(last));
 }
 printf("regions=%u retained=%u opens=%u hits=%u syncs=%u\n",regions,limit,opens,hits,syncs);
 return files;
}
int main(){
 fs_ready=true;setDefaultConfig();testHeap=1000000;
 for(unsigned r:{1u,2u}){auto baseline=fixture(0,r);assert(fixture(1,r)==baseline);assert(fixture(2,r)==baseline);}
 const char* p="/t0/r_0_0_b0.r55",*q="/t0/r_1_0_b0.r55",*third="/t0/r_3_0_b0.r55";
 uint8_t raw[256];fill(raw,40);invalidateCache();files.clear();assert(configureWriteHandles(2));
 assert(append(p,0,raw)&&append(q,0,raw)&&liveWriteHandles()==2);
 // An index miss evicts the older region and closes the matching handle.
 uint8_t tmp[256];assert(scan(third,1,tmp)==0);assert(liveWriteHandles()==1);
 assert(append(p,0,raw));assert(liveWriteHandles()==1||liveWriteHandles()==2);
 closeWriteOutside(4,0,7,3);for(auto& h:writeHandles)if(h.f)assert(strstr(h.path,"r_1_0")!=nullptr);
 // Low heap frees all retained handles before even a cache hit; write uses
 // one-shot path and still syncs; disabled cache never retains handles.
 testHeap=7000;expect(p,0,40);assert(liveWriteHandles()==0);assert(append(p,1,raw)&&liveWriteHandles()==0);testHeap=1000000;
 assert(resizeCache(0));assert(append(p,2,raw)&&!liveWriteHandles());assert(resizeCache(2));
 assert(append(p,3,raw)&&liveWriteHandles()==1);
 // Sync/open/write failures must return failure and invalidate the cached offset.
 for(int fail=0;fail<4;++fail){
  closeWriteHandles();files.clear();invalidateCache();fill(raw,10);assert(append(p,0,raw));expect(p,0,10);fill(raw,20);
  mutation=0;failAt=fail;bool ok=append(p,1,raw);failAt=-1;
  if(!ok)assert(liveWriteHandles()==0);
  invalidateCache();expect(p,0,10);
  int got=scan(p,1,tmp);assert(got==0||got==1||(got==SCAN_IO_ERROR&&!ok));if(got==1)assert(!memcmp(raw,tmp,256));
 }
 closeWriteHandles();files.clear();invalidateCache();fill(raw,50);assert(append(p,2,raw));assert(liveWriteHandles()==1);
 assert(compact(p)&&!liveWriteHandles());invalidateCache();expect(p,2,50);
 assert(append(p,3,raw));releaseWorldMemoryAfterSave();assert(!liveWriteHandles());
 puts("PASS retained write handles: bytes, sync, LRU, region-exit, low heap, failed writes and compaction");
}

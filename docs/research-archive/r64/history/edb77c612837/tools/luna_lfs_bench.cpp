#include "luna_lfs_platform.h"
#include "device_diagnostics.h"
#include "../firmware/minespclone/engine.h"

uint32_t luna_bd_reads, luna_bd_progs, luna_bd_erases, luna_bd_syncs;
uint32_t luna_bd_read_bytes, luna_bd_prog_bytes;
extern "C" {
size_t luna_usable(void*);
void luna_reset_watermark();
void luna_stack_init();
size_t luna_min_heap(),luna_min_block(),luna_stack_used();
}
static void fail(const char* expr,int line) {
  printf("[LUNA152] FAIL line=%d expr=%s\n",line,expr);
  nosdk_uart_flush();
  for(;;) {}
}
#undef assert
#define assert(x) do {if(!(x))fail(#x,__LINE__);}while(0)
namespace lab {
template<class T> static T lmin(T a,T b){return a<b?a:b;}
template<class T> static T lmax(T a,T b){return a>b?a:b;}
struct Raw {
  uint8_t bytes[256];
  uint8_t* data(){return bytes;}
  const uint8_t* begin()const{return bytes;}  // #168: lets the frozen R6T1 header compile unchanged
  const uint8_t* end()const{return bytes+sizeof bytes;}
  const uint8_t* data()const{return bytes;}
  void fill(uint8_t v){memset(bytes,v,sizeof bytes);}
  bool operator==(const Raw& r)const{return !memcmp(bytes,r.bytes,sizeof bytes);}
  bool operator!=(const Raw& r)const{return !(*this==r);}
};
using Rec=regionstore::Record;
struct IO {uint32_t scanned,misses,checkpoint,compact,shifts,prefix,replaces,growths;};
static IO io={};
static void* measuredAlloc(size_t n){return malloc(n);}
static size_t usable(void* p){return luna_usable(p);}
static int measuredRead(PlatformFile& f,uint8_t* p,size_t n,const char* s=nullptr){return platformFileRead(f,p,n,s);}
static size_t measuredWrite(PlatformFile& f,const uint8_t* p,size_t n,const char* s=nullptr){return platformFileWrite(f,p,n,s);}
static PlatformFile measuredOpen(const char* p,const char* m){return platformOpen(p,m);}
static bool measuredSeek(PlatformFile& f,uint32_t n,int m,const char* s=nullptr){return platformFileSeek(f,n,m,s);}
static size_t measuredSize(PlatformFile& f,const char* s=nullptr){return platformFileSize(f,s);}
static bool measuredExists(const char* p){return platformExists(p);}
static void measuredClose(PlatformFile& f,const char* s=nullptr){platformFileClose(f,s);}
static bool measuredFinish(PlatformFile& f,const char* s=nullptr){return platformFinishWrite(f,s);}
static bool measuredRemove(const char* p){return platformRemove(p);}
static bool measuredRename(const char* a,const char* b){return platformRename(a,b);}
static constexpr uint32_t MAGIC=0x3436524dU;
static constexpr unsigned HEAD=1028;
static void put(uint8_t* p,uint32_t v){regionstore::put32(p,v);}
static uint32_t get(const uint8_t* p){return regionstore::read32(p);}
static int readRec(PlatformFile& f,Rec& r,const char* p,bool eof=false) {
  int n=measuredRead(f,r.h,10,p);
  if(n==0&&eof)return 0;
  if(n!=10)return -2;
  regionstore::readRecordLength(r);
  if(r.h[0]!='M'||r.h[1]!='R'||r.h[3]!=1||r.n>260)return -1;
  if(r.n&&measuredRead(f,r.buf,r.n,p)!=(int)r.n)return -2;
  return regionstore::checksum(r.h[2],r.buf,r.n)==get(r.h+6)?1:-1;
}
static bool writeRec(PlatformFile& f,const Rec& r,const char* p) {
  return measuredWrite(f,r.h,10,p)==10&&(!r.n||measuredWrite(f,r.buf,r.n,p)==r.n);
}
static void path64(char* p,unsigned n,int rx,int rz,unsigned bank) {
  snprintf(p,n,"/w0/r_%d_%d_b%u.r64",rx,rz,bank);
}
static void variant(char* p,const char* base,const char* suffix) {
  const char* d=strrchr(base,'.');assert(d);snprintf(p,96,"%.*s%s",int(d-base),base,suffix);
}
static unsigned layer(unsigned k){return ((k>>6)<<2)|(k&3);}
struct Alloc {
  size_t live=0,peak=0;
  size_t cacheLive=0,cachePeak=0;
  void* take(size_t n){void* p=malloc(n);assert(p);live+=usable(p);if(live>peak)peak=live;return p;}
  void drop(void* p,size_t){if(p){live-=usable(p);free(p);}}
  void* takeIndex(size_t n) {
    void* p=take(n);cacheLive+=usable(p);
    if(cacheLive>cachePeak)cachePeak=cacheLive;
    assert(cacheLive<=1536);return p;
  }
  void dropIndex(void* p,size_t n){if(p){cacheLive-=usable(p);drop(p,n);}}
};
static Alloc alloc;
struct Buffer {
  uint8_t* p;size_t n;
  explicit Buffer(size_t size):p((uint8_t*)alloc.take(size)),n(size){}
  ~Buffer(){alloc.drop(p,n);}
  operator uint8_t*(){return p;}
};
#include "luna_r64_device_store.h"

static constexpr uint8_t order[256]={
  89,130,146,29,86,168,198,37,128,19,232,84,26,53,148,111,
  157,8,43,224,207,124,94,97,237,38,135,133,33,170,101,72,
  178,82,150,255,196,154,62,190,137,139,183,44,228,176,199,50,
  35,80,215,147,31,114,173,189,108,184,58,219,52,60,121,102,
  32,253,244,48,174,251,163,68,231,120,209,247,175,236,138,211,
  15,164,197,210,123,49,5,34,249,70,252,30,9,240,187,56,
  47,131,188,193,71,13,159,27,152,192,66,113,158,110,194,227,
  67,140,3,1,165,65,245,180,230,28,39,185,57,233,132,134,
  213,226,74,151,136,246,25,88,63,195,182,166,12,78,75,177,
  96,6,243,250,69,77,92,99,0,11,23,142,10,172,204,218,
  64,153,241,54,51,109,181,145,116,106,202,83,143,40,2,16,
  81,7,59,201,73,242,115,223,126,205,100,76,18,155,212,169,
  161,162,200,191,208,149,93,214,203,238,239,220,91,225,248,104,
  79,24,122,186,125,98,17,129,14,107,118,4,87,217,103,22,
  160,234,216,179,144,45,85,222,95,119,61,21,46,167,171,229,
  206,221,141,55,112,105,254,42,235,90,117,156,36,20,127,41,
};
constexpr bool uniqueTrace() {
  bool seen[256]={};
  for(unsigned k:order){if(seen[k])return false;seen[k]=true;}
  return true;
}
static_assert(uniqueTrace(), "trace must be a permutation");
static Raw makeRaw(unsigned k,unsigned ver) {
  Raw r={};RawSubChunk staged={};unsigned x=(k>>2)&3,z=(k>>4)&3,y=layer(k);
  bool ok=generateSubchunk(x*8,z*8,y,128,
    [&](int a,int b,int c,uint8_t v){subchunkSetVoxelRaw(&staged,a,b&7,c,v);return true;},
    [&](int a,int b,int c){return subchunkGetVoxel(&staged,a,b&7,c);});
  assert(ok);memcpy(r.data(),staged.voxels,256);
  if(k%17==0)r.fill(0);
  for(unsigned v=1;v<=ver;++v) {
    uint32_t s=0x9e3779b9U^(k*31337U)^(v*7919U);
    s=s*1664525U+1013904223U;unsigned i=(s>>8)&511,sh=(i&1)*4,val=(s>>20)%8;
    r.bytes[i>>1]=uint8_t((r.bytes[i>>1]&~(15U<<sh))|(val<<sh));
  }
  return r;
}
static uint32_t cycles(){return nosdk_ccount();}
static uint32_t times[256],versions[256],savedVersions[256];
static uint32_t minHeap, minBlock;
static void sampleHeap() {
  uint32_t h=nosdk_free_heap_bytes(),b=luna_largest_free();
  if(h<minHeap)minHeap=h;if(b<minBlock)minBlock=b;
}
static void resetCounts() {
  lio={};io={};regionstore::cacheStats={};
  luna_bd_reads=luna_bd_progs=luna_bd_erases=luna_bd_syncs=0;
  luna_bd_read_bytes=luna_bd_prog_bytes=0;
  minHeap=UINT32_MAX;minBlock=UINT32_MAX;alloc.peak=alloc.live;alloc.cachePeak=alloc.cacheLive;luna_reset_watermark();sampleHeap();
}
static void report(Layout l,unsigned e,unsigned n,const char* phase,unsigned count) {
  if(l==R55){io.scanned=regionstore::cacheStats.records;io.misses=regionstore::cacheStats.misses;}
  // Sort outside the timed operations.
  for(unsigned i=1;i<count;++i){uint32_t v=times[i];unsigned j=i;while(j&&times[j-1]>v){times[j]=times[j-1];--j;}times[j]=v;}
  unsigned p50=count?(count-1)/2:0,p95=count?(95*count+99)/100-1:0;
  printf("[LUNA152] %s,%u,%u,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",
    l==R55?"R55":"R64sorted",e,n,phase,count,count?times[p50]:0,count?times[p95]:0,count?times[count-1]:0,
    lio.opens,lio.seeks,lio.reads,lio.writes,lio.syncs,lio.exists,lio.sizes,lio.readBytes,lio.writeBytes,
    io.scanned,io.misses,luna_bd_reads,luna_bd_progs,luna_bd_erases,luna_bd_syncs,
    luna_bd_read_bytes,luna_bd_prog_bytes,(unsigned)luna_min_heap(),(unsigned)luna_min_block(),(unsigned)luna_stack_used(),(unsigned)alloc.peak,(unsigned)alloc.live,
    (unsigned)regionstore::cacheBytes());
  printf(",%u,%u\n",l==R55?(unsigned)regionstore::cacheBytes():(unsigned)alloc.cachePeak,
    l==R55?(unsigned)regionstore::cacheBytes():(unsigned)alloc.cacheLive);
  nosdk_uart_flush();
}
static void check(Adapter& a,int rx,int rz,unsigned k,unsigned version) {
  Raw got;assert(a.read(rx,rz,0,k,got)==1);assert(got==makeRaw(k,version));
}
static void runCase(Layout l,unsigned entries,unsigned n,unsigned id,bool reboot) {
  Adapter a(l,Direct,0,entries);
  int rx=-10+int(id)*4;
  memset(versions,0,sizeof versions);
  // Versions and key order match the pinned #142 trace.
  for(unsigned i=0;i<16;++i)++versions[order[0]];
  for(unsigned i=0;i<64;++i)++versions[order[i%n]];
  if(n==1)for(unsigned i=0;i<256;++i)++versions[order[0]];
  if(reboot) {
    resetCounts();
    for(unsigned i=0;i<16;++i) {
      a.cold();unsigned k=order[i%n];uint32_t t=cycles();
      check(a,rx,0,k,versions[k]);times[i]=cycles()-t;sampleHeap();
    }
    report(l,entries,n,"restart_cold",16);
    for(unsigned i=0;i<n;++i)check(a,rx,0,order[i],versions[order[i]]);
    for(int r=1;r<=2;++r)for(unsigned i=0;i<8;++i)check(a,rx,r,order[i],0);
    for(unsigned i=0;i<(n==1?1U:8U);++i) {
      Raw got;unsigned k=order[i];assert(a.read(rx,0,1,k,got)==1);assert(got==makeRaw(k,0));
    }
    printf("[LUNA152] reboot verified layout=%u entries=%u n=%u\n",(unsigned)l,entries,n);
    return;
  }
  memset(versions,0,sizeof versions);
  for(unsigned i=0;i<n;++i){unsigned k=order[i];assert(a.append(rx,0,0,k,makeRaw(k,0)));}
  for(int r=1;r<=2;++r)for(unsigned i=0;i<8;++i)assert(a.append(rx,r,0,order[i],makeRaw(order[i],0)));
  for(unsigned i=0;i<(n==1?1U:8U);++i)assert(a.append(rx,0,1,order[i],makeRaw(order[i],0)));
  resetCounts();
  for(unsigned i=0;i<16;++i){
    a.cold();unsigned k=order[i%n];uint32_t t=cycles();check(a,rx,0,k,0);times[i]=cycles()-t;sampleHeap();
  }
  report(l,entries,n,"cold_lookup",16);
  resetCounts();
  for(unsigned i=0;i<16;++i){
    a.cold();unsigned k=order[0];Raw r=makeRaw(k,++versions[k]);
    uint32_t t=cycles();assert(a.append(rx,0,0,k,r));times[i]=cycles()-t;sampleHeap();
  }
  report(l,entries,n,"first_edit",16);
  resetCounts();
  for(unsigned i=0;i<64;++i){
    unsigned k=order[i%n];Raw r=makeRaw(k,++versions[k]);
    uint32_t t=cycles();assert(a.append(rx,0,0,k,r));times[i]=cycles()-t;sampleHeap();
  }
  report(l,entries,n,"overwrites",64);
  if(n==1) {
    resetCounts();
    for(unsigned i=0;i<256;++i){
      unsigned k=order[0];Raw r=makeRaw(k,++versions[k]);
      uint32_t t=cycles();assert(a.append(rx,0,0,k,r));times[i]=cycles()-t;sampleHeap();
    }
    report(l,entries,n,"hot256",256);
  }
  resetCounts();
  for(unsigned i=0;i<64;++i) {
    unsigned k=order[i%n];uint32_t t=cycles();check(a,rx,0,k,versions[k]);times[i]=cycles()-t;sampleHeap();
  }
  report(l,entries,n,"warm_lookup",64);
  a.cold();resetCounts();
  for(unsigned i=0;i<96;++i) {
    int r=i%3;unsigned k=order[(i/3)%(r==0&&n==1?1U:8U)];unsigned v=r?0:versions[k];
    uint32_t t=cycles();check(a,rx,r,k,v);times[i]=cycles()-t;sampleHeap();
  }
  report(l,entries,n,"three_region_switch",96);
  a.cold();resetCounts();
  for(unsigned i=0;i<64;++i) {
    unsigned bank=i&1,k=order[(i/2)%(n==1?1U:8U)],v=bank?0:versions[k];
    Raw got;uint32_t t=cycles();assert(a.read(rx,0,bank,k,got)==1);
    assert(got==makeRaw(k,v));times[i]=cycles()-t;sampleHeap();
  }
  report(l,entries,n,"bank_switch",64);
  resetCounts();uint32_t t=cycles();assert(a.compact(rx,0,0));times[0]=cycles()-t;sampleHeap();
  report(l,entries,n,"compact",1);
  a.cold();
  for(unsigned i=0;i<n;++i)check(a,rx,0,order[i],versions[order[i]]);
}
} // namespace lab
extern "C" void setup() {
  using namespace lab;
  luna_stack_init();
  assert(LittleFS.begin());
  setDefaultConfig();cfg.world_h=128;applyWorldPreset(2);worldSeed=2;generatorVersion=CURRENT_GENERATOR;
  bool reboot=LittleFS.exists("/luna152_done");
  printf("[LUNA152] boot=%s cpu=%u\n",reboot?"verify":"measure",(unsigned)nosdk_cpu_mhz);
  printf("[LUNA152] columns layout,entries,N,phase,count,p50_cycles,p95_cycles,worst_cycles,opens,seeks,reads,writes,file_syncs,exists,sizes,read_bytes,write_bytes,scanned,misses,block_reads,block_progs,block_erases,block_syncs,block_read_bytes,block_prog_bytes,min_heap,min_block,stack_sample,index_peak,index_live,r55_cache_bytes,cache_peak,cache_live\n");
  unsigned id=0;
  for(Layout l:{R55,Sorted})for(unsigned e:{1U,2U,3U,4U})for(unsigned n:{1U,128U})
    runCase(l,e,n,id++,reboot);
  if(!reboot) {
    File f=LittleFS.open("/luna152_done","w");assert(f);uint8_t v=1;assert(f.write(&v,1)==1);f.flush();f.close();
    printf("[LUNA152] MEASURE_DONE\n");
  } else printf("[LUNA152] REBOOT_VERIFY_DONE\n");
  nosdk_uart_flush();
}
extern "C" void loop(){nosdk_uart_pump();}

// Three-format LittleFS comparison for #156: R55, sorted R64 (#142/#152), bank-local R6B1/R6B2 (#151).
// Derived from luna_lfs_banked.cpp; mode 4 adds the sorted whole-region R64 store.
// Round-two LittleFS comparison. Reuse the measured backend and terrain trace.
#define setup luna_unused_setup
#define loop luna_unused_loop
#include "luna_lfs_bench.cpp"
#undef setup
#undef loop
#include "luna_sol_r64_device.h"
#include "luna_sol_r6b1_device.h"

namespace roundtwo {
using namespace lab;
#ifndef LUNA_LONG_EDITS
#define LUNA_LONG_EDITS 512
#endif
static constexpr unsigned longEdits=LUNA_LONG_EDITS;
static_assert(longEdits==512 || longEdits==4096,"unsupported trace length");
static uint32_t elapsed[longEdits], version[256];
struct Case {
  unsigned mode;
  int rx;
  bank64::Scratch* scratch=nullptr;
  bank64::Store* store=nullptr;
  bank641::Scratch* scratch1=nullptr;
  bank641::Store* store1=nullptr;
  lab::Store* sorted=nullptr;
  Case(unsigned m,int x):mode(m),rx(x) {
    if(!mode)assert(regionstore::resizeCache(2));
    else if(m==4) {
      free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
      void* p=malloc(sizeof(lab::Store));assert(p);
      sorted=new(p) lab::Store(lab::Sorted,lab::Direct,0,2);
    } else if(m==3) {
      free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
      scratch1=(bank641::Scratch*)malloc(sizeof(bank641::Scratch));assert(scratch1);
      void* p=malloc(sizeof(bank641::Store));assert(p);
      store1=new(p) bank641::Store(scratch1);
    } else {
      free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
      scratch=(bank64::Scratch*)malloc(sizeof(bank64::Scratch));assert(scratch);
      void* p=malloc(sizeof(bank64::Store));assert(p);
      store=new(p) bank64::Store(scratch,mode==1?8:16);
    }
    cold();
  }
  ~Case() {
    if(sorted){sorted->~Store();free(sorted);}
    else if(store1){store1->~Store();free(store1);free(scratch1);}
    else if(store){store->~Store();free(store);free(scratch);}
    else {free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;}
  }
  void cold(){if(sorted)sorted->reset();if(store)store->cold();if(store1)store1->cold();regionstore::invalidateCache();}
  void path(char* p) {if(sorted)snprintf(p,96,"/w0/r_%d_0_b0.r64",rx);else snprintf(p,96,"/t0/r_%d_0_b0.r6b",rx);}
  void path55(char* p,unsigned k,unsigned bank=0) {
    regionstore::path(p,96,3,rx*4,0,int(bank*16+layer(k)));
  }
  int read(unsigned k,Raw& out) {
    char p[96];
    if(sorted){path(p);return sorted->read(p,k,out);}
    if(store){path(p);return store->read(p,k,out);}
    if(store1){path(p);return store1->read(p,k,out);}
    path55(p,k);return regionstore::scan(p,k&63U,out.data());
  }
  bool edit(unsigned k,const Raw& raw) {
    char p[96];
    if(sorted||store||store1) {
      path(p);Raw got;
      bool ok=sorted?sorted->append(p,k,raw):store?store->append(p,k,raw):store1->append(p,k,raw);
      return ok&&read(k,got)==1&&got==raw;
    }
    path55(p,k);bool ok=regionstore::append(p,k&63U,raw.data());Raw got;
    return ok&&read(k,got)==1&&got==raw;
  }
  bool compact() {
    char p[96];
    if(sorted){path(p);return sorted->compact(p);}
    if(store){path(p);return store->compact(p);}
    if(store1){path(p);return store1->compact(p);}
    for(unsigned b=0;b<4;++b){path55(p,b*64);if(!regionstore::compact(p))return false;}
    return true;
  }
  void check(unsigned k,unsigned v) {
    checkRaw(k,makeRaw(k,v));
  }
  void checkRaw(unsigned k,const Raw& expected) {
    Raw got;assert(read(k,got)==1);assert(got==expected);
  }
};
static int compare(const void* a,const void* b) {
  uint32_t x=*(const uint32_t*)a,y=*(const uint32_t*)b;
  return x<y?-1:x>y?1:0;
}
static void emit(Case& c,const char* phase,unsigned n) {
  if(!c.mode){io.scanned=regionstore::cacheStats.records;io.misses=regionstore::cacheStats.misses;}
  qsort(elapsed,n,sizeof(uint32_t),compare);
  unsigned p50=(n-1)/2,p95=(95*n+99)/100-1;
  printf("[LUNA156] %s,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
    c.mode==0?"R55":c.mode==1?"R6B2_8":c.mode==2?"R6B2_16":c.mode==4?"R64S":"R6B1",phase,n,
    elapsed[p50],elapsed[p95],elapsed[n-1],
    lio.opens,lio.seeks,lio.reads,lio.writes,lio.syncs,lio.exists,lio.sizes,
    lio.readBytes,lio.writeBytes,io.scanned,io.misses,
    luna_bd_reads,luna_bd_progs,luna_bd_erases,luna_bd_syncs,
    luna_bd_read_bytes,luna_bd_prog_bytes,(unsigned)luna_min_heap(),(unsigned)luna_min_block(),
    (unsigned)luna_stack_used(),c.mode==4?(unsigned)lab::alloc.cachePeak:c.mode==3?(unsigned)(sizeof(bank641::Scratch)+sizeof(bank641::Store)):
      c.mode?(unsigned)(sizeof(bank64::Scratch)+sizeof(bank64::Store)):(unsigned)regionstore::cacheBytes(),
    c.mode==4?(unsigned)lab::alloc.peak:c.mode==3?bank641::workingPeak:c.mode?bank64::workingPeak:0);
  nosdk_uart_flush();
}
static void run(unsigned mode,bool reboot) {
  Case c(mode,-10+int(mode)*4);
  lab::alloc.peak=lab::alloc.live;lab::alloc.cachePeak=lab::alloc.cacheLive;
  memset(version,0,sizeof version);
  unsigned keys[4][128],count[4]={};
  for(unsigned i=0;i<128;++i){unsigned k=order[i];keys[k>>6][count[k>>6]++]=k;}
  for(unsigned b=0;b<4;++b)assert(count[b]>=16);
  if(reboot) {
    for(unsigned i=0;i<longEdits;++i){unsigned b=i%4,k=keys[b][(i/4)%count[b]];version[k]=1+(i/4)/count[b];}
    resetCounts();
    for(unsigned i=0;i<16;++i){c.cold();unsigned k=order[i];Raw expected=makeRaw(k,version[k]);uint32_t t=cycles();c.checkRaw(k,expected);elapsed[i]=cycles()-t;sampleHeap();}
    emit(c,"restart_cold_one",16);
    for(unsigned i=0;i<128;++i)c.check(order[i],version[order[i]]);
    printf("[LUNA156] reboot verified mode=%u\n",mode);return;
  }
  resetCounts();
  for(unsigned i=0;i<128;++i){unsigned k=order[i];Raw raw=makeRaw(k,0);uint32_t t=cycles();assert(c.edit(k,raw));elapsed[i]=cycles()-t;sampleHeap();}
  emit(c,"hills_build",128);
  for(unsigned all=0;all<2;++all) {
    resetCounts();
    for(unsigned i=0;i<16;++i){c.cold();Raw expected[4];unsigned ks[4];
      unsigned countRead=all?4:1;
      for(unsigned b=0;b<countRead;++b){ks[b]=all?keys[b][i]:order[i];expected[b]=makeRaw(ks[b],0);}
      uint32_t t=cycles();for(unsigned b=0;b<countRead;++b)c.checkRaw(ks[b],expected[b]);
      elapsed[i]=cycles()-t;sampleHeap();}
    emit(c,all?"hills_cold_four":"hills_cold_one",16);
  }
  resetCounts();
  for(unsigned i=0;i<64;++i){Raw expected=makeRaw(order[i],0);uint32_t t=cycles();c.checkRaw(order[i],expected);elapsed[i]=cycles()-t;sampleHeap();}
  emit(c,"hills_warm",64);
  resetCounts();
  for(unsigned i=0;i<longEdits;++i) {
    unsigned b=i%4,k=keys[b][(i/4)%count[b]],v=1+(i/4)/count[b];version[k]=v;
    Raw raw=makeRaw(k,v);uint32_t t=cycles();assert(c.edit(k,raw));elapsed[i]=cycles()-t;sampleHeap();
    if((i&511)==511){printf("[LUNA156] progress mode=%u edits=%u\n",mode,i+1);nosdk_uart_flush();}
  }
  emit(c,longEdits==4096?"interleaved_4096":"interleaved_512",longEdits);
  for(unsigned all=0;all<2;++all) {
    resetCounts();
    for(unsigned i=0;i<16;++i){c.cold();Raw expected[4];unsigned ks[4],countRead=all?4:1;
      for(unsigned b=0;b<countRead;++b){ks[b]=all?keys[b][i]:order[i];expected[b]=makeRaw(ks[b],version[ks[b]]);}
      uint32_t t=cycles();for(unsigned b=0;b<countRead;++b)c.checkRaw(ks[b],expected[b]);
      elapsed[i]=cycles()-t;sampleHeap();}
    emit(c,all?"long_cold_four":"long_cold_one",16);
  }
  resetCounts();uint32_t t=cycles();assert(c.compact());elapsed[0]=cycles()-t;sampleHeap();
  emit(c,"compact_first",1);
  c.cold();for(unsigned i=0;i<128;++i)c.check(order[i],version[order[i]]);
  resetCounts();
  for(unsigned i=0;i<16;++i){c.cold();unsigned k=order[i];Raw expected=makeRaw(k,version[k]);uint32_t start=cycles();c.checkRaw(k,expected);elapsed[i]=cycles()-start;sampleHeap();}
  emit(c,"compact_cold_one",16);
}
}
extern "C" void setup() {
  luna_stack_init();assert(LittleFS.begin());
  setDefaultConfig();cfg.world_h=128;applyWorldPreset(2);worldSeed=2;generatorVersion=CURRENT_GENERATOR;
  bool reboot=LittleFS.exists("/luna156_done");
  printf("[LUNA156] boot=%s cpu=%u\n",reboot?"verify":"measure",(unsigned)nosdk_cpu_mhz);
  printf("[LUNA156] columns layout,phase,count,p50_cycles,p95_cycles,worst_cycles,opens,seeks,reads,writes,file_syncs,exists,sizes,read_bytes,write_bytes,scanned,misses,block_reads,block_progs,block_erases,block_syncs,block_read_bytes,block_prog_bytes,min_heap,min_block,stack_sample,resident_or_cache,modeled_working_peak\n");
  #ifdef LUNA_ONLY_MODE
  roundtwo::run(LUNA_ONLY_MODE,reboot);  // one layout per emulator process, so layouts can run in parallel
#else
  for(unsigned m=0;m<5;++m)roundtwo::run(m,reboot);
#endif
  if(!reboot){File f=LittleFS.open("/luna156_done","w");assert(f);uint8_t v=1;assert(f.write(&v,1)==1);f.flush();f.close();}
  printf("[LUNA156] %s\n",reboot?"REBOOT_VERIFY_DONE":"MEASURE_DONE");nosdk_uart_flush();
}
extern "C" void loop(){nosdk_uart_pump();}

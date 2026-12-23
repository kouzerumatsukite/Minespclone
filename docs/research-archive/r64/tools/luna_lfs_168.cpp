// #168 paired workload for R55, sorted R64, R6E1 (Sol, append-only checkpoints) and frozen R6T1 (#166, I=8 P=4).
// One layout per emulator process (LUNA_ONLY_MODE: 0 R55, 4 R64S, 5 R6E1, 6 R6T1). Three boots on one disposable image:
//   stage 0 measure: 128-key build, then interleaved edits with stops at 128, 512, 1,024 and 4,096 acknowledged edits,
//                    then 13 extra edits so an uncheckpointed tail exists;
//   stage 1 verify : fresh process verifies every key on the UNCOMPACTED log, then compaction and post-compaction reads;
//   stage 2 verify : fresh process verifies every key again after compaction.
// Reuses the #156 trace, codec and instrumented backend. Production code and defaults are not touched.
#define SOL_EOF_CHECKED_SYNC 1
#define setup luna_unused_setup
#define loop luna_unused_loop
#include "luna_lfs_bench.cpp"
#undef setup
#undef loop
#include "luna_sol_r64_device.h"
namespace lab {
#include "sol_r64_eof.h"
}
// The frozen #166 header expects Luna's helpers in scope and std::snprintf.
using namespace lab;
namespace std {
using ::snprintf; using ::memcpy;
template<class It,class P> bool all_of(It a,It b,P p){for(;a!=b;++a)if(!p(*a))return false;return true;}
}
#include "sol_r64_tail.h"

namespace r168 {
using namespace lab;
static constexpr unsigned stops[4]={128,512,1024,4096};
static constexpr unsigned total=stops[3]-128;   // interleaved edits after the 128-key build
static constexpr unsigned extra=13;              // uncheckpointed tail after the last stop
static uint32_t elapsed[total+extra+16], scratchTimes[total+extra+16], version[256];
static const char* name(unsigned m){return m==0?"R55":m==4?"R64S":m==5?"R6E1":"R6T1";}
struct Case {
  unsigned mode;
  int rx;
  lab::Store* sorted=nullptr;
  sol_eof::Scratch* es=nullptr; sol_eof::Store* eof=nullptr;
  bank64t::Scratch* ts=nullptr; bank64t::Store* tail=nullptr;
  Case(unsigned m,int x):mode(m),rx(x) {
    if(!mode)assert(regionstore::resizeCache(2));
    else {
      free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
      if(m==4){void* p=malloc(sizeof(lab::Store));assert(p);sorted=new(p) lab::Store(lab::Sorted,lab::Direct,0,2);}
      else if(m==5){es=new(std::nothrow) sol_eof::Scratch();eof=new(std::nothrow) sol_eof::Store(es);assert(es&&eof);}
      else {ts=new(std::nothrow) bank64t::Scratch();tail=new(std::nothrow) bank64t::Store(ts,8,4);assert(ts&&tail);}
    }
    cold();
  }
  ~Case() {
    if(sorted){sorted->~Store();free(sorted);}
    delete eof;delete es;delete tail;delete ts;
    if(!mode){free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;}
  }
  void cold(){if(sorted)sorted->reset();if(eof)eof->cold();if(tail)tail->cold();regionstore::invalidateCache();}
  void path(char* p) {
    if(sorted)snprintf(p,96,"/w0/r_%d_0_b0.r64",rx);
    else if(eof)snprintf(p,96,"/t0/r_%d_0_b0.r6e",rx);
    else snprintf(p,96,"/t0/r_%d_0_b0.r6t",rx);
  }
  void path55(char* p,unsigned k,unsigned bank=0){regionstore::path(p,96,3,rx*4,0,int(bank*16+layer(k)));}
  int read(unsigned k,Raw& out) {
    char p[96];
    if(sorted){path(p);return sorted->read(p,k,out);}
    if(eof){path(p);return eof->read(p,k,out);}
    if(tail){path(p);return tail->read(p,k,out);}
    path55(p,k);return regionstore::scan(p,k&63U,out.data());
  }
  bool edit(unsigned k,const Raw& raw) {
    char p[96];Raw got;
    if(sorted||eof||tail) {
      path(p);
      bool ok=sorted?sorted->append(p,k,raw):eof?eof->append(p,k,raw):tail->append(p,k,raw);
      return ok&&read(k,got)==1&&got==raw;
    }
    path55(p,k);bool ok=regionstore::append(p,k&63U,raw.data());
    return ok&&read(k,got)==1&&got==raw;
  }
  bool compact() {
    char p[96];
    if(sorted){path(p);return sorted->compact(p);}
    if(eof){path(p);return eof->compact(p);}
    if(tail){path(p);return tail->compact(p);}
    for(unsigned b=0;b<4;++b){path55(p,b*64);if(!regionstore::compact(p))return false;}
    return true;
  }
  void checkRaw(unsigned k,const Raw& expected){Raw got;assert(read(k,got)==1);assert(got==expected);}
  void check(unsigned k,unsigned v){checkRaw(k,makeRaw(k,v));}
};
static int compare(const void* a,const void* b){uint32_t x=*(const uint32_t*)a,y=*(const uint32_t*)b;return x<y?-1:x>y?1:0;}
// Stall report is computed from the unsorted per-edit times of one segment.
static void stalls(unsigned mode,const char* phase,unsigned n) {
  uint32_t* tmp=scratchTimes;memcpy(tmp,elapsed,n*sizeof(uint32_t));
  qsort(tmp,n,sizeof(uint32_t),compare);
  const uint32_t med=tmp[(n-1)/2];unsigned worst=0,over3=0,over10=0;
  for(unsigned i=0;i<n;++i){if(elapsed[i]>elapsed[worst])worst=i;if(elapsed[i]>3*med)++over3;if(elapsed[i]>10*med)++over10;}
  printf("[LUNA168] STALL %s,%s,%u,%u,%u,%u,%u\n",name(mode),phase,n,worst,(unsigned)elapsed[worst],over3,over10);
}
static void emit(Case& c,const char* phase,unsigned n) {
  if(!c.mode){io.scanned=regionstore::cacheStats.records;io.misses=regionstore::cacheStats.misses;}
  uint32_t* tmp=scratchTimes;memcpy(tmp,elapsed,n*sizeof(uint32_t));
  qsort(tmp,n,sizeof(uint32_t),compare);
  unsigned p50=(n-1)/2,p95=(95*n+99)/100-1;
  size_t resident=c.mode==4?(size_t)lab::alloc.cachePeak:c.mode==5?sizeof(sol_eof::Scratch)+sizeof(sol_eof::Store):
      c.mode==6?sizeof(bank64t::Scratch)+sizeof(bank64t::Store):regionstore::cacheBytes();
  printf("[LUNA168] %s,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
    name(c.mode),phase,n,tmp[p50],tmp[p95],tmp[n-1],
    lio.opens,lio.seeks,lio.reads,lio.writes,lio.syncs,lio.exists,lio.sizes,lio.readBytes,lio.writeBytes,io.scanned,io.misses,
    luna_bd_reads,luna_bd_progs,luna_bd_erases,luna_bd_syncs,luna_bd_read_bytes,luna_bd_prog_bytes,
    (unsigned)luna_min_heap(),(unsigned)luna_min_block(),(unsigned)luna_stack_used(),(unsigned)resident);
  nosdk_uart_flush();
}
// Deterministic version table after n interleaved edits (no I/O), used by the verifying boots.
static void replay(unsigned keys[4][128],unsigned count[4],unsigned n) {
  memset(version,0,sizeof version);
  for(unsigned i=0;i<n;++i){unsigned b=i%4,k=keys[b][(i/4)%count[b]];version[k]=1+(i/4)/count[b];}
}
static void coldReads(Case& c,unsigned keys[4][128],const char* tag) {
  char ph[48];
  for(unsigned all=0;all<2;++all) {
    resetCounts();
    for(unsigned i=0;i<16;++i){
      c.cold();unsigned ks[4],cnt=all?4:1;Raw expected[4];
      for(unsigned b=0;b<cnt;++b){ks[b]=all?keys[b][i]:order[i];expected[b]=makeRaw(ks[b],version[ks[b]]);}
      uint32_t t=cycles();for(unsigned b=0;b<cnt;++b)c.checkRaw(ks[b],expected[b]);
      elapsed[i]=cycles()-t;sampleHeap();
    }
    snprintf(ph,sizeof ph,"%s_cold_%s",tag,all?"four":"one");emit(c,ph,16);
  }
}
static void run(unsigned mode,unsigned stage) {
  Case c(mode,-10+int(mode)*4);
  lab::alloc.peak=lab::alloc.live;lab::alloc.cachePeak=lab::alloc.cacheLive;
  unsigned keys[4][128],count[4]={};
  for(unsigned i=0;i<128;++i){unsigned k=order[i];keys[k>>6][count[k>>6]++]=k;}
  for(unsigned b=0;b<4;++b)assert(count[b]>=16);
  char ph[48];
  if(stage==0) {
    memset(version,0,sizeof version);
    resetCounts();
    for(unsigned i=0;i<128;++i){unsigned k=order[i];Raw raw=makeRaw(k,0);uint32_t t=cycles();assert(c.edit(k,raw));elapsed[i]=cycles()-t;sampleHeap();}
    emit(c,"edits_128",128);stalls(mode,"edits_128",128);
    coldReads(c,keys,"at128");
    unsigned done=0;
    for(unsigned s=1;s<4;++s) {
      const unsigned target=stops[s]-128,n=target-done;
      resetCounts();
      for(unsigned j=0;j<n;++j) {
        const unsigned i=done+j,b=i%4,k=keys[b][(i/4)%count[b]],v=1+(i/4)/count[b];version[k]=v;
        Raw raw=makeRaw(k,v);uint32_t t=cycles();assert(c.edit(k,raw));elapsed[j]=cycles()-t;sampleHeap();
      }
      done=target;
      snprintf(ph,sizeof ph,"edits_%u",stops[s]);emit(c,ph,n);stalls(mode,ph,n);
      snprintf(ph,sizeof ph,"at%u",stops[s]);coldReads(c,keys,ph);
      printf("[LUNA168] progress layout=%s stop=%u\n",name(mode),stops[s]);nosdk_uart_flush();
    }
    resetCounts();
    for(unsigned j=0;j<extra;++j) {
      const unsigned i=total+j,b=i%4,k=keys[b][(i/4)%count[b]],v=1+(i/4)/count[b];version[k]=v;
      Raw raw=makeRaw(k,v);uint32_t t=cycles();assert(c.edit(k,raw));elapsed[j]=cycles()-t;sampleHeap();
    }
    emit(c,"tail_extra13",extra);stalls(mode,"tail_extra13",extra);
    return;
  }
  replay(keys,count,total+extra);
  // Fresh process: every key on the log exactly as the last boot left it.
  resetCounts();
  for(unsigned i=0;i<16;++i){c.cold();unsigned k=order[i];Raw expected=makeRaw(k,version[k]);uint32_t t=cycles();c.checkRaw(k,expected);elapsed[i]=cycles()-t;sampleHeap();}
  snprintf(ph,sizeof ph,"boot%u_cold_one",stage);emit(c,ph,16);
  c.cold();for(unsigned i=0;i<128;++i)c.check(order[i],version[order[i]]);
  for(unsigned k=0;k<256;++k){bool listed=false;for(unsigned i=0;i<128;++i)listed|=order[i]==k;
    if(!listed){c.cold();Raw got;assert(c.read(k,got)==0);}}
  printf("[LUNA168] verified layout=%s stage=%u keys=128 absent=128\n",name(mode),stage);
  if(stage==1) {
    resetCounts();uint32_t t=cycles();assert(c.compact());elapsed[0]=cycles()-t;sampleHeap();
    emit(c,"compact",1);
    coldReads(c,keys,"postcompact");
  }
}
}
extern "C" void setup() {
  luna_stack_init();assert(LittleFS.begin());
  setDefaultConfig();cfg.world_h=128;applyWorldPreset(2);worldSeed=2;generatorVersion=CURRENT_GENERATOR;
  bool seen[256]={};for(uint8_t key:order){assert(!seen[key]);seen[key]=true;}
  unsigned stage=LittleFS.exists("/luna168_stage2")?2:LittleFS.exists("/luna168_stage1")?1:0;
  printf("[LUNA168] boot stage=%u cpu=%u layout=%s\n",stage,(unsigned)nosdk_cpu_mhz,r168::name(LUNA_ONLY_MODE));
  printf("[LUNA168] columns layout,phase,count,p50_cycles,p95_cycles,worst_cycles,opens,seeks,reads,writes,file_syncs,exists,sizes,read_bytes,write_bytes,scanned,misses,block_reads,block_progs,block_erases,block_syncs,block_read_bytes,block_prog_bytes,min_heap,min_block,stack_sample,resident_or_cache\n");
  r168::run(LUNA_ONLY_MODE,stage);
  if(stage<2){
    File f=LittleFS.open(stage?"/luna168_stage2":"/luna168_stage1","w");assert(f);uint8_t v=1;assert(f.write(&v,1)==1);f.flush();f.close();
  }
  printf("[LUNA168] STAGE%u_DONE\n",stage);nosdk_uart_flush();
}
extern "C" void loop(){nosdk_uart_pump();}

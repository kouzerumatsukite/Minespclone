#define setup unused_setup
#define loop unused_loop
#include "luna_lfs_bench.cpp"
#undef setup
#undef loop
#ifdef LUNA_BANK_V1
#include "luna_sol_r6b1_device.h"
namespace bank64=bank641;
#else
#include "luna_sol_r64_device.h"
#endif

namespace recovery {
using namespace lab;
struct Config { uint32_t magic,stage,mode,op,kind,nth,after; };
static Config control={};
static bool armed=false;
static uint32_t events[3]={};
static constexpr uint32_t magic=0x156c07aa;
static constexpr uint32_t configAddress=0x1ff000;
static constexpr unsigned keys=32;
static unsigned key(unsigned i){return order[i];}
static unsigned version(unsigned k){return k==key(0)?1:0;}

struct RecoveryStore {
  unsigned mode;
  Adapter* normal=nullptr;
  bank64::Scratch* scratch=nullptr;
  bank64::Store* bank=nullptr;
  explicit RecoveryStore(unsigned m):mode(m) {
    if(m<2){
      void* p=malloc(sizeof(Adapter));assert(p);
      normal=new(p) Adapter(m==0?R55:Sorted,Direct,0,2);
    } else {
      free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
      scratch=(bank64::Scratch*)malloc(sizeof(*scratch));assert(scratch);
      void* p=malloc(sizeof(bank64::Store));assert(p);
      #ifdef LUNA_BANK_V1
      bank=new(p) bank64::Store(scratch);
#else
      bank=new(p) bank64::Store(scratch,8);
#endif
    }
  }
  ~RecoveryStore(){
    if(normal){normal->~Adapter();free(normal);}
    if(bank){bank->~Store();free(bank);free(scratch);}
  }
  void cold(){if(normal)normal->cold();if(bank)bank->cold();}
  int read(unsigned k,Raw& r){
    if(normal)return normal->read(mode==0?10:20,0,0,k,r);
    return bank->read("/l156.r6b",k,r);
  }
  bool append(unsigned k,const Raw& r){
    if(normal)return normal->append(mode==0?10:20,0,0,k,r);
    return bank->append("/l156.r6b",k,r);
  }
  bool compact(){
    if(normal)return normal->compact(mode==0?10:20,0,0);
    return bank->compact("/l156.r6b");
  }
};
}

extern "C" void luna_fault_event(int kind,int after) {
  using namespace recovery;
  if(!armed)return;
  if(!after)++events[kind];
  if(control.stage==2 && control.kind==unsigned(kind) && control.nth==events[kind] && control.after==unsigned(after)){
    printf("[LUNA156] CUT kind=%d n=%u after=%d\n",kind,(unsigned)events[kind],after);
    nosdk_uart_flush();
    for(;;)__asm__ volatile("nop");
  }
}
// Equal-budget trial. The optional pad is held throughout each run.
extern "C" void luna_reset_combined();
extern "C" size_t luna_peak_combined(),luna_peak_arena(),luna_peak_stack();
extern "C" void luna_stack_sample();
namespace recovery {
static uint32_t ticks[512];
static unsigned versions[256];
static int cmpTicks(const void* a,const void* b){
 uint32_t x=*(const uint32_t*)a,y=*(const uint32_t*)b;return x<y?-1:x>y?1:0;
}
static void startPhase(){resetCounts();luna_reset_combined();}
static void sample(){sampleHeap();luna_stack_sample();}
static void reportPhase(const char* name,unsigned n){
 qsort(ticks,n,sizeof(uint32_t),cmpTicks);
 printf("[LUNA156] METRIC mode=%u pad=%u phase=%s n=%u p50=%u p95=%u worst=%u arena=%u stack=%u combined=%u minheap=%u reads=%u progs=%u erases=%u syncs=%u\n",
  control.mode,control.nth,name,n,ticks[(n-1)/2],ticks[(95*n+99)/100-1],ticks[n-1],
  (unsigned)luna_peak_arena(),(unsigned)luna_peak_stack(),(unsigned)luna_peak_combined(),
  (unsigned)luna_min_heap(),luna_bd_reads,luna_bd_progs,luna_bd_erases,luna_bd_syncs);
 nosdk_uart_flush();
}
#ifdef LUNA_BANK_V1
static constexpr unsigned editCount=64;
#else
static constexpr unsigned editCount=512;
#endif
static void compareRun(bool verify){
 void* pad=control.nth?malloc(control.nth):nullptr;assert(!control.nth||pad);
 RecoveryStore s(control.mode);
 unsigned keysByBank[4][128],count[4]={};
 memset(versions,0,sizeof versions);
 for(unsigned i=0;i<128;++i){unsigned k=order[i];keysByBank[k>>6][count[k>>6]++]=k;}
 for(unsigned b=0;b<4;++b)assert(count[b]);
 if(verify){
   for(unsigned i=0;i<editCount;++i){unsigned b=i%4,k=keysByBank[b][(i/4)%count[b]];++versions[k];}
   for(unsigned i=0;i<128;++i){unsigned k=order[i];Raw got;assert(s.read(k,got)==1&&got==makeRaw(k,versions[k]));}
   printf("[LUNA156] EQUAL_VERIFY mode=%u pad=%u\n",control.mode,control.nth);
 } else {
   startPhase();
   for(unsigned i=0;i<128;++i){unsigned k=order[i];Raw r=makeRaw(k,0);uint32_t t=cycles();assert(s.append(k,r));ticks[i]=cycles()-t;sample();}
   reportPhase("build128",128);
   for(unsigned all=0;all<2;++all){
    startPhase();
    for(unsigned i=0;i<16;++i){s.cold();Raw r[4];unsigned ks[4],n=all?4:1;
     for(unsigned b=0;b<n;++b){ks[b]=all?keysByBank[b][i%count[b]]:order[i];r[b]=makeRaw(ks[b],0);}
     uint32_t t=cycles();for(unsigned b=0;b<n;++b){Raw got;assert(s.read(ks[b],got)==1&&got==r[b]);}
     ticks[i]=cycles()-t;sample();}
    reportPhase(all?"cold4":"cold1",16);
   }
   startPhase();
   for(unsigned i=0;i<editCount;++i){unsigned b=i%4,k=keysByBank[b][(i/4)%count[b]];Raw r=makeRaw(k,++versions[k]);
    uint32_t t=cycles();assert(s.append(k,r));ticks[i]=cycles()-t;sample();}
   reportPhase(editCount==512?"edit512":"edit64",editCount);
   for(unsigned pass=0;pass<2;++pass){
    startPhase();uint32_t t=cycles();
    if(control.mode==0){for(unsigned layer=0;layer<16;++layer){char path[96];regionstore::path(path,96,3,40,0,int(layer));assert(regionstore::compact(path));}}
    else assert(s.compact());
    ticks[0]=cycles()-t;sample();reportPhase(pass?"compact2":"compact1",1);
   }
   for(unsigned i=0;i<128;++i){unsigned k=order[i];Raw got;assert(s.read(k,got)==1&&got==makeRaw(k,versions[k]));}
   printf("[LUNA156] EQUAL_DONE mode=%u pad=%u\n",control.mode,control.nth);
 }
 free(pad);
}
}


#ifndef LUNA_NO_ENTRY
extern "C" void setup() {
  using namespace recovery;
  luna_stack_init();
  memset(&control,0,sizeof control);
  assert(nosdk_flash_read(configAddress,&control,sizeof control)==0);
  if(control.magic!=magic)control={magic,0,0,0,0,0,0};
  assert(control.mode<3 && control.stage<=5);
  assert(LittleFS.begin());
  setDefaultConfig();::cfg.world_h=128;applyWorldPreset(2);worldSeed=2;generatorVersion=CURRENT_GENERATOR;
  if(control.stage>=4){
    compareRun(control.stage==5);
  } else if(control.stage==0){
    for(unsigned m=0;m<3;++m){
      RecoveryStore s(m);
      for(unsigned i=0;i<keys;++i){unsigned k=key(i);assert(s.append(k,makeRaw(k,0)));}
      assert(s.append(key(0),makeRaw(key(0),1)));
    }
    printf("[LUNA156] SEED_DONE\n");
  } else if(control.stage==3){
    RecoveryStore s(control.mode);s.cold();
    unsigned old=0,newer=0;
    for(unsigned i=0;i<keys;++i){
      unsigned k=key(i);Raw got;assert(s.read(k,got)==1);
      if(i==0 && control.op==0 && got==makeRaw(k,2))++newer;
      else {assert(got==makeRaw(k,version(k)));++old;}
    }
    printf("[LUNA156] VERIFY_DONE mode=%u op=%u old=%u new=%u\n",control.mode,control.op,old,newer);
  } else {
    RecoveryStore s(control.mode);s.cold();Raw r=makeRaw(key(0),2);
    events[1]=events[2]=0;armed=true;
    bool ok=control.op==0?s.append(key(0),r):s.compact();
    armed=false;assert(ok);
    printf("[LUNA156] OP_DONE mode=%u op=%u programs=%u erases=%u\n",control.mode,control.op,events[1],events[2]);
  }
  nosdk_uart_flush();
}
extern "C" void loop(){nosdk_uart_pump();}


#endif

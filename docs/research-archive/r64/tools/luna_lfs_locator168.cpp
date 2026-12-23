// #168 / Terra's locator-placement microbenchmark, run on the same NoSDK LittleFS image as the #168 layouts.
// Microbenchmark only: it holds payload bytes, readback and sync count fixed and moves only WHERE the 28-byte locator
// is written (offset 8 at the front of the file, or at EOF). Variants, 16 iterations each, per fixed file length:
//   F1 front 28 B, 1 sync        E1 EOF 28 B, 1 sync        (same bytes, same sync count, different place)
//   F2 EOF 80 B + sync, then front 28 B + sync    E2 EOF 80 B + sync, then EOF 28 B + sync      (two syncs)
//   F3 EOF 80 B + front 28 B in one handle, 1 sync    E3 EOF 80 B + EOF 28 B in one handle, 1 sync   (one sync)
// Every iteration ends with a 28-byte readback of the locator it wrote. File lengths are the length before the loop.
#define SOL_EOF_CHECKED_SYNC 1
#define setup luna_unused_setup
#define loop luna_unused_loop
#include "luna_lfs_bench.cpp"
#undef setup
#undef loop
using namespace lab;
static uint32_t t[16];
static int cmp(const void* a,const void* b){uint32_t x=*(const uint32_t*)a,y=*(const uint32_t*)b;return x<y?-1:x>y?1:0;}
static const char* file="/loc168.bin";
static void make(unsigned len) {
  PlatformFile f=measuredOpen(file,"w");assert(f);
  uint8_t b[64];for(unsigned i=0;i<64;++i)b[i]=uint8_t(i*7+1);
  for(unsigned o=0;o<len;o+=64){unsigned n=len-o<64?len-o:64;assert(measuredWrite(f,b,n)==n);}
  assert(measuredFinish(f));
}
static void loc(uint8_t* p,unsigned seq){for(unsigned i=0;i<28;++i)p[i]=uint8_t(seq*13+i);}
static void readback(uint32_t at,const uint8_t* want) {
  PlatformFile f=measuredOpen(file,"r");assert(f);uint8_t g[28];
  assert(measuredSeek(f,at,0)&&measuredRead(f,g,28)==28&&!memcmp(g,want,28));measuredClose(f);
}
static void variant(const char* name,unsigned len,unsigned v) {
  make(len);resetCounts();uint8_t pay[80],l[28];memset(pay,0xA5,sizeof pay);
  for(unsigned i=0;i<16;++i) {
    loc(l,i+1);uint32_t start=cycles();
    PlatformFile f=measuredOpen(file,"r+");assert(f);
    uint32_t at;
    switch(v){
    case 0: assert(measuredSeek(f,8,0)&&measuredWrite(f,l,28)==28&&measuredFinish(f));at=8;break; // F1
    case 1: {size_t e=measuredSize(f);assert(measuredSeek(f,e,0)&&measuredWrite(f,l,28)==28&&measuredFinish(f));at=e;break;} // E1
    case 2: {size_t e=measuredSize(f);assert(measuredSeek(f,e,0)&&measuredWrite(f,pay,80)==80&&measuredFinish(f));
      f=measuredOpen(file,"r+");assert(f&&measuredSeek(f,8,0)&&measuredWrite(f,l,28)==28&&measuredFinish(f));at=8;break;} // F2
    case 3: {size_t e=measuredSize(f);assert(measuredSeek(f,e,0)&&measuredWrite(f,pay,80)==80&&measuredFinish(f));
      f=measuredOpen(file,"r+");assert(f);e=measuredSize(f);assert(measuredSeek(f,e,0)&&measuredWrite(f,l,28)==28&&measuredFinish(f));at=e;break;} // E2
    case 4: {size_t e=measuredSize(f);assert(measuredSeek(f,e,0)&&measuredWrite(f,pay,80)==80&&measuredSeek(f,8,0)&&measuredWrite(f,l,28)==28&&measuredFinish(f));at=8;break;} // F3
    default: {size_t e=measuredSize(f);assert(measuredSeek(f,e,0)&&measuredWrite(f,pay,80)==80&&measuredWrite(f,l,28)==28&&measuredFinish(f));at=e+80;break;} // E3
    }
    readback(at,l);t[i]=cycles()-start;sampleHeap();
  }
  uint32_t o[16];memcpy(o,t,sizeof o);qsort(o,16,4,cmp);
  printf("[LOC168] %s,%u,16,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",name,len,o[7],o[14],o[15],
    lio.syncs,lio.writeBytes,luna_bd_reads,luna_bd_progs,luna_bd_erases,luna_bd_syncs,luna_bd_read_bytes,luna_bd_prog_bytes,
    (unsigned)luna_min_heap(),(unsigned)luna_stack_used());
  nosdk_uart_flush();
}
extern "C" void setup() {
  luna_stack_init();assert(LittleFS.begin());
  printf("[LOC168] columns variant,start_len,iters,p50_cycles,p95_cycles,worst_cycles,file_syncs,write_bytes,block_reads,block_progs,block_erases,block_syncs,block_read_bytes,block_prog_bytes,min_heap,stack\n");
  static const char* n[6]={"F1_front_1sync","E1_eof_1sync","F2_front_2sync","E2_eof_2sync","F3_front_1sync_pay","E3_eof_1sync_pay"};
  static const unsigned lens[5]={128,512,1024,4096,16384};
  for(unsigned li=0;li<5;++li)for(unsigned v=0;v<6;++v)variant(n[v],lens[li],v);
  printf("[LOC168] DONE\n");nosdk_uart_flush();
}
extern "C" void loop(){nosdk_uart_pump();}

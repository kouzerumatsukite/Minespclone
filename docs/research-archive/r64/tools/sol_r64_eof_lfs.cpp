// #168 disposable LittleFS sample image. Reuses the #156 codec and key trace.
#define SOL_EOF_CHECKED_SYNC 1
#define setup sol_unused_setup
#define loop sol_unused_loop
#include "luna_lfs_bench.cpp"
#undef setup
#undef loop
namespace lab {
#include "sol_r64_eof.h"
}

extern "C" void setup(){
 using namespace lab;
 constexpr const char* file="/t0/r_-1_0_b0.r6e";
 luna_stack_init();
 assert(LittleFS.begin());
 setDefaultConfig();cfg.world_h=128;applyWorldPreset(2);worldSeed=2;generatorVersion=CURRENT_GENERATOR;
 bool seen[256]={};
 for(uint8_t key:order){assert(!seen[key]);seen[key]=true;}
 assert(order[0]==89&&order[127]==134);
 auto* scratch=new(std::nothrow) sol_eof::Scratch();
 auto* store=new(std::nothrow) sol_eof::Store(scratch);
 assert(scratch&&store);
 const bool reboot=LittleFS.exists(file);
 if(!reboot){
  for(unsigned i=0;i<128;++i)assert(store->append(file,order[i],makeRaw(order[i],0)));
  assert(store->compact(file));
  // Keep a nonempty replay tail and an explicit-air edit on the image.
  assert(store->append(file,order[0],Raw{}));
  for(unsigned i=1;i<16;++i)assert(store->append(file,order[i],makeRaw(order[i],1)));
 }
 store->cold();
 for(unsigned i=0;i<256;++i){
  Raw raw;const int found=store->read(file,order[i],raw);
  assert(found==int(i<128));
  if(found)assert(raw==(i==0?Raw{}:makeRaw(order[i],i<16?1:0)));
 }
 assert(store->replay==17);
 printf("[SOL168] verified 128 edited and 128 absent keys, replay=%u, reboot=%u\n",store->replay,unsigned(reboot));
 printf(reboot?"[SOL168] REBOOT_VERIFY_DONE\n":"[SOL168] MEASURE_DONE\n");
 delete store;delete scratch;nosdk_uart_flush();
}
extern "C" void loop(){nosdk_uart_pump();}

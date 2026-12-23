#define LUNA_NO_ENTRY
#include "luna_lfs_recovery.cpp"
extern "C" void setup() {
 using namespace recovery;
 luna_stack_init();
 memset(&control,0,sizeof control);
 assert(nosdk_flash_read(configAddress,&control,sizeof control)==0);
 assert(control.magic==magic && control.mode<3);
 assert(LittleFS.begin());
 setDefaultConfig();::cfg.world_h=128;applyWorldPreset(2);worldSeed=2;generatorVersion=CURRENT_GENERATOR;
 RecoveryStore s(control.mode);
 unsigned k=key(0);
 if(control.stage==5) {
   Raw got;assert(s.read(k,got)==1&&got==makeRaw(k,64));
   printf("[LUNA156] SPARSE_VERIFY mode=%u\n",control.mode);
 } else {
   startPhase();Raw initial=makeRaw(k,0);assert(s.append(k,initial));
   for(unsigned i=1;i<=64;++i){Raw r=makeRaw(k,i);uint32_t t=cycles();assert(s.append(k,r));ticks[i-1]=cycles()-t;sample();}
   reportPhase("sparse_edit64",64);
   startPhase();uint32_t t=cycles();if(control.mode==0){char path[96];regionstore::path(path,96,3,40,0,int(layer(k)));assert(regionstore::compact(path));}else assert(s.compact());ticks[0]=cycles()-t;sample();reportPhase("sparse_compact",1);
   Raw got; s.cold();assert(s.read(k,got)==1&&got==makeRaw(k,64));
   printf("[LUNA156] SPARSE_DONE mode=%u\n",control.mode);
 }
 nosdk_uart_flush();
}
extern "C" void loop(){nosdk_uart_pump();}

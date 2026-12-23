#include <Arduino.h>
#include <LittleFS.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "voxel_delta_lab/format.h"
extern "C" {
void luna_stack_init(),luna_reset_watermark();
size_t luna_min_heap(),luna_stack_used();
}
uint32_t luna_bd_reads,luna_bd_progs,luna_bd_erases,luna_bd_syncs;
uint32_t luna_bd_read_bytes,luna_bd_prog_bytes;
using namespace delta_lab;
struct Control {uint32_t magic,mode,work,edits,verify;};
static Control ctl;
static unsigned versions[4][64],sinceFull[4][64];
static uint32_t ticks[512];
static void die(const char* s){printf("[VD] FAIL %s\n",s);fflush(nullptr);for(;;){}}
static void check(bool v,const char* s){if(!v)die(s);}
static Raw make(unsigned k,unsigned r,unsigned ver){
 Raw raw{};
 for(unsigned i=0;i<512;++i){unsigned y=i/64,x=i%8,z=(i/8)%8;
  unsigned h=2+(x*3+z*5+k+r)%5;setVoxel(raw,i,y>h?0:y==h?2:1);}
 for(unsigned v=1;v<=ver;++v){
  unsigned changes=ctl.work==2?64:1;
  for(unsigned j=0;j<changes;++j){
   unsigned i=ctl.work==0?511:(v*73+j*29+k*17+19)%512;
   unsigned val=ctl.work==0?(v%2?15:0):(voxelcodec::get(raw.data(),i)+1+(v%3))%16;
   setVoxel(raw,i,val);
  }
 }
 return raw;
}
static void path(char* p,unsigned r){snprintf(p,24,"/vd%u",r);}
static void append(unsigned r,const Frame& f){
 char p[24];path(p,r);File file=LittleFS.open(p,"a");check(bool(file),"open");
 check(file.write(f.header,10)==10,"header");
 if(f.size)check(file.write(f.payload,f.size)==f.size,"payload");
 file.flush();file.close();
}
static bool lookup(unsigned r,unsigned k,Raw& raw,unsigned& frames,unsigned& ds){
 char p[24];path(p,r);File file=LittleFS.open(p,"r");if(!file)return false;
 uint8_t h[270];int32_t base=-1;frames=ds=0;
 while(file.position()<file.size()){
  unsigned pos=file.position();if(file.read(h,10)!=10)return false;
  unsigned n=h[4]|unsigned(h[5])<<8;if(n>260||file.read(h+10,n)!=(int)n)return false;
  unsigned parsed=0;if(parse(h,10+n,parsed)!=1)return false;++frames;
  if(h[2]==k){if(h[1]=='R'){base=pos;ds=0;}else{if(base<0)return false;++ds;}}
 }
 if(base<0||!file.seek(base,SeekSet))return false;
 bool present=false;
 while(file.position()<file.size()){
  if(file.read(h,10)!=10)return false;
  unsigned n=h[4]|unsigned(h[5])<<8;if(n>260||file.read(h+10,n)!=(int)n)return false;
  unsigned parsed=0;if(parse(h,10+n,parsed)!=1)return false;
  if(h[2]==k&&!apply(h,n,raw,present))return false;
 }
 file.close();return present;
}
static unsigned regions(){return ctl.work==1?4:1;}
static unsigned region(unsigned i){return regions()==4?i%4:0;}
static unsigned key(unsigned i){return ctl.work==0?7:(i*13+i/regions())%64;}
static int cmp(const void* a,const void* b){auto x=*(const uint32_t*)a,y=*(const uint32_t*)b;return x<y?-1:x>y;}
extern "C" void setup(){
 luna_stack_init();check(nosdk_flash_read(0x1ff000,&ctl,sizeof ctl)==0,"config read");
 check(ctl.magic==0x56444c31&&ctl.mode<2&&ctl.work<3&&ctl.edits>=16&&ctl.edits<=512,"config");
 check(LittleFS.begin(),"mount");
 for(unsigned r=0;r<regions();++r)for(unsigned k=0;k<64;++k)versions[r][k]=0;
 if(ctl.verify){
  for(unsigned i=0;i<ctl.edits;++i)++versions[region(i)][key(i)];
  for(unsigned r=0;r<regions();++r)for(unsigned k=0;k<64;++k){
   Raw raw{};unsigned f,d;check(lookup(r,k,raw,f,d)&&raw==make(k,r,versions[r][k]),"reboot parity");
  }
  printf("[VD] REBOOT_OK\n");
 }else{
  for(unsigned r=0;r<regions();++r)for(unsigned k=0;k<64;++k){
   Frame f;full(f,k,make(k,r,0));append(r,f);
  }
  luna_bd_reads=luna_bd_progs=luna_bd_erases=luna_bd_syncs=luna_bd_prog_bytes=0;
  luna_reset_watermark();unsigned fulls=0,deltas=0,logical=0;
  for(unsigned i=0;i<ctl.edits;++i){
   unsigned r=region(i),k=key(i),v=versions[r][k];
   Raw before=make(k,r,v),after=make(k,r,v+1);
   uint32_t t=nosdk_ccount();Frame f;unsigned ix=0,mat=0;
   bool small=ctl.mode&&sinceFull[r][k]<16&&singleChange(before,after,ix,mat);
   if(small){delta(f,k,ix,mat);++deltas;}else{full(f,k,after);++fulls;}
   append(r,f);ticks[i]=nosdk_ccount()-t;logical+=10+f.size;
   ++versions[r][k];sinceFull[r][k]=small?sinceFull[r][k]+1:0;
  }
  uint32_t reads=luna_bd_reads,progs=luna_bd_progs,bytes=luna_bd_prog_bytes,erases=luna_bd_erases,syncs=luna_bd_syncs;
  size_t heap=luna_min_heap(),stack=luna_stack_used();
  qsort(ticks,ctl.edits,sizeof(uint32_t),cmp);
  printf("[VD] mode=%u work=%u edits=%u full=%u delta=%u logical=%u reads=%u progs=%u bytes=%u erases=%u syncs=%u p50=%u p95=%u worst=%u minheap=%u stack=%u\n",
   ctl.mode,ctl.work,ctl.edits,fulls,deltas,logical,reads,progs,bytes,erases,syncs,
   ticks[(ctl.edits-1)/2],ticks[(95*ctl.edits+99)/100-1],ticks[ctl.edits-1],(unsigned)heap,(unsigned)stack);
  Raw expected=make(key(0),0,versions[0][key(0)]);luna_reset_watermark();uint32_t t=nosdk_ccount();Raw raw{};unsigned frames,ds;
  check(lookup(0,key(0),raw,frames,ds)&&raw==expected,"cold parity");
  printf("[VD] cold_cycles=%u frames=%u deltas=%u minheap=%u stack=%u\n",
   nosdk_ccount()-t,frames,ds,(unsigned)luna_min_heap(),(unsigned)luna_stack_used());
 }
 printf("[VD] DONE\n");fflush(nullptr);nosdk_uart_flush();
}
extern "C" void loop(){nosdk_uart_pump();delay(100);}

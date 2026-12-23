// Byte-accounting model only. No checkpoint implementation or production
// file format change. Uses the actual R55 append codec and record lengths.
#define main old_native_test_main
#include "native_test.cpp"
#undef main
struct Cadence {
  unsigned interval,checkpoints=0,tail=0,maxTail=0;
  void record(unsigned bytes){
    tail+=bytes;
    if(tail>=interval){++checkpoints;tail=0;}
    if(tail>maxTail)maxTail=tail;
  }
};
int main(){
  setDefaultConfig();fs_ready=true;assert(regionstore::resizeCache(2));
  const char* path="/w0/r_-1_-1.r55";
  char dirty[64];regionstore::variant(dirty,path,"_dirty.r55");
  Cadence a{256},b{4096};
  unsigned prev=0;uint8_t raw[256];
  for(unsigned i=0;i<4096;++i){
    unsigned k=(i*29)%64;
    // Same procedural-like shape as the isolated NoSDK batch probe.
    for(unsigned j=0;j<256;++j){
      unsigned y=j/32,z=(j/4)&7,x=(j&3)*2,h=2+((k+z+x/4+i)%5);
      unsigned lo=y<h?2:y==h?4:0,hi=y<h?2:y==h&&((x+z+i)&3)?4:0;
      raw[j]=uint8_t(lo|(hi<<4));
    }
    assert(regionstore::append(path,k,i%9?raw:nullptr));
    unsigned now=files[dirty].size();assert(now>prev&&now-prev<=270);
    a.record(now-prev);b.record(now-prev);prev=now;
  }
  printf("actual encoded bytes=%u mean record=%.2f B\n",prev,prev/4096.0);
  for(auto c:{a,b})
    printf("interval=%u count=%u modeled bytes=%u overhead=%.2f%% max complete tail=%u B\n",c.interval,c.checkpoints,c.checkpoints*272,100.0*c.checkpoints*272/prev,c.maxTail);
  assert(a.checkpoints>b.checkpoints&&a.maxTail<256&&b.maxTail<4096);
}

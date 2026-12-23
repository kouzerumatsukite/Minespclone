// Opt out of new segmented logs without losing existing segmented saves.
#define MINESPCLONE_R55_SEGMENT_CHECKPOINTS 0
#define main old_native_test_main
#include "native_test.cpp"
#undef main

int main(){
 setDefaultConfig();fs_ready=true;assert(regionstore::resizeCache(2));
 const char* path="/t0/r_0_0_b0.r55";
 const char* dirty="/t0/r_0_0_b0_dirty.r55";
 uint8_t raw[256],actual[256];memset(raw,0x33,256);
 assert(regionstore::append(path,0,raw));assert(files[dirty][0]=='M');
 assert(regionstore::compact(path));assert(!files.count(dirty));
 // Simulate an existing overlay created by a default-on build.
 regionstore::CacheEntry e={};regionstore::Record r;
 regionstore::encodeRecord(r,0,raw,platformYield);
 auto f=platformOpen(dirty,"a");assert(f);
 uint32_t pos=0;assert(regionstore::segment::prepareAppend(f,dirty,e,10U+r.n,pos));
 assert(platformFileWrite(f,r.h,10,dirty)==10);
 assert(platformFileWrite(f,r.buf,r.n,dirty)==r.n);
 assert(platformFinishWrite(f,dirty));regionstore::invalidateCache();
 assert(regionstore::scan(path,0,actual)==1&&!memcmp(actual,raw,256));
 for(unsigned i=0;i<40;++i){
  for(unsigned j=0;j<256;++j)raw[j]=uint8_t(j*13+i*31);
  assert(regionstore::append(path,1,raw));
 }
 regionstore::invalidateCache();
 assert(!memcmp(files[dirty].data(),"R5S1",4));
 assert(regionstore::scan(path,1,actual)==1&&!memcmp(actual,raw,256));
 assert(regionstore::compact(path));assert(!files.count(dirty));
 assert(regionstore::scan(path,1,actual)==1&&!memcmp(actual,raw,256));
 assert(regionstore::append(path,2,raw)&&files[dirty][0]=='M');
 puts("PASS legacy creation opt-out reads, extends and compacts existing segmented overlay");
}

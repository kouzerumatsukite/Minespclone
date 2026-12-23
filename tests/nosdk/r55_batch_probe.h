// Disposable emulator instrumentation only; never include in a production image.
#include "../../tools/r55_batch_read.h"
#define R55_PROBE_REQUIRE(c) do{if(!(c)){platformSerialPrintf("[R55B] FAIL line=%d\n",__LINE__);return false;}}while(0)
static uint32_t r55BatchHash(uint32_t h,const uint8_t* raw){
 if(raw)for(unsigned i=0;i<256;++i)h=(h^raw[i])*16777619u;return h;
}
static void r55BatchFixture(uint8_t* raw,unsigned key,unsigned edit){
 // Procedural-like mixtures of long material runs and boundary voxels.
 for(unsigned i=0;i<256;++i){unsigned y=i/32,z=(i/4)&7,x=(i&3)*2;
  unsigned h=2+((key+z+x/4+edit)%5);
  unsigned a=y<h?2:y==h?4:0;unsigned b=y<h?2:y==h&&((x+z+edit)&3)?4:0;
  raw[i]=uint8_t(a|(b<<4));}
}
struct R55BatchResult { uint32_t time, hashes[4]; uint16_t stored[4]; uint8_t source[4]; int8_t status[4]; };
static bool r55Measure(const char* p,bool cold,bool batch,R55BatchResult& out){
 const uint8_t keys[4]={12,13,14,15};char d[64];regionstore::variant(d,p,"_dirty.r55");
 if(cold)regionstore::invalidateCache();
 else {auto* e=regionstore::indexDirty(d);if(!e||!e->valid||!e->clean)return false;}
 out={};const uint32_t start=platformMicros();
 auto consume=[&](unsigned k,int status,const uint8_t* raw,regionstore::ScanInfo info){
  unsigned i=k-12;out.status[i]=status;out.stored[i]=info.storedBytes;
  out.source[i]=info.source;out.hashes[i]=r55BatchHash(2166136261u,raw);return true;};
 bool ok=true;
 if(batch)ok=regionstore::batchprobe::read(p,keys,4,consume);
 else for(unsigned k:keys){uint8_t raw[256];regionstore::ScanInfo info={};int result=regionstore::scanDetailed(p,k,raw,&info);
   if(result<0){ok=false;break;}consume(k,result,result==regionstore::SCAN_FOUND?raw:nullptr,info);}
 out.time=platformMicros()-start;return ok;
}
static bool r55BatchProbe(){
 R55_PROBE_REQUIRE(fs_ready);
 setDefaultConfig();R55_PROBE_REQUIRE(regionstore::resizeCache(2));
 const char* p="/w2/r_0_0.r55";platformMkdir("/w2");
 uint8_t raw[256];for(unsigned k=0;k<64;k++)if(k%4!=3){r55BatchFixture(raw,k,0);R55_PROBE_REQUIRE(regionstore::append(p,k,raw));}
 R55_PROBE_REQUIRE(regionstore::compact(p));unsigned written=0;
 for(unsigned edits:{0u,32u,128u,512u}){
  while(written<edits){unsigned k=(written*29)%64;r55BatchFixture(raw,k,written+1);R55_PROBE_REQUIRE(regionstore::append(p,k,written%9==0?nullptr:raw));++written;}
  for(int cold=0;cold<=1;++cold)for(unsigned rep=0;rep<7;++rep){
    R55BatchResult single={},batch={};uint32_t heap=platformFreeHeap();
    if(rep&1){R55_PROBE_REQUIRE(r55Measure(p,cold,true,batch));R55_PROBE_REQUIRE(r55Measure(p,cold,false,single));}
    else {R55_PROBE_REQUIRE(r55Measure(p,cold,false,single));R55_PROBE_REQUIRE(r55Measure(p,cold,true,batch));}
    R55_PROBE_REQUIRE(!memcmp(single.hashes,batch.hashes,sizeof single.hashes)&&!memcmp(single.status,batch.status,sizeof single.status)&&
                      !memcmp(single.stored,batch.stored,sizeof single.stored)&&!memcmp(single.source,batch.source,sizeof single.source));
    platformSerialPrintf("[R55B] edits=%u cold=%d rep=%u single_us=%lu batch_us=%lu free=%lu after=%lu\n",
      edits,cold,rep,(unsigned long)single.time,(unsigned long)batch.time,(unsigned long)heap,(unsigned long)platformFreeHeap());
  }
 }
 platformSerialPrintf("[R55B] PASS\n");return true;
}
#undef R55_PROBE_REQUIRE

// Host file-API experiment: exact parity on healthy R55 and fail-closed on
// read errors. Bench counters measure calls/bytes, not flash timing.
#define MINESPCLONE_R55_BATCH_COUNTERS 1
#define main old_native_test_main
#include "native_test.cpp"
#undef main
#include "../../tools/r55_batch_read.h"

using namespace regionstore;
struct Answer{int status=-99;ScanInfo info={};uint8_t raw[256]={};};
struct Answers { Answer a[64]; };
static bool same(const Answer& a,const Answer& b){
 return a.status==b.status&&a.info.storedBytes==b.info.storedBytes&&a.info.source==b.info.source&&
      (a.status!=SCAN_FOUND||!memcmp(a.raw,b.raw,256));
}
static void fill(uint8_t* r,unsigned key,unsigned step){
 for(unsigned i=0;i<256;++i)r[i]=uint8_t((i*13+key*7+step*3)^(i>>2));
}
static void fixture(const char* p,unsigned overlays,int mode){
 files.clear();invalidateCache();uint8_t raw[256];
 // Only 48/64 keys exist in the snapshot to cover fallback and absent keys.
 for(unsigned k=0;k<64;k++)if(k%4!=3){fill(raw,k,0);assert(append(p,k,raw));}
 assert(compact(p));
 if(mode==1){char bak[64];variant(bak,p,"_bak.r55");assert(platformRename(p,bak));invalidateCache();}
 for(unsigned i=0;i<overlays;i++){
  unsigned k=(i*29)%64;fill(raw,k,i+1);
  assert(append(p,k,i%9==0?nullptr:raw));
 }
 if(mode==2){
  // Cut an actual next append at its first byte. A segmented log must
  // distinguish torn framing from arbitrary garbage (including boundary
  // padding/checkpoint prefixes); the old 0xAA suffix was not a valid prefix.
  char d[64];variant(d,p,"_dirty.r55");
  auto prior=files[d];fill(raw,13,overlays+1);assert(append(p,13,raw));
  auto next=files[d];assert(next.size()>prior.size());
  files[d].assign(next.begin(),next.begin()+prior.size()+1);
 }
 invalidateCache();
}
static Answers single(const char* p,const uint8_t* k,unsigned n){
 Answers a;
 for(unsigned i=0;i<n;i++){auto& v=a.a[k[i]];v.status=scanDetailed(p,k[i],v.raw,&v.info);}
 return a;
}
static bool batch(const char* p,const uint8_t* k,unsigned n,Answers& a){
 return batchprobe::read(p,k,n,[&](uint8_t key,int status,const uint8_t* raw,ScanInfo info){auto& v=a.a[key];assert(v.status==-99);v.status=status;v.info=info;if(raw)memcpy(v.raw,raw,256);return true;});
}
static void compare(const char* p,const uint8_t* k,R55ProbeCounts& a,R55ProbeCounts& b,bool cold){
 if(cold)invalidateCache();r55probe={};auto one=single(p,k,4);a=r55probe;
 if(cold)invalidateCache();r55probe={};Answers actual;assert(batch(p,k,4,actual));b=r55probe;
 for(unsigned i=0;i<4;i++)assert(same(one.a[k[i]],actual.a[k[i]]));
}
int main(){
 setDefaultConfig();fs_ready=true;assert(resizeCache(2));uint8_t k[]={12,13,14,15};
 for(const char* p:{"/w0/r_-2_3.r55","/t0/r_-2_3_b2.r55"}){
  for(unsigned overlays:{0,1,32,128,4096})for(int type:{0,1,2}){
   // backup-only + append works as a physical region fixture, even if tall
   // engine recovery normally creates the primary before more edits.
   if(type==2&&!overlays)continue;
   fixture(p,overlays,type);
   auto before=files;R55ProbeCounts a,b;
   compare(p,k,a,b,true);
   if(type==0)printf("cold,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",p,overlays,a.opens,b.opens,a.reads,b.reads,a.seeks,b.seeks,a.bytes,b.bytes,a.exists,b.exists);
   compare(p,k,a,b,false);
   if(type==0)printf("warm,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",p,overlays,a.opens,b.opens,a.reads,b.reads,a.seeks,b.seeks,a.bytes,b.bytes,a.exists,b.exists);
   for(unsigned x=0;x<64;x+=4){uint8_t q[]={uint8_t(x+3),uint8_t(x+1),uint8_t(x),uint8_t(x+2)};compare(p,q,a,b,false);}
   assert(files==before);
  }
  // Missing snapshot and overlay: all absent and no file written.
  files.clear();invalidateCache();R55ProbeCounts a,b;compare(p,k,a,b,true);
  assert(files.empty());
  // Fail every read/seek/open ordinal in a fixture with mixed sources;
  // never publish wrong answers and never mutate the saved image.
  fixture(p,32,0);const auto before=files;
  invalidateCache();r55probe={};Answers expected;assert(batch(p,k,4,expected));unsigned count=r55probe.ordinal;
  for(unsigned f=0;f<count;f++)for(bool persistent:{false,true})for(bool shortRead:{false,true}){
   invalidateCache();r55probe={};r55readFailAt=int(f);r55readPersistent=persistent;r55shortRead=shortRead;Answers got;
   bool ok=batch(p,k,4,got);r55readFailAt=-1;r55shortRead=false;assert(files==before);
   if(ok)for(auto key:k)assert(same(expected.a[key],got.a[key]));
   invalidateCache();Answers retry;assert(batch(p,k,4,retry));for(auto key:k)assert(same(expected.a[key],retry.a[key]));
  }
  // An invalid complete overlay header is not a torn suffix; reject
  // before reading any primary or backup and never rewrite the image.
  fixture(p,32,0);char d[64];variant(d,p,"_dirty.r55");files[d].insert(files[d].end(),10,0xCC);invalidateCache();
  auto corrupt=files;Answers bad;assert(!batch(p,k,4,bad));assert(files==corrupt);
  // Segmented logs reject even a one-byte suffix if it cannot be a
  // prefix of the next MR, checkpoint header or zero padding.
  if(p[1]=='t'){
   fixture(p,32,0);variant(d,p,"_dirty.r55");assert(!memcmp(files[d].data(),"R5S1",4));
   files[d].push_back(0xAA);invalidateCache();corrupt=files;Answers invalidPrefix;
   assert(!batch(p,k,4,invalidPrefix));assert(files==corrupt);
  }
  // Primary exists but cannot be validated, even if a backup is valid.
  // Prototype is deliberately stricter than the legacy fallback.
  fixture(p,0,0);char bak[64];variant(bak,p,"_bak.r55");files[bak]=files[p];files[p][0]^=0xFF;invalidateCache();
  corrupt=files;Answers badBase;assert(!batch(p,k,4,badBase));assert(files==corrupt);
  uint8_t duplicate[]={1,1,2,3},oob[]={1,2,3,64};Answers invalid;
  assert(!batch(p,duplicate,4,invalid));assert(!batch(p,oob,4,invalid));
 }
 puts("PASS: R55 batch byte parity, backup/explicit-air/torn/absent, read/seek/open fault safety and unchanged saved bytes.");
}

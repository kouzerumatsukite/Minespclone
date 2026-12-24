#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <cmath>
#include <new>
#include <vector>
#include <array>
#include <algorithm>
#include <map>
#include <random>
#include <cassert>
#include <filesystem>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#include <malloc.h>
#else
#include <unistd.h>
#include <malloc.h>
#endif
#include "../desktop/native_platform.h"
struct Fault {int write=0,finish=0,rename=0,remove=0;int nw=0,nf=0,nr=0,nd=0;};
static Fault fault;
static bool measuredRename(const char*a,const char*b){if(++fault.nr==fault.rename)return false;return platformRename(a,b);}
static bool measuredRemove(const char*p){if(++fault.nd==fault.remove)return false;return platformRemove(p);}
struct IO {
 uint64_t opens=0,seeks=0,reads=0,writes=0,closes=0,syncs=0,exists=0,sizes=0,readBytes=0,writeBytes=0,scanned=0,misses=0,checkpoint=0,compact=0,shifts=0,prefix=0,replaces=0,growths=0;
};
static IO io;
static IO addIO(IO a,const IO&b){
 a.opens+=b.opens;a.seeks+=b.seeks;a.reads+=b.reads;a.writes+=b.writes;a.closes+=b.closes;
 a.syncs+=b.syncs;a.exists+=b.exists;a.sizes+=b.sizes;a.readBytes+=b.readBytes;a.writeBytes+=b.writeBytes;
 a.scanned+=b.scanned;a.misses+=b.misses;a.checkpoint+=b.checkpoint;a.compact+=b.compact;
 a.shifts+=b.shifts;a.prefix+=b.prefix;a.replaces+=b.replaces;a.growths+=b.growths;return a;
}
static PlatformFile measuredOpen(const char*p,const char*m){++io.opens;return platformOpen(p,m);}
static int measuredRead(PlatformFile&f,uint8_t*p,size_t n,const char*s=nullptr){++io.reads;int v=platformFileRead(f,p,n,s);if(v>0)io.readBytes+=v;return v;}
static size_t measuredWrite(PlatformFile&f,const uint8_t*p,size_t n,const char*s=nullptr){++io.writes;if(++fault.nw==fault.write)n/=2;size_t v=platformFileWrite(f,p,n,s);io.writeBytes+=v;return v;}
static bool measuredSeek(PlatformFile&f,uint32_t n,int m,const char*s=nullptr){++io.seeks;return platformFileSeek(f,n,m,s);}
static size_t measuredSize(PlatformFile&f,const char*s=nullptr){++io.sizes;return platformFileSize(f,s);}
static bool measuredExists(const char*p){++io.exists;return platformExists(p);}
static void measuredClose(PlatformFile&f,const char*p=nullptr){++io.closes;platformFileClose(f,p);}
static bool measuredFinish(PlatformFile&f,const char*p=nullptr){
 if(!f.fp)return false;
 ++io.syncs;
 bool ok=std::fflush(f.fp)==0;
#ifdef _WIN32
 if(ok)ok=_commit(_fileno(f.fp))==0;
#else
 if(ok)ok=fsync(fileno(f.fp))==0;
#endif
 ++io.closes;platformFileClose(f,p);return (++fault.nf!=fault.finish)&&ok;
}
#define platformOpen measuredOpen
#define platformFileRead measuredRead
#define platformFileWrite measuredWrite
#define platformFileSeek measuredSeek
#define platformFileSize measuredSize
#define platformExists measuredExists
#define platformFileClose measuredClose
#define platformFinishWrite measuredFinish
#define platformRename measuredRename
#define platformRemove measuredRemove
#include "../firmware/minespclone/src/core/engine.h"
#undef platformOpen
#undef platformFileRead
#undef platformFileWrite
#undef platformFileSeek
#undef platformFileSize
#undef platformExists
#undef platformFileClose
#undef platformFinishWrite
#undef platformRename
#undef platformRemove

#undef assert
#define assert(e) do { if(!(e)){std::fprintf(stderr,"[R64 FAIL] %s:%d: %s\n",__FILE__,__LINE__,#e);std::fflush(stderr);std::_Exit(1);} } while(0)
namespace lab {
using Raw=std::array<uint8_t,256>;
using Rec=regionstore::Record;
using Clock=std::chrono::steady_clock;
using Key=unsigned;
static constexpr uint32_t MAGIC=0x3436524dU; // MR64
static constexpr unsigned HEAD=1028;
static void put(uint8_t*p,uint32_t v){regionstore::put32(p,v);}
static uint32_t get(const uint8_t*p){return regionstore::read32(p);}
static int readRec(PlatformFile&f,Rec&r,const char*p,bool eof=false){
 int n=measuredRead(f,r.h,10,p);
 if(n==0&&eof)return 0;
 if(n!=10)return -2;
 regionstore::readRecordLength(r);
 if(r.h[0]!='M'||r.h[1]!='R'||r.h[3]!=1||r.n>260)return -1;
 if(r.n && measuredRead(f,r.buf,r.n,p)!=(int)r.n)return -2;
 if(regionstore::checksum(r.h[2],r.buf,r.n)!=get(r.h+6))return -1;
 return 1;
}
static bool writeRec(PlatformFile&f,const Rec&r,const char*p){
 return measuredWrite(f,r.h,10,p)==10&&(!r.n||measuredWrite(f,r.buf,r.n,p)==r.n);
}
static void path64(char*p,unsigned n,int rx,int rz,unsigned bank){
 std::snprintf(p,n,"/w0/r_%d_%d_b%u.r64",rx,rz,bank);
}
static void variant(char*p,const char*base,const char*s){
 const char*d=std::strrchr(base,'.');assert(d);std::snprintf(p,96,"%.*s%s",int(d-base),base,s);
}
static unsigned key64(int sx,int sy,int sz){
 return ((unsigned(sy)&12)<<4)|((unsigned(sz)&3)<<4)|((unsigned(sx)&3)<<2)|(unsigned(sy)&3);
}
static unsigned layer(unsigned k){return ((k>>6)<<2)|(k&3);}
static int floor4(int x){return x>=0?x/4:-1-(-(x+1))/4;}
static size_t usable(void*p){
 if(!p)return 0;
#ifdef _WIN32
 return _msize(p);
#else
 return malloc_usable_size(p);
#endif
}
// Actual allocated bytes and high-water for the experimental index buffers.
struct Alloc {
 size_t live=0,peak=0,requested=0;
 void* take(size_t n){void*p=std::malloc(n);assert(p);live+=usable(p);requested+=n;peak=std::max(peak,live);return p;}
 void drop(void*p,size_t n){if(p){live-=usable(p);requested-=n;std::free(p);}}
};
static Alloc alloc;
struct Buffer {
 uint8_t* p;size_t n;
 explicit Buffer(size_t size):p(static_cast<uint8_t*>(alloc.take(size))),n(size){}
 ~Buffer(){alloc.drop(p,n);}
 operator uint8_t*(){return p;}
};
enum Layout { R55, Full, Sorted, Bitmap };
struct Index {
 char path[64]={};
 void* mem=nullptr;
 unsigned cap=0,n=0,end=0,age=0;
 bool valid=false;
 Layout layout=Full;
 size_t bytes(unsigned c)const{
  if(layout==Full)return 1024;
  if(layout==Sorted)return ((c+3)&~3U)+4*c;
  return 40+4*c;
 }
 uint8_t* data(){return static_cast<uint8_t*>(mem);}
 uint32_t* offsets(){return reinterpret_cast<uint32_t*>(data()+(layout==Full?0:layout==Sorted?((cap+3)&~3U):40));}
 uint32_t* bits(){return reinterpret_cast<uint32_t*>(data());}
 unsigned rank(unsigned k){
  if(layout==Sorted){unsigned i=0;while(i<n&&data()[i]<k)++i;return i;}
  unsigned w=k>>5,b=k&31;uint32_t mask=b?((1U<<b)-1):0;
  return data()[32+w]+__builtin_popcount(bits()[w]&mask);
 }
 void grow(unsigned want){
  assert(want<=256);
  if(layout==Full){if(mem)return;cap=256;mem=alloc.take(bytes(cap));std::memset(mem,0,bytes(cap));return;}
  if(want<=cap)return;
  unsigned nc=cap?std::min(256U,cap*2):1;
  while(nc<want)nc=std::min(256U,nc*2);
  ++io.growths;size_t oldBytes=mem?bytes(cap):0;void*old=mem;unsigned oc=cap;
  mem=nullptr;cap=nc;mem=alloc.take(bytes(cap));std::memset(mem,0,bytes(cap));
  if(old){
   auto*o=static_cast<uint8_t*>(old);
   if(layout==Sorted){std::memcpy(data(),o,n);std::memcpy(offsets(),o+((oc+3)&~3U),4*n);}
   else {std::memcpy(data(),o,40);std::memcpy(offsets(),o+40,4*n);}
   alloc.drop(old,oldBytes);
  }
 }
 uint32_t lookup(unsigned k){
  assert(k<256);if(!mem)return 0;
  if(layout==Full)return offsets()[k];
  unsigned i=rank(k);
  bool has=layout==Sorted?(i<n&&data()[i]==k):((bits()[k>>5]>>(k&31))&1);
  return has?offsets()[i]:0;
 }
 void insert(unsigned k,uint32_t off){
  assert(k<256);
  if(mem&&lookup(k)){++io.replaces;offsets()[layout==Full?k:rank(k)]=off;return;}
  grow(layout==Full?256:n+1);
  if(layout==Full){if(!offsets()[k])++n;offsets()[k]=off;return;}
  unsigned i=rank(k);
  bool has=layout==Sorted?(i<n&&data()[i]==k):((bits()[k>>5]>>(k&31))&1);
  if(!has){
   io.shifts+=n-i;std::memmove(offsets()+i+1,offsets()+i,4*(n-i));
   if(layout==Sorted){std::memmove(data()+i+1,data()+i,n-i);data()[i]=k;}
   else {bits()[k>>5]|=1U<<(k&31);for(unsigned w=(k>>5)+1;w<8;++w){++data()[32+w];++io.prefix;}}
   ++n;
  }
  offsets()[i]=off;
 }
 void clear(){if(mem)alloc.drop(mem,bytes(cap));mem=nullptr;cap=n=end=age=0;valid=false;path[0]=0;}
};
enum Snapshot { Direct, Page, Table };
struct Store {
 Layout layout; Snapshot snap; int interval; unsigned entries;
 Index* cache=nullptr;unsigned age=0,edits=0;int crash=0;
 Store(Layout l,Snapshot s=Direct,int c=0,unsigned e=2):layout(l),snap(s),interval(c),entries(e){
  if(l!=R55){cache=static_cast<Index*>(alloc.take(entries*sizeof(Index)));
   for(unsigned i=0;i<entries;++i){new(cache+i) Index{};cache[i].layout=l;}}
 }
 ~Store(){if(cache){for(unsigned i=0;i<entries;++i)cache[i].clear();alloc.drop(cache,entries*sizeof(Index));}}
 void reset(){if(cache)for(unsigned i=0;i<entries;++i)cache[i].clear();age=edits=0;}
 bool readCheckpoint(const char*p, unsigned logSize, uint32_t &end,uint32_t*offs,int&slot){
  end=0;slot=-1;Buffer b(1036),best(1036);
  for(int i=0;i<2;++i){char cp[96];variant(cp,p,i?"_ck1.r64":"_ck0.r64");
   if(!measuredExists(cp))continue;
   auto f=measuredOpen(cp,"r");if(!f)continue;
   bool ok=measuredRead(f,b,1036,cp)==1036;measuredClose(f,cp);
   if(!ok||get(b)!=0x314b4352U||get(b+4)>logSize||
      regionstore::checksum(0x64,b,1032)!=get(b+1032))continue;
   unsigned e=get(b+4);if(e>=end){end=e;slot=i;std::memcpy(best,b,1036);}
  }
  if(slot>=0){for(unsigned k=0;k<256;++k)offs[k]=get(best+8+4*k);return true;}return false;
 }
 Index& index(const char*p){
  ++age;Index*e=nullptr;
  for(unsigned i=0;i<entries;++i)if(cache[i].valid&&!std::strcmp(cache[i].path,p)){cache[i].age=age;return cache[i];}
  ++io.misses;
  for(unsigned i=0;i<entries;++i)if(!cache[i].valid){e=&cache[i];break;}
  if(!e){e=&cache[0];for(unsigned i=1;i<entries;++i)if(cache[i].age<e->age)e=&cache[i];}
  e->clear();e->layout=layout;std::strncpy(e->path,p,63);e->age=age;e->valid=true;
  char log[96];variant(log,p,"_dirty.r64");
  if(!measuredExists(log))return *e;
  auto f=measuredOpen(log,"r");if(!f){e->valid=false;return *e;}unsigned size=measuredSize(f,log),start=0;
  if(interval){
   Buffer temp(1024);std::memset(temp,0,1024);auto*offs=reinterpret_cast<uint32_t*>(temp.p);int slot=-1;
   if(readCheckpoint(p,size,start,offs,slot)){
    for(unsigned k=0;k<256;++k)if(offs[k])e->insert(k,offs[k]);
   }
  }
  assert(measuredSeek(f,start,0,log));unsigned pos=start;Rec r;
  while(pos<size){int s=readRec(f,r,log,true);if(s==-2)break;
   if(s!=1){e->valid=false;measuredClose(f,log);return *e;}
   e->insert(r.h[2],pos+1);pos+=10+r.n;++io.scanned;
  }
  e->end=pos;measuredClose(f,log);return *e;
 }
 int snapshot(const char*p,unsigned k,Rec&r,Snapshot how){
  if(!measuredExists(p))return 0;
  auto f=measuredOpen(p,"r");if(!f)return -1;
  uint8_t magic[4];int result=-1;
  if(measuredRead(f,magic,4,p)==4&&get(magic)==MAGIC&&measuredSize(f,p)>=HEAD){
   unsigned start=how==Direct?k*4:how==Page?(k>>6)*256:0;
   unsigned len=how==Direct?4:how==Page?256:1024;
   Buffer h(len);
   if(measuredSeek(f,4+start,0,p)&&measuredRead(f,h,len,p)==(int)len){
    unsigned off=get(h.p+4*((k*4-start)/4));
    if(!off)result=0;
    else if(off>=HEAD&&measuredSeek(f,off,0,p)&&readRec(f,r,p)==1&&r.h[2]==k)result=1;
   }
  }
  measuredClose(f,p);return result;
 }
 int read(const char*p,unsigned k,Raw&raw){
  Index&e=index(p);if(!e.valid)return -1;unsigned off=e.lookup(k);Rec r;int result=0;
  if(off){
   char log[96];variant(log,p,"_dirty.r64");auto f=measuredOpen(log,"r");if(!f)return -1;
   result=measuredSeek(f,off-1,0,log)&&readRec(f,r,log)==1&&r.h[2]==k?1:-1;
   measuredClose(f,log);
  }else{
   result=snapshot(p,k,r,snap);
   if(result==0&&!measuredExists(p)){
    char bak[96];variant(bak,p,"_bak.r64");result=snapshot(bak,k,r,snap);
   }
  }
  if(result==1&&!regionstore::decode(r,raw.data()))return -1;
  return result;
 }
 bool checkpoint(const char*p,Index&e){
  ++io.checkpoint;Buffer b(1036);std::memset(b,0,1036);put(b,0x314b4352U);put(b+4,e.end);
  for(unsigned k=0;k<256;++k)put(b+8+4*k,e.lookup(k));
  put(b+1032,regionstore::checksum(0x64,b,1032));
  char a[96],c[96],tmp[96];variant(a,p,"_ck0.r64");variant(c,p,"_ck1.r64");variant(tmp,p,"_cktmp.r64");
  // Publish into the older slot, preserving the last valid checkpoint.
  char log[96];variant(log,p,"_dirty.r64");unsigned end=0;int slot=-1;Buffer tmpOff(1024);auto*offs=reinterpret_cast<uint32_t*>(tmpOff.p);
  readCheckpoint(p,e.end,end,offs,slot);
  const char*dst=slot==0?c:a;
  auto f=measuredOpen(tmp,"w");if(!f)return false;
  bool ok=measuredWrite(f,b,1036,tmp)==1036;
  ok=measuredFinish(f,tmp)&&ok;if(!ok)return false;
  if(crash==3)return false;
  if(measuredExists(dst)&&!measuredRemove(dst))return false;
  if(!measuredRename(tmp,dst))return false;
  return true;
 }
 bool append(const char*p,unsigned k,const Raw&raw,bool maintenance=true){
  Index&e=index(p);if(!e.valid)return false;char log[96];variant(log,p,"_dirty.r64");Rec r;regionstore::encodeRecord(r,k,raw.data());
  if(measuredExists(log)){
   auto f=measuredOpen(log,"r+");if(!f)return false;
   unsigned size=measuredSize(f,log);
   bool ok=size==e.end||platformFileTruncate(f,e.end,log);
   measuredClose(f,log);if(!ok)return false;
  }
  auto f=measuredOpen(log,"a");if(!f)return false;
  if(measuredSize(f,log)!=e.end){measuredClose(f,log);return false;}
  if(crash==1){measuredWrite(f,r.h,5,log);measuredFinish(f,log);e.valid=false;return false;}
  bool ok=writeRec(f,r,log);ok=measuredFinish(f,log)&&ok;
  if(!ok){e.valid=false;return false;}
  if(crash==2){e.valid=false;return false;} // durable, unacknowledged
  unsigned off=e.end;e.end+=10+r.n;e.insert(k,off+1);++edits;
  Raw verify;int s=read(p,k,verify);if(s!=1||verify!=raw){e.valid=false;return false;}
  if(maintenance&&interval&&edits%interval==0)checkpoint(p,e);
  return true;
 }
 bool compact(const char*p){
  ++io.compact;char tmp[96],bak[96],log[96];variant(tmp,p,"_temp.r64");variant(bak,p,"_bak.r64");variant(log,p,"_dirty.r64");
  Buffer tableBuf(HEAD);uint8_t*table=tableBuf.p;std::memset(table,0,HEAD);put(table,MAGIC);unsigned pos=HEAD;Rec r;Raw raw;
  // Materialize the latest values with the same codec, including explicit air.
  auto latest=[&](unsigned k,Rec&out)->int{
   Index&e=index(p);if(!e.valid)return -1;unsigned off=e.lookup(k);
   if(off){auto f=measuredOpen(log,"r");if(!f)return -1;
    bool ok=measuredSeek(f,off-1,0,log)&&readRec(f,out,log)==1&&out.h[2]==k;
    measuredClose(f,log);return ok?1:-1;}
   int s=snapshot(p,k,out,Direct);
   if(s==0&&!measuredExists(p))s=snapshot(bak,k,out,Direct);
   return s;
  };
  for(unsigned k=0;k<256;++k){int s=latest(k,r);if(s<0)return false;
   if(s){put(table+4+4*k,pos);pos+=10+r.n;}}
  auto f=measuredOpen(tmp,"w");if(!f)return false;
  bool ok=measuredWrite(f,table,HEAD,tmp)==HEAD;
  for(unsigned k=0;k<256&&ok;++k)if(get(table+4+4*k)){
   ok=latest(k,r)==1&&writeRec(f,r,tmp);
  }
  ok=measuredFinish(f,tmp)&&ok;if(!ok)return false;
  for(unsigned k=0;k<256;++k){int s=snapshot(tmp,k,r,Direct);
   if(s!=int(get(table+4+4*k)!=0)||(s==1&&!regionstore::decode(r,raw.data())))return false;}
  if(crash==4)return false;
  if(measuredExists(p)){
   if(measuredExists(bak)&&!measuredRemove(bak))return false;
   if(!measuredRename(p,bak))return false;
  }
  if(crash==5)return false;
  if(!measuredRename(tmp,p))return false;
  if(crash==6)return false;
  for(unsigned i=0;i<2;++i){char cp[96];variant(cp,p,i?"_ck1.r64":"_ck0.r64");
   if(measuredExists(cp)&&!measuredRemove(cp))return false;}
  if(measuredExists(log)&&!measuredRemove(log))return false;
  reset();return true;
 }
};
struct Adapter {
 Layout layout;Snapshot mode;int interval;unsigned entries;Store store;
 Adapter(Layout l,Snapshot s=Direct,int ck=0,unsigned e=2):layout(l),mode(s),interval(ck),entries(e),store(l,s,ck,e){
  regionstore::resizeCache(e);regionstore::invalidateCache();regionstore::cacheStats={};
 }
 void cold(){store.reset();regionstore::invalidateCache();}
 void path(char*p,int rx,int rz,unsigned bank,unsigned k){
  if(layout==R55)regionstore::path(p,96,3,rx*4,rz*4,int(bank*16+layer(k)));
  else path64(p,96,rx,rz,bank);
 }
 unsigned local(unsigned k){return layout==R55?k&63:k;}
 int read(int rx,int rz,unsigned bank,unsigned k,Raw&raw){
  char p[96];path(p,rx,rz,bank,k);
  return layout==R55?regionstore::scan(p,local(k),raw.data()):store.read(p,k,raw);
 }
 bool append(int rx,int rz,unsigned bank,unsigned k,const Raw&raw,bool maintenance=true){
  char p[96];path(p,rx,rz,bank,k);
  if(layout!=R55)return store.append(p,k,raw,maintenance);
  bool ok=regionstore::append(p,local(k),raw.data());Raw out;
  return ok&&read(rx,rz,bank,k,out)==1&&out==raw;
 }
 bool compact(int rx,int rz,unsigned bank){
  if(layout!=R55){char p[96];path(p,rx,rz,bank,0);return store.compact(p);}
  for(unsigned b=0;b<4;++b){char p[96];regionstore::path(p,96,3,rx*4,rz*4,int(bank*16+b*4));
   ++io.compact;if(!regionstore::compact(p))return false;}
  return true;
 }
 void counts(){
  if(layout==R55){io.scanned=regionstore::cacheStats.records;io.misses=regionstore::cacheStats.misses;}
 }
 size_t peakIndex(){
  if(layout==R55)return regionstore::cache?usable(regionstore::cache):0;
  return alloc.peak;
 }
};
static Raw terrain[256];
static int terrainPreset=2;static uint32_t terrainSeed=2;
static void initTerrain(){
 setDefaultConfig();cfg.world_h=128;applyWorldPreset(terrainPreset);worldSeed=terrainSeed;generatorVersion=CURRENT_GENERATOR;
 for(unsigned k=0;k<256;++k){
  RawSubChunk staged={};int x=(k>>2)&3,z=(k>>4)&3,y=layer(k);
  bool ok=generateSubchunk(x*8,z*8,y,128,
   [&](int a,int b,int c,uint8_t v){subchunkSetVoxelRaw(&staged,a,b&7,c,v);return true;},
   [&](int a,int b,int c){return subchunkGetVoxel(&staged,a,b&7,c);});
  assert(ok);std::copy_n(staged.voxels,256,terrain[k].begin());
 }
}
static Raw makeRaw(unsigned k,unsigned ver){
 Raw r=terrain[k];if(k%17==0)r.fill(0); // Explicit saved air at version zero.
 for(unsigned v=1;v<=ver;++v){
  uint32_t state=0x9e3779b9U^(k*31337U)^(v*7919U);
  state=state*1664525U+1013904223U;unsigned i=(state>>8)&511;
  unsigned shift=(i&1)*4,value=(state>>20)%8;
  r[i>>1]=uint8_t((r[i>>1]&~(15U<<shift))|(value<<shift));
 }
 return r;
}
struct Ref {std::array<Raw,256> raw;std::array<bool,256> present={};};
static void verify(Adapter&a,Ref&r,int rx=0,int rz=0,unsigned bank=0,unsigned limit=256){
 a.cold();
 for(unsigned k=0;k<limit;++k){Raw got={};int s=a.read(rx,rz,bank,k,got);
  assert(s==int(r.present[k]));if(s)assert(got==r.raw[k]);}
}
static double us(Clock::time_point t){return std::chrono::duration<double,std::micro>(Clock::now()-t).count();}
struct Times {
 std::vector<double> v;
 void add(Clock::time_point t){v.push_back(us(t));}
 double pct(double q){if(v.empty())return 0;std::sort(v.begin(),v.end());return v[size_t(std::ceil(q*v.size()))-1];}
};
static const char* name(Layout l){return l==R55?"A_R55":l==Full?"B_full":l==Sorted?"C_sorted":"D_bitmap";}
static const char* sn(Snapshot s){return s==Direct?"direct":s==Page?"page":"table";}
static void clearIO(){io={};regionstore::cacheStats={};alloc.peak=alloc.live;}
static void row(Layout l,Snapshot s,int ck,unsigned entries,unsigned n,const char*phase,Times&t,size_t peak,size_t steady,size_t budget){
 double p50=t.pct(.5),p95=t.pct(.95),worst=t.pct(1);
 std::printf("%s,%s,%d,%u,%u,%s,%zu,%.3f,%.3f,%.3f,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%zu,%zu,%zu,%d\n",
  name(l),sn(s),ck,entries,n,phase,t.v.size(),p50,p95,worst,
  (unsigned long long)io.opens,(unsigned long long)io.seeks,(unsigned long long)io.reads,
  (unsigned long long)io.writes,(unsigned long long)io.syncs,(unsigned long long)io.exists,
  (unsigned long long)io.sizes,(unsigned long long)io.readBytes,(unsigned long long)io.writeBytes,
  (unsigned long long)io.scanned,(unsigned long long)io.misses,(unsigned long long)io.checkpoint,
  peak,steady,budget,int(peak<=budget));
}
static void beginCase(const std::filesystem::path&root,const char*tag){
 std::filesystem::path p=root/tag;assert(!std::filesystem::exists(p));
 std::filesystem::create_directories(p);std::filesystem::current_path(p);
 std::filesystem::create_directories("saves");platformMkdir("/w0");platformMkdir("/t0");
}
static std::vector<unsigned> order(unsigned n,unsigned seed){
 std::vector<unsigned> k(256);for(unsigned i=0;i<256;++i)k[i]=i;
 std::mt19937 g(seed);std::shuffle(k.begin(),k.end(),g);k.resize(n);return k;
}
static size_t indexBudget(){void*p=std::malloc(2*sizeof(regionstore::CacheEntry));assert(p);size_t n=usable(p);std::free(p);return n;}
static size_t commonScratch(){return sizeof(regionstore::RegionReadScratch)+2*sizeof(Rec)+sizeof(Raw);}
static size_t budget(){return indexBudget()+sizeof(regionstore::CompactWorkspace)+commonScratch();}
static size_t steady(Adapter&a){
 return a.layout==R55?usable(regionstore::cache):alloc.live;
}
static void emit(Adapter&a,unsigned n,const char*phase,Times&t){
 a.counts();
 size_t peak=a.peakIndex()+commonScratch();
 if(a.layout==R55&&(std::strstr(phase,"compact")!=nullptr))peak+=sizeof(regionstore::CompactWorkspace);
 row(a.layout,a.mode,a.interval,a.entries,n,phase,t,peak,steady(a)+commonScratch(),budget());
}
static void sweep(const std::filesystem::path&root,Layout l,unsigned entries,unsigned n,unsigned repeat,int serial){
 char tag[96];std::snprintf(tag,sizeof tag,"sweep_%d",serial);std::fprintf(stderr,"[R64] %s %s N=%u entries=%u repeat=%u\n",tag,name(l),n,entries,repeat);std::fflush(stderr);beginCase(root,tag);
 assert(alloc.live==0);alloc.peak=0;
 Adapter a(l,Direct,0,entries);Ref ref;unsigned versions[256]={};auto keys=order(n,42);clearIO();Times build;
 for(unsigned i=0;i<n;++i){unsigned k=keys[i];Raw raw=makeRaw(k,0);auto start=Clock::now();assert(a.append(0,0,0,k,raw));build.add(start);ref.present[k]=true;ref.raw[k]=raw;}
 emit(a,n,"build_index",build);
 a.cold();clearIO();Times t;
 for(unsigned i=0;i<16;++i){a.cold();unsigned k=n?keys[i%n]:255;Raw got;auto start=Clock::now();int s=a.read(0,0,0,k,got);t.add(start);assert(s==int(ref.present[k]));if(s)assert(got==ref.raw[k]);}
 emit(a,n,"cold_lookup",t);
 a.cold();clearIO();t={};
 for(unsigned i=0;i<16;++i){a.cold();unsigned k=n?keys[0]:255;Raw raw=makeRaw(k,++versions[k]);auto start=Clock::now();assert(a.append(0,0,0,k,raw));t.add(start);ref.present[k]=true;ref.raw[k]=raw;}
 emit(a,n,"first_edit",t);
 clearIO();t={};
 for(unsigned i=0;i<64;++i){unsigned k=n?keys[i%n]:i;Raw got;auto start=Clock::now();int s=a.read(0,0,0,k,got);t.add(start);
  assert(s==int(ref.present[k]));if(s)assert(got==ref.raw[k]);}
 emit(a,n,"warm_reads",t);
 clearIO();t={};
 for(unsigned i=0;i<repeat&&n;++i){unsigned k=keys[i%n];Raw raw=makeRaw(k,++versions[k]);auto start=Clock::now();assert(a.append(0,0,0,k,raw));t.add(start);ref.raw[k]=raw;}
 emit(a,n,repeat==4096?"hot4096":"overwrites",t);
 verify(a,ref);
 clearIO();t={};if(n){auto start=Clock::now();assert(a.compact(0,0,0));t.add(start);}
 emit(a,n,"compact",t);verify(a,ref);
}
static void snapshots(const std::filesystem::path&root,Layout l,Snapshot s,int serial){
 char tag[96];std::snprintf(tag,sizeof tag,"snapshot_%d",serial);beginCase(root,tag);
 assert(alloc.live==0);alloc.peak=0;Adapter a(l,s,0,2);Ref ref;
 auto ks=order(128,17);
 for(unsigned k:ks){Raw r=makeRaw(k,0);assert(a.append(0,0,0,k,r));ref.present[k]=true;ref.raw[k]=r;}
 assert(a.compact(0,0,0));a.cold();
 for(int phase=0;phase<4;++phase){
  clearIO();Times t;
  for(unsigned i=0;i<64;++i){
   unsigned k=phase==0?ks[i]:ks[i];
   if(phase==1){unsigned missing[256],m=0;for(unsigned j=0;j<256;++j)if(!ref.present[j])missing[m++]=j;k=missing[i];}
   int rx=phase==2?1:phase==3?int(i%3):0;
   Raw out;auto start=Clock::now();int state;
   if(phase==3)state=a.read(rx,0,0,k,out);
   else if(l==R55){char p[96];a.path(p,rx,0,0,k);regionstore::Record r;
    state=regionstore::snapshotLookup(p,a.local(k),r);if(state==1)assert(regionstore::decode(r,out.data()));}
   else {char p[96];a.path(p,rx,0,0,k);Rec r;state=a.store.snapshot(p,k,r,s);
    if(state==1)assert(regionstore::decode(r,out.data()));}
   t.add(start);
   if(rx!=0)assert(state==0);
   else {assert(state==int(ref.present[k]));if(state)assert(out==ref.raw[k]);}
  }
  emit(a,128,phase==0?"snapshot_known":phase==1?"snapshot_absent":phase==2?"snapshot_absent_bank":"mounted_churn",t);
 }
 unsigned k=ks[0];Raw latest=makeRaw(k,9),out;assert(a.append(0,0,0,k,latest));
 assert(a.read(0,0,0,k,out)==1&&out==latest); // Snapshot must not hide overlay.
}
static void checkpointSweep(const std::filesystem::path&root,int interval,int serial){
 char tag[96];std::snprintf(tag,sizeof tag,"checkpoint_%d",serial);beginCase(root,tag);
 assert(alloc.live==0);alloc.peak=0;Adapter a(Full,Direct,interval,2);Ref ref;
 auto ks=order(32,73);
 for(unsigned i=0;i<32;++i){unsigned k=ks[i];Raw r=makeRaw(k,0);assert(a.append(0,0,0,k,r));ref.present[k]=true;ref.raw[k]=r;}
 clearIO();Times durable,maintenance,total;IO dio={},cio={},tio={};size_t dp=alloc.live,cpPeak=alloc.live,tp=alloc.live;
 for(unsigned i=0;i<64;++i){unsigned k=ks[i%32];Raw r=makeRaw(k,1+i/32);
  clearIO();auto start=Clock::now();assert(a.append(0,0,0,k,r,false));durable.add(start);ref.raw[k]=r;
  dio=addIO(dio,io);tio=addIO(tio,io);dp=std::max(dp,alloc.peak);tp=std::max(tp,alloc.peak);
  if(interval&&(i+1)%interval==0){clearIO();char p[96];a.path(p,0,0,0,k);auto cp=Clock::now();
   assert(a.store.checkpoint(p,a.store.index(p)));maintenance.add(cp);
   cio=addIO(cio,io);tio=addIO(tio,io);cpPeak=std::max(cpPeak,alloc.peak);tp=std::max(tp,alloc.peak);}
  total.add(start);
 }
 io=dio;alloc.peak=dp;emit(a,32,"durable_edit",durable);
 io=cio;alloc.peak=cpPeak;emit(a,32,"checkpoint_stalls",maintenance);
 io=tio;alloc.peak=tp;emit(a,32,"edit_with_checkpoint",total);
 a.cold();clearIO();Times t;unsigned k=ks[0];Raw out;
 for(unsigned i=0;i<16;++i){a.cold();auto start=Clock::now();assert(a.read(0,0,0,k,out)==1&&out==ref.raw[k]);t.add(start);}
 emit(a,32,"cold_recovery",t);
 verify(a,ref);clearIO();t={};auto start=Clock::now();assert(a.compact(0,0,0));t.add(start);emit(a,32,"checkpoint_compact",t);verify(a,ref);
}
static void indexMicro(){
 std::puts("layout,distinct,nominal_bytes,allocated_bytes,peak_bytes,shifts,prefix_updates,replacements,growths,insert_us,replace_us");
 for(Layout l:{Full,Sorted,Bitmap})for(unsigned n:{0U,1U,8U,32U,39U,40U,41U,64U,128U,245U,246U,247U,256U}){
  assert(!alloc.live);alloc.peak=0;io={};Index e;e.layout=l;auto ks=order(n,42);auto start=Clock::now();
  for(unsigned k:ks)e.insert(k,k+1);double ins=us(start);start=Clock::now();
  for(unsigned i=0;i<4096&&n;++i)e.insert(ks[i%n],i+1);double rep=us(start);
  size_t nominal=l==Full?1024:l==Sorted?5*n:40+4*n;
  std::printf("%s,%u,%zu,%zu,%zu,%llu,%llu,%llu,%llu,%.3f,%.3f\n",name(l),n,nominal,alloc.live,alloc.peak,
   (unsigned long long)io.shifts,(unsigned long long)io.prefix,(unsigned long long)io.replaces,
   (unsigned long long)io.growths,ins,rep);e.clear();
 }
}
static void checkpointInterruption(const std::filesystem::path&root,int kind,int nth,int serial){
 char tag[96];std::snprintf(tag,sizeof tag,"checkpoint_crash_%d",serial);beginCase(root,tag);
 Adapter a(Full,Direct,0,2);Ref ref;auto ks=order(8,91);char p[96];a.path(p,0,0,0,0);
 for(unsigned round=0;round<3;++round){
  for(unsigned k:ks){Raw r=makeRaw(k,round+1);assert(a.append(0,0,0,k,r));ref.present[k]=true;ref.raw[k]=r;}
  if(round<2)assert(a.store.checkpoint(p,a.store.index(p)));
 }
 fault={};if(kind==1)fault.write=nth;if(kind==2)fault.finish=nth;
 if(kind==3)fault.rename=nth;if(kind==4)fault.remove=nth;
 a.store.checkpoint(p,a.store.index(p));fault={};verify(a,ref);
}
static void corruptLog(const std::filesystem::path&root){
 beginCase(root,"corrupt_log");Adapter a(Full,Direct,0,2);Raw r=makeRaw(1,1),out;
 assert(a.append(0,0,0,1,r));char p[96],log[96];a.path(p,0,0,0,1);variant(log,p,"_dirty.r64");
 auto f=measuredOpen(log,"r+");assert(f&&measuredSeek(f,6,0,log));uint8_t bad=0xff;
 assert(measuredWrite(f,&bad,1,log)==1&&measuredFinish(f,log));
 a.cold();assert(a.read(0,0,0,1,out)==-1);assert(!a.append(0,0,0,2,r));
}
static void checkpointCorruption(const std::filesystem::path&root){
 beginCase(root,"checkpoint_corruption");Adapter a(Full,Direct,16,2);Ref ref;auto ks=order(32,99);
 for(unsigned i=0;i<37;++i){unsigned k=ks[i%32];Raw r=makeRaw(k,1+i/32);assert(a.append(0,0,0,k,r));ref.present[k]=true;ref.raw[k]=r;}
 char p[96];a.path(p,0,0,0,0);
 for(unsigned slot:{0U,1U}){
  char cp[96];variant(cp,p,slot?"_ck1.r64":"_ck0.r64");auto f=measuredOpen(cp,"r+");assert(f);
  assert(measuredSeek(f,12,0,cp));uint8_t bad=0x7f;assert(measuredWrite(f,&bad,1,cp)==1);assert(measuredFinish(f,cp));
  verify(a,ref);
 }
}
static void regionChurn(const std::filesystem::path&root,int serial,Layout l,unsigned entries,unsigned n=8){
 char tag[96];std::snprintf(tag,sizeof tag,"churn_%d",serial);beginCase(root,tag);
 Adapter a(l,Direct,0,entries);Ref refs[3];auto ks=order(n,55);
 for(int rx=0;rx<3;++rx)for(unsigned k:ks){Raw r=makeRaw(k,rx);assert(a.append(rx,0,0,k,r));refs[rx].present[k]=true;refs[rx].raw[k]=r;}
 a.cold();clearIO();Times t;
 for(unsigned i=0;i<96;++i){int rx=i%3;unsigned k=ks[(i/3)%n];Raw out;auto start=Clock::now();
  assert(a.read(rx,0,0,k,out)==1&&out==refs[rx].raw[k]);t.add(start);}
 emit(a,n,"three_region_churn",t);
}
static void heightControls(const std::filesystem::path&root,int serial,Layout l,unsigned height){
 char tag[96];std::snprintf(tag,sizeof tag,"height_%d",serial);beginCase(root,tag);
 Adapter a(l,Direct,0,2);Ref ref;Times t;clearIO();
 for(unsigned k=0;k<256;++k)if(layer(k)<height/8){Raw r=makeRaw(k,1);auto start=Clock::now();
  assert(a.append(-2,-3,0,k,r));t.add(start);ref.present[k]=true;ref.raw[k]=r;}
 emit(a,height,"height_writes",t);verify(a,ref,-2,-3);
}
static void crashCase(const std::filesystem::path&root,Layout l,int kind,int nth,int serial){
 char tag[96];std::snprintf(tag,sizeof tag,"crash_%d",serial);beginCase(root,tag);
 assert(alloc.live==0);alloc.peak=0;Adapter a(l,Direct,l==R55?0:1,2);Ref ref;
 for(unsigned k:{0U,63U,64U,255U}){Raw r=makeRaw(k,0);assert(a.append(0,0,0,k,r));ref.present[k]=true;ref.raw[k]=r;}
 assert(a.compact(0,0,0));
 for(unsigned k:{0U,63U,64U,255U}){Raw r=makeRaw(k,1);assert(a.append(0,0,0,k,r));ref.raw[k]=r;}
 assert(a.compact(0,0,0)); // Retain a stale backup before the interrupted operation.
 for(unsigned k:{0U,63U,64U,255U}){Raw r=makeRaw(k,2);assert(a.append(0,0,0,k,r));ref.raw[k]=r;}
 fault={};if(kind==1)fault.write=nth;if(kind==2)fault.finish=nth;
 if(kind==3)fault.rename=nth;if(kind==4)fault.remove=nth;
 if(kind<=2){
  Raw next=makeRaw(0,3);bool ack=a.append(0,0,0,0,next);
  fault={};a.cold();Raw got;assert(a.read(0,0,0,0,got)==1);
  if(ack)assert(got==next);else assert(got==next||got==ref.raw[0]);
  ref.raw[0]=got;
 }else {a.compact(0,0,0);fault={};}
 verify(a,ref);
}
static void aliasTest(const std::filesystem::path&root){
 beginCase(root,"alias");assert(alloc.live==0);Adapter a(Full);Raw out;
 for(unsigned bank=0;bank<2;++bank)for(unsigned k=0;k<256;++k){
  Raw r=makeRaw(k,bank+1);assert(a.append(-2,-3,bank,k,r));}
 a.cold();
 for(unsigned bank=0;bank<2;++bank)for(unsigned k=0;k<256;++k){
  Raw r=makeRaw(k,bank+1);assert(a.read(-2,-3,bank,k,out)==1&&out==r);}
 assert(a.read(-3,-3,0,255,out)==0);
 assert(key64(-2,9,-3)==153&&key64(3,15,3)==255);
}
static int restartMode(const char*mode,const char*dir,int layout,int interval){
 auto root=std::filesystem::absolute(dir);bool seed=!std::strcmp(mode,"--restart-seed");
 if(seed){assert(!std::filesystem::exists(root));std::filesystem::create_directories(root/"saves");}
 else assert(std::filesystem::exists(root/"saves"));
 std::filesystem::current_path(root);if(seed){platformMkdir("/w0");platformMkdir("/t0");}
 Adapter a(layout==0?R55:Full,Direct,interval,2);auto ks=order(32,73);
 if(seed){
  for(unsigned k:ks)assert(a.append(0,0,0,k,makeRaw(k,0)));
  for(unsigned i=0;i<64;++i){unsigned k=ks[i%32];assert(a.append(0,0,0,k,makeRaw(k,1+i/32)));}
  return 0;
 }
 unsigned k=ks[0];Raw got;clearIO();Times t;auto start=Clock::now();
 if(!std::strcmp(mode,"--restart-edit")){
  assert(a.append(0,0,0,k,makeRaw(k,3)));t.add(start);emit(a,32,"restart_first_edit",t);
 }else{
  assert(a.read(0,0,0,k,got)==1&&got==makeRaw(k,2));t.add(start);emit(a,32,"restart_first_lookup",t);
 }
 return 0;
}
} // namespace lab
int main(int argc,char**argv){ using namespace lab;
 std::setvbuf(stdout,nullptr,_IONBF,0);

#ifdef _WIN32
 _set_fmode(_O_BINARY);
#endif
 if(const char*p=std::getenv("LUNA_R64_PRESET"))terrainPreset=std::atoi(p);
 if(const char*p=std::getenv("LUNA_R64_SEED"))terrainSeed=std::strtoul(p,nullptr,0);
 initTerrain();
 if(argc==5&&(!std::strcmp(argv[1],"--restart-seed")||!std::strcmp(argv[1],"--restart-read")||!std::strcmp(argv[1],"--restart-edit")))
  return restartMode(argv[1],argv[2],std::atoi(argv[3]),std::atoi(argv[4]));
 if(argc!=2){std::fprintf(stderr,"usage: luna_r64_bench NEW_EMPTY_OUTPUT_DIRECTORY\n");return 2;}
 auto root=std::filesystem::absolute(argv[1]);
 if(std::filesystem::exists(root)){std::fprintf(stderr,"Output directory must not exist\n");return 2;}
 std::filesystem::create_directories(root);
 if(std::getenv("LUNA_R64_EXTRA")&&std::strcmp(std::getenv("LUNA_R64_EXTRA"),"trace")==0){
  std::puts("seed,ordinal,key");
  for(unsigned seed:{42U,73U,17U,55U,91U,99U}){auto ks=order(256,seed);
   for(unsigned i=0;i<ks.size();++i)std::printf("%u,%u,%u\n",seed,i,ks[i]);}
  return 0;
 }
 if(std::getenv("LUNA_R64_EXTRA")&&std::strcmp(std::getenv("LUNA_R64_EXTRA"),"index")==0){indexMicro();return 0;}
 std::puts("layout,snapshot,checkpoint_interval,entries,distinct,phase,samples,p50_us,p95_us,worst_us,opens,seeks,reads,writes,syncs,exists,sizes,read_bytes,write_bytes,scanned,misses,checkpoints,modeled_peak_bytes,modeled_steady_bytes,budget_total_bytes,peak_fits");
 int serial=0;
 if(std::getenv("LUNA_R64_EXTRA")&&std::strcmp(std::getenv("LUNA_R64_EXTRA"),"dense")==0){
  for(unsigned n:{32U,128U,256U})for(Layout l:{R55,Full,Sorted,Bitmap})
   for(unsigned e:{1U,2U})regionChurn(root,serial++,l,e,n);
  std::fprintf(stderr,"[R64] dense churn checks passed\n");return 0;
 }
 if(std::getenv("LUNA_R64_EXTRA")){
  for(int interval:{0,1,16,64})checkpointSweep(root,interval,serial++);
  checkpointCorruption(root);
  for(int kind:{1,2,3,4})for(int nth:{1,2,3})checkpointInterruption(root,kind,nth,serial++);
  corruptLog(root);
  for(Layout l:{R55,Full,Sorted,Bitmap})for(unsigned e:{1U,2U})regionChurn(root,serial++,l,e);
  for(Layout l:{R55,Full})for(unsigned h:{32U,64U,128U})heightControls(root,serial++,l,h);
  for(Layout l:{R55,Full})for(int kind:{1,2,3,4})for(int nth=1;nth<=8;++nth)crashCase(root,l,kind,nth,serial++);
  std::fprintf(stderr,"[R64] extended checks passed\n");return 0;
 }
 for(Layout l:{R55,Full,Sorted,Bitmap})for(unsigned entries:{1U,2U})
  for(unsigned n:{0U,1U,8U,32U,40U,64U,128U,246U,256U})
   sweep(root,l,entries,n,64,serial++);
 for(Layout l:{R55,Full,Sorted,Bitmap})sweep(root,l,2,1,4096,serial++);
 for(Layout l:{R55,Full})for(Snapshot s:{Direct,Page,Table}){
  if(l==R55&&s!=Direct)continue;snapshots(root,l,s,serial++);}
 for(int interval:{0,1,16,64})checkpointSweep(root,interval,serial++);
 aliasTest(root);
 for(Layout l:{R55,Full})for(int kind:{1,2,3,4})for(int nth=1;nth<=8;++nth)
  crashCase(root,l,kind,nth,serial++);
 std::fprintf(stderr,"[R64] correctness, alias and simulated interruption checks passed\n");
}

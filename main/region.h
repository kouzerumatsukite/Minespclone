#pragma once
// Indexed immutable snapshots and append-only gameplay overlays.
namespace regionstore {
static unsigned key(int32_t x,int y,int32_t z){return ((uint32_t(z)&3)*4+(uint32_t(x)&3))*4+y;}
static int32_t regionCoord(int32_t v){return v>=0?v/4:-1-(-(v+1))/4;}
static void path(char* p,size_t n,unsigned world,int32_t x,int32_t z){snprintf(p,n,"/w%u/r_%ld_%ld.r55",world,(long)regionCoord(x),(long)regionCoord(z));}
static uint32_t checksum(unsigned k,const uint8_t* p,unsigned n){uint32_t h=(2166136261u^k)*16777619u;h=(h^n)*16777619u;for(unsigned i=0;i<n;++i)h=(h^p[i])*16777619u;return h;}
static uint32_t read32(const uint8_t*p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
static void put32(uint8_t*p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=v>>(8*i);}
static void variant(char* out,const char* p,const char* suffix){size_t i=0;while(p[i]&&p[i]!='.') {out[i]=p[i];++i;}while(*suffix)out[i++]=*suffix++;out[i]=0;}
struct Record {uint8_t h[10],buf[260];unsigned n;};
static bool readRecord(PlatformFile& f,Record& r){if(f.read(r.h,10)!=10)return false;r.n=unsigned(r.h[4])|(unsigned(r.h[5])<<8);return r.h[0]=='M'&&r.h[1]=='R'&&r.h[2]<64&&r.h[3]==1&&r.n<=260&&f.read(r.buf,r.n)==r.n&&checksum(r.h[2],r.buf,r.n)==read32(r.h+6);}
static bool decode(const Record& r,uint8_t* raw){if(!r.n){memset(raw,0,256);return true;}return voxelcodec::decode(r.buf,r.n,raw);}
// One bounded LRU shared by positive and negative dirty-file lookups.
#ifndef REGION_CACHE_ENTRIES
#if defined(ESP8266)
#define REGION_CACHE_ENTRIES 2
#else
#define REGION_CACHE_ENTRIES 4
#endif
#endif
static_assert(REGION_CACHE_ENTRIES>0 && REGION_CACHE_ENTRIES<=16,"invalid region cache size");
struct CacheEntry {char path[64];uint32_t offsets[64],age,end;bool valid,clean,torn;uint8_t baseState;};
struct CacheStats {uint32_t hits,misses,records,negativeHits,lookups,lookupUs,maxLookupUs;};
#ifdef ENGINE_FREESTANDING
static CacheEntry cacheStorage[16];
static CacheEntry* cache=cacheStorage;
static unsigned cacheCapacity=REGION_CACHE_ENTRIES;
#else
static CacheEntry* cache=nullptr;
static unsigned cacheCapacity=0;
#endif
static bool cacheReuse=true;
static unsigned cacheBytes(){return cacheCapacity*sizeof(CacheEntry);}
// Zero disables reuse but retains a single scratch index for safe append/scan.
static bool resizeCache(unsigned n){
 if(n>16)return false;unsigned count=n?n:1;
#ifndef ENGINE_FREESTANDING
 if(count!=cacheCapacity){
  CacheEntry* next=(CacheEntry*)malloc(count*sizeof(CacheEntry));
  if(!next)return false;
  free(cache);cache=next;
 }
#endif
 cacheCapacity=count;cacheReuse=n!=0;memset(cache,0,cacheBytes());return true;
}
static bool ensureCache(){return cacheCapacity||resizeCache(REGION_CACHE_ENTRIES);}
static unsigned configuredCache(){return cacheReuse?(cacheCapacity?cacheCapacity:REGION_CACHE_ENTRIES):0;}
static CacheStats cacheStats={};
static uint32_t clockAge=0;
static bool samePath(const char*a,const char*b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
static void invalidateCache(){for(unsigned i=0;i<cacheCapacity;++i)cache[i].valid=false;}
static CacheEntry* findCache(const char*p){for(unsigned i=0;i<cacheCapacity;++i)if(cache[i].valid&&samePath(cache[i].path,p))return &cache[i];return nullptr;}
static void invalidatePath(const char*p){if(auto e=findCache(p))e->valid=false;}
// Rebuild is synchronous for now; each record is a future cooperative step.
static CacheEntry* indexDirty(const char* p){
 if(!ensureCache())return nullptr;
 if(!cacheReuse)invalidateCache();
 if(++clockAge==0){invalidateCache();clockAge=1;}
 if(auto e=findCache(p)){e->age=clockAge;++cacheStats.hits;if(!e->end&&e->clean)++cacheStats.negativeHits;return e;}
 ++cacheStats.misses;CacheEntry* e=&cache[0];for(unsigned i=0;i<cacheCapacity;++i){auto& c=cache[i];if(!c.valid){e=&c;break;}if(c.age<e->age)e=&c;}
 memset(e,0,sizeof(*e));strncpy(e->path,p,sizeof(e->path)-1);e->valid=true;e->clean=true;e->age=clockAge;
 if(!platformExists(p))return e;
 PlatformFile f=platformOpen(p,"r");if(!f){e->valid=false;e->clean=false;return e;}
 const size_t end=f.size();size_t pos=0;Record r;
 if(end>0xfffffffeU){e->clean=false;e->valid=false;f.close();return e;}
 while(pos<end){
  size_t remaining=end-pos;bool shortTail=remaining<10,ok=false;
  if(!shortTail&&f.read(r.h,10)==10){
   r.n=unsigned(r.h[4])|(unsigned(r.h[5])<<8);
   bool header=r.h[0]=='M'&&r.h[1]=='R'&&r.h[2]<64&&r.h[3]==1&&r.n<=260;
   if(header){shortTail=remaining-10<r.n;if(!shortTail)ok=f.read(r.buf,r.n)==r.n&&checksum(r.h[2],r.buf,r.n)==read32(r.h+6);}
  }
  if(!ok){e->clean=false;e->torn=shortTail;break;}
  e->offsets[r.h[2]]=uint32_t(pos)+1;pos+=10+r.n;++cacheStats.records;platformYield();
 }
 e->end=uint32_t(pos);f.close();return e;
}
static int dirtyLookup(const char*p,unsigned k,Record& out,bool* clean=nullptr,bool* torn=nullptr){
 if(k>=64)return -1;CacheEntry* e=indexDirty(p);if(!e){if(clean)*clean=false;if(torn)*torn=false;return -1;}if(clean)*clean=e->clean;if(torn)*torn=e->torn;
 uint32_t off=e->offsets[k];if(!off)return e->valid?0:-1;
 PlatformFile f=platformOpen(p,"r");if(!f){e->valid=false;if(clean)*clean=false;if(torn)*torn=false;return -1;}
 bool ok=f.seek(off-1,PLATFORM_SEEK_CUR)&&readRecord(f,out)&&out.h[2]==k;f.close();
 if(!ok){e->valid=false;if(clean)*clean=false;if(torn)*torn=false;return -1;}return 1;
}
static const unsigned HEAD=260;
static int snapshotLookup(const char* p,unsigned k,Record& r){if(!platformExists(p))return 0;PlatformFile f=platformOpen(p,"r");if(!f)return -1;uint8_t h[4];int result=-1;if(f.read(h,4)==4&&read32(h)==0x3535524dU&&f.size()>=HEAD&&f.seek(k*4,PLATFORM_SEEK_CUR)&&f.read(h,4)==4){uint32_t off=read32(h);if(!off)result=0;else if(off>=HEAD&&off<=f.size()&&f.seek(off-8-k*4,PLATFORM_SEEK_CUR)&&readRecord(f,r)&&r.h[2]==k)result=1;}f.close();return result;}
static int baseLookup(const char* p,unsigned k,Record& r){int s=snapshotLookup(p,k,r);if(s>=0&&platformExists(p))return s;char bak[64];variant(bak,p,"_bak.r55");return platformExists(bak)?snapshotLookup(bak,k,r):s;}
static int scanImpl(const char* p,unsigned k,uint8_t* raw){char d[64];variant(d,p,"_dirty.r55");Record r;int s=dirtyLookup(d,k,r);if(s==1&&(!raw||decode(r,raw)))return 1;
 // Cache only confirmed absence of both snapshot and backup, not read failures.
 CacheEntry* e=findCache(d);if(e&&e->baseState==1)return 0;
 if(e){char bak[64];variant(bak,p,"_bak.r55");if(!platformExists(p)&&!platformExists(bak)){e->baseState=1;return 0;}}
 s=baseLookup(p,k,r);if(s==1&&raw&&!decode(r,raw))return -1;return s;}
static int scan(const char*p,unsigned k,uint8_t*raw){uint32_t t=platformMicros();int s=scanImpl(p,k,raw);uint32_t dt=platformMicros()-t;++cacheStats.lookups;cacheStats.lookupUs+=dt;if(dt>cacheStats.maxLookupUs)cacheStats.maxLookupUs=dt;return s;}
static bool compact(const char* p);
static bool append(const char* p,unsigned k,const uint8_t* raw){char d[64];variant(d,p,"_dirty.r55");if(k>=64)return false;Record r;bool clean,torn;dirtyLookup(d,k,r,&clean,&torn);if(!clean&&(!torn||!compact(p)))return false;
 CacheEntry* e=indexDirty(d);if(!e||!e->valid||!e->clean)return false;uint32_t pos=e->end;
 r.n=raw?voxelcodec::encode(raw,r.buf):0;r.h[0]='M';r.h[1]='R';r.h[2]=k;r.h[3]=1;r.h[4]=r.n;r.h[5]=r.n>>8;put32(r.h+6,checksum(k,r.buf,r.n));
 if(pos>0xfffffffeU-10-r.n)return false;
 PlatformFile f=platformOpen(d,"a");if(!f){e->valid=false;return false;}if(f.size()!=pos){f.close();e->valid=false;return false;}
 bool ok=f.write(r.h,10)==10&&(!r.n||f.write(r.buf,r.n)==r.n);ok=platformFinishWrite(f)&&ok;
 if(ok){e->offsets[k]=pos+1;e->end=pos+10+r.n;}else e->valid=false;return ok;}
static int latest(const char* p,const char* d,unsigned k,Record& r){bool clean,torn;int s=dirtyLookup(d,k,r,&clean,&torn);if(!clean&&!torn)return -1;return s==1?s:baseLookup(p,k,r);}
static bool compact(const char* p){char d[64],tmp[64],bak[64];variant(d,p,"_dirty.r55");variant(tmp,p,"_temp.r55");variant(bak,p,"_bak.r55");// All exits invalidate cached offsets and negative existence observations.
 struct InvalidateOnExit {const char* path;~InvalidateOnExit(){invalidatePath(path);}} guard={d};
 invalidatePath(d);if(!platformExists(d))return true;
 // If interrupted after moving the previous snapshot, recover it before retrying.
 if(!platformExists(p)&&platformExists(bak)&&!platformRename(bak,p))return false;
 uint8_t table[HEAD];memset(table,0,sizeof(table));put32(table,0x3535524dU);uint32_t pos=HEAD;Record r;uint8_t raw[256];
 for(unsigned k=0;k<64;++k){int s=latest(p,d,k,r);if(s<0||(s==1&&!decode(r,raw)))return false;if(s==1){put32(table+4+k*4,pos);pos+=10+r.n;}}
 PlatformFile f=platformOpen(tmp,"w");if(!f)return false;bool ok=f.write(table,HEAD)==HEAD;
 for(unsigned k=0;k<64&&ok;++k){int s=latest(p,d,k,r);if(s<0)ok=false;else if(s==1)ok=f.write(r.h,10)==10&&(!r.n||f.write(r.buf,r.n)==r.n);platformYield();}if(!platformFinishWrite(f)||!ok)return false;
 for(unsigned k=0;k<64;++k){int s=snapshotLookup(tmp,k,r);if(s<0||s!=int(read32(table+4+k*4)!=0)||(s==1&&!decode(r,raw)))return false;}
 if(platformExists(p)){
  if(platformExists(bak)){
   // A stale backup must never cause removal of a newer primary.
   for(unsigned k=0;k<64;++k){int s=snapshotLookup(p,k,r);if(s<0||(s==1&&!decode(r,raw)))return false;}
   if(!platformRemove(bak))return false;
  }
  if(!platformRename(p,bak))return false;
 }
 if(!platformRename(tmp,p)){if(!platformExists(p)&&platformExists(bak))platformRename(bak,p);return false;}
 if(!platformRemove(d))return false;
 if(platformExists(bak))platformRemove(bak);return true;
}
static bool compactWorld(const char* dir){char p[64];while(platformNextDirty(dir,p,sizeof(p))){ // adapter returns base snapshot path
 if(!compact(p))return false;platformYield();}return true;}
}

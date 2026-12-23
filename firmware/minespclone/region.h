#pragma once
#include "text_copy.h"   // V63ey: literal copies without unaligned loads
#include "platform_flash.h"
#include "codec.h"
#include "flash_guard.h"
// Indexed immutable snapshots and append-only gameplay overlays.
namespace regionstore {
static unsigned key(int32_t x,int y,int32_t z){if(unsigned(y)>=16)return 64;return ((uint32_t(z)&3)*4+(uint32_t(x)&3))*4+(unsigned(y)&3U);}
static int32_t regionCoord(int32_t v){return v>=0?v/4:-1-(-(v+1))/4;}
// Slots 0..2 remain byte-compatible with v64cx. Tall slots 3..5 are
// isolated from old firmware's recovery/deletion paths, including bank zero.
static void worldDir(char* p,size_t n,unsigned world){if(world<3)platformSnprintf(p,n,"/w%u",world);else platformSnprintf(p,n,"/t%u",world%3);}
static void path(char* p,size_t n,unsigned world,int32_t x,int32_t z,int sy=0){
 if(world<3)platformSnprintf(p,n,"/w%u/r_%ld_%ld.r55",world,(long)regionCoord(x),(long)regionCoord(z));
 else platformSnprintf(p,n,"/t%u/r_%ld_%ld_b%u.r55",world%3,(long)regionCoord(x),(long)regionCoord(z),unsigned(sy)/4);
}
static void variant(char* out,const char* p,const char* suffix){size_t i=0;while(p[i]&&p[i]!='.') {out[i]=p[i];++i;}while(*suffix)out[i++]=*suffix++;out[i]=0;}
static bool parseRegionPath(const char* path,int32_t& rx,int32_t& rz,bool& dirty,int* bank=nullptr){
 const char* b=strrchr(path,'/');b=b?b+1:path;if(b[0]!='r'||b[1]!='_')return false;
 char* end=nullptr;long x=strtol(b+2,&end,10);if(end==b+2||*end!='_')return false;
 char* zEnd=nullptr;long z=strtol(end+1,&zEnd,10);if(zEnd==end+1)return false;
 int bnk=-1;
 if(zEnd[0]=='_'&&zEnd[1]=='b'&&zEnd[2]>='0'&&zEnd[2]<='3'){bnk=zEnd[2]-'0';zEnd+=3;}
 if(bank)*bank=bnk;
 if(strcmp(zEnd,".r55")==0)dirty=false;
 else if(strcmp(zEnd,"_dirty.r55")==0)dirty=true;
 else return false;
 rx=(int32_t)x;rz=(int32_t)z;return true;
}
static bool readRecord(PlatformFile& f,Record& r,const char* path=nullptr){if(platformFileRead(f,r.h,10,path)!=10)return false;readRecordLength(r);return validRecordHeader(r)&&platformFileRead(f,r.buf,r.n,path)==r.n&&checksum(r.h[2],r.buf,r.n,platformYield)==read32(r.h+6);}
static bool decode(const Record& r,uint8_t* raw){if(!r.n){memset(raw,0,256);return true;}return voxelcodec::decode(r.buf,r.n,raw,nullptr,platformYield);}
// One bounded LRU shared by positive and negative dirty-file lookups.
#ifndef REGION_CACHE_ENTRIES
#if defined(ESP8266)
#define REGION_CACHE_ENTRIES 2
#else
#define REGION_CACHE_ENTRIES 4
#endif
#endif
static_assert(REGION_CACHE_ENTRIES>0 && REGION_CACHE_ENTRIES<=16,"invalid region cache size");
#ifndef MINESPCLONE_R55_SEGMENT_CHECKPOINTS
#define MINESPCLONE_R55_SEGMENT_CHECKPOINTS 0
#endif
struct CacheEntry {char path[64];uint32_t offsets[64],age,end;bool valid,clean,torn;uint8_t baseState;
#if MINESPCLONE_R55_SEGMENT_CHECKPOINTS
 bool segmented;
#endif
};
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
static const unsigned HEAD=260;

// Reused by index construction and immutable-snapshot map scans. These paths
// are mutually exclusive in normal operation; the lock prevents a yield-time
// re-entry from corrupting the shared Record/table scratch.
struct RegionReadScratch { uint8_t table[HEAD]; Record record; };
static RegionReadScratch regionReadScratch = {};
static bool regionReadScratchBusy = false;

struct RegionScratchLock {
 bool* flag;
 bool acquired;
 explicit RegionScratchLock(bool& busy):flag(&busy),acquired(!busy){if(acquired)busy=true;}
 ~RegionScratchLock(){if(acquired)*flag=false;}
};

#if MINESPCLONE_R55_SEGMENT_CHECKPOINTS
#include "region_segment.h"
#endif

// Compaction-exclusive buffers are allocated only while compact() is active.
// This keeps their 984-byte working set out of permanent DRAM and avoids
// consuming the continuation stack. Shared region-read scratch remains separate
// because indexing and save-map reads also use it outside compaction.
struct CompactWorkspace {
 char dirty[64],temp[64],backup[64];
 uint8_t table[HEAD];
 Record record;
 uint8_t raw[256];
};
static_assert(sizeof(Record) == 276, "Record layout changed; revisit region workspace budget");
static_assert(sizeof(CompactWorkspace) == 984, "Compaction workspace budget changed");
static_assert(sizeof(RegionReadScratch) == 536, "Region read workspace budget changed");
static bool compactWorkspaceBusy = false;

struct CompactWorkspaceLease {
 CompactWorkspace* workspace;
 explicit CompactWorkspaceLease():workspace(nullptr){
  if(compactWorkspaceBusy)return;
  compactWorkspaceBusy=true;
  workspace=(CompactWorkspace*)malloc(sizeof(CompactWorkspace));
  if(!workspace)compactWorkspaceBusy=false;
 }
 ~CompactWorkspaceLease(){
  if(workspace){free(workspace);workspace=nullptr;compactWorkspaceBusy=false;}
 }
 bool acquired() const { return workspace!=nullptr; }
};

// Rebuild is synchronous for now; each record is a future cooperative step.
static CacheEntry* indexDirty(const char* p){
 if(!ensureCache())return nullptr;
 RegionScratchLock scratchLock(regionReadScratchBusy);
 if(!scratchLock.acquired)return nullptr;
 if(!cacheReuse)invalidateCache();
 if(++clockAge==0){invalidateCache();clockAge=1;}
 if(auto e=findCache(p)){e->age=clockAge;++cacheStats.hits;if(!e->end&&e->clean)++cacheStats.negativeHits;return e;}
 ++cacheStats.misses;CacheEntry* e=&cache[0];for(unsigned i=0;i<cacheCapacity;++i){auto& c=cache[i];if(!c.valid){e=&c;break;}if(c.age<e->age)e=&c;}
 memset(e,0,sizeof(*e));strncpy(e->path,p,sizeof(e->path)-1);e->valid=true;e->clean=true;e->age=clockAge;
 #if MINESPCLONE_R55_SEGMENT_CHECKPOINTS
 e->segmented=p[0]=='/'&&p[1]=='t';
#endif
 if(!platformExists(p))return e;
 PlatformFile f=platformOpen(p,"r");if(!f){e->valid=false;e->clean=false;return e;}
 const size_t end=platformFileSize(f,p);size_t pos=0;Record& r=regionReadScratch.record;
 if(end>0xfffffffeU){e->clean=false;e->valid=false;platformFileClose(f,p);return e;}
#if MINESPCLONE_R55_SEGMENT_CHECKPOINTS
 if(e->segmented&&end){
  uint8_t magic[4];unsigned avail=end<4?unsigned(end):4;
  bool read=platformFileRead(f,magic,avail,p)==int(avail);platformFileClose(f,p);
  if(!read){e->clean=false;e->valid=false;return e;}
  e->segmented=segment::magicPrefix(magic,avail);
  if(e->segmented){
   if(!segment::rebuild(p,uint32_t(end),*e)){e->clean=false;e->valid=false;memset(e->offsets,0,sizeof(e->offsets));}
   return e;
  }
  // Existing legacy/tall dirty logs remain legacy, even in experiment builds.
  f=platformOpen(p,"r");if(!f){e->clean=false;e->valid=false;return e;}
 }
#endif
 while(pos<end){
  size_t remaining=end-pos;bool shortTail=remaining<10,ok=false;
  if(!shortTail&&platformFileRead(f,r.h,10,p)==10){
   readRecordLength(r);
   bool header=validRecordHeader(r);
   if(header){shortTail=remaining-10<r.n;if(!shortTail)ok=platformFileRead(f,r.buf,r.n,p)==r.n&&checksum(r.h[2],r.buf,r.n,platformYield)==read32(r.h+6);}
  }
  if(!ok){e->clean=false;e->torn=shortTail;break;}
  e->offsets[r.h[2]]=uint32_t(pos)+1;pos+=10+r.n;++cacheStats.records;platformYield();
 }
 e->end=uint32_t(pos);platformFileClose(f,p);return e;
}
static int dirtyLookup(const char*p,unsigned k,Record& out,bool* clean=nullptr,bool* torn=nullptr){
 if(k>=64)return -1;CacheEntry* e=indexDirty(p);if(!e){if(clean)*clean=false;if(torn)*torn=false;return -1;}if(clean)*clean=e->clean;if(torn)*torn=e->torn;
 uint32_t off=e->offsets[k];if(!off)return e->valid?0:-1;
 PlatformFile f=platformOpen(p,"r");if(!f){e->valid=false;if(clean)*clean=false;if(torn)*torn=false;return -1;}
 bool ok=platformFileSeek(f,off-1,PLATFORM_SEEK_CUR,p)&&readRecord(f,out,p)&&out.h[2]==k;platformFileClose(f,p);
 if(!ok){e->valid=false;if(clean)*clean=false;if(torn)*torn=false;return -1;}return 1;
}
static int snapshotLookup(const char* p,unsigned k,Record& r){if(!platformExists(p))return 0;PlatformFile f=platformOpen(p,"r");if(!f)return -1;uint8_t h[4];int result=-1;if(platformFileRead(f,h,4,p)==4&&read32(h)==0x3535524dU&&platformFileSize(f,p)>=HEAD&&platformFileSeek(f,k*4,PLATFORM_SEEK_CUR,p)&&platformFileRead(f,h,4,p)==4){uint32_t off=read32(h);if(!off)result=0;else if(off>=HEAD&&off<=platformFileSize(f,p)&&platformFileSeek(f,off-8-k*4,PLATFORM_SEEK_CUR,p)&&readRecord(f,r,p)&&r.h[2]==k)result=1;}platformFileClose(f,p);return result;}
static bool tallPath(const char* p){return p[0]=='/'&&p[1]=='t';}
static int baseLookup(const char* p,unsigned k,Record& r){int s=snapshotLookup(p,k,r);if(platformExists(p)&&(s>=0||tallPath(p)))return s;char bak[64];variant(bak,p,"_bak.r55");return platformExists(bak)?snapshotLookup(bak,k,r):s;}
enum ScanSource : uint8_t { SCAN_SOURCE_NONE=0, SCAN_SOURCE_OVERLAY=1, SCAN_SOURCE_SNAPSHOT=2, SCAN_SOURCE_BACKUP=3 };
// scan()/scanDetailed() results. 1/0/-1 keep their old meaning; -2 is new and separates a
// checksum-valid record that cannot be decoded from a storage/I-O failure.
enum ScanStatus : int { SCAN_DECODE_ERROR=-2, SCAN_IO_ERROR=-1, SCAN_ABSENT=0, SCAN_FOUND=1 };
struct ScanInfo { uint16_t storedBytes; uint8_t source; };
static int scanDetailedImpl(const char* p,unsigned k,uint8_t* raw,ScanInfo* info){
 if(info){info->storedBytes=0;info->source=SCAN_SOURCE_NONE;}
 char d[64];variant(d,p,"_dirty.r55");Record r;bool clean=false,torn=false;int s=dirtyLookup(d,k,r,&clean,&torn);
 if(tallPath(p)&&(s<0||(!clean&&!torn)))return SCAN_IO_ERROR;
 if(s==1){if(raw&&!decode(r,raw))return SCAN_DECODE_ERROR;if(info){info->storedBytes=(uint16_t)(10U+r.n);info->source=SCAN_SOURCE_OVERLAY;}return 1;}
 // Cache only confirmed absence of both snapshot and backup, not read failures.
 CacheEntry* e=findCache(d);if(e&&e->baseState==1)return 0;
 char bak[64];variant(bak,p,"_bak.r55");
 if(e&&!platformExists(p)&&!platformExists(bak)){e->baseState=1;return 0;}
 s=snapshotLookup(p,k,r);
 if(tallPath(p)&&s<0&&platformExists(p))return SCAN_IO_ERROR;
 if(s>=0&&platformExists(p)){
  if(s==1){if(raw&&!decode(r,raw))return SCAN_DECODE_ERROR;if(info){info->storedBytes=(uint16_t)(10U+r.n);info->source=SCAN_SOURCE_SNAPSHOT;}}
  return s;
 }
 if(platformExists(bak)){
  s=snapshotLookup(bak,k,r);
  if(s==1){if(raw&&!decode(r,raw))return SCAN_DECODE_ERROR;if(info){info->storedBytes=(uint16_t)(10U+r.n);info->source=SCAN_SOURCE_BACKUP;}}
  return s;
 }
 return s;
}
static int scanImpl(const char* p,unsigned k,uint8_t* raw){return scanDetailedImpl(p,k,raw,nullptr);}
static int scanDetailed(const char*p,unsigned k,uint8_t*raw,ScanInfo*info){
 uint32_t t=platformMicros();int s=scanDetailedImpl(p,k,raw,info);uint32_t dt=platformMicros()-t;
 ++cacheStats.lookups;cacheStats.lookupUs+=dt;if(dt>cacheStats.maxLookupUs)cacheStats.maxLookupUs=dt;return s;
}
static int scan(const char*p,unsigned k,uint8_t*raw){return scanDetailed(p,k,raw,nullptr);}
// Read all 64 map-presence states with one file open per region file.
// 1 = stored record, 0 = absent, -1 = invalid/unreadable record set.
static int snapshotMapStatuses(const char* p,int8_t states[64]){
 RegionScratchLock scratchLock(regionReadScratchBusy);
 if(!scratchLock.acquired){memset(states,-1,64);return -1;}
 memset(states,0,64);if(!platformExists(p))return 0;
 PlatformFile f=platformOpen(p,"r");if(!f)return -1;
 uint8_t* table=regionReadScratch.table;bool ok=platformFileRead(f,table,HEAD,p)==HEAD&&read32(table)==0x3535524dU&&platformFileSize(f,p)>=HEAD;
 uint32_t cursor=HEAD;Record& r=regionReadScratch.record;
 for(unsigned k=0;k<64&&ok;++k){
  const uint32_t off=read32(table+4+k*4);
  if(!off)continue;
  if(off<cursor||off>=platformFileSize(f,p)||!platformFileSeek(f,off-cursor,PLATFORM_SEEK_CUR,p)||!readRecord(f,r,p)||r.h[2]!=k){ok=false;break;}
  states[k]=1;cursor=off+10+r.n;platformYield();
 }
 if(!ok)for(unsigned k=0;k<64;++k)if(states[k]==0)states[k]=-1;
 platformFileClose(f,p);return ok?1:-1;
}
static int mapFileStatuses(const char* p,bool dirtyFile,int8_t states[64]){
 memset(states,0,64);
 if(dirtyFile){
  CacheEntry* e=indexDirty(p);if(!e||!e->valid){memset(states,-1,64);return -1;}
  for(unsigned k=0;k<64;++k)if(e->offsets[k])states[k]=1;
  return 1;
 }
 int result=snapshotMapStatuses(p,states);
 if(result>=0&&platformExists(p))return result;
 char bak[64];variant(bak,p,"_bak.r55");
 return platformExists(bak)?snapshotMapStatuses(bak,states):result;
}
// Compatibility helper for focused single-key tests and diagnostics.
static int mapRecordStatus(const char* p,unsigned k,bool dirtyFile){
 if(k>=64)return -1;int8_t states[64];mapFileStatuses(p,dirtyFile,states);return states[k];
}
using CompactProgressCallback = void (*)(unsigned,unsigned,unsigned,unsigned,int32_t,int32_t,uint16_t);
// V63be: set by compact() when it skipped a region because flash has no room for the new snapshot. Nothing was
// written and the region still reads correctly from its snapshot + overlay; compactWorld() retries it later.
static bool lastCompactDeferred=false;
static uint32_t lastCompactNeedBytes=0;
static bool compact(const char* p,unsigned completed=0,unsigned total=0,
                    CompactProgressCallback progress=nullptr,uint16_t* completedColumnMask=nullptr);
// V63bc+1: why the last append failed (logged by storage.h): 0 ok, 1 key, 2 index, 3 corrupt (not clean, not torn),
// 4 repair open, 5 repair truncate, 6 size limit, 7 open, 8 size mismatch, 9 write/finish.
static uint8_t lastAppendFail=0;
static const char* appendFailName(uint8_t s){
 switch(s){case 1:return "key";case 2:return "index";case 3:return "corrupt-log";case 4:return "repair-open";
  case 5:return "repair-trim";case 6:return "size-limit";case 7:return "open";case 8:return "size-mismatch";
  case 9:return "write";default:return "none";}
}
static bool append(const char* p,unsigned k,const uint8_t* raw,uint16_t* storedBytes=nullptr){
 MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_APPEND_SCAN);
 lastAppendFail=0;
 char d[64];variant(d,p,"_dirty.r55");if(k>=64){lastAppendFail=1;return false;}Record r;
 CacheEntry* e=indexDirty(d);if(!e||!e->valid){lastAppendFail=2;return false;}
 // A torn tail is repaired in place by trimming only the incomplete suffix.
 // Appending a record must never trigger a full snapshot compaction.
 if(!e->clean){
  if(!e->torn){lastAppendFail=3;return false;}
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_APPEND_REPAIR);
  PlatformFile repair=platformOpen(d,"r+");if(!repair){e->valid=false;lastAppendFail=4;return false;}
  const uint32_t validEnd=e->end;
  bool repaired=platformFileSize(repair,d)>=validEnd&&platformFileTruncate(repair,validEnd,d);
  if(repaired)repaired=platformFileSize(repair,d)==validEnd;
  repaired=platformFinishWrite(repair,d)&&repaired;
  if(!repaired){e->valid=false;e->clean=false;lastAppendFail=5;return false;}
  e->clean=true;e->torn=false;
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_APPEND_SCAN);
 }
 uint32_t pos=e->end;
 encodeRecord(r,k,raw,platformYield);
 if(pos>0xfffffffeU-10-r.n){lastAppendFail=6;return false;}
 MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_APPEND_WRITE);
 PlatformFile f=platformOpen(d,"a");if(!f){e->valid=false;lastAppendFail=7;return false;}if(platformFileSize(f,d)!=pos){platformFileClose(f,d);e->valid=false;lastAppendFail=8;return false;}
 bool ok=true;
#if MINESPCLONE_R55_SEGMENT_CHECKPOINTS
 if(e->segmented)ok=segment::prepareAppend(f,d,*e,10U+r.n,pos);
#endif
 ok=ok&&platformFileWrite(f,r.h,10,d)==10&&(!r.n||platformFileWrite(f,r.buf,r.n,d)==r.n);
 MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_APPEND_FINISH);
 ok=platformFinishWrite(f,d)&&ok;
 if(ok){e->offsets[k]=pos+1;e->end=pos+10+r.n;if(storedBytes)*storedBytes=(uint16_t)(10U+r.n);}else {e->valid=false;lastAppendFail=9;if(storedBytes)*storedBytes=0;}platformYield();return ok;}
static int latest(const char* p,const char* d,unsigned k,Record& r){bool clean,torn;int s=dirtyLookup(d,k,r,&clean,&torn);if(!clean&&!torn)return -1;return s==1?s:baseLookup(p,k,r);}
static uint16_t compactColumnMaskFromTable(const uint8_t* table){
 uint16_t mask=0;
 for(unsigned column=0;column<16;++column){
  for(unsigned sy=0;sy<4;++sy){
   const unsigned k=column*4U+sy;
   if(read32(table+4U+k*4U)!=0){mask|=uint16_t(1U<<column);break;}
  }
 }
 return mask;
}

static bool compact(const char* p,unsigned completed,unsigned total,CompactProgressCallback progress,
                    uint16_t* completedColumnMask){
 if(completedColumnMask)*completedColumnMask=0;
 lastCompactDeferred=false;lastCompactNeedBytes=0;
 MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_COMPACT_SCAN);
 CompactWorkspaceLease workspaceLease;
 if(!workspaceLease.acquired())return false;
 CompactWorkspace& w=*workspaceLease.workspace;
 int32_t regionX=0,regionZ=0;bool dirtyName=false;parseRegionPath(p,regionX,regionZ,dirtyName);
 variant(w.dirty,p,"_dirty.r55");variant(w.temp,p,"_temp.r55");variant(w.backup,p,"_bak.r55");
 // All exits invalidate cached offsets and negative existence observations.
 struct InvalidateOnExit {const char* path;~InvalidateOnExit(){invalidatePath(path);}} guard={w.dirty};
 invalidatePath(w.dirty);if(!platformExists(w.dirty))return true;
 // If interrupted after moving the previous snapshot, recover it before retrying.
 if(!platformExists(p)&&platformExists(w.backup)&&!platformRename(w.backup,p))return false;
 const unsigned workTotal=192U+((platformExists(p)&&platformExists(w.backup))?64U:0U);
 memset(w.table,0,sizeof(w.table));put32(w.table,0x3535524dU);uint32_t pos=HEAD;
 Record& r=w.record;uint8_t* raw=w.raw;
 MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_REGION_COMPACT_SCAN,
  for(unsigned k=0;k<64;++k){
   int s=latest(p,w.dirty,k,r);if(s<0||(s==1&&!decode(r,raw)))return false;
   if(s==1){put32(w.table+4+k*4,pos);pos+=10+r.n;}
   platformYield();if(progress&&((k&7U)==7U||k==63))
    MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_PROGRESS,
                            progress(completed,total,k+1,workTotal,regionX,regionZ,0));
  }
 );
 // V63be preflight: the temp snapshot (pos bytes) must fit next to the old snapshot and the overlay, which are
 // only removed after it is verified. Without room, skip this region untouched instead of failing half-way.
 lastCompactNeedBytes=pos+MINESPCLONE_COMPACT_MARGIN;
 if(flashguard::probe()&&flashguard::freeBytes()<lastCompactNeedBytes){lastCompactDeferred=true;return false;}
 MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_COMPACT_WRITE);
 PlatformFile f=platformOpen(w.temp,"w");if(!f)return false;bool ok=platformFileWrite(f,w.table,HEAD,w.temp)==HEAD;
 MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_REGION_COMPACT_WRITE,
  for(unsigned k=0;k<64&&ok;++k){
   int s=latest(p,w.dirty,k,r);if(s<0)ok=false;else if(s==1)ok=platformFileWrite(f,r.h,10,w.temp)==10&&(!r.n||platformFileWrite(f,r.buf,r.n,w.temp)==r.n);
   platformYield();if(ok&&progress&&((k&7U)==7U||k==63))
    MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_PROGRESS,
                            progress(completed,total,64+k+1,workTotal,regionX,regionZ,0));
  }
 );
 MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_COMPACT_FINISH);
 static bool finishOK=false;
 MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_REGION_COMPACT_FINISH,
                         finishOK = platformFinishWrite(f,w.temp));
 if(!finishOK||!ok)return false;
 MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_COMPACT_VERIFY);
 MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_REGION_COMPACT_VERIFY,
  for(unsigned k=0;k<64;++k){
   int s=snapshotLookup(w.temp,k,r);if(s<0||s!=int(read32(w.table+4+k*4)!=0)||(s==1&&!decode(r,raw)))return false;
   platformYield();if(progress&&((k&7U)==7U||k==63))
    MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_PROGRESS,
                            progress(completed,total,128+k+1,workTotal,regionX,regionZ,0));
  }
 );
 MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_COMPACT_COMMIT);
 MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_REGION_COMPACT_COMMIT,
  if(platformExists(p)){
   if(platformExists(w.backup)){
    // A stale backup must never cause removal of a newer primary.
    for(unsigned k=0;k<64;++k){
     int s=snapshotLookup(p,k,r);if(s<0||(s==1&&!decode(r,raw)))return false;
     platformYield();if(progress&&((k&7U)==7U||k==63))
      MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_PROGRESS,
                              progress(completed,total,192+k+1,workTotal,regionX,regionZ,0));
    }
    if(!platformRemove(w.backup))return false;
   }
   if(!platformRename(p,w.backup))return false;
  }
  if(!platformRename(w.temp,p)){if(!platformExists(p)&&platformExists(w.backup))platformRename(w.backup,p);return false;}
  if(!platformRemove(w.dirty))return false;
  if(platformExists(w.backup))platformRemove(w.backup);
 );
 if(completedColumnMask)*completedColumnMask=compactColumnMaskFromTable(w.table);
 return true;
}
struct DirtyCountContext {uint32_t count;};
static void countDirtyVisitor(const char* p,void* context){
 int32_t x,z;bool dirty;if(parseRegionPath(p,x,z,dirty)&&dirty)++((DirtyCountContext*)context)->count;
}
static uint32_t dirtyRegionCount(const char* dir){DirtyCountContext c={0};platformVisitRegionFiles(dir,countDirtyVisitor,&c);return c.count;}
struct NearestDirtyContext {int32_t cx,cz,bx,bz;uint64_t best;bool found;char path[64];};
static void nearestDirtyVisitor(const char* p,void* context){
 NearestDirtyContext& c=*(NearestDirtyContext*)context;int32_t x,z;bool dirty;
 if(!parseRegionPath(p,x,z,dirty)||!dirty)return;
 const int64_t dx=int64_t(x)-c.cx,dz=int64_t(z)-c.cz;const uint64_t d=uint64_t(dx*dx)+uint64_t(dz*dz);
 if(c.found&&(d>c.best||(d==c.best&&(z>c.bz||(z==c.bz&&x>=c.bx)))))return;
 const size_t n=strlen(p);if(n<10||n>=sizeof(c.path)||strcmp(p+n-10,"_dirty.r55")!=0)return;
 memcpy(c.path,p,n-10);textCopy(c.path+n-10,sizeof(c.path)-(n-10),".r55");c.best=d;c.bx=x;c.bz=z;c.found=true;
}
static bool nextDirtyNearest(const char* dir,int32_t centerX,int32_t centerZ,char* out,size_t cap){
 NearestDirtyContext c={centerX,centerZ,0,0,UINT64_MAX,false,{0}};platformVisitRegionFiles(dir,nearestDirtyVisitor,&c);
 if(!c.found)return false;
 const size_t n=strlen(c.path);
 if(n+1>cap)return false;
 strcpy(out,c.path);return true;
}
struct DirtyRegionRef { int32_t x,z; uint64_t distance; int8_t bank; };
static uint64_t regionDistanceSquared(int32_t x,int32_t z,int32_t cx,int32_t cz){
 const uint64_t dx=(uint64_t)(x>=cx?int64_t(x)-cx:int64_t(cx)-x);
 const uint64_t dz=(uint64_t)(z>=cz?int64_t(z)-cz:int64_t(cz)-z);
 const uint64_t xx=dx*dx,zz=dz*dz;
 return UINT64_MAX-xx<zz?UINT64_MAX:xx+zz;
}
static bool dirtyRegionLess(const DirtyRegionRef& x,const DirtyRegionRef& y){
 if(x.distance!=y.distance)return x.distance<y.distance;
 if(x.z!=y.z)return x.z<y.z;
 if(x.x!=y.x)return x.x<y.x;
 return x.bank<y.bank;
}
static void dirtyRegionSiftDown(DirtyRegionRef* a,uint32_t count,uint32_t root){
 while(root<count/2U){
  uint32_t child=root*2U+1U;
  if(child+1U<count&&dirtyRegionLess(a[child],a[child+1U]))++child;
  if(!dirtyRegionLess(a[root],a[child]))return;
  DirtyRegionRef t=a[root];a[root]=a[child];a[child]=t;root=child;
 }
}
static void sortDirtyRegionRefs(DirtyRegionRef* a,uint32_t count){
 for(uint32_t i=count/2U;i>0;--i)dirtyRegionSiftDown(a,count,i-1U);
 for(uint32_t end=count;end>1U;--end){
  DirtyRegionRef t=a[0];a[0]=a[end-1U];a[end-1U]=t;
  dirtyRegionSiftDown(a,end-1U,0);
 }
}
struct DirtyRegionCollectContext { DirtyRegionRef* items;uint32_t capacity,count;int32_t cx,cz;bool overflow; };
static void collectDirtyRegionVisitor(const char* p,void* context){
 DirtyRegionCollectContext& c=*(DirtyRegionCollectContext*)context;
 int32_t x,z;bool dirty;int bank;if(!parseRegionPath(p,x,z,dirty,&bank)||!dirty)return;
 if(c.count>=c.capacity){c.overflow=true;return;}
 DirtyRegionRef& r=c.items[c.count++];r.x=x;r.z=z;r.bank=(int8_t)bank;r.distance=regionDistanceSquared(x,z,c.cx,c.cz);
}
static bool compactOneRegion(const char* dir,int32_t x,int32_t z,int bank,uint32_t done,uint32_t total,
                             CompactProgressCallback progress){
 char p[64];const int n=bank<0?platformSnprintf(p,sizeof(p),"%s/r_%ld_%ld.r55",dir,(long)x,(long)z):platformSnprintf(p,sizeof(p),"%s/r_%ld_%ld_b%d.r55",dir,(long)x,(long)z,bank);
 if(n<=0||size_t(n)>=sizeof(p))return false;
 static bool compactOK=false;
 static uint16_t completedColumnMask=0;
 MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_ONE_REGION,
                         compactOK = compact(p,done,total,progress,&completedColumnMask));
 if(!compactOK)return false;
 if(progress)
  MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_PROGRESS,
                          progress(done+1,total,0,0,x,z,completedColumnMask));
 platformYield();return true;
}
static bool compactWorld(const char* dir,int32_t centerX,int32_t centerZ,
                         CompactProgressCallback progress,
                         bool (*shouldStop)()=nullptr,bool* cancelled=nullptr,uint32_t* deferredOut=nullptr){
 if(cancelled)*cancelled=false;
 if(deferredOut)*deferredOut=0;
 uint32_t total=0;
 MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_WORLD_COUNT,
                         total = dirtyRegionCount(dir));
 if(!total)return true;
 uint32_t done=0;
 // V63be: a region without room for its new snapshot is deferred, not failed. Each compacted region frees its
 // overlay (and old snapshot), so deferred regions are retried in another pass while the previous pass freed
 // space. Whatever is still deferred stays as snapshot + overlay, which loads exactly the same.
 for(unsigned pass=0;;++pass){
  uint32_t remaining=dirtyRegionCount(dir),deferred=0,compactedThisPass=0;
  if(!remaining)return true;
  // Sorting a bounded list avoids rescanning the entire LittleFS directory once
  // per compacted region. On low-heap devices, fall back to the constant-memory
  // nearest-selection path rather than risking allocation failure or a reset.
  const size_t bytes=size_t(remaining)*sizeof(DirtyRegionRef);
  const size_t budget=platformFreeHeap()/4U<8192U?platformFreeHeap()/4U:8192U;
  DirtyRegionRef* items=(bytes/sizeof(DirtyRegionRef)==remaining&&bytes<=budget)?
    (DirtyRegionRef*)malloc(bytes):nullptr;
  bool listed=false;
  if(items){
   DirtyRegionCollectContext c={items,remaining,0,centerX,centerZ,false};
   MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_WORLD_COLLECT,
                           platformVisitRegionFiles(dir,collectDirtyRegionVisitor,&c));
   if(!c.overflow&&c.count==remaining){
    listed=true;
    MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_COMPACT_WORLD_SORT,
                            sortDirtyRegionRefs(items,remaining));
    for(uint32_t i=0;i<remaining;++i){
     if(shouldStop&&shouldStop()){if(cancelled)*cancelled=true;free(items);if(deferredOut)*deferredOut=deferred;return true;}
     if(!compactOneRegion(dir,items[i].x,items[i].z,items[i].bank,done,total,progress)){
      if(!lastCompactDeferred){free(items);return false;}
      ++deferred;continue;
     }
     ++done;++compactedThisPass;
     // Cancellation is observed only between regions. The current region's
     // temp/base/overlay transaction is therefore always left consistent.
     if(shouldStop&&shouldStop()){if(cancelled)*cancelled=true;free(items);if(deferredOut)*deferredOut=remaining-i-1+deferred;return true;}
    }
   }
   free(items);
  }
  if(!listed){
   // Low-memory or changing-directory fallback: preserve nearest-first behavior. It cannot skip a region, so the
   // first deferral ends compaction (everything left stays readable as snapshot + overlay).
   char p[64];
   while(nextDirtyNearest(dir,centerX,centerZ,p,sizeof(p))){
    if(shouldStop&&shouldStop()){if(cancelled)*cancelled=true;return true;}
    int32_t x=0,z=0;bool dirty=false;int bank;
    if(!parseRegionPath(p,x,z,dirty,&bank))return false;
    if(!compactOneRegion(dir,x,z,bank,done,total,progress)){
     if(!lastCompactDeferred)return false;
     if(deferredOut)*deferredOut=dirtyRegionCount(dir);
     return true;
    }
    ++done;
    if(shouldStop&&shouldStop()){if(cancelled)*cancelled=true;return true;}
   }
   return true;
  }
  if(!deferred)return true;
  if(!compactedThisPass||pass>=7){if(deferredOut)*deferredOut=deferred;return true;}
 }
}
}

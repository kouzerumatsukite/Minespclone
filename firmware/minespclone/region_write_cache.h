#pragma once
// Included in regionstore after samePath(), before cache invalidation.
// Experimental status-returning sync backend (NoSDK and its host mock).
static constexpr unsigned writeHandleMax=2;
static constexpr unsigned writeHandleFreeFloor=8192;
struct WriteHandle {PlatformFile f;char path[64]={};uint32_t age=0;};
struct WriteHandleStats {uint32_t opens=0,hits=0,closes=0,syncs=0,errors=0;};
static WriteHandle writeHandles[writeHandleMax];
static unsigned writeHandleLimit=1;
static uint32_t writeHandleClock=0;
static WriteHandleStats writeHandleStats;
static void closeWriteHandle(WriteHandle& h){
 if(h.f){platformFileClose(h.f,h.path);++writeHandleStats.closes;}
 // The NoSDK File::close alone does not delete the ref-counted Impl/cache.
 h.f=PlatformFile{};h.path[0]=0;h.age=0;
}
static void closeWriteHandles(){for(auto& h:writeHandles)closeWriteHandle(h);}
static void closeWritePath(const char* path){for(auto& h:writeHandles)if(h.path[0]&&samePath(h.path,path))closeWriteHandle(h);}
static unsigned liveWriteHandles(){unsigned n=0;for(auto& h:writeHandles)if(h.f)++n;return n;}
static bool configureWriteHandles(unsigned n){
 if(n>writeHandleMax)return false;closeWriteHandles();writeHandleLimit=n;return true;
}
static void closeWriteOutside(int32_t minX,int32_t minZ,int32_t maxX,int32_t maxZ){
 const int32_t rx0=regionCoord(minX),rz0=regionCoord(minZ),rx1=regionCoord(maxX),rz1=regionCoord(maxZ);
 for(auto& h:writeHandles)if(h.f){
  int32_t x,z;bool dirty;
  if(!parseRegionPath(h.path,x,z,dirty)||!dirty||x<rx0||x>rx1||z<rz0||z>rz1)closeWriteHandle(h);
 }
}
static void reclaimWriteHandlesIfLowHeap(){if(platformFreeHeap()<writeHandleFreeFloor)closeWriteHandles();}
static WriteHandle* acquireWriteHandle(const char* p){
 reclaimWriteHandlesIfLowHeap();
 if(!cacheReuse||!writeHandleLimit||platformFreeHeap()<writeHandleFreeFloor)return nullptr;
 if(++writeHandleClock==0){closeWriteHandles();writeHandleClock=1;}
 WriteHandle* best=&writeHandles[0];
 for(unsigned i=0;i<writeHandleLimit;++i){
  auto& h=writeHandles[i];
  if(h.f&&samePath(h.path,p)){h.age=writeHandleClock;++writeHandleStats.hits;return &h;}
  if(!h.f|| (best->f&&h.age<best->age))best=&h;
 }
 closeWriteHandle(*best);best->f=platformOpen(p,"a");if(!best->f)return nullptr;
 ++writeHandleStats.opens;
 strncpy(best->path,p,sizeof(best->path)-1);best->path[sizeof(best->path)-1]=0;best->age=writeHandleClock;
 // Do not retain an allocation that would leave the heap below the floor.
 if(platformFreeHeap()<writeHandleFreeFloor){closeWriteHandle(*best);return nullptr;}
 return best;
}
// Common experimental writer for 0/1/2 handles. Every successful append
// receives exactly one status-returning sync before the RAM index advances.
// Failure closes the handle and discards the index, never promises success.
static uint8_t checkedAppend(const char* p,uint32_t pos,const Record& r){
 WriteHandle* retained=acquireWriteHandle(p);
 PlatformFile local;
 if(!retained){local=platformOpen(p,"a");if(local)++writeHandleStats.opens;}
 PlatformFile& f=retained?retained->f:local;
 if(!f){++writeHandleStats.errors;return 7;}
 uint8_t err=0;
 if(platformFileSize(f,p)!=pos)err=8;
 else {
  bool ok=platformFileWrite(f,r.h,10,p)==10&&(!r.n||platformFileWrite(f,r.buf,r.n,p)==r.n);
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_APPEND_FINISH);
  if(ok){++writeHandleStats.syncs;ok=platformFileSyncChecked(f,p);}
  if(!ok)err=9;
 }
 if(err){++writeHandleStats.errors;if(retained)closeWriteHandle(*retained);}
 if(!retained){platformFileClose(local,p);++writeHandleStats.closes;}
 return err;
}

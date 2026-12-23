// Native adapter and smoke test; no Arduino libraries required.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <chrono>
#include <cassert>
#define platformSerialPrintf(...) std::printf(__VA_ARGS__)
#include "../../firmware/minespclone/device_diagnostics.h"
#define ENGINE_IRAM
#define ENGINE_FLASH
#define PLATFORM_SEEK_CUR 1
static std::map<std::string,std::vector<uint8_t>> files;
#ifdef MINESPCLONE_R55_BATCH_COUNTERS
struct R55ProbeCounts { unsigned opens=0,closes=0,reads=0,seeks=0,sizes=0,exists=0,bytes=0,ordinal=0; };
static R55ProbeCounts r55probe;
static int r55readFailAt=-1;
static bool r55readPersistent=false;
static bool r55shortRead=false;
static bool r55readFault(){const auto n=r55probe.ordinal++;return r55readFailAt>=0&&(r55readPersistent?n>=unsigned(r55readFailAt):n==unsigned(r55readFailAt));}
#define R55_COUNT(field) (++r55probe.field)
#define R55_FAULT() r55readFault()
#define R55_BYTES(n) (r55probe.bytes+=(n))
#define R55_SHORT_READ() r55shortRead
#else
#define R55_COUNT(field) ((void)0)
#define R55_FAULT() false
#define R55_BYTES(n) ((void)0)
#define R55_SHORT_READ() false
#endif

static int failAt=-1, mutation=0;
static bool cancelOnCompaction=false;
static unsigned cancelPolls=0;
static bool metaWasCommittedBeforeCompaction=false;
static float expectedMetaX=0.0f;
static bool failMutation(){return failAt>=0&&mutation++>=failAt;}
struct PlatformFile {
  std::vector<uint8_t>* data=nullptr;
  size_t pos=0;
  explicit operator bool() const {return data!=nullptr;}
  size_t size() const {return data?data->size():0;}
  size_t read(uint8_t* p,size_t n) {if(!data||pos>size())return 0; if(n>size()-pos)n=size()-pos;memcpy(p,data->data()+pos,n);pos+=n;return n;}
  size_t write(const uint8_t* p,size_t n) {if(!data)return 0;if(failMutation()){if(n>1){size_t partial=n/2;if(pos+partial>size())data->resize(pos+partial);memcpy(data->data()+pos,p,partial);pos+=partial;return partial;}return 0;}if(pos+n>size())data->resize(pos+n);memcpy(data->data()+pos,p,n);pos+=n;return n;}
  bool seek(size_t n,int) {if(!data||pos+n>size())return false;pos+=n;return true;}
  void close(){data=nullptr;}
};
static PlatformFile platformOpen(const char* path,const char* mode){PlatformFile f;R55_COUNT(opens);if(mode[0]=='r'&&R55_FAULT())return f;if(mode[0]=='w'||mode[0]=='a'){if(failMutation())return f;if(mode[0]=='w')files[path].clear();f.data=&files[path];if(mode[0]=='a')f.pos=f.size();}else{auto it=files.find(path);if(it!=files.end())f.data=&it->second;}return f;}
static size_t platformFileSize(PlatformFile& f, const char* = nullptr) { R55_COUNT(sizes);return f.size(); }
static int platformFileRead(PlatformFile& f, uint8_t* data, size_t n, const char* = nullptr) { R55_COUNT(reads);if(R55_FAULT()){if(!R55_SHORT_READ()||!n)return 0;--n;}const auto got=f.read(data,n);R55_BYTES(got);return got; }
static size_t platformFileWrite(PlatformFile& f, const uint8_t* data, size_t n, const char* = nullptr) { return f.write(data,n); }
static void platformFileClose(PlatformFile& f, const char* = nullptr) { R55_COUNT(closes);f.close(); }
static bool platformFileSeek(PlatformFile& f, uint32_t offset, int mode, const char* = nullptr) {
  R55_COUNT(seeks);if(R55_FAULT())return false;
  if (mode != PLATFORM_SEEK_CUR) f.pos = 0;
  return f.seek(offset, mode);
}
static bool platformFileTruncate(PlatformFile& f, uint32_t size, const char* = nullptr) {
  if (!f || failMutation()) return false;
  f.data->resize(size);
  return true;
}
static bool platformFinishWrite(PlatformFile& f, const char* = nullptr){f.close();return !failMutation();}
#if defined(MINESPCLONE_R55_RETAIN_WRITES) && MINESPCLONE_R55_RETAIN_WRITES
static bool platformFileSyncChecked(PlatformFile& f,const char* = nullptr){return f&&!failMutation();}
#endif
static bool platformExists(const char* p){R55_COUNT(exists);if(files.count(p))return true;std::string prefix=std::string(p)+"/";for(auto& e:files)if(e.first.compare(0,prefix.size(),prefix)==0)return true;return false;}
static void platformMkdir(const char* path){ files.try_emplace(path); }
static void platformRemoveDirectory(const char* p){files.erase(p);std::string prefix=std::string(p)+"/";for(auto i=files.begin();i!=files.end();)if(i->first.compare(0,prefix.size(),prefix)==0)i=files.erase(i);else ++i;}
static bool platformRemove(const char* p){return !failMutation()&&files.erase(p)!=0;}
static bool platformRename(const char* a,const char* b){if(failMutation()||!files.count(a)||files.count(b))return false;files[b]=std::move(files[a]);files.erase(a);return true;}
static bool platformNextDirty(const char* dir,char* out,size_t cap){for(auto& e:files){auto n=e.first; if(n.compare(0,strlen(dir)+1,std::string(dir)+"/")==0&&n.size()>=10&&n.substr(n.size()-10)=="_dirty.r55"){n.resize(n.size()-10);n+=".r55";if(n.size()>=cap)return false;strcpy(out,n.c_str());return true;}}return false;}
using PlatformRegionVisitor = void (*)(const char*,void*);
static void platformVisitRegionFiles(const char* dir,PlatformRegionVisitor visit,void* context){
 const std::string prefix=std::string(dir)+"/";
 for(const auto& e:files){if(e.first.compare(0,prefix.size(),prefix)!=0)continue;
  const std::string base=e.first.substr(prefix.size());
  if(base.compare(0,2,"r_")!=0)continue;
  if(base.size()<4||!(base.substr(base.size()-4)==".r55"||
     (base.size()>=10&&base.substr(base.size()-10)=="_dirty.r55")))continue;
  visit(e.first.c_str(),context);
 }
}
#include "../../firmware/minespclone/save_map.h"
static unsigned saveUiCalls=0,saveUiLastBar=0,saveUiLastSide=0;
static uint16_t saveUiLastColor=0;
static bool saveUiSawRed=false,saveUiSawOrange=false,saveUiSawYellow=false,saveUiSawGreen=false;
static bool saveUiSawPreparing=false,saveUiSawSaving=false;
static void (*saveCommitObserver)()=nullptr;
static unsigned saveUiPreparingUpdates=0;
static unsigned saveUiLastNonBlack=0,saveUiMaxNonBlack=0;
static void saveUiObserve(const char* label,unsigned bar,uint16_t color,unsigned side){
 ++saveUiCalls;saveUiLastBar=bar;saveUiLastColor=color;saveUiLastSide=side;
 if(color==0xF800)saveUiSawRed=true;if(color==0x07E0)saveUiSawGreen=true;
 if(label&&strstr(label,"Preparing save")){saveUiSawPreparing=true;++saveUiPreparingUpdates;}
 if(label&&strstr(label,"Saving world"))saveUiSawSaving=true;
}
static void platformSaveUiBegin(const char* label,unsigned bar,uint16_t color,unsigned side){saveUiObserve(label,bar,color,side);saveUiLastNonBlack=0;}
static void platformSaveUiProgress(const char* label,unsigned bar,uint16_t color,unsigned side){
 saveUiObserve(label,bar,color,side);
 if(label&&strcmp(label,"Saving metadata...")==0&&saveCommitObserver)saveCommitObserver();
}
static void platformSaveUiClearMap(unsigned){saveUiLastNonBlack=0;}
static void platformSaveUiPaintRect(unsigned,unsigned,unsigned w,unsigned h,uint8_t status){
 if(status!=SAVE_MAP_BLACK){saveUiLastNonBlack+=w*h;if(saveUiLastNonBlack>saveUiMaxNonBlack)saveUiMaxNonBlack=saveUiLastNonBlack;}
 if(status==SAVE_MAP_RED)saveUiSawRed=true;else if(status==SAVE_MAP_ORANGE)saveUiSawOrange=true;else if(status==SAVE_MAP_YELLOW)saveUiSawYellow=true;else if(status==SAVE_MAP_GREEN)saveUiSawGreen=true;
}
static void platformSaveUiReset(){}
static uint32_t testHeap=1000000;
static uint32_t platformFreeHeap(){return testHeap;}
static uint32_t platformMicros(){return (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
static uint32_t millis() { return platformMicros()/1000; }
static void platformYield(){}
static bool platformSavePollCancel(bool allowCancel);
static uint8_t platformReadByte(const uint8_t* p){return *p;}
static uint32_t platformReadWord(const uint32_t* p){return *p;}
#define platformLog(...) std::printf(__VA_ARGS__)
static uint16_t framebuffer[128*112];
static void platformBeginPixels(){}
static void platformEndPixels(){}
static void platformPixels(int x,int y,int w,int h,uint16_t* p){assert(x>=0&&y>=0&&x+w<=128&&y+h<=112);for(int j=0;j<h;++j)memcpy(framebuffer+(y+j)*128+x,p+j*w,w*2);}
#include "../../firmware/minespclone/engine.h"
static bool poolReleasedBeforeMetaCommit=false;
static void observePoolReleasedBeforeMetaCommit(){
 poolReleasedBeforeMetaCommit=!subchunk_pool&&active_pool_slots==0&&allocated_pool_capacity==0&&
                               !plane_lanesSoA&&!plane_lanesAoS;
}
static bool platformSavePollCancel(bool allowCancel){
 if(!allowCancel||!cancelOnCompaction)return false;
 if(cancelPolls++==0)return false; // first poll is before opening a region
 cancelOnCompaction=false;
 auto it=files.find("/w0/meta.bin");
 if(it!=files.end()&&it->second.size()==sizeof(SavedWorldMeta)){
  SavedWorldMeta m={};memcpy(&m,it->second.data(),sizeof(m));
  metaWasCommittedBeforeCompaction=(m.magic==WORLD_MAGIC&&m.px==expectedMetaX);
 }
 return true;
}
static void saveConfig(){}
static uint32_t checksum(){uint32_t h=2166136261u;for(auto v:framebuffer){h=(h^uint8_t(v))*16777619u;h=(h^uint8_t(v>>8))*16777619u;}return h;}
static float fromBits(uint32_t u){float f;memcpy(&f,&u,4);return f;}
static void testRegions(){
  char p[40],q[40];regionstore::path(p,sizeof(p),0,-1,-4);regionstore::path(q,sizeof(q),0,-4,-1);assert(!strcmp(p,q));
  assert(!strcmp(p,"/w0/r_-1_-1.r55"));
  uint8_t a[256],b[256];memset(a,0x22,256);
  unsigned k=regionstore::key(-1,0,-4),k2=regionstore::key(-4,3,-1);
  assert(k!=k2&&regionstore::scan(p,k,b)==0);
  assert(regionstore::append(p,k,a));assert(regionstore::scan(p,k,b)==1&&!memcmp(a,b,256));
  char dirtyPath[64];regionstore::variant(dirtyPath,p,"_dirty.r55");
  assert(regionstore::mapRecordStatus(dirtyPath,k,true)==1);
  assert(regionstore::mapRecordStatus(p,k,false)==0);
  int8_t mapStates[64];assert(regionstore::mapFileStatuses(dirtyPath,true,mapStates)==1);
  assert(mapStates[k]==1&&mapStates[k2]==0);
  memset(a,0x33,256);assert(regionstore::append(p,k2,a));assert(regionstore::scan(p,k2,b)==1&&!memcmp(a,b,256));
  assert(regionstore::mapFileStatuses(dirtyPath,true,mapStates)==1&&mapStates[k]==1&&mapStates[k2]==1);
  assert(regionstore::append(p,k,nullptr));assert(regionstore::scan(p,k,b)==1);for(auto v:b)assert(v==0);
  assert(regionstore::scan(p,k2,b)==1&&!memcmp(a,b,256));
  assert(regionstore::compact(p));assert(regionstore::scan(p,k2,b)==1&&!memcmp(a,b,256));
  assert(regionstore::mapRecordStatus(dirtyPath,k,true)==0);
  assert(regionstore::mapRecordStatus(p,k,false)==1);
  assert(regionstore::mapFileStatuses(p,false,mapStates)==1);
  assert(mapStates[k]==1&&mapStates[k2]==1);
  assert(regionstore::append(p,k,a));char d[64];regionstore::variant(d,p,"_dirty.r55");files[d].push_back(0xff);regionstore::invalidateCache();assert(regionstore::scan(p,k,b)==1);assert(regionstore::append(p,k,a));assert(regionstore::scan(p,k,b)==1&&!memcmp(a,b,256));files.erase(d);files.erase(p);regionstore::invalidateCache();
  // Recovery after interruption between old snapshot rename and new snapshot rename.
  assert(regionstore::append(p,k,a));assert(regionstore::compact(p));
  char bak[64];regionstore::variant(bak,p,"_bak.r55");assert(platformRename(p,bak));regionstore::invalidateCache();
  assert(regionstore::scan(p,k,b)==1&&!memcmp(a,b,256));
  assert(regionstore::append(p,k2,nullptr));assert(regionstore::compactWorld("/w0",0,0,nullptr));
  assert(!platformExists(bak)&&!platformExists(d));assert(regionstore::scan(p,k,b)==1&&!memcmp(a,b,256));
  assert(regionstore::scan(p,k2,b)==1);for(auto v:b)assert(v==0);
  files[d].push_back(0xff);regionstore::invalidateCache();assert(regionstore::scan(p,k,b)==1&&!memcmp(a,b,256));assert(regionstore::compact(p));files.clear();regionstore::invalidateCache();
  // Exercise edited resident slices, explicit empty slices, and unrelated unloaded slices.
  cfg.cols_xz=5;cfg.world_h=32;cfg.max_pool_slots=40;stream_offset_x=-8;stream_offset_z=-32;ring_origin_cx=ring_origin_cz=0;assert(resetPoolAndGrid());
  assert(loadSingleSubChunk(0,0,0));assert(worldSetVoxel(0,0,0,BLOCK_PLANKS));
  for(int y=0;y<8;++y)for(int z=0;z<8;++z)for(int x=0;x<8;++x)assert(worldSetVoxel(x,y,z,BLOCK_AIR));
  assert(getRingColumn(0,0).dirty==1);assert(unloadSubChunk(0,0,0));assert(loadSingleSubChunk(0,0,0));assert(getRingColumn(0,0).nonempty_mask==0);
  assert(loadSingleSubChunk(0,1,0));assert(worldSetVoxel(0,8,0,BLOCK_PLANKS));assert(saveColumnIfDirty(0,0));assert(unloadSubChunk(0,1,0));assert(loadSingleSubChunk(0,1,0));assert(worldGetVoxel(0,8,0)==BLOCK_PLANKS);
  assert(worldSetVoxel(0,8,0,BLOCK_STONE));regionstore::path(p,sizeof(p),cfg.world_slot,-1,-4);regionstore::variant(d,p,"_dirty.r55");files[d].push_back(0xff);regionstore::invalidateCache();
  failAt=0;mutation=0;assert(!unloadSubChunk(0,1,0));assert(worldGetVoxel(0,8,0)==BLOCK_STONE);assert(getRingColumn(0,0).dirty==2);assert(!shiftWorldRing(1,0));assert(stream_offset_x==-8);failAt=-1;files.clear();regionstore::invalidateCache();
  save_backoff_active = false;  // End the injected failure before the next independent save test.
  puts("Region append/reload, negative coordinates, air tombstones, partial residency and failed eviction checks passed");
}
static void testNearestCompaction(){
 files.clear();regionstore::invalidateCache();uint8_t raw[256];memset(raw,0x55,sizeof(raw));
 char p[64],nearest[64];
 regionstore::path(p,sizeof(p),0,12,0);assert(regionstore::append(p,0,raw)); // region (3,0)
 regionstore::path(p,sizeof(p),0,4,0);assert(regionstore::append(p,0,raw));  // region (1,0)
 regionstore::path(p,sizeof(p),0,0,8);assert(regionstore::append(p,0,raw));  // region (0,2)
 assert(regionstore::nextDirtyNearest("/w0",0,0,nearest,sizeof(nearest)));
 assert(!strcmp(nearest,"/w0/r_1_0.r55"));
 regionstore::DirtyRegionRef refs[3]={{3,0,9},{1,0,1},{0,2,4}};
 regionstore::sortDirtyRegionRefs(refs,3);
 assert(refs[0].x==1&&refs[1].z==2&&refs[2].x==3);
 assert(regionstore::compactWorld("/w0",0,0,nullptr)); // sorted-list path
 assert(regionstore::dirtyRegionCount("/w0")==0);
 // Recreate dirty regions and force the low-heap constant-memory fallback.
 regionstore::path(p,sizeof(p),0,12,0);assert(regionstore::append(p,0,raw));
 regionstore::path(p,sizeof(p),0,4,0);assert(regionstore::append(p,0,raw));
 regionstore::path(p,sizeof(p),0,0,8);assert(regionstore::append(p,0,raw));
 const uint32_t savedHeap=testHeap;testHeap=0;
 assert(regionstore::compactWorld("/w0",0,0,nullptr));
 testHeap=savedHeap;assert(regionstore::dirtyRegionCount("/w0")==0);
 files.clear();regionstore::invalidateCache();
 puts("Nearest-first region compaction ordering and low-heap fallback passed");
}
static void testFaults(){
 const char* p="/w0/r_0_0.r55";char d[64];regionstore::variant(d,p,"_dirty.r55");
 uint8_t a[256],b[256],out[256];memset(a,0x22,256);memset(b,0x33,256);
 files.clear();regionstore::invalidateCache();assert(regionstore::append(p,0,a));assert(regionstore::compact(p));assert(regionstore::append(p,1,b));
 auto baseline=files;
 for(int i=0;i<40;++i){files=baseline;regionstore::invalidateCache();mutation=0;failAt=i;regionstore::compact(p);failAt=-1;
  assert(regionstore::scan(p,0,out)==1&&!memcmp(a,out,256));assert(regionstore::scan(p,1,out)==1&&!memcmp(b,out,256));
  assert(regionstore::compact(p));assert(regionstore::scan(p,1,out)==1&&!memcmp(b,out,256));
 }
 // A complete bad record is never automatically discarded.
 files=baseline;regionstore::invalidateCache();files[d][6]^=1;regionstore::invalidateCache();auto damaged=files;assert(!regionstore::append(p,2,a));assert(!regionstore::compact(p));assert(files==damaged);
 // Exercise every possible short suffix of a valid record.
 files=baseline;regionstore::invalidateCache();assert(regionstore::append(p,2,a));auto full=files[d];size_t old=baseline[d].size();
 for(size_t n=old+1;n<full.size();++n){files=baseline;regionstore::invalidateCache();files[d].assign(full.begin(),full.begin()+n);regionstore::invalidateCache();assert(regionstore::append(p,3,a));assert(regionstore::scan(p,1,out)==1&&!memcmp(b,out,256));assert(regionstore::scan(p,3,out)==1&&!memcmp(a,out,256));}
 files.clear();regionstore::invalidateCache();puts("Fault injection: 40 compaction cut points, torn suffixes, and complete corruption protection passed");
}
static void testCache(){
 using namespace regionstore;files.clear();invalidateCache();cacheStats={};uint8_t a[256],b[256];memset(a,0x22,256);const char*p="/w0/r_0_0.r55";
 assert(scan(p,0,b)==0);assert(scan(p,1,b)==0);assert(cacheStats.misses==1&&cacheStats.negativeHits==1);
 for(unsigned k=0;k<64;++k)assert(append(p,k,a));assert(cacheStats.records==0);
 invalidateCache();assert(scan(p,0,b)==1&&!memcmp(a,b,256));assert(cacheStats.records==64);
 for(unsigned k=0;k<64;++k)assert(scan(p,k,b)==1&&!memcmp(a,b,256));assert(cacheStats.records==64);
 assert(append(p,1,nullptr));assert(scan(p,1,b)==1);for(auto v:b)assert(v==0);assert(cacheStats.records==64);
 for(unsigned k=0;k<REGION_CACHE_ENTRIES;++k){char q[64];snprintf(q,sizeof(q),"/w0/r_%u_1.r55",k);assert(scan(q,0,b)==0);}
 assert(scan(p,0,b)==1);assert(cacheStats.records==129);assert(compact(p));assert(scan(p,1,b)==1);for(auto v:b)assert(v==0);
 assert(resizeCache(8));assert(cacheBytes()==8*sizeof(CacheEntry));assert(scan(p,1,b)==1);assert(resizeCache(0));assert(configuredCache()==0);auto misses=cacheStats.misses;assert(scan(p,1,b)==1);assert(scan(p,1,b)==1);assert(cacheStats.misses==misses+2);assert(append(p,2,a));assert(scan(p,2,b)==1&&!memcmp(a,b,256));assert(compact(p));assert(resizeCache(REGION_CACHE_ENTRIES));
 files.clear();invalidateCache();printf("Region cache: %zu bytes, negative hits, 64-record reuse, append update, eviction and compaction passed\n",size_t(cacheBytes()));
}

static void testConstexprTextureAtlases(){
  static_assert(tex_atlas[BLOCK_AIR][0]==24,"air side atlas must be constexpr");
  static_assert(top_atlas[BLOCK_AIR][0]==0,"unset air top atlas must remain zero");
  static_assert(sizeof(tex_atlas)==BLOCK_COUNT*256,"side atlas dimensions changed");
  static_assert(sizeof(top_atlas)==BLOCK_COUNT*256,"top atlas dimensions changed");
  uint8_t expectedSide[BLOCK_COUNT][256]={};
  uint8_t expectedTop[BLOCK_COUNT][256]={};
  for(int y=0;y<16;++y)for(int x=0;x<16;++x){
    const int idx=y*16+x;
    const uint32_t n=hash2d(x,y,42);
    const uint8_t grass_g=(n&3)==0?8:((n&1)?7:6);
    const uint8_t dirt_b=(n&3)==0?4:5;
    expectedSide[BLOCK_AIR][idx]=24;
    expectedSide[BLOCK_BEDROCK][idx]=(n&3)==0?0:((n&1)?1:2);
    expectedSide[BLOCK_STONE][idx]=((x+(n&3))&3)==0?2:3;
    expectedSide[BLOCK_DIRT][idx]=dirt_b;
    expectedSide[BLOCK_GRASS][idx]=(y<4||(y==4&&((hash2d(x,4,77)&3)!=0)))?grass_g:dirt_b;
    expectedTop[BLOCK_GRASS][idx]=grass_g;
    expectedTop[BLOCK_DIRT][idx]=dirt_b;
    expectedTop[BLOCK_STONE][idx]=expectedSide[BLOCK_STONE][idx];
    expectedTop[BLOCK_BEDROCK][idx]=expectedSide[BLOCK_BEDROCK][idx];
    expectedSide[BLOCK_SAND][idx]=(n&3)==0?9:10;
    expectedTop[BLOCK_SAND][idx]=expectedSide[BLOCK_SAND][idx];
    expectedSide[BLOCK_WATER][idx]=((x+y*2+(n&1))&3)==0?12:11;
    expectedTop[BLOCK_WATER][idx]=expectedSide[BLOCK_WATER][idx];
    expectedSide[BLOCK_WOOD][idx]=((x+(n&1))&3)==0?13:14;
    const int dx=x-7,dy=y-7;
    const int ring=(int)sqrtf((float)(dx*dx+dy*dy));
    expectedTop[BLOCK_WOOD][idx]=(ring%3==0)?13:((ring&1)?20:21);
    expectedSide[BLOCK_LEAVES][idx]=(n&3)==0?15:((n&1)?16:17);
    expectedTop[BLOCK_LEAVES][idx]=expectedSide[BLOCK_LEAVES][idx];
    const bool mortar=(y%4==0)||((x+(y/4)*3)%5==0);
    expectedSide[BLOCK_COBBLESTONE][idx]=mortar?2:((n&1)?18:19);
    expectedTop[BLOCK_COBBLESTONE][idx]=expectedSide[BLOCK_COBBLESTONE][idx];
    const bool plank_seam=(y%4==0)||(x==((y/4)*7)%16);
    expectedSide[BLOCK_PLANKS][idx]=plank_seam?13:((n&1)?20:21);
    expectedTop[BLOCK_PLANKS][idx]=expectedSide[BLOCK_PLANKS][idx];
    expectedSide[BLOCK_LAVA][idx]=expectedTop[BLOCK_LAVA][idx]=((x+2U*y+(hash2d(x/2U,y/2U,117)&3U))&7U)<3U?31:30;
    expectedSide[BLOCK_SNOW][idx]=expectedTop[BLOCK_SNOW][idx]=(n&7)==0?22:26;
    expectedSide[BLOCK_ICE][idx]=expectedTop[BLOCK_ICE][idx]=(n&3)==0?25:24;
    // V63hk: glass (frame, pane, two glints) and cactus (ribs with spines; rim, body, core with flecks on top).
    const bool edge=x==0||x==15||y==0||y==15;
    const bool glint=((x+y==6||x+y==7)&&x>=2&&x<=6)||(x+y==13&&x>=7&&x<=10);
    expectedSide[BLOCK_GLASS][idx]=expectedTop[BLOCK_GLASS][idx]=edge?22:glint?26:25;
    const uint32_t c=hash2d(x,y,91);
    expectedSide[BLOCK_CACTUS][idx]=(x&3)==0?27:(x&3)==2?((c&7)==0?10:29):28;
    expectedTop[BLOCK_CACTUS][idx]=edge?27:(x<3||x>12||y<3||y>12)?28:((c&7)==0?10:29);
  }
  for(unsigned b=0;b<BLOCK_COUNT;++b)for(unsigned i=0;i<256;++i){
    assert(tex_atlas[b][i]==expectedSide[b][i]);
    assert(top_atlas[b][i]==expectedTop[b][i]);
  }
  puts("Texture atlases: constexpr side/top tables match all 8,192 pixel values");
}

int main(){
  setDefaultConfig();testConstexprTextureAtlases();initTexturesAndPalette();fs_ready=true;testRegions();testNearestCompaction();testFaults();testCache();setDefaultConfig();assert(initNewWorld());assert(saved_world_exists);assert(continueSavedWorld());
  saveUiCalls=saveUiLastBar=saveUiLastSide=0;saveUiLastColor=0;
  saveUiSawRed=saveUiSawOrange=saveUiSawYellow=saveUiSawGreen=false;
  saveUiSawPreparing=saveUiSawSaving=false;
  saveUiPreparingUpdates=saveUiLastNonBlack=saveUiMaxNonBlack=0;
  // Seed multiple dirty region files so preparation has a real scan to report.
  uint8_t scanRaw[256];memset(scanRaw,0x5a,sizeof(scanRaw));
  char scanPath[64];
  regionstore::path(scanPath,sizeof(scanPath),cfg.world_slot,0,0);assert(regionstore::append(scanPath,0,scanRaw));
  regionstore::path(scanPath,sizeof(scanPath),cfg.world_slot,8,0);assert(regionstore::append(scanPath,0,scanRaw));
  regionstore::invalidateCache();
  assert(worldSetVoxel((int)player.x,(int)player.y-1,(int)player.z,BLOCK_PLANKS));
  assert(saveFullWorldStateToFlash());
  assert(subchunk_pool&&active_pool_slots>=16); // ordinary saves keep the world resident
  assert(saveUiCalls>1 && saveUiLastBar==100 && saveUiLastSide<=SAVE_MAP_MAX);
  assert(saveUiSawRed&&saveUiSawOrange&&!saveUiSawYellow&&saveUiSawGreen);
  assert(saveUiSawPreparing&&saveUiSawSaving);
  assert(saveUiPreparingUpdates>=2); // progressive per-file preparation updates
  assert(saveUiMaxNonBlack>0); // discovered region data progressively populates the map
  assert(saveUiLastColor==0x07E0);
  puts("Ordinary save progress without compaction passed");

  // A second save must commit the newest player position before compaction.
  // Request cancellation from inside compaction and verify that the active
  // region completes while at least one later overlay remains pending.
  uint8_t pendingRaw[256];memset(pendingRaw,0x6b,sizeof(pendingRaw));
  char pendingPath[64];
  regionstore::path(pendingPath,sizeof(pendingPath),cfg.world_slot,16,0);
  assert(regionstore::append(pendingPath,0,pendingRaw));
  regionstore::path(pendingPath,sizeof(pendingPath),cfg.world_slot,24,0);
  assert(regionstore::append(pendingPath,0,pendingRaw));
  regionstore::invalidateCache();
  player.x=18.5f;expectedMetaX=player.x;metaWasCommittedBeforeCompaction=false;
  cancelOnCompaction=true;cancelPolls=0;
  assert(saveFullWorldStateToFlash(true));
  assert(!cancelOnCompaction&&metaWasCommittedBeforeCompaction);
  assert(regionstore::dirtyRegionCount("/w0")>=1);
  SavedWorldMeta committedMeta={};
  assert(readSavedWorldMeta(committedMeta)&&committedMeta.px==expectedMetaX);
  assert(saveUiLastBar==100);
  assert(continueSavedWorld());  // Quit released the pool before compaction.
  // A failed metadata temp open must stop before compaction and preserve the
  // previous committed position and pending overlay records.
  const uint32_t overlaysBeforeFailure=regionstore::dirtyRegionCount("/w0");
  player.x=22.0f;failAt=0;mutation=0;
  assert(!saveFullWorldStateToFlash());
  failAt=-1;
  SavedWorldMeta afterFailedMeta={};
  assert(readSavedWorldMeta(afterFailedMeta)&&afterFailedMeta.px==expectedMetaX);
  assert(regionstore::dirtyRegionCount("/w0")==overlaysBeforeFailure);
  // Simulate reset after old meta -> backup and before temp -> primary.
  SavedWorldMeta recoveredMeta=committedMeta;recoveredMeta.px=21.25f;
  files["/w0/meta.tmp"].assign((uint8_t*)&recoveredMeta,(uint8_t*)&recoveredMeta+sizeof(recoveredMeta));
  assert(platformRename("/w0/meta.bin","/w0/meta.bak"));
  SavedWorldMeta recoveryRead={};
  assert(readSavedWorldMeta(recoveryRead)&&recoveryRead.px==recoveredMeta.px);
  assert(platformExists("/w0/meta.bin")&&!platformExists("/w0/meta.tmp")&&!platformExists("/w0/meta.bak"));
  // Quit-save must return the voxel pool and both plane-lane allocations before
  // the metadata UI checkpoint, while ordinary save above retained the pool.
  assert(preparePlaneLanes(8));
  poolReleasedBeforeMetaCommit=false;saveCommitObserver=observePoolReleasedBeforeMetaCommit;
  assert(saveFullWorldStateToFlash(true));
  saveCommitObserver=nullptr;
  assert(saveUiSawYellow == (!MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN && !MINESPCLONE_DIAG_QUIET_COMPACTION_LCD));
  assert(regionstore::dirtyRegionCount("/w0")==0);
  assert(poolReleasedBeforeMetaCommit&&!subchunk_pool&&active_pool_slots==0&&allocated_pool_capacity==0);
  assert(continueSavedWorld()); // The durable world can be reconstructed after quit-time release.
  puts("Quit save: voxel pool and renderer lanes released before position commit; reload passed");
  puts("Save checkpoint: metadata committed before interruptible compaction; early stop preserves pending overlays");
  puts("Metadata temp/backup recovery passed");
  cfg.world_h=32;cfg.cols_xz=5;cfg.base_ground=6;cfg.water_level=3;cfg.world_preset=0;
  stream_offset_x=8;stream_offset_z=-104;ring_origin_cx=ring_origin_cz=0;assert(resetPoolAndGrid());
  player.x=fromBits(0x41bf1a7d);player.y=fromBits(0x41100000);player.z=fromBits(0x41b96b9f);player.yaw=fromBits(0xc1b2311c);player.pitch=fromBits(0x3cac0918);
  update3DChunkStreaming(active_cols_xz*active_cols_xz*active_sub_y);
  cfg.interlaced_lcd=true;
  uint32_t reference=0;
  bench_active=true; bench_warmup=false;
  for(int mode=0;mode<3;++mode){renderer_mode=mode;vertical_sweep=mode==1;for(int width: {4,8,16,32}){if(mode!=2&&width!=4)continue;plane_width=width;if(mode==2)assert(preparePlaneLanes(width));memset(framebuffer,0,sizeof(framebuffer));lcd_interlace_phase=0;engineRenderViewport();engineRenderViewport();uint32_t h=checksum();printf("mode=%d width=%d checksum=%08x\n",mode,width,h);assert(h!=0);if(mode==0)reference=h;if(mode==2)assert(h==reference);}}
  releasePlaneLanes();
  cfg.max_pool_slots=0;cfg.cols_xz=MAX_COLS_XZ;cfg.world_h=32;
  assert(resetPoolAndGrid());assert(active_pool_slots==MAX_POOL_SLOTS);
  for(int i=0;i<active_pool_slots;++i)assert(poolTake()==i);
  assert(poolTake()==INVALID_SLOT && poolFreeCount()==0);
  for(int i=active_pool_slots-1;i>=0;--i)poolRelease((PoolSlot)i);
  assert(poolFreeCount()==active_pool_slots);
  poolRelease(0);assert(poolFreeCount()==active_pool_slots);
  // Exercise a large window with actual terrain and all true-pitch renderers.
  player.x=active_world_w*0.5f+0.5f;player.z=active_world_d*0.5f+0.5f;player.y=9;
  update3DChunkStreaming(active_cols_xz*active_cols_xz*active_sub_y);
  int usedSlots=active_pool_slots-poolFreeCount();
  printf("Auto pool=%d used=%d grid=%dx%d slotBytes=%zu\n",active_pool_slots,usedSlots,active_world_w,active_world_d,sizeof(PoolSlot));
  if(MAX_POOL_SLOTS>255)assert(usedSlots>255);
  renderer_mode=0;vertical_sweep=false;lcd_interlace_phase=0;memset(framebuffer,0,sizeof(framebuffer));engineRenderViewport();engineRenderViewport();reference=checksum();
  for(int width:{4,8,16,32}) {renderer_mode=2;plane_width=width;assert(preparePlaneLanes(width));lcd_interlace_phase=0;memset(framebuffer,0,sizeof(framebuffer));engineRenderViewport();engineRenderViewport();printf("wide plane %d %08x vs %08x\n",width,checksum(),reference);assert(checksum()==reference);}
  releasePlaneLanes();free(subchunk_pool);subchunk_pool=nullptr;allocated_pool_capacity=0;
  testHeap=EMERGENCY_FREE_HEAP_BYTES+4096+sizeof(SubChunk)*40;
  assert(resetPoolAndGrid());assert(active_pool_slots==40 && poolFreeCount()==40);
  free(subchunk_pool);subchunk_pool=nullptr;allocated_pool_capacity=0;
  testHeap=EMERGENCY_FREE_HEAP_BYTES;
  // Failed first allocation must report failure and must not erase a saved slot.
  files["/w0/meta.bin"].assign(4,0x5a);
  assert(!resetPoolAndGrid());
  assert(!subchunk_pool && active_pool_slots==0 && poolTake()==INVALID_SLOT);
  assert(platformExists("/w0/meta.bin"));
  // New World must not delete an existing save when the pool cannot be allocated.
  assert(!initNewWorld());
  assert(platformExists("/w0/meta.bin"));
  files.clear();
  puts("Adaptive budget, allocation-failure rollback and insufficient-heap checks passed");return 0;
}

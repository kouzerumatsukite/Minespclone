// Native adapter and smoke test; no Arduino libraries required.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <chrono>
#include <cassert>
#define ENGINE_IRAM
#define ENGINE_FLASH
#define PLATFORM_SEEK_CUR 1
static std::map<std::string,std::vector<uint8_t>> files;
struct PlatformFile {
  std::vector<uint8_t>* data=nullptr;
  size_t pos=0;
  explicit operator bool() const {return data!=nullptr;}
  size_t size() const {return data?data->size():0;}
  size_t read(uint8_t* p,size_t n) {if(!data||pos>size())return 0; if(n>size()-pos)n=size()-pos;memcpy(p,data->data()+pos,n);pos+=n;return n;}
  size_t write(const uint8_t* p,size_t n) {if(!data)return 0;if(pos+n>size())data->resize(pos+n);memcpy(data->data()+pos,p,n);pos+=n;return n;}
  bool seek(size_t n,int) {if(!data||pos+n>size())return false;pos+=n;return true;}
  void close(){data=nullptr;}
};
static PlatformFile platformOpen(const char* path,const char* mode){PlatformFile f;if(mode[0]=='w'){files[path].clear();f.data=&files[path];}else{auto it=files.find(path);if(it!=files.end())f.data=&it->second;}return f;}
static bool platformExists(const char* p){if(files.count(p))return true;std::string prefix=std::string(p)+"/";for(auto& e:files)if(e.first.compare(0,prefix.size(),prefix)==0)return true;return false;}
static void platformMkdir(const char*){}
static void platformRemoveDirectory(const char* p){std::string prefix=std::string(p)+"/";for(auto i=files.begin();i!=files.end();)if(i->first.compare(0,prefix.size(),prefix)==0)i=files.erase(i);else ++i;}
static uint32_t testHeap=1000000;
static uint32_t platformFreeHeap(){return testHeap;}
static uint32_t platformMicros(){return (uint32_t)std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}
static void platformYield(){}
static uint32_t platformReadWord(const uint32_t* p){return *p;}
#define platformLog(...) std::printf(__VA_ARGS__)
static uint16_t framebuffer[128*112];
static void platformBeginPixels(){}
static void platformEndPixels(){}
static void platformPixels(int x,int y,int w,int h,uint16_t* p){assert(x>=0&&y>=0&&x+w<=128&&y+h<=112);for(int j=0;j<h;++j)memcpy(framebuffer+(y+j)*128+x,p+j*w,w*2);}
#include "main/engine.h"
static void saveConfig(){}
static uint32_t checksum(){uint32_t h=2166136261u;for(auto v:framebuffer){h=(h^uint8_t(v))*16777619u;h=(h^uint8_t(v>>8))*16777619u;}return h;}
static float fromBits(uint32_t u){float f;memcpy(&f,&u,4);return f;}
int main(){
  setDefaultConfig();initTexturesAndPalette();fs_ready=true;initNewWorld();assert(saved_world_exists);assert(continueSavedWorld());
  cfg.world_h=32;cfg.cols_xz=5;cfg.base_ground=6;cfg.water_level=3;cfg.world_preset=0;
  stream_offset_x=8;stream_offset_z=-104;ring_origin_cx=ring_origin_cz=0;resetPoolAndGrid();
  player.x=fromBits(0x41bf1a7d);player.y=fromBits(0x41100000);player.z=fromBits(0x41b96b9f);player.yaw=fromBits(0xc1b2311c);player.pitch=fromBits(0x3cac0918);
  update3DChunkStreaming(active_cols_xz*active_cols_xz*active_sub_y);
  cfg.interlaced_lcd=true;
  uint32_t reference=0;
  bench_active=true; bench_warmup=false;
  for(int mode=0;mode<3;++mode){renderer_mode=mode;vertical_sweep=mode==1;for(int width: {4,8,16,32}){if(mode!=2&&width!=4)continue;plane_width=width;if(mode==2)assert(preparePlaneLanes(width));memset(framebuffer,0,sizeof(framebuffer));lcd_interlace_phase=0;engineRenderViewport();engineRenderViewport();uint32_t h=checksum();printf("mode=%d width=%d checksum=%08x\n",mode,width,h);assert(h!=0);if(mode==0)reference=h;if(mode==2)assert(h==reference);}}
  releasePlaneLanes();
  cfg.max_pool_slots=0;cfg.cols_xz=MAX_COLS_XZ;cfg.world_h=32;
  resetPoolAndGrid();assert(active_pool_slots==MAX_POOL_SLOTS);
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
  resetPoolAndGrid();assert(active_pool_slots==40 && poolFreeCount()==40);
  free(subchunk_pool);subchunk_pool=nullptr;allocated_pool_capacity=0;
  testHeap=EMERGENCY_FREE_HEAP_BYTES;resetPoolAndGrid();assert(active_pool_slots==0 && poolTake()==INVALID_SLOT);
  puts("Adaptive budget and insufficient heap checks passed");return 0;
}

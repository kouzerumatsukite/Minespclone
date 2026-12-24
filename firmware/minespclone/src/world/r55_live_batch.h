#pragma once
// Opt-in research path, no persistent data cache. Included after storage and
// world_ignore_stored_regions. The two buffers live only in this streaming tick.
#include "region_batch.h"
struct R55LiveRecord {
  int cx, sy, cz;
  regionstore::ScanInfo info;
  int8_t status;
  uint8_t raw[256];
};
struct R55LiveStats {
  uint32_t attempts, successes, used, fallback, discarded, read_us;
};
static bool r55_live_batch_enabled=false;
static R55LiveStats r55_live_stats={};

struct R55LivePair {
  R55LiveRecord* records=nullptr;
  int32_t ox=0,oz=0;
  uint8_t slot=0;
  ~R55LivePair(){clear();}
  R55LivePair()=default;
  R55LivePair(const R55LivePair&)=delete;
  R55LivePair& operator=(const R55LivePair&)=delete;
  void clear(){
    if(!records)return;
    for(unsigned i=0;i<2;i++)if(records[i].status>=0)++r55_live_stats.discarded;
    free(records);records=nullptr;
  }
  static bool allowed(){
    if(!r55_live_batch_enabled||!fs_ready||world_ignore_stored_regions||cfg.world_slot>=6)return false;
#ifdef MINESPCLONE_TEST_HOOKS
    if(g_test_read_hook)return false;
#endif
#if MINESPCLONE_GEN_JOBS
    if(world_gen_async_now)return false;
#endif
    // Keep the ordinary soft-low heap floor plus room for the two decoded
    // buffers and the allocator/file handle overhead. Never prefetch if a
    // worst-case pair might force an eviction.
    return worldFreeHeap()>=EMERGENCY_FREE_HEAP_BYTES+sizeof(R55LiveRecord)*2+1024U &&
           poolFreeCount()>=RESERVED_EDIT_SLOTS+4;
  }
  bool prepare(int ax,int ay,int az,int bx,int by,int bz){
    clear();
    if(!allowed()||ay<0||by<0||ay>=active_sub_y||by>=active_sub_y||
       (cfg.world_slot<3&&(ay>=4||by>=4)))return false;
    const int32_t gx=(stream_offset_x>>3),gz=(stream_offset_z>>3);
    if(worldRegionCoord(gx+ax)!=worldRegionCoord(gx+bx)||
       worldRegionCoord(gz+az)!=worldRegionCoord(gz+bz)||(ay>>2)!=(by>>2))return false;
    uint8_t keys[]={uint8_t(regionstore::key(gx+ax,ay,gz+az)),uint8_t(regionstore::key(gx+bx,by,gz+bz))};
    if(keys[0]==keys[1])return false;
    records=static_cast<R55LiveRecord*>(malloc(2*sizeof(R55LiveRecord)));
    if(!records)return false;
    new(records) R55LiveRecord{}; new(records+1) R55LiveRecord{};
    records[0].cx=ax;records[0].sy=ay;records[0].cz=az;
    records[1].cx=bx;records[1].sy=by;records[1].cz=bz;
    records[0].status=records[1].status=-1;
    ox=stream_offset_x;oz=stream_offset_z;slot=cfg.world_slot;
    char path[64];regionstore::path(path,sizeof(path),slot,gx+ax,gz+az,ay);
    ++r55_live_stats.attempts;
    const uint32_t start=platformMicros();
    bool ok=regionstore::batchprobe::read(path,keys,2,[&](uint8_t key,int status,const uint8_t* raw,regionstore::ScanInfo info){
      const unsigned i=key==keys[0]?0:1;
      if(key!=keys[i]||records[i].status>=0)return false;
      records[i].status=status;records[i].info=info;
      if(raw)memcpy(records[i].raw,raw,256);
      return true;
    });
    r55_live_stats.read_us+=platformMicros()-start;
    if(!ok||records[0].status<0||records[1].status<0){
      ++r55_live_stats.fallback;clear();return false;
    }
    ++r55_live_stats.successes;return true;
  }
  R55LiveRecord* take(int cx,int sy,int cz){
    if(!records)return nullptr;
    if(ox!=stream_offset_x||oz!=stream_offset_z||slot!=cfg.world_slot){clear();return nullptr;}
    for(unsigned i=0;i<2;i++)if(records[i].status>=0&&records[i].cx==cx&&records[i].sy==sy&&records[i].cz==cz)
      return &records[i];
    clear();return nullptr;
  }
};

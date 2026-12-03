#pragma once
// World persistence; included after engine state and voxel helpers.
#include "region.h"
#include "save_map.h"


static void getMetaFilePath(char *out, size_t out_sz, uint8_t slot) {
  snprintf(out, out_sz, "/w%u/meta.bin", slot);
}

static void refreshSavedWorldFlag() {
  if (!fs_ready) { saved_world_exists = false; return; }
  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  saved_world_exists = platformExists(path);
}

static bool saveColumnIfDirty(int cx, int cz) {
  ChunkColumn &col = getRingColumn(cx, cz);
  if (!col.dirty) return true;
  if (!fs_ready) return false;
  char dir[16], path[64]; snprintf(dir,sizeof(dir),"/w%u",cfg.world_slot);
  if (!platformExists(dir)) platformMkdir(dir);
  int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
  regionstore::path(path,sizeof(path),cfg.world_slot,gx,gz);
  for(int sy=0;sy<active_sub_y;++sy) if(col.dirty&(1U<<sy)) {
    const uint8_t* raw=(col.nonempty_mask&(1U<<sy))?subchunk_pool[col.slot_idx[sy]].voxels:nullptr;
    if(!regionstore::append(path,regionstore::key(gx,sy,gz),raw)) {platformLog("Region save failed\n");return false;}
    col.dirty &= ~(1U<<sy);
    platformYield();
  }
  return true;
}

static SaveMapLayout save_progress_layout = {};
static uint8_t save_progress_map[SAVE_MAP_BYTES];
static unsigned save_progress_overall = 0;
static constexpr uint16_t SAVE_UI_RED = 0xF800;
static constexpr uint16_t SAVE_UI_GREEN = 0x07E0;

struct SaveDiscoveryContext {
  bool any;
  int32_t minX,minZ,maxX,maxZ;
  uint32_t files;
};
static void saveDiscoveryVisitor(const char* p,void* context){
  SaveDiscoveryContext& d=*(SaveDiscoveryContext*)context;
  ++d.files;
  int32_t x,z;bool dirty;
  if(regionstore::parseRegionPath(p,x,z,dirty)&&dirty){
    if(!d.any){d.minX=d.maxX=x;d.minZ=d.maxZ=z;d.any=true;}
    else {if(x<d.minX)d.minX=x;if(x>d.maxX)d.maxX=x;if(z<d.minZ)d.minZ=z;if(z>d.maxZ)d.maxZ=z;}
  }
}

static void saveProgressDraw(const char* label,unsigned percent,uint16_t color){
  if(percent>100)percent=100;
  save_progress_overall=percent;
  platformSaveUiDraw(label,percent,color,save_progress_map,save_progress_layout.side);
}

struct SaveMapBuildContext { uint32_t total,processed; };
static void saveMapBuildVisitor(const char* p,void* context){
  int32_t rx,rz;bool dirty;
  if(regionstore::parseRegionPath(p,rx,rz,dirty)){
    int8_t states[64];
    regionstore::mapFileStatuses(p,dirty,states);
    // A region contains 4x4 horizontal chunk columns and four vertical
    // subchunks per column. Fold vertical records into their XZ map cell.
    for(unsigned lz=0;lz<4;++lz)for(unsigned lx=0;lx<4;++lx){
      const unsigned column=lz*4U+lx;
      bool found=false;
      for(unsigned sy=0;sy<4;++sy)if(states[column*4U+sy]==1)found=true;
      const int32_t gx=rx*4+(int32_t)lx,gz=rz*4+(int32_t)lz;
      // Existing compacted snapshots are historical (black). Only pending
      // overlays are orange; RAM dirtiness is painted separately in red.
      if(found&&dirty)saveMapPaintChunkColumn(save_progress_map,save_progress_layout,gx,gz,SAVE_MAP_ORANGE);
    }
  }
  SaveMapBuildContext* progress=(SaveMapBuildContext*)context;
  if(progress){
    ++progress->processed;
    const unsigned percent=progress->total?
      (unsigned)((uint64_t(progress->processed)*100U)/progress->total):100U;
    char label[32];snprintf(label,sizeof(label),"Preparing save...%u%%",percent);
    saveProgressDraw(label,percent,SAVE_UI_RED);
  }
  platformYield();
}

// Refresh only the progress text/bar when the map lifecycle is being updated
// incrementally by the compaction callback.
static void saveProgressRefresh(unsigned overall,bool redrawMap=true){
  if(overall>100)overall=100;
  char label[32];snprintf(label,sizeof(label),"Saving world... %u%%",overall);
  save_progress_overall=overall;
  if(!redrawMap){
    platformSaveUiProgress(label,overall,SAVE_UI_GREEN,save_progress_layout.side);
    return;
  }
  saveMapClear(save_progress_map);
  char dir[16];snprintf(dir,sizeof(dir),"/w%u",cfg.world_slot);
  platformVisitRegionFiles(dir,saveMapBuildVisitor,nullptr);
  // RAM-resident edits are red and remain visible over other stages when map
  // aggregation causes multiple chunk columns to share a pixel.
  for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
    const ChunkColumn& col=getRingColumn(cx,cz);if(!col.dirty)continue;
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    saveMapPaintChunkColumn(save_progress_map,save_progress_layout,gx,gz,SAVE_MAP_RED);
  }
  platformSaveUiDraw(label,overall,SAVE_UI_GREEN,save_progress_map,save_progress_layout.side);
}
static void saveMapPaintRegionRecords(const char* path,bool dirtyFile,int32_t rx,int32_t rz,uint8_t color){
  int8_t states[64];
  regionstore::mapFileStatuses(path,dirtyFile,states);
  for(unsigned lz=0;lz<4;++lz)for(unsigned lx=0;lx<4;++lx){
    const unsigned column=lz*4U+lx;
    bool found=false;
    for(unsigned sy=0;sy<4;++sy)if(states[column*4U+sy]==1){found=true;break;}
    if(found)saveMapPaintChunkColumn(save_progress_map,save_progress_layout,
                                     rx*4+(int32_t)lx,rz*4+(int32_t)lz,color);
  }
}
static void saveCompactionProgress(unsigned done,unsigned total,unsigned current,unsigned currentTotal,
                                   int32_t rx,int32_t rz){
  const uint64_t fraction= currentTotal ? (uint64_t(current)*1000U)/currentTotal : 0U;
  const uint64_t units=uint64_t(done)*1000U+fraction;
  const unsigned overall=50U+(total?(unsigned)((units*49U)/(uint64_t(total)*1000U)):49U);
  char base[64],dirty[64];
  regionstore::path(base,sizeof(base),cfg.world_slot,rx*4,rz*4);
  regionstore::variant(dirty,base,"_dirty.r55");
  if(currentTotal){
    // This region is actively being compacted: orange -> yellow.
    saveMapPaintRegionRecords(dirty,true,rx,rz,SAVE_MAP_YELLOW);
  }else{
    // The compact transaction committed and removed its overlay: yellow -> green.
    saveMapPaintRegionRecords(base,false,rx,rz,SAVE_MAP_GREEN);
  }
  char label[32];snprintf(label,sizeof(label),"Saving world... %u%%",overall);
  save_progress_overall=overall;
  // Redraw the active region's yellow/green transition and the matching bar.
  platformSaveUiDraw(label,overall,SAVE_UI_GREEN,save_progress_map,save_progress_layout.side);
  platformYield();
}

static bool saveFullWorldStateToFlash() {
  if (!fs_ready) return false;

  char dir_path[16];snprintf(dir_path,sizeof(dir_path),"/w%u",cfg.world_slot);
  platformSaveUiReset();
  // Show feedback before even enumerating LittleFS. A temporary one-region
  // map is replaced once the discovery pass has established the true bounds.
  const int32_t playerChunkX=(stream_offset_x>>3)+(int32_t)(player.x/8.0f);
  const int32_t playerChunkZ=(stream_offset_z>>3)+(int32_t)(player.z/8.0f);
  const int32_t playerRegionX=regionstore::regionCoord(playerChunkX);
  const int32_t playerRegionZ=regionstore::regionCoord(playerChunkZ);
  save_progress_layout=saveMapLayout(playerRegionX,playerRegionZ,playerRegionX,playerRegionZ);
  saveMapClear(save_progress_map);
  saveProgressDraw("Preparing save...0%",0,SAVE_UI_RED);

  // Lightweight filename-only pass: count every candidate and find the dirty
  // region bounds. The next pass reads each file's map state exactly once.
  SaveDiscoveryContext discovery={false,0,0,0,0,0};
  platformVisitRegionFiles(dir_path,saveDiscoveryVisitor,&discovery);
  unsigned dirtyColumns=0;
  for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
    const ChunkColumn& col=getRingColumn(cx,cz);if(!col.dirty)continue;++dirtyColumns;
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    const int32_t rx=regionstore::regionCoord(gx),rz=regionstore::regionCoord(gz);
    if(!discovery.any){discovery.minX=discovery.maxX=rx;discovery.minZ=discovery.maxZ=rz;discovery.any=true;}
    else {if(rx<discovery.minX)discovery.minX=rx;if(rx>discovery.maxX)discovery.maxX=rx;if(rz<discovery.minZ)discovery.minZ=rz;if(rz>discovery.maxZ)discovery.maxZ=rz;}
  }
  if(!discovery.any){
    discovery.minX=discovery.maxX=playerRegionX;
    discovery.minZ=discovery.maxZ=playerRegionZ;
  }
  save_progress_layout=saveMapLayout(discovery.minX,discovery.minZ,discovery.maxX,discovery.maxZ);
  saveMapClear(save_progress_map);
  // Resident edits appear red immediately; discovered dirty overlays appear
  // orange as the detailed scan reaches those files.
  for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
    const ChunkColumn& col=getRingColumn(cx,cz);if(!col.dirty)continue;
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    saveMapPaintChunkColumn(save_progress_map,save_progress_layout,gx,gz,SAVE_MAP_RED);
  }
  saveProgressDraw("Preparing save...0%",0,SAVE_UI_RED);

  // Detailed scan: progressively populate orange overlay cells over the black
  // historical-snapshot background and advance the red preparation bar.
  SaveMapBuildContext build={discovery.files,0};
  platformVisitRegionFiles(dir_path,saveMapBuildVisitor,&build);
  if(!discovery.files)saveProgressDraw("Preparing save...100%",100,SAVE_UI_RED);

  // Saving phase starts only after discovery is complete. Flush resident dirty
  // columns nearest the player first, changing their map cells red -> orange.
  bool visited[MAX_COLS_XZ][MAX_COLS_XZ]={};
  const float playerCx=player.x/8.0f,playerCz=player.z/8.0f;
  for(unsigned n=0;n<dirtyColumns;++n){
    int bestX=-1,bestZ=-1;float bestDist=1.0e30f;
    for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
      if(visited[cz][cx]||!getRingColumn(cx,cz).dirty)continue;
      const float dx=cx-playerCx,dz=cz-playerCz,d=dx*dx+dz*dz;
      if(bestX<0||d<bestDist){bestX=cx;bestZ=cz;bestDist=d;}
    }
    if(bestX<0)break;
    visited[bestZ][bestX]=true;
    if(!saveColumnIfDirty(bestX,bestZ)){
      platformSaveUiDraw("SAVE FAILED - RETRY",save_progress_overall,SAVE_UI_RED,save_progress_map,save_progress_layout.side);
      return false;
    }
    const int32_t gx=(stream_offset_x>>3)+bestX,gz=(stream_offset_z>>3)+bestZ;
    saveMapPaintChunkColumn(save_progress_map,save_progress_layout,gx,gz,SAVE_MAP_ORANGE);
    const unsigned overall=dirtyColumns?(unsigned)((uint64_t(n+1)*50U)/dirtyColumns):50U;
    char label[32];snprintf(label,sizeof(label),"Saving world... %u%%",overall);
    saveProgressDraw(label,overall,SAVE_UI_GREEN);
    platformYield();
  }

  if (!platformExists(dir_path)) platformMkdir(dir_path);
  // Rebuild once after all RAM columns have been flushed. This clears their
  // red state and exposes the orange overlay state before compaction begins.
  saveProgressRefresh(50,true);
  const uint32_t dirtyRegions=regionstore::dirtyRegionCount(dir_path);
  if(!dirtyRegions)saveProgressRefresh(99,false);
  if(!regionstore::compactWorld(dir_path,playerRegionX,playerRegionZ,saveCompactionProgress)){
    platformSaveUiDraw("SAVE FAILED - RETRY",save_progress_overall,SAVE_UI_RED,save_progress_map,save_progress_layout.side);
    return false;
  }

  SavedWorldMeta meta={};
  meta.magic=WORLD_MAGIC;meta.terrain_preset=cfg.world_preset;
  meta.seed=worldSeed;meta.generator=generatorVersion;
  meta.world_h=cfg.world_h;meta.cols_xz=cfg.cols_xz;
  meta.base_ground=cfg.base_ground;meta.water_level=cfg.water_level;
  meta.stream_offset_x=stream_offset_x;meta.stream_offset_z=stream_offset_z;
  meta.px=player.x;meta.py=player.y;meta.pz=player.z;
  meta.yaw=player.yaw;meta.pitch=player.pitch;
  char path[32];getMetaFilePath(path,sizeof(path),cfg.world_slot);
  PlatformFile f=platformOpen(path,"w");
  if(f){
    bool ok=f.write((const uint8_t*)&meta,sizeof(meta))==sizeof(meta);
    if(!platformFinishWrite(f)||!ok){
      platformSaveUiDraw("SAVE FAILED - RETRY",save_progress_overall,SAVE_UI_RED,save_progress_map,save_progress_layout.side);
      return false;
    }
    saved_world_exists=true;
    saveProgressRefresh(100,false);
    return true;
  }
  platformSaveUiDraw("SAVE FAILED - RETRY",save_progress_overall,SAVE_UI_RED,save_progress_map,save_progress_layout.side);
  return false;
}

static void deleteSavedWorldSlot(uint8_t slot) {
  if (!fs_ready) return;
  char dir_path[16];
  snprintf(dir_path, sizeof(dir_path), "/w%u", slot);
  if (!platformExists(dir_path)) return;

  regionstore::invalidateCache();
  platformRemoveDirectory(dir_path);
  saved_world_exists = false;
}

static bool readSavedWorldMeta(SavedWorldMeta &meta) {
  if (!fs_ready) return false;
  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  if (!platformExists(path)) return false;

  PlatformFile f = platformOpen(path, "r");
  if (!f) return false;
  const size_t legacySize=offsetof(SavedWorldMeta,seed),size=f.size();
  bool readOK=(size==legacySize||size==sizeof(meta)) && f.read((uint8_t *)&meta,size)==size;
  f.close();
  if(!readOK)return false;
  if(size==legacySize){if(meta.magic!=LEGACY_WORLD_MAGIC)return false;meta.seed=0;meta.generator=0;}
  else if(meta.magic!=WORLD_MAGIC||meta.generator>CURRENT_GENERATOR)return false;
  if (meta.cols_xz < 4 || meta.cols_xz > MAX_COLS_XZ ||
      meta.world_h!=32 || !validPresetVersion(meta.terrain_preset,meta.generator) || meta.base_ground<3 || meta.base_ground>26 || meta.water_level>27) return false;

  return true;
}

// Return the region scan status unchanged: error, absent, or stored record.
static int readStoredSubchunk(int cx, int sy, int cz, uint8_t* raw) {
  int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
  char path[64]; regionstore::path(path,sizeof(path),cfg.world_slot,gx,gz);
  return regionstore::scan(path,regionstore::key(gx,sy,gz),raw);
}

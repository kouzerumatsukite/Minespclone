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
static uint8_t save_progress_map[(SAVE_MAP_MAX * SAVE_MAP_MAX) / 4];
static unsigned save_progress_overall = 0;
static unsigned save_progress_bar = 0;

struct SaveBoundsContext {bool any;int32_t minX,minZ,maxX,maxZ;};
static void saveBoundsVisitor(const char* p,void* context){
  SaveBoundsContext& b=*(SaveBoundsContext*)context;int32_t x,z;bool dirty;
  if(!regionstore::parseRegionPath(p,x,z,dirty)||!dirty)return;
  if(!b.any){b.minX=b.maxX=x;b.minZ=b.maxZ=z;b.any=true;}
  else {if(x<b.minX)b.minX=x;if(x>b.maxX)b.maxX=x;if(z<b.minZ)b.minZ=z;if(z>b.maxZ)b.maxZ=z;}
}
static void saveMapBuildVisitor(const char* p,void*){
  int32_t rx,rz;bool dirty;if(!regionstore::parseRegionPath(p,rx,rz,dirty))return;
  // A region contains 4x4 horizontal chunk columns and four vertical
  // subchunks per column. Fold vertical records into their XZ map cell.
  for(unsigned lz=0;lz<4;++lz)for(unsigned lx=0;lx<4;++lx){
    const unsigned column= lz*4U+lx;
    for(unsigned sy=0;sy<4;++sy){
      const unsigned key=column*4U+sy;
      const int state=regionstore::mapRecordStatus(p,key,dirty);
      if(state==1){
        const int32_t gx=rx*4+(int32_t)lx,gz=rz*4+(int32_t)lz;
        saveMapPaintChunkColumn(save_progress_map,save_progress_layout,gx,gz,
                                dirty?SAVE_MAP_YELLOW:SAVE_MAP_GREEN);
      }else if(state<0){
        const int32_t gx=rx*4+(int32_t)lx,gz=rz*4+(int32_t)lz;
        saveMapPaintChunkColumn(save_progress_map,save_progress_layout,gx,gz,SAVE_MAP_RED);
      }
      platformYield();
    }
  }
}
static void saveProgressRefresh(unsigned overall,unsigned bar,bool redrawMap=true){
  if(overall>100)overall=100;
  if(bar>100)bar=100;
  save_progress_overall=overall;save_progress_bar=bar;
  char label[32];snprintf(label,sizeof(label),"Saving world... %u",overall);
  size_t labelLen=strlen(label);if(labelLen+1<sizeof(label)){label[labelLen]='%';label[labelLen+1]=0;}
  if(!redrawMap){platformSaveUiProgress(label,bar,save_progress_layout.side);return;}
  saveMapClear(save_progress_map);
  char dir[16];snprintf(dir,sizeof(dir),"/w%u",cfg.world_slot);
  platformVisitRegionFiles(dir,saveMapBuildVisitor,nullptr);
  // RAM-resident edits are red; pending overlays have higher pixel priority.
  for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
    const ChunkColumn& col=getRingColumn(cx,cz);if(!col.dirty)continue;
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    saveMapPaintChunkColumn(save_progress_map,save_progress_layout,gx,gz,SAVE_MAP_RED);
  }
  platformSaveUiDraw(label,bar,save_progress_map,save_progress_layout.side);
}
static void saveCompactionProgress(unsigned done,unsigned total,unsigned current,unsigned currentTotal){
  const unsigned bar=total?(unsigned)((uint64_t(done)*100U)/total):100U;
  const uint64_t fraction= currentTotal ? (uint64_t(current)*1000U)/currentTotal : 0U;
  const uint64_t units=uint64_t(done)*1000U+fraction;
  const unsigned overall=50U+(total?(unsigned)((units*49U)/(uint64_t(total)*1000U)):49U);
  const bool regionDone=currentTotal==0;
  saveProgressRefresh(overall,bar,regionDone&&((done%3U)==0U||done==total));
  platformYield();
}

static bool saveFullWorldStateToFlash() {
  if (!fs_ready) return false;

  // Determine the complete affected-region bounds before changing any files.
  SaveBoundsContext bounds={false,0,0,0,0};
  char dir_path[16];snprintf(dir_path,sizeof(dir_path),"/w%u",cfg.world_slot);
  platformVisitRegionFiles(dir_path,saveBoundsVisitor,&bounds);
  unsigned dirtyColumns=0;
  for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
    const ChunkColumn& col=getRingColumn(cx,cz);if(!col.dirty)continue;++dirtyColumns;
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    const int32_t rx=regionstore::regionCoord(gx),rz=regionstore::regionCoord(gz);
    if(!bounds.any){bounds.minX=bounds.maxX=rx;bounds.minZ=bounds.maxZ=rz;bounds.any=true;}
    else {if(rx<bounds.minX)bounds.minX=rx;if(rx>bounds.maxX)bounds.maxX=rx;if(rz<bounds.minZ)bounds.minZ=rz;if(rz>bounds.maxZ)bounds.maxZ=rz;}
  }
  if(!bounds.any){
    const int32_t gx=(stream_offset_x>>3)+(int32_t)(player.x/8.0f);
    const int32_t gz=(stream_offset_z>>3)+(int32_t)(player.z/8.0f);
    bounds.minX=bounds.maxX=regionstore::regionCoord(gx);
    bounds.minZ=bounds.maxZ=regionstore::regionCoord(gz);bounds.any=true;
  }
  save_progress_layout=saveMapLayout(bounds.minX,bounds.minZ,bounds.maxX,bounds.maxZ);
  platformSaveUiReset();
  saveProgressRefresh(0,0);

  // Flush resident dirty columns nearest the player first. This turns red
  // regions yellow progressively instead of making the display appear idle.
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
      saveProgressRefresh(save_progress_overall,save_progress_bar);
      platformSaveUiDraw("SAVE FAILED - RETRY",save_progress_bar,save_progress_map,save_progress_layout.side);
      return false;
    }
    const unsigned done=n+1;
    saveProgressRefresh(dirtyColumns?(unsigned)((uint64_t(done)*50U)/dirtyColumns):50U,0,
                        (done%3U)==0U||done==dirtyColumns);
    platformYield();
  }

  if (!platformExists(dir_path)) platformMkdir(dir_path);
  if(!dirtyColumns)saveProgressRefresh(50,0);
  const int32_t playerChunkX=(stream_offset_x>>3)+(int32_t)(player.x/8.0f);
  const int32_t playerChunkZ=(stream_offset_z>>3)+(int32_t)(player.z/8.0f);
  const int32_t playerRegionX=regionstore::regionCoord(playerChunkX);
  const int32_t playerRegionZ=regionstore::regionCoord(playerChunkZ);
  const uint32_t dirtyRegions=regionstore::dirtyRegionCount(dir_path);
  if(!dirtyRegions)saveProgressRefresh(99,100);
  if(!regionstore::compactWorld(dir_path,playerRegionX,playerRegionZ,saveCompactionProgress)){
    platformSaveUiDraw("SAVE FAILED - RETRY",save_progress_bar,save_progress_map,save_progress_layout.side);
    return false;
  }

  SavedWorldMeta meta={};
  meta.magic           = WORLD_MAGIC;
  meta.terrain_preset = cfg.world_preset;
  meta.seed=worldSeed;meta.generator=generatorVersion;
  meta.world_h         = cfg.world_h;
  meta.cols_xz         = cfg.cols_xz;
  meta.base_ground     = cfg.base_ground;
  meta.water_level     = cfg.water_level;
  meta.stream_offset_x = stream_offset_x;
  meta.stream_offset_z = stream_offset_z;
  meta.px              = player.x;
  meta.py              = player.y;
  meta.pz              = player.z;
  meta.yaw             = player.yaw;
  meta.pitch           = player.pitch;

  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  PlatformFile f = platformOpen(path, "w");
  if (f) {
    bool ok=f.write((const uint8_t *)&meta, sizeof(meta))==sizeof(meta);
    if(!platformFinishWrite(f)||!ok){
      platformSaveUiDraw("SAVE FAILED - RETRY",save_progress_bar,save_progress_map,save_progress_layout.side);
      return false;
    }
    saved_world_exists = true;
    saveProgressRefresh(100,100);
    return true;
  }
  platformSaveUiDraw("SAVE FAILED - RETRY",save_progress_bar,save_progress_map,save_progress_layout.side);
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

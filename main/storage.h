#pragma once
// World persistence; included after engine state and voxel helpers.
#include "region.h"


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
  }
  return true;
}

static bool saveFullWorldStateToFlash() {
  if (!fs_ready) return false;
  for (int cz = 0; cz < active_cols_xz; cz++) {
    for (int cx = 0; cx < active_cols_xz; cx++) {
      if(!saveColumnIfDirty(cx, cz)) return false;
    }
  }

  char dir_path[16];
  snprintf(dir_path, sizeof(dir_path), "/w%u", cfg.world_slot);
  if (!platformExists(dir_path)) platformMkdir(dir_path);

  if(!regionstore::compactWorld(dir_path)) return false;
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
    if(!platformFinishWrite(f)||!ok)return false;
    saved_world_exists = true;
    return true;
  }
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

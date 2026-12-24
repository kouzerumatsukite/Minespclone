#pragma once
// Part of world.h (Refactor v2 Phase 4): voxel get/set, residency queries, region log, unload. Included only from world.h, in order.
// Snapshot only the resident geometry that the LCD renderers can see.
// UNLOADED subchunks continue to render as air for compatibility; callers that
// need to distinguish unknown from known-empty must query worldSubChunkResidency().
static void rebuildRenderYBounds() {
  render_ylo=0; render_yhi=active_world_h-1;
  if(renderer_mode==1 || !subchunk_pool || (active_world_h>32 && unknown_fog)) return;
  if(active_world_h==32){
    uint32_t mask=0;
    for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
      const ChunkColumn& col=world_cols[cz*active_cols_xz+cx];
      unsigned bits=col.nonempty_mask;while(bits){int sy=__builtin_ctz(bits);bits&=bits-1;mask|=uint32_t(chunkYMask(col,sy))<<(sy*8);}
    }
    if(mask){render_ylo=__builtin_ctz(mask);render_yhi=31-__builtin_clz(mask);}
    return;
  }
  int lo=active_world_h,hi=-1;
  for(int cz=0;cz<active_cols_xz;++cz) for(int cx=0;cx<active_cols_xz;++cx) {
    const ChunkColumn &col=world_cols[((cz)*active_cols_xz+cx)*(active_sub_y/4)];
    for(int sy=0;sy<active_sub_y;++sy) if(chunkNonempty(col,sy)) {
      unsigned m=chunkYMask(col,sy);if(!m)continue;
      int a=sy*8+__builtin_ctz(m),b=sy*8+31-__builtin_clz(m);
      if(a<lo)lo=a;if(b>hi)hi=b;
    }
  }
  if(hi>=0){render_ylo=lo;render_yhi=hi;}
}

static uint8_t worldGetVoxel(int x, int y, int z) {
  if ((unsigned)x >= (unsigned)active_world_w ||
      (unsigned)y >= (unsigned)active_world_h ||
      (unsigned)z >= (unsigned)active_world_d) {
    return BLOCK_AIR;
  }
  int cx = x >> 3;
  int sy = y >> 3;
  int cz = z >> 3;
  const ChunkColumn &col = getRingColumn(cx, cz);
  // Unknown and in-progress data is deliberately non-solid. Even if a stale
  // allocation bit survives an interrupted transition, voxel queries used by
  // physics must not expose it until residency is fully committed as DATA.
  if (chunkSubChunkResidency(col, sy) != SUBCHUNK_RESIDENT_DATA) return BLOCK_AIR;
  if (chunkNonempty(col,sy) == 0) return BLOCK_AIR;
  return chunkVoxel(col,sy,x&7,y&7,z&7);
}

// Query the logical knowledge state independently of whether a voxel slab is
// allocated. The renderer may continue treating UNLOADED as air, while loaders
// and gameplay code can distinguish it from a known-empty subchunk.
static inline SubChunkResidency worldSubChunkResidency(int cx, int sy, int cz) {
  if ((unsigned)cx >= (unsigned)active_cols_xz ||
      (unsigned)cz >= (unsigned)active_cols_xz ||
      (unsigned)sy >= (unsigned)active_sub_y) return SUBCHUNK_UNLOADED;
  return chunkSubChunkResidency(getRingColumn(cx, cz), sy);
}

static inline bool worldSubChunkIsKnown(int cx, int sy, int cz) {
  if ((unsigned)cx >= (unsigned)active_cols_xz ||
      (unsigned)cz >= (unsigned)active_cols_xz ||
      (unsigned)sy >= (unsigned)active_sub_y) return false;
  return chunkSubChunkIsResident(getRingColumn(cx, cz), sy);
}

static bool worldSetVoxel(int x, int y, int z, uint8_t id, bool reserve_guard = false) {
  if ((unsigned)x >= (unsigned)active_world_w ||
      (unsigned)y >= (unsigned)active_world_h ||
      (unsigned)z >= (unsigned)active_world_d) {
    return false;
  }
  int cx = x >> 3;
  int sy = y >> 3;
  int cz = z >> 3;
  ChunkColumn &col = getRingColumn(cx, cz);
  if (!reserve_guard && !chunkSubChunkIsResident(col, sy)) return false;
  bool allocated = chunkNonempty(col,sy) != 0;

  if(id>=BLOCK_COUNT) return false; // current R55 raw voxel domain is 4-bit
  if(!allocated && id==BLOCK_AIR) return true;
  RawSubChunk raw={};
  if(allocated) chunkUnpack(col,sy,raw.voxels);
#if MINESPCLONE_SAVE_DEBOUNCE
  if (dirty_save_debounce_enabled && !reserve_guard &&
      subchunkGetVoxel(&raw,x&7,y&7,z&7)==id) return true;
#endif
  subchunkSetVoxelRaw(&raw,x&7,y&7,z&7,id);
  subchunkRebuildPyramid(&raw);
  if(!raw.l3) {
    if(allocated) {
      const PoolSlot slot=chunkInline(col,sy)?INVALID_SLOT:chunkSlot(col,sy);
      const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
      worldLogSlotEvent("released-empty",gx,sy,gz,worldRegionCoord(gx),worldRegionCoord(gz),slot);
      chunkReleaseRecord(col,sy);
    }
    chunkSetNonempty(col,sy,false);
    chunkSetSubChunkResidency(col,sy,SUBCHUNK_RESIDENT_EMPTY);
  } else {
    const int reserve=reserve_guard?RESERVED_EDIT_SLOTS:0;
    if(allocated ? !chunkReplaceRecord(col,sy,raw.voxels,reserve)
                 : !chunkTakeRecord(col,sy,raw.voxels,reserve)) {
      platformLog("[chunk] edit refused at %d,%d,%d: pool cannot fit replacement\n",x,y,z);
      return false;
    }
    if(!allocated) {
      const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
      worldLogSlotEvent("allocated-edit",gx,sy,gz,worldRegionCoord(gx),worldRegionCoord(gz),chunkInline(col,sy)?INVALID_SLOT:chunkSlot(col,sy));
    }
    chunkSetNonempty(col,sy,true);
    chunkSetSubChunkResidency(col,sy,SUBCHUNK_RESIDENT_DATA);
  }
  if(!reserve_guard) {
#if MINESPCLONE_SAVE_DEBOUNCE
    if (dirty_save_debounce_enabled) dirtyBatchEdited(col,sy);
#endif
    chunkSetDirty(col,sy,true);
  }
  return true;
}

// Shift lines (blocks from the window's low side): the window shifts -X / -Z once the player is below lo and
// +X / +Z once at or past hi. The two middle columns (one for an odd size) plus one column each side stay put, so
// the player is kept within about a chunk and a half of the centre. Up to 6 columns this is the old rule, 8 blocks
// from either edge; bigger windows (up to 12 on the board, more on the host) used to shift only there too, so the
// player could walk most of the window off centre and the loaded part sat at one side of it.
static inline float worldShiftLineLo() {
  const int lo = (active_cols_xz - 1) / 2 - 2;
  return (float)((lo < 0 ? 0 : lo) + 1) * (float)CHUNK_W;
}
static inline float worldShiftLineHi() {
  const int hi = active_cols_xz / 2 + 2;
  return (float)(hi > active_cols_xz - 1 ? active_cols_xz - 1 : hi) * (float)CHUNK_W;
}
#include "storage.h"

// Small recent-region set keeps one concise flash inventory log per region
// during normal streaming without allocating heap or a world-sized bitmap.
struct WorldRegionLogEntry { int32_t rx,rz; uint8_t world; bool valid; };
static WorldRegionLogEntry world_region_log_seen[8] = {};
static uint8_t world_region_log_next = 0;
static uint32_t worldRegionFileBytes(const char* path) {
  if(!platformExists(path))return 0;
  PlatformFile f=platformOpen(path,"r");if(!f)return 0;
  uint32_t n=(uint32_t)platformFileSize(f,path);platformFileClose(f,path);return n;
}
static void worldLogRegionAccess(int32_t gx,int32_t gz,int sy) {
  const int32_t rx=worldRegionCoord(gx),rz=worldRegionCoord(gz);
  for(unsigned i=0;i<8;++i){const WorldRegionLogEntry& e=world_region_log_seen[i];
    if(e.valid&&e.world==(cfg.world_slot+6*(sy/4))&&e.rx==rx&&e.rz==rz)return;
  }
  char base[64],overlay[64],backup[64];
  regionstore::path(base,sizeof(base),cfg.world_slot,gx,gz,sy);
  regionstore::variant(overlay,base,"_dirty.r55");
  regionstore::variant(backup,base,"_bak.r55");
  const uint32_t baseBytes=worldRegionFileBytes(base),overlayBytes=worldRegionFileBytes(overlay),backupBytes=worldRegionFileBytes(backup);
  WorldRegionLogEntry& e=world_region_log_seen[world_region_log_next++&7U];
  e.rx=rx;e.rz=rz;e.world=cfg.world_slot+6*(sy/4);e.valid=true;
  if(!fs_ready)
    platformLog("[region] unavailable %ld,%ld (LittleFS offline)\n",(long)rx,(long)rz);
  else if(baseBytes||overlayBytes||backupBytes)
    platformLog("[region] loaded %ld,%ld flash %lu B (snapshot %lu + overlay %lu + backup %lu)\n",
      (long)rx,(long)rz,(unsigned long)(baseBytes+overlayBytes+backupBytes),(unsigned long)baseBytes,(unsigned long)overlayBytes,(unsigned long)backupBytes);
  else
    platformLog("[region] generated %ld,%ld (no stored region files)\n",(long)rx,(long)rz);
}
static void worldLogSlotEvent(const char* action,int32_t gx,int sy,int32_t gz,int32_t rx,int32_t rz,PoolSlot slot) {
  platformLog("[slot] %s chunk %ld,%d,%ld region %ld,%ld at slot id %u\n",
    action,(long)gx,sy,(long)gz,(long)rx,(long)rz,(unsigned)slot);
}


// Shutdown-only reclamation after every resident dirty column has been
// persisted to the LittleFS overlay. The save path no longer needs voxel data,
// but metadata commit and region compaction still need the player/world scalars.
static void worldReleaseWindow();
static void releaseWorldMemoryAfterSave() {
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  ++ysweep_region_revision;
#endif
  chunkFailResetAll();
  releasePlaneLanes();
  free(subchunk_pool);
  subchunk_pool=nullptr;
  active_pool_slots=allocated_pool_capacity=0;
  pool_in_psram=false;
  poolResetFree();
  worldReleaseWindow();
  rebuildRenderYBounds();
  platformLog("[Pool] Released voxel and renderer working memory after overlay flush\n");
}

// Compute 3D squared distance in sub-chunk units from player's 3D sub-chunk coordinate
static inline int subchunkDistSq3D(int cx, int sy, int cz, int pcx, int psy, int pcz) {
  int dx = cx - pcx;
  int dy = sy - psy;
  int dz = cz - pcz;
  return dx * dx + dy * dy + dz * dz;
}

// Unload a single 8x8x8 sub-chunk (flushing column to LittleFS first if dirty)
static bool unloadSubChunk(int cx, int sy, int cz) {
  ChunkColumn &col = getRingColumn(cx, cz);
  if (chunkColumnDirty(col) && !saveColumnIfDirty(cx,cz)) return false;
  if(chunkNonempty(col,sy)) {
    PoolSlot slot = chunkInline(col,sy)?INVALID_SLOT:chunkSlot(col,sy);
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    if(slot<active_pool_slots)worldLogSlotEvent("released",gx,sy,gz,worldRegionCoord(gx),worldRegionCoord(gz),slot);
    chunkReleaseRecord(col,sy);
    chunkSetNonempty(col,sy,false);
  }
  // DIRTY is deliberately independent: saveColumnIfDirty() must have cleared
  // it before residency can be discarded.
  chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);
  return true;
}


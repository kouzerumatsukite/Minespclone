#pragma once
#include "../core/platform_flash.h"
// World persistence; included after engine state and voxel helpers.
#include "region.h"
#include "save_map.h"

// Compaction shows the normal save-progress text and bar. The quiet-LCD experiment stays
// available as an opt-in build override, while the
// optional progress-only LittleFS map scan remains disabled by default.
#ifndef MINESPCLONE_DIAG_QUIET_COMPACTION_LCD
#define MINESPCLONE_DIAG_QUIET_COMPACTION_LCD 0
#endif
#ifndef MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN
#define MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN 1
#endif

static void getMetaFilePath(char *out, size_t out_sz, uint8_t slot) {
  if(slot<3)platformSnprintf(out,out_sz,"/w%u/meta.bin",slot);else platformSnprintf(out,out_sz,"/t%u/meta.bin",slot%3);
}

static void refreshSavedWorldFlag() {
  if (!fs_ready) { saved_world_exists = false; return; }
  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  saved_world_exists = platformExists(path);
}

// Commit exactly one dirty vertical subchunk. The source bytes are snapshotted
// before encoding, then the appended R55 record is read back and decoded. The
// dirty bit is cleared only when both the persisted bytes and the current live
// bytes still match that snapshot.
// Deferred read-back: the background save queue appends a record, remembers a 32-bit checksum of
// the bytes it wrote (12 bytes of state, no 256 B copy) and verifies on a later service call, so the
// append and the read-back never share one frame. The dirty bit stays set until verification passes.
struct PendingVerify { bool active; int32_t gx, gz; int8_t sy; uint32_t crc; uint16_t storedBytes; uint32_t startedUs; uint32_t dueMs; };
static PendingVerify pending_verify = {};
#ifndef MINESPCLONE_VERIFY_DELAY_MS
#define MINESPCLONE_VERIFY_DELAY_MS 250UL
#endif
static uint32_t saveBytesChecksum(const uint8_t* data, size_t n) {
  uint32_t h = 2166136261UL;                       // FNV-1a
  for (size_t i = 0; i < n; ++i) { h ^= data[i]; h *= 16777619UL; }
  return h;
}
// After a failed append, saves fail fast for SAVE_BACKOFF_MS instead of retrying (each retry re-indexed
// the region log for ~420 ms, and ring shift / eviction retried every frame -> 1 fps). Edits stay dirty in RAM.
#ifndef MINESPCLONE_SAVE_BACKOFF_MS
#define MINESPCLONE_SAVE_BACKOFF_MS 5000UL
#endif
// Save scheduling, flash-full and save-screen state. The cancel flag is set from the web server, so it stays volatile.
struct SaveState {
  uint32_t backoff_until_ms = 0;
  bool backoff_active = false;
  uint32_t fail_count = 0;
  bool flash_full = false;
  uint32_t flash_full_probe_ms = 0;
  bool quit_mode = false;
  char ui_text[28];
  SaveMapLayout progress_layout = {};
  unsigned progress_overall = 0;
  volatile bool compaction_cancel_requested = false;
};
static SaveState g_save;
// Flash-full mode: entered when free flash drops under MINESPCLONE_FLASH_SAVE_FLOOR (or an append fails
// with flash that low). Gameplay saves then fail fast without touching flash, ring shifts and evictions keep
// dirty columns in RAM, and the HUD shows FLASH FULL. Free space is re-read every MINESPCLONE_FLASH_FULL_PROBE_MS;
// the quit save (g_save.quit_mode) may use the space below the floor and compacts first to free overlays.
static bool saveFlashFull() { return g_save.flash_full; }
// Fixed save-screen texts stay in flash; SAVE_UI_P copies one into this buffer right before it is drawn.
#define SAVE_UI_P(s) (platformFlashCopy(g_save.ui_text, sizeof g_save.ui_text, platformFlashP(s)), g_save.ui_text)
static void saveEnterFlashFull(const char* whyP) {   // whyP is a flash string (platformFlashP)
  if (g_save.flash_full) return;
  g_save.flash_full = true;
  char why[24]; platformFlashCopy(why, sizeof why, whyP);
  g_save.flash_full_probe_ms = millis() + MINESPCLONE_FLASH_FULL_PROBE_MS;
  platformLog("[save] FLASH FULL (%s): free %lu B of %lu B, floor %lu B. Saves paused, edits kept in RAM, "
              "chunks with unsaved edits stay loaded. Quit to the menu to save and compact.\n",
              why, (unsigned long)flashguard::freeBytes(), (unsigned long)flashguard::state.total,
              (unsigned long)MINESPCLONE_FLASH_SAVE_FLOOR);
}
// True when a gameplay save may write now. Cheap while full: one probe per MINESPCLONE_FLASH_FULL_PROBE_MS.
static bool saveFlashGate() {
  if (g_save.quit_mode) return true;
  if (g_save.flash_full) {
    if ((int32_t)(millis() - g_save.flash_full_probe_ms) < 0) return false;
    g_save.flash_full_probe_ms = millis() + MINESPCLONE_FLASH_FULL_PROBE_MS;
    flashguard::probe();
    if (!flashguard::savesAllowed()) return false;
    g_save.flash_full = false;
    platformLog("[save] flash has room again (free %lu B), saves resumed\n", (unsigned long)flashguard::freeBytes());
    return true;
  }
  if (!flashguard::savesAllowed()) {
    flashguard::probe();                      // the cached estimate may be stale; decide on a fresh reading
    if (!flashguard::savesAllowed()) { saveEnterFlashFull(platformFlashP("free space under floor")); return false; }
  }
  return true;
}
static void saveLogFsUsage(size_t& total, size_t& used) {
  total = 0; used = 0;
#if defined(ESP32)
  total = LittleFS.totalBytes(); used = LittleFS.usedBytes();
#elif defined(ESP8266)
  FSInfo fi;
  if (LittleFS.info(fi)) { total = fi.totalBytes; used = fi.usedBytes; }
#endif   // desktop build: unknown (0 / 0)
}
static void saveClearDirty(ChunkColumn& col,int sy) {
#if MINESPCLONE_SAVE_DEBOUNCE
  if (dirty_save_debounce_enabled && chunkDirty(col,sy) && dirty_batch.count) {
    if (!--dirty_batch.count) {
      dirty_batch.draining=false;
      dirty_batch.retryWait=false;
    }
  }
#endif
  chunkSetDirty(col,sy,false);
}
static int saveOneDirtySubChunk(int cx, int cz, bool deferVerify = false, int selectedSy = -1) {
  ChunkColumn &col = getRingColumn(cx, cz);
  if (!chunkColumnDirty(col)) return 0;
  if (g_save.backoff_active) {
    if ((int32_t)(millis() - g_save.backoff_until_ms) < 0) return -1;   // fail fast, no flash access
    g_save.backoff_active = false;
  }
  if (!saveFlashGate()) return -1;                                    // Flash full, no flash access
#ifdef MINESPCLONE_TEST_HOOKS
  if (g_test_save_fail_hook && g_test_save_fail_hook(cx, cz)) return -1;
#endif
  if (!fs_ready || !subchunk_pool) {
    platformLog("[save] deferred column %d,%d reason=storage-or-pool-offline\n",cx,cz);
    return -1;
  }

  int sy = selectedSy;
  if (sy < 0) {
    for (int i=0; i<active_sub_y; ++i) {
      if (chunkDirty(col,i)) { sy=i; break; }
    }
  }
  if (sy < 0 || sy >= active_sub_y || !chunkDirty(col,sy)) return 0;

  const int32_t gx=(stream_offset_x>>3)+cx, gz=(stream_offset_z>>3)+cz;
  const int32_t rx=regionstore::regionCoord(gx), rz=regionstore::regionCoord(gz);
  const bool hadSlot=(chunkNonempty(col,sy)) != 0;
  uint8_t snapshot[256];
  if (hadSlot) chunkUnpack(col,sy,snapshot);   // Slots are packed
  else memset(snapshot,0,sizeof(snapshot));

  char dir[16], path[64];
  regionstore::worldDir(dir,sizeof(dir),cfg.world_slot);
  if (!platformExists(dir)) platformMkdir(dir);
  if (!platformExists(dir)) {
    platformLog("[save] failed chunk %ld,%d,%ld reason=mkdir\n",(long)gx,sy,(long)gz);
    return -1;
  }
  regionstore::path(path,sizeof(path),cfg.world_slot,gx,gz,sy);

  uint16_t storedBytes=0;
  const uint32_t started=platformMicros();
  const uint8_t *raw=hadSlot?snapshot:nullptr;
  if (!regionstore::append(path,regionstore::key(gx,sy,gz),raw,&storedBytes)) {
    size_t fsTotal, fsUsed; saveLogFsUsage(fsTotal, fsUsed);
    ++g_save.fail_count;
    g_save.backoff_active = true; g_save.backoff_until_ms = millis() + MINESPCLONE_SAVE_BACKOFF_MS;
    // A failure with flash (nearly) full is not a 5 s glitch: switch to flash-full mode.
    if (!g_save.quit_mode && flashguard::probe() && !flashguard::savesAllowed()) saveEnterFlashFull(platformFlashP("append failed"));
    platformLog("[save] failed chunk %ld,%d,%ld region %ld,%ld reason=append stage=%s in %lu ms | flash used %lu / %lu B | fail #%lu, saves paused %lu s\n",
      (long)gx,sy,(long)gz,(long)rx,(long)rz,regionstore::appendFailName(regionstore::lastAppendFail),
      (unsigned long)((platformMicros()-started)/1000UL),(unsigned long)fsUsed,(unsigned long)fsTotal,
      (unsigned long)g_save.fail_count,(unsigned long)(MINESPCLONE_SAVE_BACKOFF_MS/1000UL));
    return -1;
  }
  flashguard::noteWritten(storedBytes);
  {
    const uint32_t appendUs = platformMicros() - started;
    if (appendUs >= 100000UL)
      platformLog("[save] slow append chunk %ld,%d,%ld region %ld,%ld took %lu ms (%u B)\n",
        (long)gx,sy,(long)gz,(long)rx,(long)rz,(unsigned long)(appendUs/1000UL),(unsigned)storedBytes);
  }

  if (deferVerify) {
    pending_verify.active = true; pending_verify.gx = gx; pending_verify.gz = gz; pending_verify.sy = (int8_t)sy;
    pending_verify.crc = saveBytesChecksum(snapshot, sizeof(snapshot));
    pending_verify.storedBytes = storedBytes; pending_verify.startedUs = started;
    pending_verify.dueMs = 0;                       // set by serviceDirtySaveQueue()
    return 1;                                       // appended; dirty bit kept until verifyPendingSave()
  }
  uint8_t verified[256];
  regionstore::ScanInfo verifyInfo={};
  const int verifyStatus=regionstore::scanDetailed(path,regionstore::key(gx,sy,gz),verified,&verifyInfo);
  if (verifyStatus != 1 || memcmp(snapshot,verified,sizeof(snapshot)) != 0) {
    platformLog("[save] verify failed chunk %ld,%d,%ld region %ld,%ld status=%d\n",
      (long)gx,sy,(long)gz,(long)rx,(long)rz,verifyStatus);
    return -1;
  }

  // A mutation during a yielding storage operation must remain dirty. This
  // comparison also protects against future asynchronous save implementations.
  bool liveMatches=false;
  if (chunkNonempty(col,sy)) {
    liveMatches=chunkMatchesRaw(col,sy,snapshot);
  } else {
    // No 256 B zero table (a plain const array sits in RAM on the ESP8266).
    liveMatches=true;
    for (size_t i=0;i<sizeof(snapshot);++i) if (snapshot[i]) { liveMatches=false; break; }
  }
  if (!liveMatches) {
    platformLog("[save] committed older snapshot; retained dirty chunk %ld,%d,%ld\n",
      (long)gx,sy,(long)gz);
    return 1;
  }

  saveClearDirty(col,sy);
  const unsigned ratio=(unsigned)storedBytes*100U/256U;
  platformLog("[chunk] saved %ld,%d,%ld region %ld,%ld flash %u B raw 256 B ratio %u%% verify=ok in %lu us\n",
    (long)gx,sy,(long)gz,(long)rx,(long)rz,(unsigned)storedBytes,ratio,
    (unsigned long)(platformMicros()-started));
  platformYield();
  return 1;
}

// Synchronous compatibility wrapper used by explicit save and eviction paths.
// It commits one record at a time and stops immediately on an unverified write.
static bool saveColumnIfDirty(int cx, int cz) {
  ChunkColumn &col=getRingColumn(cx,cz);
  while (chunkColumnDirty(col)) {
    const int result=saveOneDirtySubChunk(cx,cz);
    if (result < 0) return false;
    if (result == 0) break;
  }
  return chunkColumnDirty(col) == 0;
}

// Allocation-free cooperative background save queue. A rotating column cursor
// spreads writes across the active window; at most one subchunk record is
// appended per service call. Forced save/eviction still uses the wrapper above.
static uint16_t dirty_save_cursor=0;
static uint32_t dirty_save_last_ms=0;
#ifndef MINESPCLONE_DIRTY_SAVE_INTERVAL_MS
#define MINESPCLONE_DIRTY_SAVE_INTERVAL_MS 1500UL
#endif
// Second half of a deferred save. Drops the pending state without touching anything if the chunk
// left the window or was already saved synchronously (eviction/ring shift verify on their own).
static bool verifyPendingSave() {
  const PendingVerify pv = pending_verify;
  pending_verify.active = false;
  if (!pv.active || !fs_ready || !subchunk_pool) return false;
  const int cx = (int)(pv.gx - (stream_offset_x>>3)), cz = (int)(pv.gz - (stream_offset_z>>3));
  if (cx < 0 || cz < 0 || cx >= active_cols_xz || cz >= active_cols_xz || pv.sy < 0 || pv.sy >= active_sub_y) return false;
  ChunkColumn &col = getRingColumn(cx, cz);
  if (!chunkDirty(col,pv.sy)) return false;   // already clean: a synchronous save finished it
  char path[64]; regionstore::path(path,sizeof(path),cfg.world_slot,pv.gx,pv.gz,pv.sy);
  uint8_t verified[256];
  regionstore::ScanInfo info={};
  const uint32_t verifyT0 = platformMicros();
  const int status=regionstore::scanDetailed(path,regionstore::key(pv.gx,pv.sy,pv.gz),verified,&info);
  {
    const uint32_t verifyUs = platformMicros() - verifyT0;
    if (verifyUs >= 100000UL)
      platformLog("[save] slow verify chunk %ld,%d,%ld took %lu ms\n",(long)pv.gx,(int)pv.sy,(long)pv.gz,(unsigned long)(verifyUs/1000UL));
  }
  if (status != 1 || saveBytesChecksum(verified,sizeof(verified)) != pv.crc) {
    platformLog("[save] verify failed chunk %ld,%d,%ld status=%d (kept dirty, will rewrite)\n",(long)pv.gx,(int)pv.sy,(long)pv.gz,status);
    return false;
  }
  uint32_t liveCrc = 2166136261UL;                   // checksum of 256 zero bytes (chunk saved as empty)
  if (chunkNonempty(col,pv.sy)) {
    uint8_t live[256]; chunkUnpack(col,pv.sy,live);   // Slots are packed
    liveCrc = saveBytesChecksum(live,256);
  }
  else for (int i=0;i<256;++i) liveCrc *= 16777619UL;
  if (liveCrc != pv.crc) {
    platformLog("[save] committed older snapshot; retained dirty chunk %ld,%d,%ld\n",(long)pv.gx,(int)pv.sy,(long)pv.gz);
    return true;
  }
  saveClearDirty(col,pv.sy);
  platformLog("[chunk] saved %ld,%d,%ld flash %u B raw 256 B ratio %u%% verify=ok (deferred) in %lu us\n",
    (long)pv.gx,(int)pv.sy,(long)pv.gz,(unsigned)pv.storedBytes,(unsigned)pv.storedBytes*100U/256U,
    (unsigned long)(platformMicros()-pv.startedUs));
  return true;
}

// R5: The window edge the next ring shift drops, on the axis whose shift is nearer. Off the centre column the
// player is heading for one side; the shift then saves whatever is still dirty on the far edge synchronously
// (`[STALL] shift`), so the background queue cleans that edge first. Returns false when no edge column is dirty.
static bool saveQueueEdgeColumn(int &out_cx, int &out_cz) {
  const int n = active_cols_xz, mid = n / 2;
  if (n < 3) return false;
  const float px = player.x, pz = player.z;
  const int pcx = ((int)floorf(px)) >> 3, pcz = ((int)floorf(pz)) >> 3;
  // Distance to each axis's shift line (physics.h, worldShiftLineLo/Hi) and the edge that shift would drop.
  const float lo = worldShiftLineLo(), hi = worldShiftLineHi();
  int ex = -1, ez = -1; float dx = 1e9f, dz = 1e9f;
  if (pcx < mid) { ex = n - 1; dx = px - lo; } else if (pcx > (n - 1) / 2) { ex = 0; dx = hi - px; }
  if (pcz < mid) { ez = n - 1; dz = pz - lo; } else if (pcz > (n - 1) / 2) { ez = 0; dz = hi - pz; }
  for (int pass = 0; pass < 2; ++pass) {
    const bool xAxis = (pass == 0) == (dx <= dz);
    const int e = xAxis ? ex : ez;
    if (e < 0) continue;
    for (int i = 0; i < n; ++i) {
      const int cx = xAxis ? e : i, cz = xAxis ? i : e;
      if (chunkColumnDirty(getRingColumn(cx, cz))) { out_cx = cx; out_cz = cz; return true; }
    }
  }
  return false;
}

static bool serviceDirtySaveQueue(uint32_t nowMs) {
  if (!fs_ready || !subchunk_pool || active_cols_xz<=0) return false;
  if (pending_verify.active) {                      // finish the previous save before starting another
    if ((int32_t)(nowMs - pending_verify.dueMs) < 0) return false;
    const bool verified=verifyPendingSave();
#if MINESPCLONE_SAVE_DEBOUNCE
    if (dirty_save_debounce_enabled && !verified && dirty_batch.count) {
      dirty_batch.retryWait=true; dirty_batch.hadFailure=true; dirty_save_last_ms=nowMs;
    }
#endif
    return verified;
  }
#if MINESPCLONE_SAVE_DEBOUNCE
  if (dirty_save_debounce_enabled) {
    // A drain visits each subchunk at most once, then starts a new batch for
    // any edits that arrived during the drain. Otherwise continuous editing
    // during delayed verification could cause an append every frame.
    if (!dirty_batch.count) return false;
    const unsigned cols=(unsigned)active_cols_xz, layers=(unsigned)active_sub_y;
    const unsigned total=cols*cols*layers;
    if (!dirty_batch.draining) {
      if ((uint32_t)(nowMs-dirty_batch.lastMs)<MINESPCLONE_SAVE_IDLE_MS &&
          (uint32_t)(nowMs-dirty_batch.firstMs)<MINESPCLONE_SAVE_MAX_DIRTY_MS) return false;
      dirty_batch.draining=true;
      dirty_batch.remaining=total;
      dirty_batch.drainMs=nowMs;
      dirty_batch.hadFailure=false;
    }
    if (dirty_batch.retryWait &&
        (uint32_t)(nowMs-dirty_save_last_ms)<MINESPCLONE_DIRTY_SAVE_INTERVAL_MS) return false;
    // One append per service, rotating by subchunk, not just by column.
    // Physical eviction/shift/Save & Exit bypass the timer synchronously.
    while (dirty_batch.remaining) {
      const unsigned index=dirty_batch.cursor%total;
      dirty_batch.cursor=(index+1U)%total;
      --dirty_batch.remaining;
      // Visit stable physical ring positions even if the window shifts.
      const int cx=(int)(((index/layers)%cols+cols-ring_origin_cx)%cols);
      const int cz=(int)((index/layers/cols+cols-ring_origin_cz)%cols);
      const int sy=(int)(index%layers);
      if (!chunkDirty(getRingColumn(cx,cz),sy)) continue;
      dirty_save_last_ms=nowMs;
      const int saved=saveOneDirtySubChunk(cx,cz,true,sy);
      dirty_batch.retryWait=saved<0;
      if(saved<0) dirty_batch.hadFailure=true;
      if (pending_verify.active) pending_verify.dueMs=worldNowMs()+MINESPCLONE_VERIFY_DELAY_MS;
      return saved>0;
    }
    // Failed saves retain the original (expired) deadline. Otherwise every
    // remaining dirty slab was edited during this pass. Conservatively use the drain's start as its next oldest age.
    if (!dirty_batch.hadFailure) dirty_batch.firstMs=dirty_batch.drainMs;
    dirty_batch.draining=false;
    return false;
  }
#endif
  if ((uint32_t)(nowMs-dirty_save_last_ms) < MINESPCLONE_DIRTY_SAVE_INTERVAL_MS) return false;
  {  // R5: The outgoing edge first; FLASH FULL and the back-off still refuse inside saveOneDirtySubChunk
    int ecx, ecz;
    if ((res_features & RES_F_PRESAVE) && saveQueueEdgeColumn(ecx, ecz)) {
      dirty_save_last_ms=nowMs;
      const int saved=saveOneDirtySubChunk(ecx,ecz,true);
      if (pending_verify.active) pending_verify.dueMs=nowMs+MINESPCLONE_VERIFY_DELAY_MS;
      if (saved>0 && res_edge_presaves != 0xFFFFU) ++res_edge_presaves;
      return saved>0;
    }
  }
  const unsigned columns=(unsigned)active_cols_xz*(unsigned)active_cols_xz;
  for (unsigned n=0; n<columns; ++n) {
    const unsigned index=(dirty_save_cursor+n)%columns;
    const int cx=(int)(index%(unsigned)active_cols_xz);
    const int cz=(int)(index/(unsigned)active_cols_xz);
    if (!chunkColumnDirty(getRingColumn(cx,cz))) continue;
    dirty_save_cursor=(uint16_t)((index+1U)%columns);
    dirty_save_last_ms=nowMs;
    const int saved=saveOneDirtySubChunk(cx,cz,true);
    if (pending_verify.active) pending_verify.dueMs=nowMs+MINESPCLONE_VERIFY_DELAY_MS;
    return saved>0;
  }
  dirty_save_cursor=(uint16_t)((dirty_save_cursor+1U)%columns);
  dirty_save_last_ms=nowMs;
  return false;
}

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
  g_save.progress_overall=percent;
  platformSaveUiProgress(label,percent,color,g_save.progress_layout.side);
}

// Render a chunk-column status directly to the LCD. The screen itself retains
// the previous image, so no packed current/previous 96x96 maps are required.
static void saveProgressPaintChunkColumn(int32_t gx,int32_t gz,uint8_t status){
  const SaveMapRect r=saveMapChunkColumnRect(g_save.progress_layout,gx,gz);
  if(r.visible)platformSaveUiPaintRect(r.x,r.y,r.w,r.h,status);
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
      if(found&&dirty)saveProgressPaintChunkColumn(gx,gz,SAVE_MAP_ORANGE);
    }
  }
  SaveMapBuildContext* progress=(SaveMapBuildContext*)context;
  if(progress){
    ++progress->processed;
    const unsigned percent=progress->total?
      (unsigned)((uint64_t(progress->processed)*100U)/progress->total):100U;
    char label[32];platformSnprintf(label,sizeof(label),"Preparing save...%u%%",percent);
    saveProgressDraw(label,percent,SAVE_UI_RED);
  }
  platformSavePollCancel(false); // M cannot cancel the RAM-to-overlay flush.
  platformYield();
}

// Refresh only the progress text/bar when the map lifecycle is being updated
// incrementally by the compaction callback.
static void saveProgressRefresh(unsigned overall,bool redrawMap=true){
  if(overall>100)overall=100;
  char label[32];platformSnprintf(label,sizeof(label),"Saving world... %u%%",overall);
  g_save.progress_overall=overall;
  if(!redrawMap){
    platformSaveUiProgress(label,overall,SAVE_UI_GREEN,g_save.progress_layout.side);
    return;
  }
  platformSaveUiClearMap(g_save.progress_layout.side);
  char dir[16];regionstore::worldDir(dir,sizeof(dir),cfg.world_slot);
  platformVisitRegionFiles(dir,saveMapBuildVisitor,nullptr);
  // RAM-resident edits are red and remain visible over other stages when map
  // aggregation causes multiple chunk columns to share a pixel.
  for(int cz=0;world_cols && cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
    const ChunkColumn& col=getRingColumn(cx,cz);if(!chunkColumnDirty(col))continue;
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    saveProgressPaintChunkColumn(gx,gz,SAVE_MAP_RED);
  }
  platformSaveUiProgress(label,overall,SAVE_UI_GREEN,g_save.progress_layout.side);
}
static void saveMapPaintRegionRecords(const char* path,bool dirtyFile,int32_t rx,int32_t rz,uint8_t color){
  int8_t states[64];
  regionstore::mapFileStatuses(path,dirtyFile,states);
  for(unsigned lz=0;lz<4;++lz)for(unsigned lx=0;lx<4;++lx){
    const unsigned column=lz*4U+lx;
    bool found=false;
    for(unsigned sy=0;sy<4;++sy)if(states[column*4U+sy]==1){found=true;break;}
    if(found)saveProgressPaintChunkColumn(rx*4+(int32_t)lx,rz*4+(int32_t)lz,color);
  }
}
static void saveCompactionProgress(unsigned done,unsigned total,unsigned current,unsigned currentTotal,
                                   int32_t rx,int32_t rz,uint16_t completedColumnMask){
  if(platformSavePollCancel(true))g_save.compaction_cancel_requested=true;
  const uint64_t fraction= currentTotal ? (uint64_t(current)*1000U)/currentTotal : 0U;
  const uint64_t units=uint64_t(done)*1000U+fraction;
  const unsigned overall=50U+(total?(unsigned)((units*49U)/(uint64_t(total)*1000U)):49U);
  g_save.progress_overall=overall;
  if(currentTotal==0){
    // compact() passes this mask from its in-memory snapshot offset table only
    // after the base/dirty transaction has committed. Paint only occupied XZ
    // columns, without reopening the snapshot or rescanning LittleFS.
    for(unsigned lz=0;lz<4;++lz)for(unsigned lx=0;lx<4;++lx){
      const unsigned column=lz*4U+lx;
      if(completedColumnMask&(uint16_t(1U)<<column))
        saveProgressPaintChunkColumn(rx*4+(int32_t)lx,rz*4+(int32_t)lz,SAVE_MAP_GREEN);
    }
  }
#if !MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN
  else {
    // Optional yellow progress painting remains available for A/B diagnostics.
    // It is deliberately disabled by default to avoid progress-only LittleFS reads.
    char base[64],dirty[64];
    regionstore::path(base,sizeof(base),cfg.world_slot,rx*4,rz*4);
    regionstore::variant(dirty,base,"_dirty.r55");
    const uint32_t previousStorageContext=MinespcloneDiag::getStorageContext();
    MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_COMPACT_PROGRESS_MAP);
#if MINESPCLONE_DIAG_QUIET_COMPACTION_LCD
    int8_t states[64];regionstore::mapFileStatuses(dirty,true,states);
#else
    saveMapPaintRegionRecords(dirty,true,rx,rz,SAVE_MAP_YELLOW);
#endif
    MinespcloneDiag::setStorageContext(previousStorageContext);
  }
#endif
#if !MINESPCLONE_DIAG_QUIET_COMPACTION_LCD
  char label[32];platformSnprintf(label,sizeof(label),"Saving world... %u%%",overall);
  // Redraw the active region's yellow/green transition and the matching bar.
  platformSaveUiProgress(label,overall,SAVE_UI_GREEN,g_save.progress_layout.side);
#endif
  platformYield();
}
static bool saveShouldStopCompaction(){
  if(platformSavePollCancel(true))g_save.compaction_cancel_requested=true;
  return g_save.compaction_cancel_requested;
}

static bool writeSavedWorldMetaAtomic(const SavedWorldMeta& meta){
  char path[32],tmp[40],bak[40];getMetaFilePath(path,sizeof(path),cfg.world_slot);
  if(cfg.world_slot<3)platformSnprintf(tmp,sizeof(tmp),"/w%u/meta.tmp",cfg.world_slot);else platformSnprintf(tmp,sizeof(tmp),"/t%u/meta.tmp",cfg.world_slot%3);
  if(cfg.world_slot<3)platformSnprintf(bak,sizeof(bak),"/w%u/meta.bak",cfg.world_slot);else platformSnprintf(bak,sizeof(bak),"/t%u/meta.bak",cfg.world_slot%3);
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_META_PREPARE);
  if(platformExists(tmp)&&!platformRemove(tmp))return false;
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_META_WRITE);
  PlatformFile f=platformOpen(tmp,"w");if(!f)return false;
  bool ok=platformFileWrite(f,(const uint8_t*)&meta,sizeof(meta),tmp)==sizeof(meta);
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_META_FINISH);
  ok=platformFinishWrite(f,tmp)&&ok;
  if(!ok){platformRemove(tmp);return false;}
  platformYield(); // Let networking/input run after the temporary file is closed.
  // Verify the complete temporary image before touching the committed file.
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_META_VERIFY);
  PlatformFile check=platformOpen(tmp,"r");SavedWorldMeta verify={};
  bool valid=check&&platformFileSize(check,tmp)==sizeof(verify)&&platformFileRead(check,(uint8_t*)&verify,sizeof(verify),tmp)==sizeof(verify);
  if(check)platformFileClose(check,tmp);
  platformYield(); // Verification handle is closed; the committed file is untouched.
  bool same=valid;
  const uint8_t* a=(const uint8_t*)&verify;const uint8_t* b=(const uint8_t*)&meta;
  for(size_t i=0;same&&i<sizeof(meta);++i)if(a[i]!=b[i])same=false;
  if(!same){MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_META_COMMIT);platformRemove(tmp);return false;}
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_META_COMMIT);
  if(platformExists(bak)&&!platformRemove(bak)){platformRemove(tmp);return false;}
  if(platformExists(path)&&!platformRename(path,bak)){platformRemove(tmp);return false;}
  if(!platformRename(tmp,path)){
    if(!platformExists(path)&&platformExists(bak))platformRename(bak,path);
    return false;
  }
  if(platformExists(bak))platformRemove(bak);
  platformYield(); // Atomic rename/rollback decision is complete.
  return true;
}

static bool saveFullWorldStateToFlashImpl(bool release_world_memory_after_flush);
// The quit save may use the flash below the gameplay floor and ignores the gameplay back-off.
static bool saveFullWorldStateToFlash(bool release_world_memory_after_flush) {
  g_save.quit_mode = release_world_memory_after_flush;
  if (g_save.quit_mode) g_save.backoff_active = false;
  const bool ok = saveFullWorldStateToFlashImpl(release_world_memory_after_flush);
  g_save.quit_mode = false;
  if (ok && release_world_memory_after_flush) { g_save.flash_full = false; flashguard::probe(); }
  return ok;
}
static bool saveFullWorldStateToFlashImpl(bool release_world_memory_after_flush) {
  if (!fs_ready) return false;
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_SAVE_PREPARE);
  platformSavePollCancel(false); // Discard any M buffered before save began.
  g_save.compaction_cancel_requested=false;

  char dir_path[16];regionstore::worldDir(dir_path,sizeof(dir_path),cfg.world_slot);
  platformSaveUiReset();
  // Show feedback before even enumerating LittleFS. A temporary one-region
  // map is replaced once the discovery pass has established the true bounds.
  const int32_t playerChunkX=(stream_offset_x>>3)+(int32_t)(player.x/8.0f);
  const int32_t playerChunkZ=(stream_offset_z>>3)+(int32_t)(player.z/8.0f);
  const int32_t playerRegionX=regionstore::regionCoord(playerChunkX);
  const int32_t playerRegionZ=regionstore::regionCoord(playerChunkZ);
  g_save.progress_layout=saveMapLayout(playerRegionX,playerRegionZ,playerRegionX,playerRegionZ);
  platformSaveUiBegin(SAVE_UI_P("Preparing save...0%"),0,SAVE_UI_RED,g_save.progress_layout.side);

  // Lightweight filename-only pass: count every candidate and find the dirty
  // region bounds. The next pass reads each file's map state exactly once.
  SaveDiscoveryContext discovery={false,0,0,0,0,0};
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_SAVE_DISCOVERY);
  MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_SAVE_DISCOVERY,
    platformVisitRegionFiles(dir_path,saveDiscoveryVisitor,&discovery));
  unsigned dirtyColumns=0;
  for(int cz=0;world_cols && cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
    const ChunkColumn& col=getRingColumn(cx,cz);if(!chunkColumnDirty(col))continue;++dirtyColumns;
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    const int32_t rx=regionstore::regionCoord(gx),rz=regionstore::regionCoord(gz);
    if(!discovery.any){discovery.minX=discovery.maxX=rx;discovery.minZ=discovery.maxZ=rz;discovery.any=true;}
    else {if(rx<discovery.minX)discovery.minX=rx;if(rx>discovery.maxX)discovery.maxX=rx;if(rz<discovery.minZ)discovery.minZ=rz;if(rz>discovery.maxZ)discovery.maxZ=rz;}
  }
  if(!discovery.any){
    discovery.minX=discovery.maxX=playerRegionX;
    discovery.minZ=discovery.maxZ=playerRegionZ;
  }
  g_save.progress_layout=saveMapLayout(discovery.minX,discovery.minZ,discovery.maxX,discovery.maxZ);
  platformSaveUiBegin(SAVE_UI_P("Preparing save...0%"),0,SAVE_UI_RED,g_save.progress_layout.side);

  // Detailed scan: progressively populate orange overlay cells over the black
  // historical-snapshot background and advance the red preparation bar.
  SaveMapBuildContext build={discovery.files,0};
  MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_SAVE_MAP_BUILD,
    platformVisitRegionFiles(dir_path,saveMapBuildVisitor,&build));
  // Resident edits are drawn last so red remains the highest-priority status
  // when adaptive scaling merges several chunk columns into one map pixel.
  for(int cz=0;world_cols && cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
    const ChunkColumn& col=getRingColumn(cx,cz);if(!chunkColumnDirty(col))continue;
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    saveProgressPaintChunkColumn(gx,gz,SAVE_MAP_RED);
  }
  if(!discovery.files)saveProgressDraw(SAVE_UI_P("Preparing save...100%"),100,SAVE_UI_RED);

  // Low flash at quit. Writing the RAM edits needs room, and an overlay that has been compacted
  // into its snapshot frees most of its space, so compact the on-disk overlays FIRST. Only on-disk state is
  // touched: RAM edits are flushed afterwards and get compacted in phase 3.
  if(release_world_memory_after_flush&&dirtyColumns&&flashguard::probe()&&
     (g_save.flash_full||flashguard::freeBytes()<MINESPCLONE_FLASH_LOG_RESERVE)){
    const uint32_t before=flashguard::freeBytes();
    saveProgressDraw(SAVE_UI_P("Low flash: compacting..."),0,SAVE_UI_RED);
    uint32_t deferred=0;bool stopped=false;
    const bool ok=regionstore::compactWorld(dir_path,playerRegionX,playerRegionZ,nullptr,nullptr,&stopped,&deferred);
    flashguard::probe();
    platformLog("[save] low flash before quit flush: pre-compaction %s, free %lu -> %lu B, %lu region(s) left\n",
                ok?"done":"FAILED",(unsigned long)before,(unsigned long)flashguard::freeBytes(),(unsigned long)deferred);
    saveProgressDraw(SAVE_UI_P("Preparing save...100%"),100,SAVE_UI_RED);
  }

  // Saving phase starts only after discovery is complete. Flush resident dirty
  // columns nearest the player first, changing their map cells red -> orange.
  const float playerCx=player.x/8.0f,playerCz=player.z/8.0f;
  for(unsigned n=0;n<dirtyColumns;++n){
    int bestX=-1,bestZ=-1;float bestDist=1.0e30f;
    for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
      if(!chunkColumnDirty(getRingColumn(cx,cz)))continue;
      const float dx=cx-playerCx,dz=cz-playerCz,d=dx*dx+dz*dz;
      if(bestX<0||d<bestDist){bestX=cx;bestZ=cz;bestDist=d;}
    }
    if(bestX<0)break;
    static bool columnSaved=false;
    MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_SAVE_COLUMN_FLUSH,
                            columnSaved = saveColumnIfDirty(bestX,bestZ));
    if(!columnSaved){
      platformSavePollCancel(false);
      const bool full=flashguard::probe()&&flashguard::freeBytes()<MINESPCLONE_FLASH_SAVE_FLOOR;
      if(full)platformLog("[save] quit save stopped: flash full (free %lu B). The game stays open with all edits in RAM.\n",
                          (unsigned long)flashguard::freeBytes());
      platformSaveUiProgress(full?SAVE_UI_P("FLASH FULL - SAVE FAILED"):SAVE_UI_P("SAVE FAILED - RETRY"),g_save.progress_overall,SAVE_UI_RED,g_save.progress_layout.side);
      return false;
    }
    const int32_t gx=(stream_offset_x>>3)+bestX,gz=(stream_offset_z>>3)+bestZ;
    saveProgressPaintChunkColumn(gx,gz,SAVE_MAP_ORANGE);
    // Repaint remaining RAM-dirty columns last. This preserves red priority
    // when adaptive scaling merges multiple world columns into one LCD pixel.
    for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
      const ChunkColumn& pending=getRingColumn(cx,cz);if(!chunkColumnDirty(pending))continue;
      saveProgressPaintChunkColumn((stream_offset_x>>3)+cx,(stream_offset_z>>3)+cz,SAVE_MAP_RED);
    }
    const unsigned overall=dirtyColumns?(unsigned)((uint64_t(n+1)*50U)/dirtyColumns):50U;
    char label[32];platformSnprintf(label,sizeof(label),"Saving world... %u%%",overall);
    saveProgressDraw(label,overall,SAVE_UI_GREEN);
    platformSavePollCancel(false); // Phase 1 is deliberately non-interruptible.
    platformYield();
  }
  platformSavePollCancel(false);

  // A normal in-game save keeps the active world resident. A quit save can
  // release its large voxel/render working set now: every dirty RAM column is
  // durable in the overlay, and the remaining phases need only scalar metadata
  // plus the on-disk region files. This intentionally precedes the position
  // checkpoint so compaction runs with the maximum available heap.
  if(release_world_memory_after_flush){
    MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_SAVE_POOL_RELEASE,
                            releaseWorldMemoryAfterSave());
  }

  if (!platformExists(dir_path)) platformMkdir(dir_path);
  // Rebuild once after all RAM columns have been flushed. This clears their
  // red state and exposes the orange overlay state before compaction begins.
  MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_SAVE_MAP_REFRESH,
                          saveProgressRefresh(50,true));
  // Phase 2: commit the latest player/world metadata before doing any
  // compaction. A reset during phase 3 will therefore restore this position.
  SavedWorldMeta meta={};
  meta.magic=cfg.world_slot<3?WORLD_MAGIC:WORLD_MAGIC_TALL;meta.terrain_preset=cfg.world_preset;
  meta.seed=worldSeed;meta.generator=generatorVersion;
  meta.world_h=cfg.world_h;meta.cols_xz=cfg.cols_xz;
  meta.base_ground=cfg.base_ground;meta.water_level=cfg.water_level;
  meta.stream_offset_x=stream_offset_x;meta.stream_offset_z=stream_offset_z;
  meta.px=player.x;meta.py=player.y;meta.pz=player.z;
  meta.yaw=player.yaw;meta.pitch=player.pitch;
  char path[32];getMetaFilePath(path,sizeof(path),cfg.world_slot);
  saveProgressDraw(SAVE_UI_P("Saving metadata..."),50,SAVE_UI_GREEN);
  static bool metaSaved=false;
  MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_SAVE_META_ATOMIC,
                          metaSaved = writeSavedWorldMetaAtomic(meta));
  if(!metaSaved){
    platformSavePollCancel(false);
    platformSaveUiProgress(SAVE_UI_P("META SAVE FAILED - RETRY"),g_save.progress_overall,SAVE_UI_RED,g_save.progress_layout.side);
    return false;
  }
  saved_world_exists=true;
  // Discard any M pressed during metadata commit. Cancellation starts only
  // after this durable checkpoint has completed.
  platformSavePollCancel(false);

  // Ordinary saves only append durable records and commit metadata. Snapshot
  // compaction is maintenance reserved for the quit path, after the voxel pool
  // has been released and the heap is available for its temporary workspace.
  if(!release_world_memory_after_flush){
    saveProgressRefresh(100,false);
    return true;
  }
  // Phase 3: compact only while quitting, and only after the active region's
  // crash-safe append transaction and the metadata checkpoint are complete.
  MinespcloneDiag::setStorageContext(MinespcloneDiag::STORAGE_CTX_REGION_COMPACT_SCAN);
  uint32_t dirtyRegions=0;
  MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_SAVE_DIRTY_COUNT,
                          dirtyRegions = regionstore::dirtyRegionCount(dir_path));
  if(!dirtyRegions)saveProgressRefresh(99,false);
  bool compactionCancelled=false;
  g_save.compaction_cancel_requested=false;
  static bool compacted=false;
  static uint32_t compactDeferred=0;
  MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_SAVE_COMPACT_WORLD,
    compacted = regionstore::compactWorld(dir_path,playerRegionX,playerRegionZ,saveCompactionProgress,
                                          saveShouldStopCompaction,&compactionCancelled,&compactDeferred));
  if(!compacted){
    platformSaveUiProgress(SAVE_UI_P("COMPACTION FAILED - RETRY"),g_save.progress_overall,SAVE_UI_RED,g_save.progress_layout.side);
    return false;
  }
  if(compactionCancelled){
    platformSaveUiProgress(SAVE_UI_P("Saved - compaction paused"),100,SAVE_UI_GREEN,g_save.progress_layout.side);
    return true;
  }
  if(compactDeferred){
    // The world is saved (overlays + metadata); only the clean-up of some regions waits for free space.
    platformLog("[save] saved; %lu region(s) not compacted: not enough free flash for the new snapshot (needed %lu B, free %lu B). They load normally and are retried at the next quit.\n",
                (unsigned long)compactDeferred,(unsigned long)regionstore::lastCompactNeedBytes,(unsigned long)flashguard::freeBytes());
    platformSaveUiProgress(SAVE_UI_P("Saved - low flash"),100,SAVE_UI_GREEN,g_save.progress_layout.side);
    return true;
  }
  saveProgressRefresh(100,false);
  return true;
}

static void deleteSavedWorldSlot(uint8_t slot) {
  if (!fs_ready || slot>=6) return;
  char dir_path[16];
  regionstore::worldDir(dir_path,sizeof(dir_path),slot);
  if (!platformExists(dir_path)) return;

  regionstore::invalidateCache();
  platformRemoveDirectory(dir_path);
  saved_world_exists = false;
}

enum SavedMetaStatus : uint8_t { META_ABSENT, META_INVALID, META_UNSUPPORTED, META_VALID };
static SavedMetaStatus inspectSavedWorldMeta(const char* path,SavedWorldMeta& meta) {
  if(!platformExists(path))return META_ABSENT;
  PlatformFile f=platformOpen(path,"r");
  if(!f)return META_UNSUPPORTED; // I/O failure is not proof of corruption
  const size_t size=platformFileSize(f,path);
  // A nonempty unfamiliar layout might be a newer version, never roll it back.
  const bool readOK=size==sizeof(meta)&&platformFileRead(f,(uint8_t*)&meta,size,path)==size;
  platformFileClose(f,path);
  if(!readOK)return size<sizeof(meta)?META_INVALID:META_UNSUPPORTED;
  if(meta.magic!=(cfg.world_slot<3?WORLD_MAGIC:WORLD_MAGIC_TALL)||meta.generator>CURRENT_GENERATOR||
     (cfg.world_slot<3?meta.world_h!=32:(meta.world_h!=64&&meta.world_h!=128)))return META_UNSUPPORTED;
  if(meta.cols_xz<4||meta.cols_xz>MAX_COLS_XZ||!validPresetVersion(meta.terrain_preset,meta.generator)||
     meta.base_ground<3||meta.base_ground>26||meta.water_level>27)return META_INVALID;
  return META_VALID;
}
static bool readSavedWorldMetaCandidate(const char* path,SavedWorldMeta& meta){
  return inspectSavedWorldMeta(path,meta)==META_VALID;
}
static bool readSavedWorldMeta(SavedWorldMeta &meta) {
  if (!fs_ready || cfg.world_slot>=6) return false;
  char path[32],tmp[40],bak[40];getMetaFilePath(path,sizeof(path),cfg.world_slot);
  if(cfg.world_slot<3)platformSnprintf(tmp,sizeof(tmp),"/w%u/meta.tmp",cfg.world_slot);else platformSnprintf(tmp,sizeof(tmp),"/t%u/meta.tmp",cfg.world_slot%3);
  if(cfg.world_slot<3)platformSnprintf(bak,sizeof(bak),"/w%u/meta.bak",cfg.world_slot);else platformSnprintf(bak,sizeof(bak),"/t%u/meta.bak",cfg.world_slot%3);
  if(cfg.world_slot>=3) {
    if(platformExists(path)){
      const auto status=inspectSavedWorldMeta(path,meta);
      if(status==META_UNSUPPORTED)platformLog("[World] Tall primary unsupported or unreadable; refusing fallback\n");
      if(status==META_INVALID)platformLog("[World] Tall primary corrupt; refusing automatic replacement\n");
      return status==META_VALID;
    }
    const auto t=inspectSavedWorldMeta(tmp,meta);
    if(t==META_VALID)return true;
    if(t==META_UNSUPPORTED)return false;
    return readSavedWorldMetaCandidate(bak,meta);
  }
  // Recover an interrupted metadata commit. A verified temp is the newest
  // complete image; otherwise restore the previous committed backup.
  if(!platformExists(path)){
    SavedWorldMeta candidate={};
    if(platformExists(tmp)&&readSavedWorldMetaCandidate(tmp,candidate)){
      if(platformRename(tmp,path))meta=candidate;
    }
    if(!platformExists(path)&&platformExists(bak))platformRename(bak,path);
  }
  // If the primary is malformed but a previous committed backup is valid,
  // restore it rather than discarding the only recoverable metadata copy.
  if(!readSavedWorldMetaCandidate(path,meta)&&platformExists(bak)){
    SavedWorldMeta backup={};
    if(readSavedWorldMetaCandidate(bak,backup)){
      if(platformExists(path))platformRemove(path);
      if(platformRename(bak,path))meta=backup;
    }
  }
  if(platformExists(path)){
    platformRemove(tmp);
    platformRemove(bak);
  }
  return readSavedWorldMetaCandidate(path,meta);
}

// Only after allocation and spawn preload succeeded may a tall interrupted
// metadata commit be repaired. A failed Continue must not modify the tree.
static bool finishTallMetaRecovery() {
  if(cfg.world_slot<3)return true;
  char path[32],tmp[40],bak[40];getMetaFilePath(path,sizeof(path),cfg.world_slot);
  platformSnprintf(tmp,sizeof(tmp),"/t%u/meta.tmp",cfg.world_slot%3);
  platformSnprintf(bak,sizeof(bak),"/t%u/meta.bak",cfg.world_slot%3);
  SavedWorldMeta m={};
  if(platformExists(path))return readSavedWorldMetaCandidate(path,m);
  const auto t=inspectSavedWorldMeta(tmp,m);
  if(t==META_UNSUPPORTED)return false;
  const char* source=t==META_VALID?tmp:bak;
  return readSavedWorldMetaCandidate(source,m)&&platformRename(source,path);
}
// Return the region scan status unchanged: error, absent, or stored record.
static int readStoredSubchunk(int cx, int sy, int cz, uint8_t* raw, regionstore::ScanInfo* info=nullptr) {
  if(unsigned(sy)>=unsigned(active_sub_y)||cfg.world_slot>=6||(cfg.world_slot<3&&sy>=4))return regionstore::SCAN_IO_ERROR;
  int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
#ifdef MINESPCLONE_TEST_HOOKS
  if (g_test_read_hook) { const int forced = g_test_read_hook(gx, sy, gz); if (forced < 0) return forced; }
#endif
  char path[64]; regionstore::path(path,sizeof(path),cfg.world_slot,gx,gz,sy);
  return regionstore::scanDetailed(path,regionstore::key(gx,sy,gz),raw,info);
}

#pragma once
// Part of world.h (Refactor v2 Phase 4): chunk-fail state, stream stats and console commands. Included only from world.h, in order.

// ---- Load-failure state: per column, O(1), independent of how many chunks fail ----------------------
// world_fail[][] mirrors world_cols[][] (same physical ring index), so a ring shift clears exactly the
// columns whose chunks are replaced. bits 0-3: that sub-chunk's last load failed (storage or generator
// error); bit 4: the last eviction save of this column failed.
// Failed chunks leave the nearest-first scan entirely, so any number of them costs the scheduler
// nothing. They are retried by a single slow lane: ONE failed chunk per retry interval, round-robin,
// interval doubling 1 s -> 30 s while retries fail and resetting when one succeeds.
static constexpr uint8_t  FAILBIT_VICTIM = 0x10;
static constexpr uint32_t FAIL_RETRY_MIN_MS = 1000UL, FAIL_RETRY_MAX_MS = 30000UL, VICTIM_BLOCK_MS = 30000UL;

#if defined(ENGINE_BROWSER_LIMITS)
using WorldRetryIndex = uint32_t;
#else
using WorldRetryIndex = uint16_t;
#endif
struct WorldRetryState {
  WorldRetryIndex fail_count = 0;          // number of failed sub-chunks across the window
  uint32_t retry_next_ms = 0, retry_interval_ms = FAIL_RETRY_MIN_MS;
  WorldRetryIndex retry_cursor = 0;
  bool     victim_blocks = false;          // any FAILBIT_VICTIM set
  uint32_t victim_expire_ms = 0;
};
static WorldRetryState g_world_retry;

static inline uint8_t &chunkFailByte(int cx, int cz, int sy=0) {
  int rx = (cx + ring_origin_cx) % active_cols_xz;
  int rz = (cz + ring_origin_cz) % active_cols_xz;
  if (rx < 0) rx += active_cols_xz;
  if (rz < 0) rz += active_cols_xz;
  return world_fail[((rz)*active_cols_xz+rx)*(active_sub_y/4)+(sy>>2)];
}
static inline bool chunkFailed(int cx, int sy, int cz) { return (chunkFailByte(cx, cz,sy) >> chunkLocal(sy)) & 1U; }
static inline void chunkFailSet(int cx, int sy, int cz) {
  uint8_t &f = chunkFailByte(cx, cz,sy);
  sy=chunkLocal(sy);
  if ((f >> sy) & 1U) return;
  if (g_world_retry.fail_count == 0) { g_world_retry.retry_interval_ms = FAIL_RETRY_MIN_MS; g_world_retry.retry_next_ms = worldNowMs() + g_world_retry.retry_interval_ms; }
  f |= (uint8_t)(1U << sy); ++g_world_retry.fail_count; STREAM_STAT(fail_marked);
#ifdef MINESPCLONE_STREAM_STATS_ON
  if (g_world_retry.fail_count > g_stream_stats.fail_peak) g_stream_stats.fail_peak = g_world_retry.fail_count;
#endif
}
static inline void chunkFailClear(int cx, int sy, int cz) {
  uint8_t &f = chunkFailByte(cx, cz,sy);
  sy=chunkLocal(sy);
  if (!((f >> sy) & 1U)) return;
  f &= (uint8_t)~(1U << sy); --g_world_retry.fail_count; STREAM_STAT(fail_cleared);
}
// Drop all failure state of one physical column (its chunks are being replaced by a ring shift).
static inline void chunkFailDropColumn(int cx, int cz) {
  for(int b=0;b<active_sub_y;b+=4){uint8_t &f=chunkFailByte(cx,cz,b);g_world_retry.fail_count-=__builtin_popcount(f&15U);f=0;}
}
static inline bool chunkVictimBlocked(int cx, int cz) { return g_world_retry.victim_blocks && (chunkFailByte(cx, cz) & FAILBIT_VICTIM); }
static inline void chunkVictimBlock(int cx, int cz) {
  if (!g_world_retry.victim_blocks) { g_world_retry.victim_blocks = true; g_world_retry.victim_expire_ms = worldNowMs() + VICTIM_BLOCK_MS; }
  chunkFailByte(cx, cz) |= FAILBIT_VICTIM;
}
// Victim blocks expire as a group, so M columns with a bad flush cost at most M save attempts per 30 s.
static void chunkVictimExpire(uint32_t now) {
  if (!g_world_retry.victim_blocks || (int32_t)(now - g_world_retry.victim_expire_ms) < 0) return;
  for (int rz = 0; rz < active_cols_xz; ++rz) for (int rx = 0; rx < active_cols_xz; ++rx) world_fail[((rz)*active_cols_xz+rx)*(active_sub_y/4)] &= (uint8_t)~FAILBIT_VICTIM;
  g_world_retry.victim_blocks = false;
}
static void chunkFailResetAll() {
  if (world_fail) memset(world_fail, 0, window_columns*world_window_banks);
  g_world_retry.fail_count = 0; g_world_retry.retry_cursor = 0; g_world_retry.retry_next_ms = 0; g_world_retry.retry_interval_ms = FAIL_RETRY_MIN_MS;
  g_world_retry.victim_blocks = false;
}

#ifdef MINESPCLONE_STREAM_STATS_ON
static void worldLoadProbe() {
  const uint32_t now = worldFreeHeap();
  StreamStats &t = g_stream_stats;
  if (!t.heap_probe_seen || now < t.heap_min_seen) { t.heap_min_seen = now; t.heap_probe_seen = 1; }
  if (g_probe_heap_before > now && g_probe_heap_before - now > t.load_drop_max) t.load_drop_max = g_probe_heap_before - now;
#if defined(ESP8266)
  const uint32_t fs = ESP.getFreeContStack();
  if (!t.stack_min_free || fs < t.stack_min_free) t.stack_min_free = fs;
#endif
}
static void worldStreamStatsReport() {
  const StreamStats &t = g_stream_stats;
  platformSerialPrintf("[STREAM] fail now=%u peak=%lu marked=%lu cleared=%lu | loadfail storage=%lu decode=%lu gen=%lu | decode reread-ok=%lu regen=%lu\n",
    (unsigned)g_world_retry.fail_count, (unsigned long)t.fail_peak, (unsigned long)t.fail_marked, (unsigned long)t.fail_cleared,
    (unsigned long)t.load_fail_storage, (unsigned long)t.load_fail_decode, (unsigned long)t.load_fail_gen,
    (unsigned long)t.decode_reread_ok, (unsigned long)t.regenerations);
  platformSerialPrintf("[STREAM] retry attempts=%lu ok=%lu backoff-doublings=%lu interval=%lu ms | evict pool-reserve=%lu load-fallback=%lu victim-save-fail=%lu victim-skips=%lu | heap-low-pauses=%lu | steps total=%lu healthy=%lu retry=%lu\n",
    (unsigned long)t.retry_attempts, (unsigned long)t.retry_success, (unsigned long)t.backoff_doublings,
    (unsigned long)g_world_retry.retry_interval_ms, (unsigned long)t.evict_pool_reserve, (unsigned long)t.evict_load_fallback,
    (unsigned long)t.evict_blocked, (unsigned long)t.victim_skips, (unsigned long)t.heap_low_pauses,
    (unsigned long)t.steps_total, (unsigned long)t.steps_healthy, (unsigned long)t.steps_retry);
#if MINESPCLONE_GEN_JOBS
  worldGenStatsReport();
#endif
  platformSerialPrintf("[STREAM] heap-probe min-free=%lu B max-load-drop=%lu B min-free-stack=%lu B\n",
    (unsigned long)(t.heap_probe_seen ? t.heap_min_seen : 0UL), (unsigned long)t.load_drop_max, (unsigned long)t.stack_min_free);
#ifdef MINESPCLONE_PLATFORM_IO_PROBE
  // Net heap change sampled right after open/read, while the File object is alive (not a peak-allocation measure).
  platformSerialPrintf("[STREAM] io-probe opens=%lu min-free-while-open=%lu B max-open-drop=%lu B max-read-drop=%lu B\n",
    (unsigned long)g_io_open_count, (unsigned long)(g_io_open_count ? g_io_heap_min : 0UL),
    (unsigned long)g_io_open_drop_max, (unsigned long)g_io_read_drop_max);
#endif
}
#else
static void worldStreamStatsReport() {}
#endif


static void worldPrintChunksStatus() {
  unsigned unloaded=0, loading=0, empty=0, data=0, dirty_columns=0, inline_count=0, surface_count=0, exception_count=0;
  for (int cz=0; cz<active_cols_xz; ++cz) {
    for (int cx=0; cx<active_cols_xz; ++cx) {
      const ChunkColumn &col=getRingColumn(cx,cz);
      if (chunkColumnDirty(col)) ++dirty_columns;
      for (int sy=0; sy<active_sub_y; ++sy) {
        switch (chunkSubChunkResidency(col,sy)) {
          case SUBCHUNK_LOADING: ++loading; break;
          case SUBCHUNK_RESIDENT_EMPTY: ++empty; break;
          case SUBCHUNK_RESIDENT_DATA:
            ++data; if(chunkInline(col,sy))++inline_count;
            else if(chunkBinaryTag(col,sy)) {
              const auto &b=chunkBinary(col,sy);
              if(b.mode&128U)++surface_count;
              if(surfacePoolCount(b))++exception_count;
            }
            break;
          default: ++unloaded; break;
        }
      }
    }
  }
  platformLog("[CHUNKS] freeze=%s streamer=%s ring=active window=%dx%dx%d\n",
    world_chunks_frozen?"true":"false", world_chunks_frozen?"paused":"running",
    active_cols_xz,active_sub_y,active_cols_xz);
  platformLog("[CHUNKS] residency data=%u empty=%u loading=%u unloaded=%u dirty-columns=%u\n",
    data,empty,loading,unloaded,dirty_columns);
  platformLog("[CHUNKS] pool used=%d free=%d/%d heap=%lu B player=%.2f,%.2f,%.2f\n",
    active_pool_slots-poolFreeCount(),poolFreeCount(),active_pool_slots,
    (unsigned long)platformFreeHeap(),player.x,player.y,player.z);
  platformLog("[CHUNKS] units used=%d/%d free-whole-pairs=%d binary=%s inline=%s inline-count=%u\n",
    2*active_pool_slots-poolFreeHalves(),2*active_pool_slots,poolFreeCount(),world_binary_pool_enabled?"on":"off",world_inline_pool_enabled?"on":"off",inline_count);
  platformLog("[CHUNKS] surface-cap=%d surface-count=%u exception-records=%u\n",
    (int)world_surface_cap,surface_count,exception_count);
  platformLog("[CHUNKS] load-failed=%u retry-interval=%lu ms victim-blocks=%u\n",
    (unsigned)g_world_retry.fail_count,(unsigned long)g_world_retry.retry_interval_ms,(unsigned)g_world_retry.victim_blocks);
  resReport(false);
  worldStreamStatsReport();
}

static bool worldCommandTokenEq(const char *a,const char *b) {
  while (*a && *b) {
    char ca=*a++, cb=*b++;
    if (ca>='A' && ca<='Z') ca=(char)(ca-'A'+'a');
    if (cb>='A' && cb<='Z') cb=(char)(cb-'A'+'a');
    if (ca!=cb) return false;
  }
  return *a==0 && *b==0;
}

static const char* const worldCommandPaths[] = {
  "help", "set", "set player", "set player noclip", "set player freefly",
  "set chunks", "set chunks freeze", "set chunks status", "set chunks binary", "set chunks inline", "set chunks surface", "tp"
};
static const unsigned worldCommandPathCount = sizeof(worldCommandPaths)/sizeof(worldCommandPaths[0]);
static void worldPrintCommandHelp(const char* path) {
  char normalized[48]={0}; unsigned n=0;
  if(path) while(*path && n<sizeof(normalized)-1) { char c=*path++; normalized[n++]=(c>='A'&&c<='Z')?char(c-'A'+'a'):c; }
  unsigned first=0;while(first<n && normalized[first]==' ')++first;if(first){unsigned j=0;while(first+j<n){normalized[j]=normalized[first+j];++j;}normalized[j]=0;n=j;}
  while(n && normalized[n-1]==' ') normalized[--n]=0;
  if(!n) {
    platformLog("Available root commands:\n  /help [path]\n  /set\n  /tp x,z | /tp x,y,z\n"); return;
  }
  if(worldCommandTokenEq(normalized,"set")) {
    platformLog("/set commands:\n  player\n  chunks\n"); return;
  }
  if(worldCommandTokenEq(normalized,"set player")) {
    platformLog("/set player commands:\n  noclip <true|false>\n  freefly <true|false>\n"); return;
  }
  if(worldCommandTokenEq(normalized,"set chunks")) {
    platformLog("/set chunks commands:\n  freeze <true|false>\n  binary <true|false>\n  inline <true|false>\n  surface <off|0|3|full>\n  status\n"); return;
  }
  if(worldCommandTokenEq(normalized,"help")) {
    platformLog("Usage: /help [command path]\n"); return;
  }
  platformLog("No help for: %s\n",normalized);
}

static void worldHandleConsoleCommand(char *line) {
  if (!line) return;
  while (*line==' ' || *line=='\t') ++line;
  if (*line=='/') ++line;
  while (*line==' ' || *line=='\t') ++line;

  char t0[16]={0},t1[16]={0},t2[16]={0},t3[16]={0},extra[2]={0};
  const int n=sscanf(line," %15s %15s %15s %15s %1s",t0,t1,t2,t3,extra);
  if(worldCommandTokenEq(t0,"help")) {
    char path[48]={0};
    if(n>=2) { strncpy(path,line+4,sizeof(path)-1); }
    worldPrintCommandHelp(path); return;
  }
  if (n==3 && worldCommandTokenEq(t0,"set") &&
      worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"status")) {
    worldPrintChunksStatus(); return;
  }
  if(n==4 && worldCommandTokenEq(t0,"set") &&
      worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"surface")) {
    if(worldCommandTokenEq(t3,"off") || worldCommandTokenEq(t3,"false")) world_surface_cap=-1;
    else if(worldCommandTokenEq(t3,"0")) world_surface_cap=0;
    else if(worldCommandTokenEq(t3,"3")) world_surface_cap=3;
    else if(worldCommandTokenEq(t3,"full") || worldCommandTokenEq(t3,"true")) world_surface_cap=14;
    else {platformLog("[CMD] ERR expected off, 0, 3 or full\n");return;}
    platformLog("[CMD] OK surface cap=%d (new loads/edits; existing records remain valid)\n",(int)world_surface_cap);return;
  }
#if MINESPCLONE_FLASH_CACHE
  if(n==4 && worldCommandTokenEq(t0,"set") && worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"flash")) {
    if(worldCommandTokenEq(t3,"snap")) flashMirrorSnapshot();
    else if(worldCommandTokenEq(t3,"off")) { flashMirrorOff(); platformLog("[FCACHE] off, reading RAM\n"); }
    else if(worldCommandTokenEq(t3,"status")) flashMirrorStatus();
    else if(worldCommandTokenEq(t3,"test")) flashCacheSelfTest();
    else if(worldCommandTokenEq(t3,"tier")) { if(flashTierBegin()) platformLog("[FCACHE] tier ready, %u entries at 0x%X\n",(unsigned)FLASH_TIER_ENTRIES,(unsigned)g_ft.base); }
    else if(worldCommandTokenEq(t3,"free")) { const unsigned n=flashTierMoveAll(); platformLog("[FCACHE] moved %u chunks to flash\n",n); flashTierStatus(); }
    else if(worldCommandTokenEq(t3,"auto")) { g_ft.autoMove=true; platformLog("[FCACHE] auto move on\n"); }
    else if(worldCommandTokenEq(t3,"manual")) { g_ft.autoMove=false; platformLog("[FCACHE] auto move off\n"); }
    else if(worldCommandTokenEq(t3,"back")) { const unsigned n=flashTierPromoteAll(); platformLog("[FCACHE] promoted %u chunks back to RAM\n",n); flashTierStatus(); }
    else if(worldCommandTokenEq(t3,"tstat")) flashTierStatus();
    else if(worldCommandTokenEq(t3,"check")) flashTierCheck();
    else platformLog("[CMD] ERR expected snap, off, status, test, tier, free, auto, manual, back, tstat or check\n");
    return;
  }
#endif
  if(n==4 && worldCommandTokenEq(t0,"set") && worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"inline")) {
    if(worldCommandTokenEq(t3,"true")) world_inline_pool_enabled=true;
    else if(worldCommandTokenEq(t3,"false")) world_inline_pool_enabled=false;
    else {platformLog("[CMD] ERR expected true or false\n");return;}
    platformLog("[CMD] OK inline slabs=%s (new loads/edits; existing records remain valid)\n",world_inline_pool_enabled?"true":"false");return;
  }
  if(n==4 && worldCommandTokenEq(t0,"set") && worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"binary")) {
    if(worldCommandTokenEq(t3,"true")) world_binary_pool_enabled=true;
    else if(worldCommandTokenEq(t3,"false")) world_binary_pool_enabled=false;
    else { platformLog("[CMD] ERR expected true or false\n"); return; }
    platformLog("[CMD] OK binary pool=%s (new loads/edits; existing records remain valid)\n",world_binary_pool_enabled?"true":"false");
    return;
  }
  if (n==4 && worldCommandTokenEq(t0,"set") &&
      worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"freeze")) {
    if (worldCommandTokenEq(t3,"true")) {
      world_chunks_frozen=true;
      platformLog("[CMD] OK set chunks freeze true; automatic loads and emergency evictions paused\n");
      platformLog("[CMD] Ring shifts still save and release outgoing columns; physics and edits remain active\n");
    } else if (worldCommandTokenEq(t3,"false")) {
      world_chunks_frozen=false;
      platformLog("[CMD] OK set chunks freeze false; automatic streaming resumed\n");
    } else platformLog("[CMD] ERR expected true or false: /set chunks freeze <true|false>\n");
    return;
  }
  if (n==4 && worldCommandTokenEq(t0,"set") &&
      worldCommandTokenEq(t1,"player") &&
      (worldCommandTokenEq(t2,"noclip") || worldCommandTokenEq(t2,"freefly"))) {
    bool value;
    if (worldCommandTokenEq(t3,"true")) value=true;
    else if (worldCommandTokenEq(t3,"false")) value=false;
    else { platformLog("[CMD] ERR expected true or false\n"); return; }
    if (worldCommandTokenEq(t2,"noclip")) {
      player.noclip=value;
      platformLog("[CMD] OK player noclip=%s\n",value?"true":"false");
    } else {
      player.freefly=value;
      player.vy=0.0f;
      player.on_ground=false;
      platformLog("[CMD] OK player freefly=%s\n",value?"true":"false");
    }
    return;
  }
  if (worldCommandTokenEq(t0,"tp")) {
    float x=0.0f,y=player.y,z=0.0f; char tail=0;
    // Parsed by hand instead of sscanf("%f"): the nonos8266 and Arduino ESP8266 libc builds have no float
    // scanf, so /tp always answered "ERR usage" there (found while scripting fixed camera spots for espemu
    // benchmarks). strtof would pull libgcc double helpers into nonos8266's nearly full IRAM.
    float v[3]; int count=0; (void)tail;
    const char *p=line; while (*p==' ') ++p; while (*p && *p!=' ') ++p;   // skip "tp"
    while (count<3) {
      while (*p==' ') ++p;
      const bool neg=*p=='-'; if (*p=='-' || *p=='+') ++p;
      if ((*p<'0' || *p>'9') && *p!='.') break;
      uint32_t whole=0, frac=0, scale=1;
      while (*p>='0' && *p<='9') { if (whole<100000000U) whole=whole*10U+(uint32_t)(*p-'0'); ++p; }
      if (*p=='.') { ++p; while (*p>='0' && *p<='9') { if (scale<100000U) { frac=frac*10U+(uint32_t)(*p-'0'); scale*=10U; } ++p; } }
      const float f=(float)whole+(float)frac/(float)scale;
      v[count++]=neg?-f:f;
      while (*p==' ') ++p;
      if (*p==',') { ++p; continue; }
      break;
    }
    while (*p==' ' || *p=='\r' || *p=='\n') ++p;
    if (*p || (count!=2 && count!=3)) {
      platformLog("[CMD] ERR usage: /tp x,z  OR  /tp x,y,z\n"); return;
    }
    if (count==3) { x=v[0]; y=v[1]; z=v[2]; } else { x=v[0]; z=v[1]; }
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) ||
        x<0.0f || x>=(float)active_world_w ||
        z<0.0f || z>=(float)active_world_d ||
        y<1.0f || y>30000.0f) {
      platformLog("[CMD] ERR coordinates outside active window (x=0..%d, y=1..30000, z=0..%d)\n",
                  active_world_w-1,active_world_d-1); return;
    }
    player.x=x; player.y=y; player.z=z;
    player.vx=player.vy=player.vz=0.0f; player.on_ground=false;
    player.last_input_ms=millis(); player.auto_demo=false;
    platformLog("[CMD] OK teleport local position %.2f,%.2f,%.2f\n",x,y,z);
    return;
  }
  platformLog("[CMD] ERR unknown command: %s\n",line);
  platformLog("[CMD] Available: /set chunks freeze true|false ; /set chunks status ; /set player noclip|freefly true|false ; /tp x,z|x,y,z\n");
}


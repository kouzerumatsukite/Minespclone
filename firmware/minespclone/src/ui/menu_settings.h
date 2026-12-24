#pragma once
// Settings table and toggles (split from device_ui.h in Refactor v2 Phase 4): MenuInput / MenuSetting, one value and one
// action function per row id, the menu_settings[] table (flash), and menuBuildItems, which turns the table into the
// visible rows. Included after menu_model.h and log_viewer.h.

// ---------------------------------------------------------------------------------------------------------------------
// Row behaviour keyed by item id (V63am): how a row shows its value and what it does on adjust / select.
// Navigation (ENTER_MENU, BACK) stays in the descriptor table; this table has the rest.
// ---------------------------------------------------------------------------------------------------------------------
static bool oled_game_clear_pending = true;   // set by every menu frame; OLED gameplay clears the canvas once on entry
static void wifiManagerStartScan();
static void applyWifiConfig();
static void menuLeavePage(MenuPageId target);
static void menuEnterPage(MenuPageId page);
static inline void menuRedraw() { menu_dirty = true; menu_sync_req = true; }

#define UI_MENU_KIND (menuOnOled() ? "OLED" : "TFT")
#define UI_GAME_SCREEN (OUTPUT_ON_OLED ? "OLED" : "TFT")

struct MenuInput { int delta; int adj_dir; bool select; };   // delta = adj_dir, or +1 when only select was pressed
struct MenuSetting {
  MenuItemId id;
  const char* (*value)(char* buf, size_t cap);   // text shown at the right of the row, or nullptr
  void (*act)(const MenuInput& in);              // adjust / execute; nullptr when the row has no behaviour of its own
  const char* (*label)(char* buf, size_t cap);   // optional dynamic label (V63dv: written into buf); nullptr = descriptor name
};

#define MENU_VAL(name) static const char* name(char* b, size_t n)
#define MENU_ACT(name) static void name(const MenuInput& in)
#define MENU_FMT(...) (platformSnprintf(b, n, __VA_ARGS__), b)
// V63dv: a fixed value or label kept in flash, copied into the row's buffer (a plain literal costs DRAM on the ESP8266)
#define MENU_STR(s) (platformFlashCopy(b, n, platformFlashP(s)), b)

// Play
MENU_VAL(mvPlaySlot) { if(cfg.world_slot<3)return MENU_FMT("Slot %u",(unsigned)cfg.world_slot+1U);return MENU_FMT("Tall %u",(unsigned)cfg.world_slot%3+1U); }
MENU_ACT(maPlaySlot) { cfg.world_slot = (cfg.world_slot + (in.delta > 0 ? 1 : 5)) % 6; cfg.world_h=cfg.world_slot<3?32:64; SavedWorldMeta meta={};if(cfg.world_slot>=3&&readSavedWorldMeta(meta))cfg.world_h=meta.world_h; saveConfig(); refreshSavedWorldFlag(); menuRedraw(); }
MENU_VAL(mvPlayMode) { return cfg.play_mode == 0 ? MENU_STR("LCD Only") : (cfg.play_mode == 2 ? MENU_STR("LCD+Srv") : MENU_STR("Server")); }
MENU_ACT(maPlayMode) { cfg.play_mode = (cfg.play_mode + (in.delta > 0 ? 1 : 2)) % 3; saveConfig(); menuRedraw(); }
MENU_ACT(maPlayContinue) { if (in.select && !startWorldFromMenu()) platformLog("Cannot start world\n"); }
MENU_VAL(mlPlayContinue) { return saved_world_exists || cfg.world_slot>=3 ? nullptr : MENU_STR("Continue (New)"); }
// New World
MENU_VAL(mvNwPreset) { return MENU_FMT("%.12s", terrainName(cfg.world_preset)); }
MENU_ACT(maNwPreset) { applyWorldPreset((cfg.world_preset + (in.delta > 0 ? 1 : PRESET_COUNT-1)) % PRESET_COUNT); menuRedraw(); }
MENU_VAL(mvNwSeed) { return MENU_FMT("%08lX", (unsigned long)worldSeed); }
MENU_ACT(maNwSeed) { worldSeed += in.delta; if (in.select) worldSeed = deriveSeed(worldSeed, millis()); menuRedraw(); }
MENU_VAL(mvView) {
  switch (view_selection.preset) {
    case VIEW_TINY: return MENU_STR("Tiny");
    case VIEW_SHORT: return MENU_STR("Short");
    case VIEW_NORMAL: return MENU_STR("Normal");
    case VIEW_FAR: return MENU_STR("Far");
    case VIEW_EXTREME: return MENU_STR("Extreme");
    default: return MENU_STR("Custom");
  }
}
MENU_ACT(maView) {
  const int next = ((int)view_selection.preset + (in.delta < 0 ? VIEW_COUNT - 1 : 1)) % VIEW_COUNT;
  viewSelect(view_selection, (ViewPreset)next, viewDeviceResolution());
  menuViewSave();
}
MENU_VAL(mvNwSize) {
  const ViewResolution r = viewDeviceResolution();
  const unsigned cols = view_selection.preset == VIEW_CUSTOM ? r.requested.cols : r.effective.cols;
  return MENU_FMT("%ux%u ch", cols, cols);
}
MENU_ACT(maNwSize) {
  if (view_selection.preset != VIEW_CUSTOM) return;
  int cols = (int)view_selection.custom.cols + (in.delta < 0 ? -1 : 1);
  if (cols < 4) cols = 63;
  if (cols > 63) cols = 4;
  view_selection.custom.cols = (uint8_t)cols;
  menuViewSave();
}
MENU_VAL(mvNwGround) { return MENU_FMT("%u", (unsigned)cfg.base_ground*(cfg.world_h/32)); }
MENU_ACT(maNwGround) {
  int max_g = 26;
  int next_g = (int)cfg.base_ground + in.delta;
  if (next_g < 3) next_g = max_g;
  if (next_g > max_g) next_g = 3;
  cfg.base_ground = (uint8_t)next_g;
  if (cfg.water_level > cfg.base_ground) cfg.water_level = cfg.base_ground - 1;
  menuRedraw();
}
MENU_VAL(mvNwWater) { return MENU_FMT("%u", (unsigned)cfg.water_level*(cfg.world_h/32)); }
MENU_ACT(maNwWater) {
  int max_w = 27;
  int next_w = (int)cfg.water_level + in.delta;
  if (next_w < 1) next_w = max_w;
  if (next_w > max_w) next_w = 1;
  cfg.water_level = (uint8_t)next_w;
  menuRedraw();
}
MENU_VAL(mvNwHeight) { if(cfg.world_h==32)return MENU_FMT("32 (Slot %u)",unsigned(cfg.world_slot%3+1));return MENU_FMT("%u (Tall %u)",unsigned(cfg.world_h),unsigned(cfg.world_slot%3+1)); }
MENU_ACT(maNwHeight) {
  unsigned i=cfg.world_h==128?2:cfg.world_h==64?1:0;
  i=(i+(in.delta<0?2:1))%3;cfg.world_h=uint8_t(32U<<i);
  cfg.world_slot=uint8_t(cfg.world_slot%3+(i?3:0));
  viewApplyConfig();refreshSavedWorldFlag();menuRedraw();
}
MENU_ACT(maNwStart) {
  if (!in.select) return;
  if (!viewPrepareWorld()) {
    platformLog("Cannot create world: insufficient memory for the selected view distance\n");
    menuRedraw();
    return;
  }
  generatorVersion = newWorldGeneratorVersion();
  if (!initNewWorld()) {
    platformLog("Cannot create world: pool allocation or spawn preload failed; see [WORLD] diagnostics and retry\n");
    menuRedraw();
  } else {
    viewLogWorldAllocation();
    saveConfig();
    if (displayHasTft()) lcd.fillScreen(TFT_BLACK);
    player.auto_demo = false; player.last_input_ms = millis();   // V64ap: demo idle time counts from the start
    app_state = STATE_PLAYING; menu_sync_req = true;
  }
}
// Engine
MENU_VAL(mvEnPool) {
  const ViewResolution r = viewDeviceResolution();
  const unsigned pool = view_selection.preset == VIEW_CUSTOM ? r.requested.pool : r.effective.pool;
  if (!pool) return MENU_FMT("Auto ~%u", r.pool_slots);
  return pool == r.pool_slots ? MENU_FMT("%u slots", pool) : MENU_FMT("%u/~%u", pool, r.pool_slots);
}
MENU_ACT(maEnPool) {
  if (view_selection.preset != VIEW_CUSTOM) return;
  int next = (int)view_selection.custom.pool + (in.delta < 0 ? -4 : 4);
  const int limit = activeMaxPoolSlots();
  if (!view_selection.custom.pool) next = in.delta < 0 ? limit : 24;
  else if (next < 24 || next > limit) next = 0;
  view_selection.custom.pool = (uint16_t)next;
  menuViewSave();
}
MENU_VAL(mvEnCache) { return MENU_FMT("%u", (unsigned)regionstore::configuredCache()); }
MENU_ACT(maEnCache) { int c = (int)regionstore::configuredCache() + in.delta; if (c < 0) c = 16; if (c > 16) c = 0; if (regionstore::resizeCache(c)) saveConfig(); menuRedraw(); }
MENU_VAL(mvEnSteps) { return MENU_FMT("%u/tick", (unsigned)stream_steps_per_tick); }
MENU_ACT(maEnSteps) {
  int c = (int)stream_steps_per_tick + in.delta;
  if (c < STREAM_STEPS_MIN) c = STREAM_STEPS_MAX; if (c > STREAM_STEPS_MAX) c = STREAM_STEPS_MIN;
  stream_steps_per_tick = (uint8_t)c; saveConfig();
  platformLog("[CONFIG] Chunk steps per tick: %u\n", (unsigned)stream_steps_per_tick);
  menuRedraw();
}
MENU_VAL(mvEnBudget) {
  const unsigned ms = STREAM_BUDGET_MS[stream_budget_index < STREAM_BUDGET_COUNT ? stream_budget_index : STREAM_BUDGET_DEFAULT];
  return ms ? MENU_FMT("%u ms", ms) : "Off";
}
MENU_ACT(maEnBudget) {
  stream_budget_index = (uint8_t)((stream_budget_index + (in.delta < 0 ? STREAM_BUDGET_COUNT - 1 : 1)) % STREAM_BUDGET_COUNT);
  saveConfig();
  platformLog("[CONFIG] Stream budget: %u ms (0 = off)\n", (unsigned)STREAM_BUDGET_MS[stream_budget_index]);
  menuRedraw();
}
MENU_VAL(mvEnRetry) { if (stream_retry_per_tick) return MENU_FMT("%u/tick", (unsigned)stream_retry_per_tick); return MENU_FMT("Off"); }
MENU_ACT(maEnRetry) {
  int c = (int)stream_retry_per_tick + in.delta;
  if (c < STREAM_RETRY_MIN) c = STREAM_RETRY_MAX; if (c > STREAM_RETRY_MAX) c = STREAM_RETRY_MIN;
  stream_retry_per_tick = (uint8_t)c; saveConfig();
  platformLog("[CONFIG] Retry steps per tick: %u\n", (unsigned)stream_retry_per_tick);
  menuRedraw();
}
// Render
MENU_VAL(mvEnOrder) { return stream_order_view ? MENU_STR("View") : MENU_STR("Nearby"); }
MENU_ACT(maEnOrder) {
  (void)in;
  if (view_selection.preset != VIEW_CUSTOM) return;
  view_selection.custom.order_view = !view_selection.custom.order_view;
  menuViewSave();
}
MENU_VAL(mvRnFov) { return MENU_FMT("%u%%", (unsigned)cfg.fov_pct); }
MENU_ACT(maRnFov) { int f = (int)cfg.fov_pct + in.delta * 4; if (f < 56) f = 96; if (f > 96) f = 56; cfg.fov_pct = (uint8_t)f; saveConfig(); menuRedraw(); }
MENU_VAL(mvRnSteps) {
  const ViewResolution r = viewDeviceResolution();
  return MENU_FMT("%u", (unsigned)(view_selection.preset == VIEW_CUSTOM ? r.requested.steps : r.effective.steps));
}
MENU_ACT(maRnSteps) {
  if (view_selection.preset != VIEW_CUSTOM) return;
  view_selection.custom.steps = viewNextSteps(view_selection.custom.steps, in.delta);
  menuViewSave();
}
MENU_VAL(mlRnSteps) { return renderer_mode == 1 ? MENU_STR("Max Depth") : nullptr; }
MENU_VAL(mvRnFog) { return cfg.fog_enabled ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maRnFog) { (void)in; cfg.fog_enabled = !cfg.fog_enabled; saveConfig(); menuRedraw(); }
MENU_VAL(mvDpSkyTime) { return sky_night_mode ? MENU_STR("Night") : MENU_STR("Day"); }
MENU_ACT(maDpSkyTime) { (void)in; setSkyNight(!sky_night_mode); saveConfig(); menuRedraw(); }
MENU_VAL(mvRnClouds) { return sky_cloud_mode == CLOUD_FANCY ? MENU_STR("Fancy") : sky_cloud_mode == CLOUD_FAST ? MENU_STR("Fast") : MENU_STR("Off"); }
MENU_ACT(maRnClouds) {
  sky_cloud_mode = (uint8_t)((sky_cloud_mode + (in.delta < 0 ? CLOUD_MODE_COUNT - 1 : 1)) % CLOUD_MODE_COUNT);
  saveConfig(); menuRedraw();
}
MENU_VAL(mvRnUnknown) { return unknown_fog ? MENU_STR("Fog") : MENU_STR("Air"); }   // V64b (R1)
MENU_ACT(maRnUnknown) { (void)in; unknown_fog = unknown_fog ? 0 : 1; saveConfig(); menuRedraw(); }
// V64i: Chunk Loading switches, one bit of res_features each (residency.h).
static const char *menuResFeatureVal(uint8_t f, char *b, size_t n) { return (res_features & f) ? MENU_STR("On") : MENU_STR("Off"); }
static void menuResFeatureFlip(uint8_t f) {
  if (f == RES_F_DEMAND || f == RES_F_EVICT_VIEW) {
    if (view_selection.preset != VIEW_CUSTOM) return;
    if (f == RES_F_DEMAND) view_selection.custom.demand = !view_selection.custom.demand;
    else view_selection.custom.evict_view = !view_selection.custom.evict_view;
    menuViewSave();
    return;
  }
  res_features ^= f; resGuardSync(); saveConfig(); menuRedraw();   // V64cb: frees or allocates the load guard tables
  platformLog("[CONFIG] Chunk loading switches: 0x%02X\n", (unsigned)res_features);
}
MENU_VAL(mvClDemand) { return menuResFeatureVal(RES_F_DEMAND, b, n); }
MENU_ACT(maClDemand) { (void)in; menuResFeatureFlip(RES_F_DEMAND); }
MENU_VAL(mvClPredict) { return menuResFeatureVal(RES_F_PREDICT, b, n); }
MENU_ACT(maClPredict) { (void)in; menuResFeatureFlip(RES_F_PREDICT); }
MENU_VAL(mvClEvict) { return menuResFeatureVal(RES_F_EVICT_VIEW, b, n); }
MENU_ACT(maClEvict) { (void)in; menuResFeatureFlip(RES_F_EVICT_VIEW); }
MENU_VAL(mvClPresave) { return menuResFeatureVal(RES_F_PRESAVE, b, n); }
MENU_ACT(maClPresave) { (void)in; menuResFeatureFlip(RES_F_PRESAVE); }
MENU_VAL(mvClCooldown) { return menuResFeatureVal(RES_F_COOLDOWN, b, n); }
MENU_ACT(maClCooldown) { (void)in; menuResFeatureFlip(RES_F_COOLDOWN); }
MENU_VAL(mvClSwap) { return menuResFeatureVal(RES_F_SWAP, b, n); }   // V64bv
MENU_ACT(maClSwap) { (void)in; menuResFeatureFlip(RES_F_SWAP); }
MENU_VAL(mvClNear) { return menuResFeatureVal(RES_F_NEAR, b, n); }   // V64cg
MENU_ACT(maClNear) { (void)in; menuResFeatureFlip(RES_F_NEAR); }
MENU_VAL(mvClBuried) { return menuResFeatureVal(RES_F_BURIED, b, n); }   // V64cg
MENU_ACT(maClBuried) { (void)in; menuResFeatureFlip(RES_F_BURIED); }
// V63ht: Texture Cache Off / 320 B / 640 B / 960 B / 1280 B (0..4 ways of 64 four-texel words); the value shows
// what was allocated, so a size the heap can't give shows the smaller one that was used.
MENU_VAL(mvRnTexCache) {
  return texel_cache_ways ? MENU_FMT("%u B", texelCacheBytes(texel_cache_ways)) : MENU_STR("Off");
}
MENU_ACT(maRnTexCache) {
  texel_cache_ways = (uint8_t)((texel_cache_ways + (in.delta < 0 ? TEXEL_CACHE_MAX_WAYS : 1U)) % (TEXEL_CACHE_MAX_WAYS + 1U));
  texelCacheApply(); saveConfig(); menuRedraw();
}
MENU_VAL(mvRnCross) { return cfg.show_crosshair ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maRnCross) { (void)in; cfg.show_crosshair = !cfg.show_crosshair; saveConfig(); menuRedraw(); }
MENU_VAL(mvRnRenderer) {
  return renderer_mode == 4 ? MENU_STR("H-Sweep") : renderer_mode == 3 ? MENU_STR("Plane AoS") : renderer_mode == 2 ? MENU_STR("Plane SoA") :
         renderer_mode == 1 ? MENU_STR("Y-Sweep") : MENU_STR("HDDA");
}
MENU_ACT(maRnRenderer) {
  deviceSelectRenderer((renderer_mode + (in.delta < 0 ? 4U : 1U)) % 5U);
  lcd_interlace_phase = 0; saveConfig(); menuRedraw();
}
MENU_VAL(mvRnPacket) { return MENU_FMT("%u", (unsigned)plane_width); }
MENU_ACT(maRnPacket) {
  if (renderer_mode != 1) return;
  const unsigned w = plane_width;
  saved_sweep_width = plane_width = in.delta < 0 ? (w == 4 ? 128 : w / 2) : (w == 128 ? 4 : w * 2);
  lcd_interlace_phase = 0; saveConfig(); menuRedraw();
}
// Display
MENU_VAL(mvDpOutput) { outputModeName(output_mode, b, (unsigned)n); return b; }
MENU_ACT(maDpOutput) {
  output_mode = (uint8_t)((output_mode + (in.delta < 0 ? OUTPUT_MODE_COUNT - 1 : 1)) % OUTPUT_MODE_COUNT);
  applyOutputMode(); lcd_interlace_phase = 0; saveConfig(); menuRedraw();
  oled_game_clear_pending = true;
}
MENU_VAL(mvDpInterlace) { return cfg.interlaced_lcd ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maDpInterlace) { (void)in; cfg.interlaced_lcd = !cfg.interlaced_lcd; saveConfig(); menuRedraw(); }
MENU_VAL(mvDpBright) { return MENU_FMT("%+d", (int)oled_brightness); }
MENU_ACT(maDpBright) { int v = (int)oled_brightness + in.delta; if (v < -4) v = 4; if (v > 4) v = -4; oled_brightness = (int8_t)v; saveConfig(); menuRedraw(); }
MENU_VAL(mvDpInvert) { return oled_invert ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maDpInvert) { (void)in; oled_invert = !oled_invert; saveConfig(); menuRedraw(); }
// Wi-Fi
MENU_VAL(mvWfMode) { return cfg.wifi_mode == 0 ? MENU_STR("AP+STA") : (cfg.wifi_mode == 1 ? MENU_STR("AP Only") : MENU_STR("STA Only")); }
// V63cg: the mode is chosen on its own page (MENU_PAGE_WIFI_MODE); the Wi-Fi Settings row only opens it, so a stray
// press or left/right there no longer switches the mode. Picking the current mode again just returns.
static void menuWifiModePick(uint8_t mode) {
  if (mode != cfg.wifi_mode) {
    cfg.wifi_mode = mode;
    saveConfig();
    if (mode == 0) platformLog("[WIFI] Mode set to AP+STA\n");
    else if (mode == 1) platformLog("[WIFI] Mode set to AP only\n");
    else platformLog("[WIFI] Mode set to STA only\n");
    applyWifiConfig();
  }
  menuLeavePage(MENU_PAGE_WIFI_SETTINGS);
}
MENU_VAL(mvWfMode0) { return cfg.wifi_mode == 0 ? MENU_STR("current") : nullptr; }
MENU_VAL(mvWfMode1) { return cfg.wifi_mode == 1 ? MENU_STR("current") : nullptr; }
MENU_VAL(mvWfMode2) { return cfg.wifi_mode == 2 ? MENU_STR("current") : nullptr; }
MENU_ACT(maWfMode0) { if (in.select) menuWifiModePick(0); }
MENU_ACT(maWfMode1) { if (in.select) menuWifiModePick(1); }
MENU_ACT(maWfMode2) { if (in.select) menuWifiModePick(2); }
// V63cg: captive portal + DNS on the ESP's AP and mDNS name minespclone.local (server.h netPortalApply).
MENU_VAL(mvWfPortal) { return net_portal_enabled ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maWfPortal) {
  (void)in;
  net_portal_enabled = !net_portal_enabled;
  saveConfig();
  netPortalApply();
  menuRedraw();
}
MENU_ACT(maWfScan) { if (in.select) wifiManagerStartScan(); }
MENU_ACT(maWfReconnect) { if (in.select) { applyWifiConfig(); menuRedraw(); } }
// Logs
MENU_ACT(maLgShow) {
  if (!in.select) return;
  menu_show_log = true;
  menu_history_scroll = 0;
  menuRedraw();
}
// Log to Flash: OFF, Instant, 1s .. 60s (flush interval while recording). Position 0 = OFF, k = LOG_FLUSH_SECONDS[k-1].
MENU_VAL(mvLgRecord) {
  if (!menu_log_record_enabled) return MENU_STR("OFF");
  const unsigned sec = LOG_FLUSH_SECONDS[log_flush_index < LOG_FLUSH_COUNT ? log_flush_index : 5];
  return sec ? MENU_FMT("%us", sec) : MENU_STR("Instant");
}
MENU_ACT(maLgRecord) {
  const int positions = LOG_FLUSH_COUNT + 1;
  const int cur = menu_log_record_enabled ? (int)log_flush_index + 1 : 0;
  const int next = (cur + (in.delta < 0 ? positions - 1 : 1)) % positions;
  const bool enabled = next != 0;
  if (enabled) log_flush_index = (uint8_t)(next - 1);
  const bool saved = menuLogSaveOptions();
  if (enabled != menu_log_record_enabled) {
    const bool ok = menuLogSetRecording(enabled);
    if (ok && enabled) platformLog("[LOG] File recording enabled\n");
    else if (ok) platformLog("[LOG] File recording disabled\n");
    else if (enabled) platformLog("[LOG] ERROR | Could not enable file recording\n");
    else platformLog("[LOG] ERROR | Could not disable file recording\n");
  }
  const unsigned sec = (unsigned)LOG_FLUSH_SECONDS[log_flush_index];   // V63dw: 0 = Instant (was "every 0 s")
  if (enabled && !sec && saved) platformLog("[LOG] Flash flush instant (every line)\n");
  else if (enabled && !sec) platformLog("[LOG] Flash flush instant (every line) (not saved)\n");
  else if (enabled && saved) platformLog("[LOG] Flash flush every %u s\n", sec);
  else if (enabled) platformLog("[LOG] Flash flush every %u s (not saved)\n", sec);
  menuRedraw();
}
MENU_VAL(mvLgEnabled) { return log_enabled ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maLgEnabled) {
  (void)in;
  if (log_enabled) platformLog("[LOG] Logging disabled (error lines still shown)\n");
  log_enabled = !log_enabled;
  const bool saved = menuLogSaveOptions();
  if (log_enabled && saved) platformLog("[LOG] Logging enabled\n");
  else if (log_enabled) platformLog("[LOG] Logging enabled (not saved)\n");
  menuRedraw();
}
// One checkbox per LogCategory (log_filter.h).
static void menuLogToggleCategory(uint8_t cat) {
  log_category_mask ^= (uint8_t)(1U << cat);
  menuLogSaveOptions();
  menuRedraw();
}
#define LOGCAT_ROW(fn, cat) \
  MENU_VAL(mvLc##fn) { return (log_category_mask & (1U << (cat))) ? MENU_STR("[x]") : MENU_STR("[ ]"); } \
  MENU_ACT(maLc##fn) { (void)in; menuLogToggleCategory(cat); }
LOGCAT_ROW(Chunk, LOGCAT_CHUNK)
LOGCAT_ROW(Slot, LOGCAT_SLOT)
LOGCAT_ROW(Pool, LOGCAT_POOL)
LOGCAT_ROW(Fps, LOGCAT_FPS)
LOGCAT_ROW(Oled, LOGCAT_OLED)
LOGCAT_ROW(Debug, LOGCAT_DEBUG)
LOGCAT_ROW(Other, LOGCAT_OTHER)
#undef LOGCAT_ROW
MENU_VAL(mvLgWs) { return menu_log_ws_enabled ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maLgWs) {
  const bool enabled = !menu_log_ws_enabled;
  const bool saved = menuLogSetWs(enabled);
  if (enabled) platformLog("[LOG] WebSocket logging enabled%s\n", saved ? "" : " (not saved)");
  else platformLog("[LOG] WebSocket logging disabled%s\n", saved ? "" : " (not saved)");
  menuRedraw();
}
// V63gf: log conversion. "Compress selected" opens Saved logs in pick mode: Select on a file converts it.
static bool log_pick_mode = false;
static void menuLogConvert(uint8_t op) {
  menu_show_mem_diag = false; mem_view_menu = false;      // the progress screen replaces Memory view
  logconv::start((logconv::Op)op);
  menuRedraw();
}
static void menuLogPickStart() {
  menu_show_mem_diag = false; mem_view_menu = false;
  log_pick_mode = true;
  menuEnterPage(MENU_PAGE_LOG_FILES);
}
MENU_ACT(maLgCompressAll) { if (in.select) menuLogConvert(logconv::OP_COMPRESS); }
MENU_ACT(maLgCompressPick) { if (in.select) menuLogPickStart(); }
MENU_ACT(maLgRecompressAll) { if (in.select) menuLogConvert(logconv::OP_RECOMPRESS); }
MENU_ACT(maLgUncompressAll) { if (in.select) menuLogConvert(logconv::OP_UNCOMPRESS); }
MENU_ACT(maLgWipeConfirm) {
  if (!in.select) return;
  const bool ok = menuLogRemoveSessions();
  if (ok) platformLog("[LOG] Saved session logs wiped\n"); else platformLog("[LOG] ERROR | Failed to wipe saved logs\n");
  menuLogRefreshUsage();
  menuLeavePage(MENU_PAGE_LOG_STORAGE);
}
// V63be Log Storage page. Sizes on this page are all in KB (one unit for the three rows).
MENU_VAL(mvLgLimit) { return MENU_FMT("%u KB", (unsigned)LOG_LIMIT_KB[logLimitEffective(log_limit_index)]); }
static void menuLogApplyLimit(uint8_t index) {
  log_limit_index = index;
  const bool saved = menuLogSaveOptions();
  platformLog("[LOG] Log limit %lu B%s\n", (unsigned long)logLimitBytes(index), saved ? "" : " (not saved)");
}
// V63dg: PX1 window; a change saves the options and, while a PX1 session is open, starts a new one with it.
// V63di: Auto (after 2048 B) picks per session; the row's description shows what it would take now.
MENU_VAL(mvLgWindow) {
  const uint8_t ws = logPx1WindowSetting();
  return ws == LOG_PX1_WINDOW_OFF ? MENU_FMT("Off") : ws == LOG_PX1_WINDOW_AUTO ? MENU_FMT("Auto") : MENU_FMT("%u B", (unsigned)LOG_PX1_WINDOWS[ws]);
}
MENU_ACT(maLgWindow) {
  const uint8_t steps = LOG_PX1_WINDOW_COUNT + 2U, cur = logPx1WindowSetting();   // V63ge: 256..2048, Auto, Off
  log_px1_window_index = (uint8_t)((cur + (in.delta < 0 ? steps - 1U : 1U)) % steps);
  menuLogSaveOptions();
  { char v[16]; platformLog("[LOG] PX1 window %s\n", mvLgWindow(v, sizeof v)); }
  if (menu_log_record_enabled && !log_px1_suppressed) menuLogStartSession();   // also retries PX1 after a .txt fallback
  menuRedraw();
}
// V63dh: PX1 match-finder table, same handling as the window.
MENU_VAL(mvLgTable) {
  const uint8_t ts = logPx1TableSetting();
  return ts == LOG_PX1_TABLE_AUTO ? MENU_FMT("Auto") : ts == LOG_PX1_TABLE_SCAN ? MENU_FMT("Scan") : MENU_FMT("%u B", (unsigned)LOG_PX1_TABLES[ts].bytes);
}
MENU_ACT(maLgTable) {
  const uint8_t steps = LOG_PX1_TABLE_COUNT + 1U, cur = logPx1TableSetting();
  log_px1_table_index = (uint8_t)((cur + (in.delta < 0 ? steps - 1U : 1U)) % steps);
  menuLogSaveOptions();
  { char v[16]; platformLog("[LOG] PX1 table %s\n", mvLgTable(v, sizeof v)); }
  if (menu_log_record_enabled && !log_px1_suppressed) menuLogStartSession();
  menuRedraw();
}
MENU_ACT(maLgLimit) {
  const uint8_t steps = (uint8_t)(logLimitMaxIndex() + 1U);   // only limits that fit this flash
  const uint8_t cur = logLimitEffective(log_limit_index);
  const uint8_t next = (uint8_t)((cur + (in.delta < 0 ? steps - 1U : 1U)) % steps);
  menuLogRefreshUsage();
  if (menu_log_usage_bytes > logLimitBytes(next)) {
    // Lower than what is stored: ask before deleting anything.
    log_limit_pending = next;
    menuEnterPage(MENU_PAGE_LOG_TRIM_CONFIRM);
    return;
  }
  menuLogApplyLimit(next);
  menuRedraw();
}
MENU_VAL(mvLgUsage) { return MENU_FMT("%lu KB", (unsigned long)((menu_log_usage_bytes + 1023UL) / 1024UL)); }
MENU_ACT(maLgUsage) { if (!in.select) return; menuLogRefreshUsage(); menuRedraw(); }
MENU_VAL(mvFlashFree) {
  if (!flashguard::state.known) return "?";
  return MENU_FMT("%lu KB", (unsigned long)(flashguard::freeBytes() / 1024UL));
}
MENU_ACT(maFlashFree) {
  if (!in.select) return;
  flashguard::probe();
  platformLog("[FLASH] LittleFS used %lu / %lu B, free %lu B\n", (unsigned long)flashguard::state.used,
              (unsigned long)flashguard::state.total, (unsigned long)flashguard::freeBytes());
  menuRedraw();
}
MENU_ACT(maLgTrimCancel) {
  if (!in.select) return;
  log_limit_pending = 0xFF;
  platformLog("[LOG] Log limit unchanged; old logs kept\n");
  menuLeavePage(MENU_PAGE_LOG_STORAGE);
}
MENU_ACT(maLgTrimConfirm) {
  if (!in.select) return;
  if (log_limit_pending < LOG_LIMIT_COUNT) {
    menuLogApplyLimit(log_limit_pending);
    unsigned removed = 0;
    const uint32_t freed = menuLogTrimTo(logLimitBytes(log_limit_index), &removed);
    platformLog("[LOG] Deleted %u old session log(s), freed %lu B; logs now use %lu B\n", removed,
                (unsigned long)freed, (unsigned long)menu_log_usage_bytes);
    if (menu_log_usage_bytes > logLimitBytes(log_limit_index))
      platformLog("[LOG] The open session alone is over the limit; it rolls over to a new file as it grows\n");
  }
  log_limit_pending = 0xFF;
  menuLeavePage(MENU_PAGE_LOG_STORAGE);
}

// V63cu: Experimental resets. 1 = settings (EEPROM + the /logs/*.cfg options), 2 = also every session log,
// 3 = factory reset (settings + format the whole LittleFS). Each goes through the shared confirmation page.
static uint8_t menu_erase_level = 0;
static const MenuItemId menu_erase_items[4] = {MENU_ITEM_NONE, MENU_ITEM_EXP_RESET_SETTINGS, MENU_ITEM_EXP_RESET_SETTINGS_LOGS,
                                               MENU_ITEM_EXP_FACTORY_RESET};
static void menuEraseAsk(uint8_t level) { menu_erase_level = level; menuEnterPage(MENU_PAGE_ERASE_CONFIRM); menu_cursor = 0; }
static void menuEraseAndRestart(uint8_t level) {
  if (level < 1 || level > 3) return;
  if (level == 3) platformLog("[UI] Factory reset: settings and the whole file system, then restart\n");
  else if (level == 2) platformLog("[UI] Reset settings and delete session logs, then restart\n");
  else platformLog("[UI] Reset settings, then restart\n");
  menu_log_record_enabled = false;
  menuLogCloseRecorder();                                  // flushes and closes the open session first
  for (size_t i = 0; i < CONFIG_EEPROM_BYTES; ++i) EEPROM.write((int)i, 0xFF);   // no magic -> defaults on boot
  EEPROM.commit();
  if (fs_ready) {
    if (level == 3) {
      LittleFS.end();
      const bool ok = LittleFS.format();
      if (ok) platformSerialPrintf("[UI] LittleFS format done\n"); else platformSerialPrintf("[UI] LittleFS format FAILED\n");
    } else {
      LittleFS.remove(MENU_LOG_SETTING_PATH); LittleFS.remove(MENU_LOG_WS_SETTING_PATH); LittleFS.remove(MENU_LOG_OPTS_PATH);
      LittleFS.remove(oled2::CFG_PATH);                     // V63ea: grey-mode settings
      if (level == 2) menuLogRemoveSessions();
    }
  }
  delay(50);
  ESP.restart();
}
// V63dk: start or stop the on-device PX1 benchmark (px1bench::service does the work from loop()).
MENU_VAL(mvExPx1Bench) {
  using namespace px1bench;
  switch (st.phase) {
    case SOURCE: return MENU_FMT("Text");
    case RUN: case VERIFY: return MENU_FMT("%u/%u", (unsigned)st.run + 1U, (unsigned)RUNS);
    case DONE: return MENU_FMT("Done");
    case FAILED: return MENU_FMT("Failed");
    case STOPPED: return MENU_FMT("Stopped");
    default: return MENU_FMT("Run");
  }
}
MENU_ACT(maExPx1Bench) {
  if (!in.select) return;
  if (px1bench::running()) px1bench::stop(px1bench::W_MENU);
  else px1bench::start();
  menuRedraw();
}
// V63gm: USB keyboard / mouse host. The value says what it found: OFF, ON (looking), KEYB, MOUSE, KB+MS.
MENU_VAL(mvExUsbHost) {
  switch (usbhost::state()) {
    case 0: return MENU_STR("OFF");
    case 1: return MENU_STR("ON");
    case 2: return MENU_STR("KEYB");
    case 3: return MENU_STR("MOUSE");
    default: return MENU_STR("KB+MS");
  }
}
MENU_ACT(maExUsbHost) {
  (void)in;
  usb_host_enabled = !usb_host_enabled;
  if (usb_host_enabled) { if (!usbhost::begin()) usb_host_enabled = false; }
  else usbhost::end();
  saveConfig();
  menuRedraw();
}
// V63gr: demo camera in gameplay: Auto (after 12 s idle, as before), Always, Off.
MENU_VAL(mvExDemoMode) { return demo_mode == DEMO_ALWAYS ? MENU_STR("Always") : demo_mode == DEMO_OFF ? MENU_STR("Off") : MENU_STR("Auto"); }
MENU_ACT(maExDemoMode) {
  demo_mode = (uint8_t)((demo_mode + (in.delta > 0 ? 1 : DEMO_MODE_COUNT - 1)) % DEMO_MODE_COUNT);
  player.auto_demo = demo_mode == DEMO_ALWAYS; player.last_input_ms = millis();
  saveConfig();
  menuRedraw();
}
MENU_ACT(maExSettings) { if (in.select) menuEraseAsk(1); }
MENU_ACT(maExSettingsLogs) { if (in.select) menuEraseAsk(2); }
MENU_ACT(maExFactory) { if (in.select) menuEraseAsk(3); }
MENU_ACT(maEraseCancel) {
  if (!in.select) return;
  const uint8_t level = menu_erase_level <= 3 ? menu_erase_level : 0;
  menu_erase_level = 0;
  menuLeavePage(MENU_PAGE_EXPERIMENTAL);
  const int row = menuRowOfItem(menu_erase_items[level]);   // back on the row that asked
  if (row >= 0) menu_cursor = (int8_t)row;
}
MENU_ACT(maEraseConfirm) { if (in.select) menuEraseAndRestart(menu_erase_level); }
MENU_VAL(mlEraseConfirm) {
  return menu_erase_level == 3 ? MENU_STR("Erase everything") : menu_erase_level == 2 ? MENU_STR("Erase settings+logs") : MENU_STR("Erase settings");
}

// V63dz/V63ea: OLED Special Mode (Experimental, OLED-only boards). The grey-mode settings are tuned in the demo.
MENU_VAL(mvO2Gameplay) {
  oled2::settingsLoad();
  if (!oled2::gameplay) return MENU_STR("OFF");
  if (oled2::gameplay_failed) return MENU_STR("ON (failed)");
  return MENU_FMT("ON %ub %s", (unsigned)oled2::saved.bits, oled2::transportTag(oled2::saved.transport));
}
MENU_ACT(maO2Gameplay) {
  (void)in;
  oled2::settingsLoad();
  oled2::gameplay = !oled2::gameplay; oled2::gameplay_failed = false;
  oled2::settingsSave();
  if (oled2::gameplay) platformLog("[OLED2] grey gameplay on (%u-bit, %s)\n", (unsigned)oled2::saved.bits, oled2::transportName(oled2::saved.transport));
  else platformLog("[OLED2] grey gameplay off\n");
  menuRedraw();
}
MENU_VAL(mvO2Demo) { return MENU_STR("Run"); }
MENU_VAL(mvO2Probe) { return oled2::probeAvailable() ? MENU_STR("Run") : MENU_STR("n/a"); }   // V63ee
MENU_ACT(maO2Probe) {
  if (!in.select) return;
  if (!oled2::probeStart()) menuRedraw();
}
MENU_ACT(maO2Demo) {
  if (!in.select) return;
  if (!oled2::demoStart()) { platformLog("[OLED2] demo could not start\n"); menuRedraw(); }
}
// V63ia: Grey Settings. The tuning rows themselves are handled in handleMenuAction (menuO2SettingRow); these are the
// two rows under them.
MENU_VAL(mvO2Apply) { return oled2::liveChanged() ? MENU_STR("Save") : MENU_STR("saved"); }
MENU_ACT(maO2Apply) {
  if (!in.select) return;
  if (!oled2::liveChanged()) return;
  oled2::saved = oled2::live;
  if (oled2::settingsSave()) platformLog("[OLED2] Grey Settings applied (saved to %s)\n", oled2::CFG_PATH);
  else platformLog("[OLED2] Grey Settings applied, but %s could not be written\n", oled2::CFG_PATH);
  menuRedraw();
}
MENU_VAL(mvO2SetBack) { return oled2::liveChanged() ? MENU_STR("drops changes") : nullptr; }

// Others (V63ct)
MENU_ACT(maOtAbout) { if (in.select) menuOpenAbout(); }
MENU_ACT(maOtMemory) { if (in.select) menuOpenMemDiag(); }   // V63ga
// ESP.restart() rather than ESP.reset(): the SDK shuts Wi-Fi down cleanly first, and ESP32 has only restart().
MENU_ACT(maOtReset) {
  if (!in.select) return;
  platformLog("[UI] Restart from the menu (free heap %u B)\n", (unsigned)ESP.getFreeHeap());
  menuLogRecordFlush();
  delay(50);
  ESP.restart();
}

static const MenuSetting menu_settings[] PROGMEM = {
  { MENU_ITEM_PLAY_SAVE_SLOT, mvPlaySlot, maPlaySlot, nullptr },
  { MENU_ITEM_PLAY_RUN_MODE, mvPlayMode, maPlayMode, nullptr },
  { MENU_ITEM_PLAY_CONTINUE_WORLD, nullptr, maPlayContinue, mlPlayContinue },
  { MENU_ITEM_VIEW_DISTANCE, mvView, maView, nullptr },
  { MENU_ITEM_NEW_WORLD_PRESET, mvNwPreset, maNwPreset, nullptr },
  { MENU_ITEM_NEW_WORLD_SEED, mvNwSeed, maNwSeed, nullptr },
  { MENU_ITEM_NEW_WORLD_HORIZ_SIZE, mvNwSize, maNwSize, nullptr },
  { MENU_ITEM_NEW_WORLD_GROUND_HEIGHT, mvNwGround, maNwGround, nullptr },
  { MENU_ITEM_NEW_WORLD_WATER_LEVEL, mvNwWater, maNwWater, nullptr },
  { MENU_ITEM_NEW_WORLD_HEIGHT, mvNwHeight, maNwHeight, nullptr },
  { MENU_ITEM_NEW_WORLD_START, nullptr, maNwStart, nullptr },
  { MENU_ITEM_ENGINE_SLAB_POOL, mvEnPool, maEnPool, nullptr },
  { MENU_ITEM_ENGINE_REGION_CACHE, mvEnCache, maEnCache, nullptr },
  { MENU_ITEM_ENGINE_CHUNK_STEPS, mvEnSteps, maEnSteps, nullptr },
  { MENU_ITEM_ENGINE_STREAM_BUDGET, mvEnBudget, maEnBudget, nullptr },
  { MENU_ITEM_ENGINE_RETRY_STEPS, mvEnRetry, maEnRetry, nullptr },
  { MENU_ITEM_ENGINE_LOAD_ORDER, mvEnOrder, maEnOrder, nullptr },
  { MENU_ITEM_RENDER_FOV, mvRnFov, maRnFov, nullptr },
  { MENU_ITEM_RENDER_RAY_STEPS, mvRnSteps, maRnSteps, mlRnSteps },
  { MENU_ITEM_RENDER_FOG, mvRnFog, maRnFog, nullptr },
  { MENU_ITEM_RENDER_CLOUDS, mvRnClouds, maRnClouds, nullptr },
  { MENU_ITEM_RENDER_UNKNOWN, mvRnUnknown, maRnUnknown, nullptr },
  { MENU_ITEM_CL_DEMAND, mvClDemand, maClDemand, nullptr },      // V64i
  { MENU_ITEM_CL_PREDICT, mvClPredict, maClPredict, nullptr },
  { MENU_ITEM_CL_EVICT, mvClEvict, maClEvict, nullptr },
  { MENU_ITEM_CL_PRESAVE, mvClPresave, maClPresave, nullptr },
  { MENU_ITEM_CL_COOLDOWN, mvClCooldown, maClCooldown, nullptr },
  { MENU_ITEM_CL_SWAP, mvClSwap, maClSwap, nullptr },
  { MENU_ITEM_CL_NEAR, mvClNear, maClNear, nullptr },
  { MENU_ITEM_CL_BURIED, mvClBuried, maClBuried, nullptr },
  { MENU_ITEM_RENDER_TEX_CACHE, mvRnTexCache, maRnTexCache, nullptr },
  { MENU_ITEM_RENDER_CROSSHAIR, mvRnCross, maRnCross, nullptr },
  { MENU_ITEM_RENDER_RENDERER, mvRnRenderer, maRnRenderer, nullptr },
  { MENU_ITEM_RENDER_PACKET_RAYS, mvRnPacket, maRnPacket, nullptr },
  { MENU_ITEM_DISPLAY_OUTPUT_MODE, mvDpOutput, maDpOutput, nullptr },
  { MENU_ITEM_DISPLAY_SKY_TIME, mvDpSkyTime, maDpSkyTime, nullptr },
  { MENU_ITEM_DISPLAY_INTERLACE, mvDpInterlace, maDpInterlace, nullptr },
  { MENU_ITEM_DISPLAY_BRIGHTNESS, mvDpBright, maDpBright, nullptr },
  { MENU_ITEM_DISPLAY_INVERT, mvDpInvert, maDpInvert, nullptr },
  { MENU_ITEM_WIFI_MODE, mvWfMode, nullptr, nullptr },
  { MENU_ITEM_WIFI_PORTAL, mvWfPortal, maWfPortal, nullptr },
  { MENU_ITEM_WIFI_MODE_APSTA, mvWfMode0, maWfMode0, nullptr },
  { MENU_ITEM_WIFI_MODE_AP, mvWfMode1, maWfMode1, nullptr },
  { MENU_ITEM_WIFI_MODE_STA, mvWfMode2, maWfMode2, nullptr },
  { MENU_ITEM_WIFI_SCAN, nullptr, maWfScan, nullptr },
  { MENU_ITEM_WIFI_RECONNECT, nullptr, maWfReconnect, nullptr },
  { MENU_ITEM_LOG_SHOW_SESSION, nullptr, maLgShow, nullptr },
  { MENU_ITEM_LOG_RECORD, mvLgRecord, maLgRecord, nullptr },
  { MENU_ITEM_LOG_WS, mvLgWs, maLgWs, nullptr },
  { MENU_ITEM_LOG_ENABLED, mvLgEnabled, maLgEnabled, nullptr },
  { MENU_ITEM_LOGCAT_CHUNK, mvLcChunk, maLcChunk, nullptr },
  { MENU_ITEM_LOGCAT_SLOT, mvLcSlot, maLcSlot, nullptr },
  { MENU_ITEM_LOGCAT_POOL, mvLcPool, maLcPool, nullptr },
  { MENU_ITEM_LOGCAT_FPS, mvLcFps, maLcFps, nullptr },
  { MENU_ITEM_LOGCAT_OLED, mvLcOled, maLcOled, nullptr },
  { MENU_ITEM_LOGCAT_DEBUG, mvLcDebug, maLcDebug, nullptr },
  { MENU_ITEM_LOGCAT_OTHER, mvLcOther, maLcOther, nullptr },
  { MENU_ITEM_LOG_WIPE_CONFIRM, nullptr, maLgWipeConfirm, nullptr },
  { MENU_ITEM_LOG_LIMIT, mvLgLimit, maLgLimit, nullptr },
  { MENU_ITEM_LOG_PX1_WINDOW, mvLgWindow, maLgWindow, nullptr },
  { MENU_ITEM_LOG_PX1_TABLE, mvLgTable, maLgTable, nullptr },
  { MENU_ITEM_LOG_USAGE, mvLgUsage, maLgUsage, nullptr },
  { MENU_ITEM_LOG_COMPRESS_ALL, nullptr, maLgCompressAll, nullptr },      // V63gf
  { MENU_ITEM_LOG_COMPRESS_PICK, nullptr, maLgCompressPick, nullptr },
  { MENU_ITEM_LOG_RECOMPRESS_ALL, nullptr, maLgRecompressAll, nullptr },
  { MENU_ITEM_LOG_UNCOMPRESS_ALL, nullptr, maLgUncompressAll, nullptr },
  { MENU_ITEM_FLASH_FREE, mvFlashFree, maFlashFree, nullptr },
  { MENU_ITEM_LOG_TRIM_CANCEL, nullptr, maLgTrimCancel, nullptr },
  { MENU_ITEM_LOG_TRIM_CONFIRM, nullptr, maLgTrimConfirm, nullptr },
  { MENU_ITEM_OTHERS_ABOUT, nullptr, maOtAbout, nullptr },
  { MENU_ITEM_OTHERS_MEMORY, nullptr, maOtMemory, nullptr },
  { MENU_ITEM_OTHERS_RESET, nullptr, maOtReset, nullptr },
  { MENU_ITEM_EXP_PX1_BENCH, mvExPx1Bench, maExPx1Bench, nullptr },
  { MENU_ITEM_EXP_USB_HOST, mvExUsbHost, maExUsbHost, nullptr },
  { MENU_ITEM_EXP_DEMO_MODE, mvExDemoMode, maExDemoMode, nullptr },
  { MENU_ITEM_EXP_RESET_SETTINGS, nullptr, maExSettings, nullptr },
  { MENU_ITEM_EXP_RESET_SETTINGS_LOGS, nullptr, maExSettingsLogs, nullptr },
  { MENU_ITEM_EXP_FACTORY_RESET, nullptr, maExFactory, nullptr },
  { MENU_ITEM_ERASE_CANCEL, nullptr, maEraseCancel, nullptr },
  { MENU_ITEM_ERASE_CONFIRM, nullptr, maEraseConfirm, mlEraseConfirm },
  { MENU_ITEM_OLED2_GAMEPLAY, mvO2Gameplay, maO2Gameplay, nullptr },
  { MENU_ITEM_OLED2_DEMO, mvO2Demo, maO2Demo, nullptr },
  { MENU_ITEM_OLED2_PROBE, mvO2Probe, maO2Probe, nullptr },
  { MENU_ITEM_OLED2_SET_APPLY, mvO2Apply, maO2Apply, nullptr },     // V63ia
  { MENU_ITEM_OLED2_SET_BACK, mvO2SetBack, nullptr, nullptr },
};
#undef MENU_VAL
#undef MENU_ACT
#undef MENU_FMT

static bool menuSettingFor(MenuItemId id, MenuSetting& out) {
  for (unsigned i = 0; i < sizeof(menu_settings) / sizeof(menu_settings[0]); ++i) {
#if defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32)
    memcpy_P(&out, &menu_settings[i], sizeof(out));
#else
    out = menu_settings[i];
#endif
    if (out.id == id) return true;
  }
  return false;
}

static void menuBuildItems(DeviceMenuItem* items, char values[8][20], int& count) {
  count = menuItemCountForState();
  if (menu_cursor >= count) menu_cursor = (int8_t)(count > 0 ? count - 1 : 0);   // V63ia: before the window is placed
  if (menu_cursor < 0) menu_cursor = 0;
  menu_window_base = menuWindowBaseFor(count);
  if (app_state == STATE_MENU_LOG_FILES) {
    if (!menu_log_file_count) {
      platformFlashCopy(menu_label_pool[0], sizeof(menu_label_pool[0]), platformFlashP("No Saved Logs"));
      menuSetItem(items[0], menu_label_pool[0], nullptr);
      menuSetItem(items[1], menuLabelForRow(1), nullptr);
    } else {
      for (unsigned i = 0; i < menu_log_file_count; ++i) {
        const char* digits = menu_log_files[i] + 8;
        const size_t nl = strlen(menu_log_files[i]);   // V63gf: the extension shows which logs are compressed
        platformSnprintf(values[i], sizeof(values[i]), "#%.6s %s", digits, nl > 3 ? menu_log_files[i] + nl - 3 : "");
        platformFlashCopy(menu_label_pool[i & 7], sizeof(menu_label_pool[0]), platformFlashP("Session"));
        menuSetItem(items[i], menu_label_pool[i & 7], values[i]);
      }
      menuSetItem(items[menu_log_file_count], menuLabelForRow((int)menu_log_file_count), nullptr);
    }
    return;
  }
  const int base = menu_window_base;
  for (int i = base; i < count && i < base + MENU_WINDOW; ++i) {
    const int k = i - base;                            // V63ia: slot in the window (i & 7 is also unique within it)
    const char* label = nullptr;
    const char* value = nullptr;
    const MenuItemId id = menuTftItemIdForIndex(i);
    MenuSetting st;
    if (id == MENU_ITEM_OLED2_SET_ROW) {               // V63ia: the demo HUD's own label and value text
      oled2::rowText(oled2::menuRowAt(i), oled2::live, oled2::spiAvailable(), menu_label_pool[i & 7], sizeof(menu_label_pool[0]),
                     values[k], sizeof(values[k]));
      label = menu_label_pool[i & 7]; value = values[k];
    } else if (menuSettingFor(id, st)) {
      if (st.value) value = st.value(values[k], sizeof(values[k]));
      if (value && menuViewLocked(id)) {
        if (value != values[k]) {
          platformSnprintf(values[k], sizeof(values[k]), "%s", value);
          value = values[k];
        }
        const size_t len = strlen(values[k]);
        if (len + 2 < sizeof(values[k])) { values[k][len] = ' '; values[k][len + 1] = '*'; values[k][len + 2] = 0; }
      }
      if (st.label) label = st.label(menu_label_pool[i & 7], sizeof(menu_label_pool[0]));
    }
    menuSetItem(items[k], label ? label : menuLabelForRow(i), value);
  }
}

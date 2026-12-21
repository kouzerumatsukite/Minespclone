#pragma once
#include "platform_flash.h"
// Device session state, configuration, server integration and world lifecycle.
enum AppState : uint8_t {
  STATE_SPLASH = 0,
  STATE_MENU_MAIN,
  STATE_MENU_PLAY,
  STATE_MENU_NEW_WORLD,
  STATE_MENU_ENGINE,
  STATE_MENU_RENDER,
  STATE_MENU_WIFI,
  STATE_PLAYING,
  STATE_MENU_LOG_SETTINGS,
  STATE_MENU_LOG_FILES,
  STATE_MENU_LOG_WIPE_CONFIRM,
  STATE_MENU_DISPLAY,         // appended: earlier values are asserted/used elsewhere
  STATE_MENU_LOG_CATEGORIES,  // V63ba
  STATE_MENU_LOG_STORAGE,     // V63be
  STATE_MENU_LOG_TRIM_CONFIRM, // V63be
  STATE_MENU_WIFI_MODE,         // V63cg
  STATE_MENU_OTHERS,            // V63ct
  STATE_MENU_EXPERIMENTAL,      // V63ct
  STATE_MENU_ERASE_CONFIRM,     // V63cu
  STATE_MENU_OLED_SPECIAL,      // V63dz
  STATE_MENU_LOG_CONVERT,       // V63gf
  STATE_MENU_OLED2_SETTINGS,    // V63ia
  STATE_MENU_CHUNK_LOADING      // V64i
};
static_assert(STATE_SPLASH==0 && STATE_MENU_MAIN==1 && STATE_MENU_PLAY==2 &&
              STATE_MENU_NEW_WORLD==3 && STATE_MENU_ENGINE==4 &&
              STATE_MENU_RENDER==5 && STATE_MENU_WIFI==6 && STATE_PLAYING==7,
              "Update device_diagnostics.h AppState-to-stage mapping");
static_assert(STATE_MENU_CHUNK_LOADING == 22, "New AppState: add it to stageForAppState() in device_diagnostics.h");
// Diagnostics must be available before server.h is included below.
#include "device_diagnostics.h"
// Camera messages are queued by WS and applied at the frame boundary.
struct BenchCamera { uint32_t x,y,z,yaw,pitch; int32_t ox,oz; unsigned slot,h,cols,ground,water,preset,generator; uint32_t seed; };
static BenchCamera camera_request;
static volatile uint8_t camera_command=0; // 1 save, 2 restore, 3 resume
static bool camera_hold=false;
static AppState app_state = STATE_SPLASH;
static int8_t   menu_cursor = 0;
static bool     menu_dirty = true;
static volatile bool menu_sync_req = false;
// Shared Wi-Fi candidate state is declared before server.h because the
// asynchronous status poller commits credentials after a successful join.
static uint8_t wifi_ui_page = 0;
static char wifi_candidate_ssid[32] = {};
static char wifi_password_input[32] = {};
static bool wifi_candidate_pending = false;
static uint8_t wifi_manager_connect_state = 0;

static void saveConfig();
static bool startWorldFromMenu();
static bool stopWorldFromMenu();
#include "usb_host.h"   // V63gm: bit-banged USB keyboard / mouse (Others > Experimental > USB keyboard)
static bool usb_host_enabled = false;                 // V63gm: EEPROM +19 (0xD0 | on), off by default
enum : uint8_t { DEMO_AUTO = 0, DEMO_ALWAYS = 1, DEMO_OFF = 2, DEMO_MODE_COUNT = 3 };
static uint8_t demo_mode = DEMO_AUTO;                 // V63gr: EEPROM +20 (0xE0 | mode); Auto = demo after 12 s idle
static constexpr uint8_t DEVICE_PLANE_WIDTH = 16;
static constexpr uint8_t DEVICE_DEFAULT_RENDERER = 3; // Plane AoS
static constexpr uint8_t DEVICE_DEFAULT_SWEEP_WIDTH = 32;
static uint8_t saved_sweep_width = DEVICE_DEFAULT_SWEEP_WIDTH;
static volatile uint8_t requested_sweep_width = 0;
static bool deviceRendererAllowed(unsigned mode) { return mode <= 3; }
static void deviceSelectRenderer(uint8_t mode) {
  renderer_mode = mode;
  vertical_sweep = mode == 1;
  plane_width = vertical_sweep ? saved_sweep_width : DEVICE_PLANE_WIDTH;
}
static bool deviceSetSweepWidth(unsigned width) {
  if (!vertical_sweep || !validPlaneWidth(width)) return false;
  plane_width = width;
  return true;
}
static bool deviceBenchWidthAllowed(unsigned mode, unsigned width) {
  return mode < 2 ? validPlaneWidth(width) : width == DEVICE_PLANE_WIDTH;
}
// The two outline display styles still use the classic tracer internally.
static void deviceRenderViewport() {
  if (render_style < RS_VBOUND) { engineRenderViewport(); return; }
  const uint8_t selected = renderer_mode;
  const bool selected_sweep = vertical_sweep;
  renderer_mode = 0;
  vertical_sweep = false;
  engineRenderViewport();
  renderer_mode = selected;
  vertical_sweep = selected_sweep;
}
static bool viewRemotePoolAllowed(uint8_t pool);
static void viewSetRemotePool(uint8_t pool);
static unsigned viewRequestedPool();
#include "server.h"
// EEPROM bytes the settings use: EngineConfig, then the extra bytes up to +25 (V63bs: +16 TFT output mode, +17 its
// marker; V63cg: +18 portal; V63gm: +19 USB host; V63gr: +20 demo mode; V64b: +21 unknown chunks Air / Fog; V64d: +22
// load order; V63hr: +23 sky clouds; V63ht: +24 texture cache; V64i:
// +25 chunk loading switches). V63cu: also what the settings resets erase.
static constexpr size_t CONFIG_EEPROM_BYTES = sizeof(DeviceConfigV1) + 36;   // V64bv: +35 Swap Guard
static ViewSelection view_selection = viewFreshSelection();
static uint8_t view_saved_cols = 0;
// Read the committed header when entering Play or changing slots. Avoid
// recovery writes and filesystem reads during menu rendering.
static void viewRefreshSavedWindow() {
  view_saved_cols = 0;
  if (!fs_ready || !saved_world_exists) return;
  char path[32]; getMetaFilePath(path, sizeof(path), cfg.world_slot);
  SavedWorldMeta meta = {};
  if (readSavedWorldMetaCandidate(path, meta)) view_saved_cols = meta.cols_xz;
}

// Plan against the allocator's metadata size and contiguous-block constraints.
// Saved windows retain their dimensions even when the current budget is short.
static ViewResolution viewDeviceResolution(unsigned saved_cols = 0) {
  const ViewValues v = view_selection.preset == VIEW_CUSTOM && view_selection.has_custom
      ? view_selection.custom : viewNamedValues(view_selection.preset);
  const unsigned max_cols = (unsigned)activeMaxColsXZ();
  const unsigned target_cols = saved_cols ? saved_cols : (v.cols < max_cols ? v.cols : max_cols);
  const size_t reserve = (size_t)POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES +
      (world_pool_display_reserve_hook ? world_pool_display_reserve_hook() : 0U);
  WorldViewDistance request = {v.steps, (uint8_t)target_cols, v.pool, v.order_view,
                               v.demand, v.evict_view, WORLD_POOL_INTERNAL};
  const WorldViewPlan plan = worldPlanViewDistance(request, worldFreeHeap(),
      platformMaxFreeBlock(), 0, reserve);
  ViewCapabilities cap = {(unsigned)MAX_RAY_STEPS, plan.cols ? (unsigned)plan.cols : 4U,
                          (unsigned)activeMaxPoolSlots(), (unsigned)plan.slots, saved_cols};
  ViewResolution result = viewResolve(view_selection, cap);
  if (!plan.cols || (saved_cols && plan.cols != saved_cols)) result.insufficient = true;
  return result;
}
// Menus run outside gameplay. Pool and window take effect at world initialization.
static void viewApplyConfig() {
  const ViewResolution r = viewDeviceResolution();
  cfg.cols_xz = r.effective.cols;
  cfg.max_ray_steps = (RayStepCount)r.effective.steps;
  cfg.max_pool_slots = r.requested.pool <= MAX_MANUAL_POOL ? (uint8_t)r.requested.pool : 0;
  stream_order_view = r.effective.order_view;
  res_features = (uint8_t)((res_features & ~(RES_F_DEMAND | RES_F_EVICT_VIEW)) |
      (r.effective.demand ? RES_F_DEMAND : 0) | (r.effective.evict_view ? RES_F_EVICT_VIEW : 0));
}
static unsigned viewRequestedPool() {
  return view_selection.preset == VIEW_CUSTOM ? view_selection.custom.pool : 0;
}
static bool viewRemotePoolAllowed(uint8_t pool) {
  return view_selection.preset == VIEW_CUSTOM ? (pool == 0 || pool >= 24) : pool == 0;
}
static void viewSetRemotePool(uint8_t pool) {
  if (view_selection.preset == VIEW_CUSTOM) {
    view_selection.custom.pool = pool;
    viewApplyConfig();
  }
}
// Apply the engine contract only when starting a world. Browsing never reallocates.
static bool viewPrepareWorld() {
  viewApplyConfig();
  const ViewResolution r = viewDeviceResolution();
  if (r.insufficient) return false;
  const uint16_t pool = r.requested.pool > (unsigned)activeMaxPoolSlots()
      ? (uint16_t)activeMaxPoolSlots() : r.requested.pool;
  const WorldViewDistance request = {r.effective.steps, r.effective.cols, pool,
      r.effective.order_view, r.effective.demand, r.effective.evict_view, WORLD_POOL_INTERNAL};
  return worldApplyViewDistance(request, true);
}
static void viewLogWorldAllocation(bool saved_window) {
  const ViewResolution r = viewDeviceResolution(saved_window ? active_cols_xz : 0);
  platformLog("[VIEW] %s: requested %u steps/%u chunks; active %u steps/%d chunks; "
              "pool %d/%d allocated slots%s\n",
              viewPresetName(view_selection.preset), (unsigned)r.requested.steps, (unsigned)r.requested.cols,
              (unsigned)cfg.max_ray_steps, active_cols_xz, active_pool_slots, allocated_pool_capacity,
              saved_window ? " (saved window)" : "");
}
static void viewReadConfig() {
  const size_t base = sizeof(DeviceConfigV1);
  const uint8_t preset = EEPROM.read(base + 27), flags = EEPROM.read(base + 28);
  const uint16_t steps = (uint16_t)(EEPROM.read(base + 29) | (EEPROM.read(base + 30) << 8));
  const uint8_t cols = EEPROM.read(base + 31), load = EEPROM.read(base + 33);
  const uint8_t marker = EEPROM.read(base + 26);
  const uint16_t pool = EEPROM.read(base + 32) |
      (marker == 0xD7 ? (uint16_t)EEPROM.read(base + 34) << 8 : 0);
  if ((marker == 0xD6 || marker == 0xD7) && preset < VIEW_COUNT && (flags & 0xFE) == 0 &&
      (!(flags & 1) || (steps >= 24 && steps <= 1024 && cols >= 4 && cols <= 63 &&
                        (!pool || (pool >= 24 && pool <= 3844)) && (load & 0xF8) == 0)) &&
      (preset != VIEW_CUSTOM || (flags & 1))) {
    view_selection = {(ViewPreset)preset, (flags & 1) != 0,
                      {steps, cols, pool, (load & 1) != 0, (load & 2) != 0, (load & 4) != 0}};
    return;
  }
  // Legacy config has no preset identity. Preserve its values as Custom.
  view_selection = {VIEW_CUSTOM, true,
      {(uint16_t)(cfg.max_ray_steps ? cfg.max_ray_steps : 44), cfg.cols_xz, cfg.max_pool_slots,
       stream_order_view != 0, (res_features & RES_F_DEMAND) != 0, (res_features & RES_F_EVICT_VIEW) != 0}};
}
static void viewWriteConfig() {
  const size_t base = sizeof(DeviceConfigV1);
  const ViewValues v = view_selection.custom;
  EEPROM.write(base + 26, 0xD7);
  EEPROM.write(base + 27, (uint8_t)view_selection.preset);
  EEPROM.write(base + 28, view_selection.has_custom ? 1 : 0);
  EEPROM.write(base + 29, (uint8_t)v.steps);
  EEPROM.write(base + 30, (uint8_t)(v.steps >> 8));
  EEPROM.write(base + 31, v.cols);
  EEPROM.write(base + 32, (uint8_t)v.pool);
  EEPROM.write(base + 34, (uint8_t)(v.pool >> 8));
  EEPROM.write(base + 33, (uint8_t)((v.order_view ? 1 : 0) | (v.demand ? 2 : 0) | (v.evict_view ? 4 : 0)));
}
static void loadConfig() {
  platformHeapTrace("config: before EEPROM");
  EEPROM.begin(CONFIG_EEPROM_BYTES);   // V63bs: +16 TFT output mode, +17 its marker; V63cg: +18 portal; V63gm: +19 USB; V63gr: +20 demo; V64b: +21 unknown; V64d: +22 order; V63hr: +23 clouds; V63ht: +24 texture cache; V64i: +25 chunk loading
  platformHeapTrace("config: after EEPROM.begin");
  DeviceConfigV1 legacyConfig={};
  EEPROM.get(0, legacyConfig);
  decodeDeviceConfig(legacyConfig, cfg);
  if (EEPROM.read(sizeof(DeviceConfigV1)+26)==0x71) {
    const unsigned steps=EEPROM.read(sizeof(DeviceConfigV1)+27) |
                         (unsigned(EEPROM.read(sizeof(DeviceConfigV1)+28))<<8);
    if (steps>=24 && steps<=MAX_DEVICE_RAY_STEPS) cfg.max_ray_steps=steps;
  }
  platformHeapTrace("config: after EEPROM.get");
  cfg.world_h=32;
  const uint8_t modeByte = EEPROM.read(sizeof(DeviceConfigV1));
  // The existing width byte now applies only to Y-Sweep.
  const uint8_t widthByte = EEPROM.read(sizeof(DeviceConfigV1) + 2);
  saved_sweep_width = (EEPROM.read(sizeof(DeviceConfigV1) + 3) == 0xD5 && validPlaneWidth(widthByte))
    ? widthByte : DEVICE_DEFAULT_SWEEP_WIDTH;
  deviceSelectRenderer(modeByte <= 1 ? modeByte : modeByte == 0xB2 ? 2 : DEVICE_DEFAULT_RENDERER);
  unsigned cachePref=EEPROM.read(sizeof(DeviceConfigV1)+4);
  if(EEPROM.read(sizeof(DeviceConfigV1)+5)!=0x58 || cachePref>16)cachePref=REGION_CACHE_ENTRIES;
  stream_steps_per_tick = STREAM_STEPS_DEFAULT; stream_retry_per_tick = STREAM_RETRY_DEFAULT;
  if (EEPROM.read(sizeof(DeviceConfigV1)+10) == 0x5B) {   // streaming budgets saved (bytes +8, +9)
    const uint8_t st = EEPROM.read(sizeof(DeviceConfigV1)+8), re = EEPROM.read(sizeof(DeviceConfigV1)+9);
    if (st >= STREAM_STEPS_MIN && st <= STREAM_STEPS_MAX) stream_steps_per_tick = st;
    if (re <= STREAM_RETRY_MAX) stream_retry_per_tick = re;
  }
  stream_budget_index = STREAM_BUDGET_DEFAULT;
  {  // V63bc: stream time budget in byte +15, high nibble 0xA0 marks it as written
    const uint8_t sb = EEPROM.read(sizeof(DeviceConfigV1)+15);
    if ((sb & 0xF0) == 0xA0 && (sb & 0x0F) < STREAM_BUDGET_COUNT) stream_budget_index = sb & 0x0F;
  }
  output_mode = OUTPUT_MODE_DEFAULT; oled_brightness = 0; oled_invert = false;
  output_mode_saved_oled = 0xFF; output_mode_saved_tft = 0xFF;
  const uint8_t dmark = EEPROM.read(sizeof(DeviceConfigV1)+14);
  if (dmark == 0x5D || dmark == 0x5E) {                 // display settings saved (bytes +11..+13)
    const uint8_t om = EEPROM.read(sizeof(DeviceConfigV1)+11), br = EEPROM.read(sizeof(DeviceConfigV1)+12);
    // byte +11 holds the OLED mode (it was the only one before V63bs); V63fj: 0x5D = the list with 8x8 Bayer
    output_mode_saved_oled = dmark == 0x5D ? outputModeFromV1(om) : om;
    if (br <= 8) oled_brightness = (int8_t)br - 4;
    oled_invert = EEPROM.read(sizeof(DeviceConfigV1)+13) == 1;
  }
  if (EEPROM.read(sizeof(DeviceConfigV1)+17) == 0x5F) output_mode_saved_tft = EEPROM.read(sizeof(DeviceConfigV1)+16);
  {  // V63cg: Portal + DNS switch, high nibble 0xC0 marks it as written; default on
    const uint8_t pb = EEPROM.read(sizeof(DeviceConfigV1)+18);
    net_portal_enabled = (pb & 0xF0) == 0xC0 ? (pb & 1) != 0 : true;
  }
  {  // V63gm: USB host switch, high nibble 0xD0 marks it as written; default off
    const uint8_t ub = EEPROM.read(sizeof(DeviceConfigV1)+19);
    usb_host_enabled = (ub & 0xF0) == 0xD0 && (ub & 1) != 0;
  }
  {  // V63gr: demo mode, high nibble 0xE0 marks it as written; erased or unknown = Auto (the old behaviour)
    const uint8_t db = EEPROM.read(sizeof(DeviceConfigV1)+20);
    demo_mode = ((db & 0xF0) == 0xE0 && (db & 0x0F) < DEMO_MODE_COUNT) ? (uint8_t)(db & 0x0F) : (uint8_t)DEMO_AUTO;
  }
  {  // V63hr: sky clouds at +23 (+21/+22 are left to V64's R1/R3 settings); high nibble 0xF0 marks it as
     // written (0 Off, 1 Fast, 2 Fancy), default Fast
    const uint8_t cb = EEPROM.read(sizeof(DeviceConfigV1)+23);
    sky_cloud_mode = ((cb & 0xF0) == 0xF0 && (cb & 0x0F) < CLOUD_MODE_COUNT) ? (uint8_t)(cb & 0x0F) : (uint8_t)CLOUD_FAST;
  }
  {  // V64b (R1): unknown chunks Air / Fog, high nibble 0x90 marks it as written; erased or unknown = Air (the old look)
    const uint8_t kb = EEPROM.read(sizeof(DeviceConfigV1)+21);
    unknown_fog = ((kb & 0xF0) == 0x90 && (kb & 0x0F) < 2) ? (uint8_t)(kb & 0x0F) : (uint8_t)0;
  }
  {  // V64d (R3): load order, high nibble 0xA0 marks it as written; erased or unknown = View (the V64 order)
    const uint8_t ob = EEPROM.read(sizeof(DeviceConfigV1)+22);
    stream_order_view = ((ob & 0xF0) == 0xA0 && (ob & 0x0F) < 2) ? (uint8_t)(ob & 0x0F) : (uint8_t)1;
  }
  {  // V63ht: texture cache ways at +24 (0 Off, 1..4), high nibble 0x60 marks it as written; default 2 ways.
     // initTexturesAndPalette() allocates it after this.
    const uint8_t tb = EEPROM.read(sizeof(DeviceConfigV1)+24);
    texel_cache_ways = ((tb & 0xF0) == 0x60 && (tb & 0x0F) <= TEXEL_CACHE_MAX_WAYS) ? (uint8_t)(tb & 0x0F)
                                                                                    : (uint8_t)TEXEL_CACHE_DEFAULT_WAYS;
  }
  {  // V64i: chunk loading switches at +25 (bits 0..4 = RES_F_*), top bits 100 mark it as written; erased = all on
    const uint8_t fb = EEPROM.read(sizeof(DeviceConfigV1)+25);
    res_features = (fb & 0xE0) == 0x80 ? (uint8_t)(fb & RES_F_BYTE25) : (uint8_t)RES_F_BYTE25;
  }
  {  // V64bv: Swap Guard at +35, high nibble 0x70 marks it as written; erased = on.
     // VNEXT: bit 1 = Near Ring off, bit 2 = Skip Buried off, so a byte saved by V64bv..V64ca has both on.
    const uint8_t gb = EEPROM.read(sizeof(DeviceConfigV1)+35);
    const bool written = (gb & 0xF0) == 0x70;
    if (!written || (gb & 1)) res_features |= RES_F_SWAP;
    if (!written || !(gb & 2)) res_features |= RES_F_NEAR;
    if (!written || !(gb & 4)) res_features |= RES_F_BURIED;
  }
  outputModeSelectForDisplay();
  platformHeapTrace("config: before region cache");
  if(!regionstore::resizeCache(cachePref))regionstore::resizeCache(1);
  platformHeapTrace("config: after region cache");
  if (cfg.magic != CFG_MAGIC ||
      cfg.play_mode > 2 ||
      cfg.world_preset >= PRESET_COUNT || cfg.base_ground<3 || cfg.base_ground>26 || cfg.water_level>27 ||
      cfg.cols_xz < 4 || cfg.cols_xz > 63 ||
      (cfg.max_pool_slots != 0 && (cfg.max_pool_slots < 24 || cfg.max_pool_slots > MAX_MANUAL_POOL))) {
    setDefaultConfig();
    view_selection = viewFreshSelection();
    viewApplyConfig();
    viewWriteConfig();
    saved_sweep_width = DEVICE_DEFAULT_SWEEP_WIDTH;
    deviceSelectRenderer(DEVICE_DEFAULT_RENDERER);
    EEPROM.write(sizeof(DeviceConfigV1), 0xB3);
    EEPROM.write(sizeof(DeviceConfigV1) + 1, 0xA1);
    EEPROM.write(sizeof(DeviceConfigV1) + 2, saved_sweep_width);
    EEPROM.write(sizeof(DeviceConfigV1) + 3, 0xD5);
    EEPROM.put(0, encodeDeviceConfig(cfg));
    EEPROM.commit();
    platformHeapTrace("config: after defaults commit");
  } else {
    viewReadConfig();
    viewApplyConfig();
  }
  platformHeapTrace("config: complete");
}

static void saveConfig() {
  cfg.magic = CFG_MAGIC;
  viewWriteConfig();
  EEPROM.write(sizeof(DeviceConfigV1), renderer_mode >= 2 ? (0xB0 | renderer_mode) : renderer_mode);
  EEPROM.write(sizeof(DeviceConfigV1) + 1, 0xA1);
  EEPROM.write(sizeof(DeviceConfigV1) + 2, saved_sweep_width);
  EEPROM.write(sizeof(DeviceConfigV1) + 3, 0xD5);
  EEPROM.write(sizeof(DeviceConfigV1)+4,regionstore::configuredCache());
  EEPROM.write(sizeof(DeviceConfigV1)+5,0x58);
  // +6 unused since V63cq (was the one-time preset migration marker 0x59)
  EEPROM.write(sizeof(DeviceConfigV1)+8,stream_steps_per_tick);
  EEPROM.write(sizeof(DeviceConfigV1)+9,stream_retry_per_tick);
  EEPROM.write(sizeof(DeviceConfigV1)+10,0x5B);
  // V63bs: one output mode per display kind, so swapping the panel keeps each one's choice.
  if (output_on_oled) output_mode_saved_oled = output_mode; else output_mode_saved_tft = output_mode;
  EEPROM.write(sizeof(DeviceConfigV1)+11,output_mode_saved_oled == 0xFF ? (uint8_t)1 : output_mode_saved_oled);   // V63fj: 4x4 Bayer
  EEPROM.write(sizeof(DeviceConfigV1)+16,output_mode_saved_tft == 0xFF ? (uint8_t)0 : output_mode_saved_tft);
  EEPROM.write(sizeof(DeviceConfigV1)+17,0x5F);
  EEPROM.write(sizeof(DeviceConfigV1)+18,(uint8_t)(0xC0 | (net_portal_enabled ? 1 : 0)));
  EEPROM.write(sizeof(DeviceConfigV1)+19,(uint8_t)(0xD0 | (usb_host_enabled ? 1 : 0)));
  EEPROM.write(sizeof(DeviceConfigV1)+20,(uint8_t)(0xE0 | (demo_mode & 0x0F)));   // V63gr
  EEPROM.write(sizeof(DeviceConfigV1)+21,(uint8_t)(0x90 | (unknown_fog & 1)));      // V64b (R1)
  EEPROM.write(sizeof(DeviceConfigV1)+22,(uint8_t)(0xA0 | (stream_order_view & 1))); // V64d (R3)
  EEPROM.write(sizeof(DeviceConfigV1)+23,(uint8_t)(0xF0 | (sky_cloud_mode & 0x0F)));   // V63hr
  EEPROM.write(sizeof(DeviceConfigV1)+24,(uint8_t)(0x60 | (texel_cache_ways & 0x0F)));   // V63ht
  EEPROM.write(sizeof(DeviceConfigV1)+25,(uint8_t)(0x80 | (res_features & RES_F_BYTE25)));   // V64i
  EEPROM.write(sizeof(DeviceConfigV1)+35,(uint8_t)(0x70 | ((res_features & RES_F_SWAP) ? 1 : 0) |   // V64bv: Swap Guard
                 ((res_features & RES_F_NEAR) ? 0 : 2) | ((res_features & RES_F_BURIED) ? 0 : 4)));   // VNEXT: off bits
  EEPROM.write(sizeof(DeviceConfigV1)+12,(uint8_t)(oled_brightness + 4));
  EEPROM.write(sizeof(DeviceConfigV1)+13,oled_invert ? 1 : 0);
  EEPROM.write(sizeof(DeviceConfigV1)+14,0x5E);           // V63fj: OLED mode list without 8x8 Bayer
  EEPROM.write(sizeof(DeviceConfigV1)+15,(uint8_t)(0xA0 | (stream_budget_index & 0x0F)));
  EEPROM.put(0, encodeDeviceConfig(cfg));
  EEPROM.commit();
}

static bool startWorldFromMenu(){
 if(app_state==STATE_PLAYING || app_state==STATE_SPLASH || !fs_ready)return false;
 if (!viewPrepareWorld()) return false;
 refreshSavedWorldFlag();
 const bool continued = continueSavedWorld();
 if(!continued){
  char dir[16];platformSnprintf(dir,sizeof(dir),"/w%u",cfg.world_slot);
  // A missing metadata file is not proof that the region directory is empty.
  if(saved_world_exists||platformExists(dir)) {
   platformLog("[World] Continue blocked: slot data exists; refusing automatic replacement\n");
   return false;
  }
  generatorVersion=CURRENT_GENERATOR;if(!initNewWorld())return false;
 }
 if(!subchunk_pool || active_pool_slots<16)return false;
 viewLogWorldAllocation(continued);
 // V63be: fresh flash reading for the save floor / FLASH FULL warning.
 save_flash_full=false;
 if(flashguard::probe()){
  platformLog("[FLASH] world start: free %lu of %lu B (save floor %lu B)\n",(unsigned long)flashguard::freeBytes(),
              (unsigned long)flashguard::state.total,(unsigned long)MINESPCLONE_FLASH_SAVE_FLOOR);
  if(!flashguard::savesAllowed())saveEnterFlashFull("free space under floor at world start");
 }
 ws_ctrl.key_mask=0;ws_ctrl.pending_dyaw=ws_ctrl.pending_dpitch=0;ws_ctrl.mine_req=ws_ctrl.place_req=false;
 // V64ap: Demo mode Auto counts its 12 s from the world start, not from the last gameplay input before the menus
 // (a new world opened more than 12 s after boot started in the demo, turning the camera on its own).
 player.auto_demo=false;player.last_input_ms=millis();
 if (displayHasTft()) lcd.fillScreen(TFT_BLACK);app_state=STATE_PLAYING;menu_sync_req=true;return true;
}
static bool stopWorldFromMenu(){
 if(app_state!=STATE_PLAYING)return false;
 static bool saveOK=false;
 MINESPCLONE_STACK_PROBE(MinespcloneDiag::STAGE_STACK_PROBE_STOP_WORLD_SAVE,
                         saveOK = saveFullWorldStateToFlash(true));
 if(!saveOK){
  // If failure occurred after the post-flush release point (metadata or
  // compaction), rebuild from the durable overlay and last committed metadata
  // before allowing gameplay to continue. If that cannot be done, leave the
  // engine in the menu rather than a PLAYING state with a null voxel pool.
  if(!subchunk_pool){
   if(!continueSavedWorld()){
    releaseWorldMemoryAfterSave();
    bench_active=false;bench_hold=false;bench_requested=false;camera_hold=false;
    ws_ctrl.key_mask=0;ws_ctrl.pending_dyaw=ws_ctrl.pending_dpitch=0;ws_ctrl.mine_req=ws_ctrl.place_req=false;
    app_state=STATE_MENU_MAIN;menu_cursor=0;menu_dirty=true;menu_sync_req=true;
    platformLog("[World] Save failed and reload was unavailable; returned to menu\n");
   }else platformLog("[World] Save failed; restored the last durable checkpoint\n");
  }
  return false;
 }
 bench_active=false;bench_hold=false;bench_requested=false;camera_hold=false;
 ws_ctrl.key_mask=0;ws_ctrl.pending_dyaw=ws_ctrl.pending_dpitch=0;ws_ctrl.mine_req=ws_ctrl.place_req=false;
 app_state=STATE_MENU_MAIN;menu_cursor=0;menu_dirty=true;menu_sync_req=true;return true;
}


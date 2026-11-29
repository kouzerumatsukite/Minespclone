/**
 * ============================================================================
 * ESP8266 VOXEL SANDBOX ENGINE (ST7735 128x128 + LovyanGFX + WebGL Server)
 * ============================================================================
 */

#include <Arduino.h>
#include <EEPROM.h>
#include <FS.h>
#include <LittleFS.h>
#include <math.h>
#include <string.h>
#include <new>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#if defined(ESP32)
#include <driver/spi_master.h>
#endif
// ============================================================================
// 1. LOVYANGFX ST7735 CONFIGURATION (128x128, board-specific pins below)
// ============================================================================
// Override these defaults for your specific board before compiling.
#if defined(ESP8266)
#define LCD_SCK 14
#define LCD_MOSI 13
#define LCD_CS 4
#define LCD_DC 5
#define LCD_RST 16
#elif defined(ESP32)
// Classic ESP32 DevKit example; other variants need their own pin mapping.
#define LCD_SCK 18
#define LCD_MOSI 23
#define LCD_CS 5
#define LCD_DC 27
#define LCD_RST 33
#else
#error Unsupported Arduino platform
#endif
#define LCD_MISO -1
#define LCD_SPI_FREQ 40000000

class LGFX_ESP8266_ST7735 : public lgfx::LGFX_Device {
  lgfx::Panel_ST7735S _panel_instance;
  lgfx::Bus_SPI       _bus_instance;

public:
  LGFX_ESP8266_ST7735(void) {
    {
      auto bcfg = _bus_instance.config();
      bcfg.spi_mode   = 0;
      bcfg.freq_write = LCD_SPI_FREQ;
#if defined(ESP32)
      bcfg.spi_host = SPI2_HOST;
#endif
      bcfg.freq_read  = 16000000;
      bcfg.pin_sclk   = LCD_SCK;
      bcfg.pin_mosi   = LCD_MOSI;
      bcfg.pin_miso   = LCD_MISO;
      bcfg.pin_dc     = LCD_DC;
      _bus_instance.config(bcfg);
      _panel_instance.setBus(&_bus_instance);
    }

    {
      auto pcfg = _panel_instance.config();
      pcfg.pin_cs           = LCD_CS;
      pcfg.pin_rst          = LCD_RST;
      pcfg.pin_busy         = -1;
      pcfg.panel_width      = 128;
      pcfg.panel_height     = 128;
      pcfg.offset_x         = 2;
      pcfg.offset_y         = 31;
      pcfg.offset_rotation  = 0;
      pcfg.readable         = false;
      pcfg.invert           = false;
      pcfg.rgb_order        = false;
      pcfg.dlen_16bit       = false;
      pcfg.bus_shared       = false;
      _panel_instance.config(pcfg);
    }

    setPanel(&_panel_instance);
  }
};

static LGFX_ESP8266_ST7735 lcd;


// Platform adapter: all rendering hot-path calls can inline on the ESP.
#define ENGINE_IRAM IRAM_ATTR
#define ENGINE_FLASH PROGMEM
using PlatformFile = File;
#define PLATFORM_SEEK_CUR SeekCur
static inline PlatformFile platformOpen(const char* p,const char* mode) { return LittleFS.open(p,mode); }
static inline bool platformFinishWrite(PlatformFile& f) { f.flush(); f.close(); return true; }
static inline bool platformExists(const char* p) { return LittleFS.exists(p); }
static inline void platformMkdir(const char* p) { LittleFS.mkdir(p); }
static void platformRemoveDirectory(const char* path) {
#if defined(ESP32)
  File dir=LittleFS.open(path); if(!dir) return;
  for(File f=dir.openNextFile(); f; f=dir.openNextFile()) { String name=f.path(); f.close(); LittleFS.remove(name); }
  dir.close();
#else
  Dir dir=LittleFS.openDir(path);
  while(dir.next()) { String name=String(path)+"/"+dir.fileName(); LittleFS.remove(name); }
#endif
  LittleFS.rmdir(path);
}
static bool platformRemove(const char* p){return LittleFS.remove(p);}
static bool platformRename(const char* a,const char* b){return LittleFS.rename(a,b);}
static bool platformNextDirty(const char* dir,char* out,size_t cap){
#if defined(ESP32)
 File folder=LittleFS.open(dir); if(!folder)return false;
 for(File f=folder.openNextFile();f;f=folder.openNextFile()) {String name=f.path();f.close();
#else
 Dir folder=LittleFS.openDir(dir);while(folder.next()){String name=folder.fileName();
#endif
 if(!name.startsWith("/"))name=String(dir)+"/"+name;
 if(name.endsWith("_dirty.r55")){name.remove(name.length()-10);name+=".r55";if(name.length()>=cap)return false;strcpy(out,name.c_str());return true;}}
 return false;
}
static inline uint32_t platformFreeHeap() { return ESP.getFreeHeap(); }
static inline uint32_t platformMicros() { return micros(); }
static inline void platformYield() { yield(); }
static inline uint32_t platformReadWord(const uint32_t* p) { return pgm_read_dword(p); }
#define platformLog(...) Serial.printf(__VA_ARGS__)
static inline void platformBeginPixels() { lcd.startWrite(); }
static inline void platformEndPixels() { lcd.endWrite(); }
static inline void platformPixels(int x,int y,int w,int h,uint16_t* pixels) { lcd.pushImage(x,y,w,h,pixels); }
#include "engine.h"
enum AppState : uint8_t {
  STATE_SPLASH = 0,
  STATE_MENU_MAIN,
  STATE_MENU_PLAY,
  STATE_MENU_NEW_WORLD,
  STATE_MENU_ENGINE,
  STATE_MENU_RENDER,
  STATE_MENU_WIFI,
  STATE_PLAYING
};
// Camera messages are queued by WS and applied at the frame boundary.
struct BenchCamera { uint32_t x,y,z,yaw,pitch; int32_t ox,oz; unsigned slot,h,cols,ground,water,preset,generator; uint32_t seed; };
static BenchCamera camera_request;
static volatile uint8_t camera_command=0; // 1 save, 2 restore, 3 resume
static bool camera_hold=false;
static AppState app_state = STATE_SPLASH;
static int8_t   menu_cursor = 0;
static bool     menu_dirty = true;
static volatile bool menu_sync_req = false;

static void saveConfig();
static bool startWorldFromMenu();
static bool stopWorldFromMenu();
#include "server.h"
static void loadConfig() {
  EEPROM.begin(sizeof(EngineConfig) + 8);
  EEPROM.get(0, cfg);
  if(cfg.magic==CFG_MAGIC && EEPROM.read(sizeof(EngineConfig)+6)!=0x59){applyWorldPreset(0);EEPROM.put(0,cfg);EEPROM.write(sizeof(EngineConfig)+6,0x59);EEPROM.commit();}
  cfg.world_h=32;
  const uint8_t modeByte = EEPROM.read(sizeof(EngineConfig));
  renderer_mode = (modeByte == 3 || modeByte == 4 || modeByte == 5 || modeByte == 0xB2) ? 2 :
                  (modeByte == 1 || modeByte == 0xA7 || modeByte == 0xA8 || modeByte == 0xA9) ? 1 : 0;
  vertical_sweep = renderer_mode == 1;
  const uint8_t widthByte = EEPROM.read(sizeof(EngineConfig) + 2);
  saved_plane_width = (EEPROM.read(sizeof(EngineConfig) + 3) == 0xD5 && validPlaneWidth(widthByte)) ? widthByte : 32;
  plane_width = saved_plane_width;
  unsigned cachePref=EEPROM.read(sizeof(EngineConfig)+4);
  if(EEPROM.read(sizeof(EngineConfig)+5)!=0x58 || cachePref>16)cachePref=REGION_CACHE_ENTRIES;
  if(!regionstore::resizeCache(cachePref))regionstore::resizeCache(1);
  if (cfg.magic != CFG_MAGIC ||
      cfg.play_mode > 2 ||
      cfg.world_preset > 4 || cfg.base_ground<3 || cfg.base_ground>26 || cfg.water_level>27 ||
      cfg.cols_xz < 4 || cfg.cols_xz > MAX_COLS_XZ ||
      (cfg.max_pool_slots != 0 && (cfg.max_pool_slots < 24 || cfg.max_pool_slots > MAX_MANUAL_POOL))) {
    setDefaultConfig();
    plane_width = saved_plane_width = 32;
    renderer_mode = 0;
    vertical_sweep = false;
    EEPROM.write(sizeof(EngineConfig), 0);
    EEPROM.write(sizeof(EngineConfig) + 1, 0xA1);
    EEPROM.write(sizeof(EngineConfig) + 2, saved_plane_width);
    EEPROM.write(sizeof(EngineConfig) + 3, 0xD5);
    EEPROM.put(0, cfg);
    EEPROM.write(sizeof(EngineConfig)+6,0x59);
    EEPROM.commit();
  }
}

static void saveConfig() {
  cfg.magic = CFG_MAGIC;
  EEPROM.write(sizeof(EngineConfig), renderer_mode == 2 ? 0xB2 : renderer_mode);
  EEPROM.write(sizeof(EngineConfig) + 1, 0xA1);
  EEPROM.write(sizeof(EngineConfig) + 2, saved_plane_width);
  EEPROM.write(sizeof(EngineConfig) + 3, 0xD5);
  EEPROM.write(sizeof(EngineConfig)+4,regionstore::configuredCache());
  EEPROM.write(sizeof(EngineConfig)+5,0x58);
  EEPROM.write(sizeof(EngineConfig)+6,0x59);
  EEPROM.put(0, cfg);
  EEPROM.commit();
}

static bool startWorldFromMenu(){
 if(app_state==STATE_PLAYING || app_state==STATE_SPLASH || !fs_ready)return false;
 refreshSavedWorldFlag();
 if(!continueSavedWorld()){
  char dir[16];snprintf(dir,sizeof(dir),"/w%u",cfg.world_slot);
  // A missing metadata file is not proof that the region directory is empty.
  if(saved_world_exists||platformExists(dir))return false;
  resetPoolAndGrid();if(!active_pool_slots)return false;
  generatorVersion=CURRENT_GENERATOR;initNewWorld();
 }
 if(!active_pool_slots)return false;
 ws_ctrl.key_mask=0;ws_ctrl.pending_dyaw=ws_ctrl.pending_dpitch=0;ws_ctrl.mine_req=ws_ctrl.place_req=false;
 lcd.fillScreen(TFT_BLACK);app_state=STATE_PLAYING;menu_sync_req=true;return true;
}
static bool stopWorldFromMenu(){
 if(app_state!=STATE_PLAYING||!saveFullWorldStateToFlash())return false;
 bench_active=false;bench_hold=false;bench_requested=false;camera_hold=false;
 releasePlaneLanes();free(subchunk_pool);subchunk_pool=nullptr;active_pool_slots=allocated_pool_capacity=0;poolResetFree();
 ws_ctrl.key_mask=0;ws_ctrl.pending_dyaw=ws_ctrl.pending_dpitch=0;ws_ctrl.mine_req=ws_ctrl.place_req=false;
 app_state=STATE_MENU_MAIN;menu_cursor=0;menu_dirty=true;menu_sync_req=true;return true;
}

// ============================================================================
// 8. SPLASH SCREEN & INTERACTIVE ST7735 MENU SYSTEM
// ============================================================================
static void drawSplashScreen() {
  lcd.fillScreen(rgb565(8, 12, 21));
  lcd.fillRect(48, 14, 32, 10, rgb565(34, 197, 94));
  lcd.fillRect(48, 24, 32, 20, rgb565(138, 76, 24));
  lcd.drawRect(48, 14, 32, 30, TFT_WHITE);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_CYAN, rgb565(8, 12, 21));
  lcd.setCursor(18, 52);
  lcd.print("ESP VOXEL ENGINE");

  lcd.setTextColor(TFT_GREENYELLOW, rgb565(8, 12, 21));
  lcd.setCursor(16, 65);
  lcd.print("DDA + WebGL v2.6");

  lcd.setTextColor(TFT_LIGHTGREY, rgb565(8, 12, 21));
  lcd.setCursor(14, 96);
  lcd.printf("Free DRAM: %u KB", ESP.getFreeHeap() / 1024);

  lcd.setTextColor(TFT_YELLOW, rgb565(8, 12, 21));
  lcd.setCursor(22, 114);
  lcd.print("Loading Menu...");
}

static void drawMenuHeader(const char* title) {
  lcd.fillScreen(rgb565(10, 15, 28));
  lcd.fillRect(0, 0, SCREEN_W, 16, rgb565(20, 35, 60));
  lcd.drawFastHLine(0, 16, SCREEN_W, TFT_CYAN);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_CYAN, rgb565(20, 35, 60));
  lcd.setCursor(6, 4);
  lcd.print(title);
}

static void drawMenuItem(int idx, int y, const char* label, const char* val = nullptr) {
  bool sel = (menu_cursor == idx);
  uint16_t bg = sel ? rgb565(16, 185, 129) : rgb565(10, 15, 28);
  uint16_t fg = sel ? TFT_BLACK : TFT_WHITE;
  if (sel) {
    lcd.fillRect(4, y - 2, SCREEN_W - 8, 13, bg);
  }
  lcd.setTextColor(fg, bg);
  lcd.setCursor(8, y);
  lcd.print(sel ? "> " : "  ");
  lcd.print(label);
  if (val) {
    int vx = SCREEN_W - (int)strlen(val) * 6 - 8;
    lcd.setCursor(vx, y);
    lcd.print(val);
  }
}

static void renderMenuScreen() {
  if (!menu_dirty) return;
  menu_dirty = false;

  if (app_state == STATE_MENU_MAIN) {
    drawMenuHeader("MINESPCLONE MENU");
    drawMenuItem(0, 22, "Play Game");
    drawMenuItem(1, 36, "Engine Settings");
    drawMenuItem(2, 50, "Render Settings");
    drawMenuItem(3, 64, "Wi-Fi Settings");

    lcd.drawFastHLine(0, 80, SCREEN_W, TFT_DARKGREY);
    lcd.setTextColor(TFT_GREENYELLOW, rgb565(10, 15, 28));
    lcd.setCursor(6, 84);
    lcd.printf("STA: %s", ws_ctrl.sta_ip_str);

    lcd.setTextColor(TFT_ORANGE, rgb565(10, 15, 28));
    lcd.setCursor(6, 95);
    lcd.printf("AP : %s", ws_ctrl.ap_ip_str);

    const char* m_short = (cfg.play_mode == 0) ? "LCD" : ((cfg.play_mode == 2) ? "L+S" : "SRV");
    lcd.setTextColor(TFT_LIGHTGREY, rgb565(10, 15, 28));
    lcd.setCursor(6, 107);
    lcd.printf("Mode:%s %uKB", m_short, ESP.getFreeHeap() / 1024);
    lcd.setCursor(6, 117);
    lcd.printf("WS:%u", ws_ctrl.client_count);
  }
  else if (app_state == STATE_MENU_PLAY) {
    drawMenuHeader("PLAY GAME");
    char buf[20];
    snprintf(buf, sizeof(buf), "Slot %u", cfg.world_slot + 1);
    drawMenuItem(0, 20, "Save Slot", buf);
    const char* m_name = (cfg.play_mode == 0) ? "LCD Only" : ((cfg.play_mode == 2) ? "LCD+Srv" : "Server");
    drawMenuItem(1, 33, "Run Mode", m_name);
    drawMenuItem(2, 46, saved_world_exists ? "Continue World" : "Continue (New)");
    drawMenuItem(3, 59, "New World >");
    drawMenuItem(4, 72, "< Back to Main");

    lcd.drawFastHLine(0, 86, SCREEN_W, TFT_DARKGREY);
    lcd.setTextColor(TFT_CYAN, rgb565(10, 15, 28));
    lcd.setCursor(6, 91);
    lcd.printf("Flash %s | S%u:%s", fs_ready ? "OK" : "NO",
               cfg.world_slot + 1, saved_world_exists ? "Saved" : "Empty");
    lcd.setCursor(6, 104);
    lcd.print(cfg.play_mode == 0 ? "LCD + Remote Ctrl" : "WebGL 3D + Sync");
  }
  else if (app_state == STATE_MENU_NEW_WORLD) {
    drawMenuHeader("NEW WORLD & PRESETS");
    const char* p_names[5] = { "Plains", "Hills", "Mountains", "Superflat", "Riverlands" };
    char buf[16];

    drawMenuItem(0, 20, "Preset", p_names[cfg.world_preset % 5]);
    snprintf(buf,sizeof(buf),"%08lX",(unsigned long)worldSeed);
    drawMenuItem(1,33,"Seed hex",buf);
    snprintf(buf, sizeof(buf), "%dx%d", cfg.cols_xz * 8, cfg.cols_xz * 8);
    drawMenuItem(2, 46, "Horiz Size", buf);
    snprintf(buf, sizeof(buf), "%d", cfg.base_ground);
    drawMenuItem(3, 59, "Ground Hgt", buf);
    snprintf(buf, sizeof(buf), "%d", cfg.water_level);
    drawMenuItem(4, 72, "Water Level", buf);
    drawMenuItem(5, 86, "START NEW WORLD!");
    drawMenuItem(6, 99, "< Back to Play Menu");

    lcd.setTextColor(TFT_CYAN, rgb565(10, 15, 28));
    lcd.setCursor(6, 114);
    lcd.printf("Sky room: %d blk", cfg.world_h - cfg.base_ground);
  }
  else if (app_state == STATE_MENU_ENGINE) {
    drawMenuHeader("ENGINE / DRAM TWEAK");
    char buf[16];
    if(cfg.max_pool_slots) snprintf(buf, sizeof(buf), "%d slots", cfg.max_pool_slots);
    else snprintf(buf,sizeof(buf),"Auto");
    drawMenuItem(0, 24, "Slab Pool", buf);
    snprintf(buf,sizeof(buf),"%u",regionstore::configuredCache());
    drawMenuItem(1, 40, "Region Cache",buf);
    drawMenuItem(2, 53, "< Back to Main");

    uint32_t pool_kb = (cfg.max_pool_slots * sizeof(SubChunk)) / 1024;
    lcd.drawFastHLine(0, 62, SCREEN_W, TFT_DARKGREY);
    lcd.setTextColor(TFT_GREENYELLOW, rgb565(10, 15, 28));
    lcd.setCursor(6, 70);
    if(cfg.max_pool_slots) lcd.printf("Pool RAM: ~%u KB", pool_kb);
    else lcd.print("Pool RAM: adaptive");
    lcd.setTextColor(TFT_LIGHTGREY, rgb565(10, 15, 28));
    lcd.setCursor(6, 84);
    lcd.printf("Free Heap: %u KB", ESP.getFreeHeap() / 1024);
    lcd.setCursor(6, 98);
    lcd.print("Hi = denser terrain;");
    lcd.setCursor(6, 109);
    lcd.print("Lo = more Wi-Fi RAM.");
  }
  else if (app_state == STATE_MENU_RENDER) {
    drawMenuHeader("RENDER SETTINGS");
    // Five 13px rows, followed by a fixed context-sensitive help panel.
    constexpr int total = 8, visible = 5;
    static int top = 0;
    if (menu_cursor < top) top = menu_cursor;
    if (menu_cursor >= top + visible) top = menu_cursor - visible + 1;
    char values[8][12] = {};
    snprintf(values[0], sizeof(values[0]), "%u%%", (unsigned)cfg.fov_pct);
    snprintf(values[1], sizeof(values[1]), "%u", (unsigned)cfg.max_ray_steps);
    snprintf(values[2], sizeof(values[2]), "%s", cfg.fog_enabled ? "ON" : "OFF");
    snprintf(values[3], sizeof(values[3]), "%s", cfg.show_crosshair ? "ON" : "OFF");
    snprintf(values[4], sizeof(values[4]), "%s", cfg.interlaced_lcd ? "ON" : "OFF");
    snprintf(values[5], sizeof(values[5]), "%s", renderer_mode == 2 ? "Plane" : renderer_mode == 1 ? "V-Sweep" : "HDDA");
    snprintf(values[6], sizeof(values[6]), "%u", (unsigned)plane_width);
    const char* labels[8] = {"FOV", renderer_mode == 1 ? "Max Depth" : "Ray Steps", "Fog", "Crosshair", "Interlace", "Renderer", "Packet Rays", "< Back"};
    for (int i = top; i < top + visible; ++i)
      drawMenuItem(i, 20 + (i-top)*13, labels[i], i == 7 ? nullptr : values[i]);
    // Scroll thumb is drawn after the row highlights.
    lcd.fillRect(125, 19, 2, 65, TFT_DARKGREY);
    lcd.fillRect(125, 19 + top*65/total, 2, visible*65/total, TFT_CYAN);
    lcd.fillRect(2, 86, 124, 40, rgb565(20, 35, 60));
    lcd.drawFastHLine(2, 86, 124, TFT_CYAN);
    lcd.setTextColor(TFT_LIGHTGREY, rgb565(20, 35, 60));
    const char* h1 = "", *h2 = "", *h3 = "";
    char ram[21];
    switch (menu_cursor) {
      case 0: h1="Wider view shows"; h2="more surroundings."; h3="Changes projection."; break;
      case 1: h1="Higher = farther"; h2="visibility, more CPU"; h3="Lower = faster."; break;
      case 2: h1="Blends distant land"; h2="into sky color."; h3="Visual effect."; break;
      case 3: h1="Shows aim marker"; h2="at screen center."; h3="Visual aid."; break;
      case 4: h1="Alternate scanlines"; h2="Less work per pass."; h3="May show artifacts."; break;
      case 5:
        if (renderer_mode == 1) { h1="Shared XZ traversal"; h2="Fastest; fake pitch"; h3="Y mask intersection"; }
        else if (renderer_mode == 2) { h1="Shared ray planes"; h2="True pitch + cache"; h3="Uses packet RAM."; }
        else { h1="Hierarchical DDA"; h2="True pitch; skips"; h3="empty voxel regions"; }
        break;
      case 6:
        snprintf(ram, sizeof(ram), "Lanes: %u B", (unsigned)plane_width*32U);
        h1=ram; h2=plane_width==32 ? "Speed priority" : plane_width==16 ? "Balanced RAM/speed" : "Lower RAM, slower";
        h3=renderer_mode==2 ? "Plane +32B cache" : "Plane mode only";
        break;
      case 7: h1="Return to main menu"; h2="LCD changes saved."; h3="Press Select."; break;
    }
    lcd.setCursor(5, 91); lcd.print(h1);
    lcd.setCursor(5, 102); lcd.print(h2);
    lcd.setCursor(5, 113); lcd.print(h3);
  }
  else if (app_state == STATE_MENU_WIFI) {
    drawMenuHeader("WI-FI SETTINGS");
    const char* mode_lbl = (cfg.wifi_mode == 0) ? "AP+STA" : ((cfg.wifi_mode == 1) ? "AP Only" : "STA Only");
    drawMenuItem(0, 22, "Wi-Fi Mode", mode_lbl);
    drawMenuItem(1, 36, "Reconnect Wi-Fi");
    drawMenuItem(2, 50, "< Back to Main");

    lcd.drawFastHLine(0, 68, SCREEN_W, TFT_DARKGREY);
    lcd.setTextColor(TFT_GREENYELLOW, rgb565(10, 15, 28));
    lcd.setCursor(6, 74);
    lcd.printf("STA: %s", ws_ctrl.sta_ip_str);
    lcd.setTextColor(TFT_ORANGE, rgb565(10, 15, 28));
    lcd.setCursor(6, 86);
    lcd.printf("AP : %s", ws_ctrl.ap_ip_str);
    lcd.setTextColor(TFT_LIGHTGREY, rgb565(10, 15, 28));
    lcd.setCursor(6, 98);
    lcd.printf("SSID: %s", cfg.sta_ssid[0] ? cfg.sta_ssid : "(none)");
    lcd.setCursor(6, 112);
    lcd.print("Saved in EEPROM/Web");
  }
}

static void handleMenuAction(int nav_dir, int adj_dir, bool select_pressed) {
  int max_items = 4;
  if (app_state == STATE_MENU_PLAY)      max_items = 5;
  if (app_state == STATE_MENU_NEW_WORLD) max_items = 7;
  if (app_state == STATE_MENU_ENGINE)    max_items = 3;
  if (app_state == STATE_MENU_RENDER)    max_items = 8;
  if (app_state == STATE_MENU_WIFI)      max_items = 3;

  if (nav_dir != 0) {
    menu_cursor = (menu_cursor + nav_dir + max_items) % max_items;
    menu_dirty = true;
    menu_sync_req = true;
  }

  if (adj_dir == 0 && !select_pressed) return;
  int delta = (adj_dir != 0) ? adj_dir : 1;

  if (app_state == STATE_MENU_MAIN) {
    if (!select_pressed) return;
    if (menu_cursor == 0) {
      refreshSavedWorldFlag();
      app_state = STATE_MENU_PLAY;
      menu_cursor = saved_world_exists ? 2 : 3;
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1) {
      app_state = STATE_MENU_ENGINE; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2) {
      app_state = STATE_MENU_RENDER; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 3) {
      app_state = STATE_MENU_WIFI; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_PLAY) {
    if (menu_cursor == 0) {
      cfg.world_slot = (cfg.world_slot + (delta > 0 ? 1 : 2)) % 3;
      saveConfig(); refreshSavedWorldFlag(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1) {
      cfg.play_mode = (cfg.play_mode + (delta > 0 ? 1 : 2)) % 3;
      saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2 && select_pressed) {
      if(!startWorldFromMenu())platformLog("Cannot start world\n");
    } else if (menu_cursor == 3 && select_pressed) {
      app_state = STATE_MENU_NEW_WORLD; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 4 && select_pressed) {
      app_state = STATE_MENU_MAIN; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_NEW_WORLD) {
    if (menu_cursor == 0) {
      applyWorldPreset((cfg.world_preset + (delta > 0 ? 1 : 4)) % 5);
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1) {
      worldSeed+=delta; if(select_pressed)worldSeed=deriveSeed(worldSeed,millis());
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2) {
      cfg.cols_xz += delta;
      if (cfg.cols_xz < 4) cfg.cols_xz = MAX_COLS_XZ;
      if (cfg.cols_xz > MAX_COLS_XZ) cfg.cols_xz = 4;
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 3) {
      int max_g = cfg.world_h - 6;
      int next_g = (int)cfg.base_ground + delta;
      if (next_g < 3) next_g = max_g;
      if (next_g > max_g) next_g = 3;
      cfg.base_ground = (uint8_t)next_g;
      if (cfg.water_level > cfg.base_ground) cfg.water_level = cfg.base_ground - 1;
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 4) {
      int max_w = cfg.world_h - 5;
      int next_w = (int)cfg.water_level + delta;
      if (next_w < 1) next_w = max_w;
      if (next_w > max_w) next_w = 1;
      cfg.water_level = (uint8_t)next_w;
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 5 && select_pressed) {
      generatorVersion=CURRENT_GENERATOR;saveConfig();
      initNewWorld();
      lcd.fillScreen(TFT_BLACK);
      app_state = STATE_PLAYING; menu_sync_req = true;
    } else if (menu_cursor == 6 && select_pressed) {
      app_state = STATE_MENU_PLAY; menu_cursor = 3; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_ENGINE) {
    if (menu_cursor == 0) {
      int next_slots = (int)cfg.max_pool_slots + delta * 4;
      if (!cfg.max_pool_slots) next_slots = delta>0 ? 24 : MAX_MANUAL_POOL;
      else if (next_slots < 24 || next_slots > MAX_MANUAL_POOL) next_slots = 0;
      cfg.max_pool_slots = (uint8_t)next_slots;
      saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if(menu_cursor==1){
      int n=(int)regionstore::configuredCache()+delta;if(n<0)n=16;if(n>16)n=0;
      if(regionstore::resizeCache(n))saveConfig();menu_dirty=true;menu_sync_req=true;
    } else if (menu_cursor == 2 && select_pressed) {
      app_state = STATE_MENU_MAIN; menu_cursor = 1; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_RENDER) {
    if (menu_cursor == 0) {
      int f = (int)cfg.fov_pct + delta * 4;
      if (f < 56) f = 96; if (f > 96) f = 56;
      cfg.fov_pct = (uint8_t)f; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1) {
      int s = (int)cfg.max_ray_steps + delta * 4;
      if (s < 24) s = 56; if (s > 56) s = 24;
      cfg.max_ray_steps = (uint8_t)s; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2) {
      cfg.fog_enabled = !cfg.fog_enabled; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 3) {
      cfg.show_crosshair = !cfg.show_crosshair; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 4) {
      cfg.interlaced_lcd = !cfg.interlaced_lcd; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 5) {
      renderer_mode = (renderer_mode + (delta < 0 ? 2U : 1U)) % 3U;
      vertical_sweep = renderer_mode == 1; lcd_interlace_phase = 0; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 6) {
      const unsigned w = plane_width;
      plane_width = delta < 0 ? (w == 4 ? 32 : w / 2) : (w == 32 ? 4 : w * 2);
      saved_plane_width = plane_width;
      lcd_interlace_phase = 0;
      saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 7 && select_pressed) {
      app_state = STATE_MENU_MAIN; menu_cursor = 2; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_WIFI) {
    if (menu_cursor == 0) {
      cfg.wifi_mode = (cfg.wifi_mode + (delta > 0 ? 1 : 2)) % 3;
      saveConfig(); applyWifiConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1 && select_pressed) {
      applyWifiConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2 && select_pressed) {
      app_state = STATE_MENU_MAIN; menu_cursor = 3; menu_dirty = true; menu_sync_req = true;
    }
  }
}

static void updateMenuInput() {
  static uint16_t prev_ws_mask = 0;
  static uint32_t last_nav_ms = 0;
  uint32_t now = millis();

  int nav_dir = 0, adj_dir = 0;
  bool sel = false;

  uint16_t km = ws_ctrl.key_mask;
  uint16_t rising = km & ~prev_ws_mask;
  prev_ws_mask = km;

  if (rising & ((1U << 0) | (1U << 8))) nav_dir = -1;
  if (rising & ((1U << 1) | (1U << 9))) nav_dir = +1;
  if (rising & ((1U << 2) | (1U << 6))) adj_dir = -1;
  if (rising & ((1U << 3) | (1U << 7))) adj_dir = +1;
  if (rising & (1U << 4)) sel = true;

  if (Serial.available() > 0) {
    if (Serial.peek() == 'S' || Serial.peek() == 'P') {
      String line = Serial.readStringUntil('\n');
      line.trim();
      if (line.startsWith("SSID=")) {
        strncpy(cfg.sta_ssid, line.substring(5).c_str(), sizeof(cfg.sta_ssid) - 1);
        cfg.sta_ssid[sizeof(cfg.sta_ssid) - 1] = '\0';
        saveConfig(); applyWifiConfig(); menu_dirty = true; menu_sync_req = true; return;
      } else if (line.startsWith("PASS=")) {
        strncpy(cfg.sta_pass, line.substring(5).c_str(), sizeof(cfg.sta_pass) - 1);
        cfg.sta_pass[sizeof(cfg.sta_pass) - 1] = '\0';
        saveConfig(); applyWifiConfig(); menu_dirty = true; menu_sync_req = true; return;
      }
    }
    while (Serial.available() > 0) {
      char c = (char)Serial.read();
      if (c == 'w' || c == 'W' || c == 'i' || c == 'I') nav_dir = -1;
      else if (c == 's' || c == 'S' || c == 'k' || c == 'K') nav_dir = +1;
      else if (c == 'a' || c == 'A' || c == 'j' || c == 'J') adj_dir = -1;
      else if (c == 'd' || c == 'D' || c == 'l' || c == 'L') adj_dir = +1;
      else if (c == ' ' || c == '\r' || c == '\n' || c == 'e' || c == 'E') sel = true;
      else if (c == 'm' || c == 'M') {
        app_state = STATE_MENU_MAIN; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
      }
    }
  }

  if ((nav_dir != 0 || adj_dir != 0 || sel) && (now - last_nav_ms > 90)) {
    last_nav_ms = now;
    handleMenuAction(nav_dir, adj_dir, sel);
  }
}

// ============================================================================
// 9. PLAYER PHYSICS, SERVER TELEMETRY/CHUNKS & MULTI RENDER MODES
// ============================================================================
static void updatePlayer(float dt) {
  uint32_t now = millis();
  float move_fwd = 0.0f, move_strafe = 0.0f;
  bool sprint_req = false, jump_req = false;
  bool mine_req = ws_ctrl.mine_req;
  bool place_req = ws_ctrl.place_req;
  ws_ctrl.mine_req = false;
  ws_ctrl.place_req = false;

  const uint16_t km = ws_ctrl.key_mask;
  if (km & (1U << 0)) move_fwd += 1.0f;
  if (km & (1U << 1)) move_fwd -= 1.0f;
  if (km & (1U << 2)) move_strafe -= 1.0f;
  if (km & (1U << 3)) move_strafe += 1.0f;
  if (km & (1U << 4)) jump_req = true;
  if (km & (1U << 5)) sprint_req = true;

  const float arrow_turn_speed  = 1.85f;
  const float arrow_pitch_speed = 1.40f;
  if (km & (1U << 6)) player.yaw -= arrow_turn_speed * dt;
  if (km & (1U << 7)) player.yaw += arrow_turn_speed * dt;
  if (km & (1U << 8)) player.pitch += arrow_pitch_speed * dt;
  if (km & (1U << 9)) player.pitch -= arrow_pitch_speed * dt;

  if (ws_ctrl.pending_dyaw != 0.0f || ws_ctrl.pending_dpitch != 0.0f) {
    player.yaw += ws_ctrl.pending_dyaw;
    player.pitch += ws_ctrl.pending_dpitch;
    ws_ctrl.pending_dyaw = 0.0f;
    ws_ctrl.pending_dpitch = 0.0f;
  }

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    player.auto_demo = false;
    player.last_input_ms = now;
    switch (c) {
      case 'w': case 'W': move_fwd += 1.0f; break;
      case 's': case 'S': move_fwd -= 1.0f; break;
      case 'd': case 'D': move_strafe += 1.0f; break;
      case 'a': case 'A': move_strafe -= 1.0f; break;
      case 'j': case 'J': player.yaw -= 0.14f; break;
      case 'l': case 'L': player.yaw += 0.14f; break;
      case 'i': case 'I': player.pitch += 0.10f; break;
      case 'k': case 'K': player.pitch -= 0.10f; break;
      case ' ': jump_req = true; break;
      case 'e': case 'E': mine_req = true; break;
      case 'q': case 'Q': place_req = true; break;
      case 'm': case 'M':
        if(!stopWorldFromMenu())platformLog("Save failed; staying in world\n");
        return;
      case '1': player.selected_block = BLOCK_COBBLESTONE; break;
      case '2': player.selected_block = BLOCK_PLANKS; break;
      case '3': player.selected_block = BLOCK_GRASS; break;
      default: break;
    }
  }

  if (!player.auto_demo && ws_ctrl.client_count == 0 && (now - player.last_input_ms > 12000)) {
    player.auto_demo = true;
  }

  if (player.auto_demo) {
    move_fwd = 0.65f;
    player.yaw += 0.35f * dt;
    player.pitch = -0.08f + sinf(now * 0.0012f) * 0.14f;
  }

  engineStepPhysics(dt,now,move_fwd,move_strafe,sprint_req,jump_req,mine_req,place_req);
}
static void renderServerStatsDisplay(float fps) {
  static uint32_t last_lcd_ms = 0;
  uint32_t now = millis();
  if (now - last_lcd_ms < 250) return;
  last_lcd_ms = now;

  int used_slots = active_pool_slots - poolFreeCount();
  uint32_t free_kb = ESP.getFreeHeap() / 1024;
  int wx = (int)floorf(player.x) + stream_offset_x;
  int wy = (int)floorf(player.y);
  int wz = (int)floorf(player.z) + stream_offset_z;

  lcd.fillScreen(rgb565(8, 12, 21));
  lcd.fillRect(0, 0, SCREEN_W, 15, rgb565(20, 45, 70));
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_CYAN, rgb565(20, 45, 70));
  lcd.setCursor(6, 4);
  lcd.printf("SRV MODE  %.1fFPS", fps);

  lcd.setTextColor(TFT_GREENYELLOW, rgb565(8, 12, 21));
  lcd.setCursor(6, 22);
  lcd.printf("Free RAM: %u KB", free_kb);

  lcd.setTextColor(TFT_WHITE, rgb565(8, 12, 21));
  lcd.setCursor(6, 34);
  lcd.printf("Pool: %2d/%2d slabs", used_slots, active_pool_slots);

  lcd.setCursor(6, 46);
  lcd.printf("Pos: X%d Y%d Z%d", wx, wy, wz);

  lcd.setTextColor(TFT_YELLOW, rgb565(8, 12, 21));
  lcd.setCursor(6, 70);
  lcd.printf("Slot:%u W:%dx%dx%d", cfg.world_slot + 1, active_world_w, active_world_h, active_world_d);

  lcd.setTextColor(TFT_CYAN, rgb565(8, 12, 21));
  lcd.setCursor(6, 84);
  lcd.printf("WS Clients: %u", ws_ctrl.client_count);

  lcd.setTextColor(TFT_ORANGE, rgb565(8, 12, 21));
  lcd.setCursor(6, 96);
  lcd.printf("AP : %s", ws_ctrl.ap_ip_str);

  lcd.setTextColor(TFT_GREENYELLOW, rgb565(8, 12, 21));
  lcd.setCursor(6, 108);
  lcd.printf("STA: %s", ws_ctrl.sta_ip_str);
}

static void renderLcdWorld(float fps) {
  engineRenderViewport();
  int used_slots = active_pool_slots - poolFreeCount();
  lcd.fillRect(0, VIEW_H, SCREEN_W, HUD_H, TFT_BLACK);
  lcd.drawFastHLine(0, VIEW_H, SCREEN_W, TFT_DARKGREY);
  lcd.setTextSize(1);

  lcd.setTextColor(TFT_GREENYELLOW, TFT_BLACK);
  lcd.setCursor(2, VIEW_H + 1);
  lcd.printf("%.1fFPS %2d/%dSL %2dKB", fps, used_slots, active_pool_slots, ESP.getFreeHeap() / 1024);

  lcd.setCursor(2, VIEW_H + 9);
  if (ws_ctrl.client_count > 0) {
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.printf("WS:%u X%d Y%d Z%d",
               ws_ctrl.client_count,
               (int)floorf(player.x) + stream_offset_x,
               (int)floorf(player.y),
               (int)floorf(player.z) + stream_offset_z);
  } else {
    lcd.setTextColor(TFT_ORANGE, TFT_BLACK);
    lcd.printf("AP %s", ws_ctrl.ap_ip_str);
  }
}

static void renderFrame(float fps) {
  sweep_stats = {};
  if (cfg.play_mode == 1) renderServerStatsDisplay(fps);
  else renderLcdWorld(fps);
}

// ============================================================================
// 10. ARDUINO SETUP & MAIN LOOP
// ============================================================================
static uint32_t splash_start_ms = 0;

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println(F("\n[ESP8266] Initializing Voxel Engine + WebGL Render Server..."));

  fs_ready = LittleFS.begin();
  loadConfig();
  refreshSavedWorldFlag();

  lcd.init();
  lcd.setRotation(2);
  lcd.setSwapBytes(true);
  lcd.fillScreen(rgb565(8, 12, 21));

  initTexturesAndPalette();
  initWifiAndWebSocket();

  app_state = STATE_SPLASH;
  splash_start_ms = millis();
  drawSplashScreen();

  Serial.printf("[ESP8266] Ready! STA: %s | AP IP: %s | Free Heap: %u B\n",
                ws_ctrl.sta_ip_str, ws_ctrl.ap_ip_str, ESP.getFreeHeap());
}

static uint32_t cameraFloatBits(float f) { uint32_t u; memcpy(&u,&f,4); return u; }
static float cameraBitsFloat(uint32_t u) { float f; memcpy(&f,&u,4); return f; }
static void clearCameraInput() {
  ws_ctrl.key_mask=0; ws_ctrl.pending_dyaw=0; ws_ctrl.pending_dpitch=0;
  ws_ctrl.mine_req=false; ws_ctrl.place_req=false;
  player.vx=player.vy=player.vz=0; player.auto_demo=false; player.last_input_ms=millis();
}
static void handleCameraCommand() {
  const uint8_t cmd=camera_command;
  if(!cmd) return;
  camera_command=0;
  if(cmd==3) {camera_hold=false; clearCameraInput(); ws_server.textAll("U|ok|Movement resumed"); return;}
  if(bench_hold || bench_active || app_state!=STATE_PLAYING || cfg.play_mode==1) {
    ws_server.textAll("U|error|Stop benchmark and enter LCD play mode first"); return;
  }
  if(cmd==1) {
    camera_hold=true; clearCameraInput();
    char buf[192];
    snprintf(buf,sizeof(buf),"U|saved|%08lx,%08lx,%08lx,%08lx,%08lx,%ld,%ld,%u,%u,%u,%u,%u,%u,%08lx,%u",
      (unsigned long)cameraFloatBits(player.x),(unsigned long)cameraFloatBits(player.y),
      (unsigned long)cameraFloatBits(player.z),(unsigned long)cameraFloatBits(player.yaw),
      (unsigned long)cameraFloatBits(player.pitch),(long)stream_offset_x,(long)stream_offset_z,
      (unsigned)cfg.world_slot,(unsigned)cfg.world_h,(unsigned)cfg.cols_xz,(unsigned)cfg.base_ground,
      (unsigned)cfg.water_level,(unsigned)cfg.world_preset,(unsigned long)worldSeed,(unsigned)generatorVersion);
    ws_server.textAll(buf); return;
  }
  const BenchCamera c=camera_request;
  const float x=cameraBitsFloat(c.x), y=cameraBitsFloat(c.y), z=cameraBitsFloat(c.z),
              yaw=cameraBitsFloat(c.yaw), pitch=cameraBitsFloat(c.pitch);
  if(c.slot!=cfg.world_slot || c.h!=cfg.world_h || c.cols!=cfg.cols_xz || c.ground!=cfg.base_ground ||
     c.water!=cfg.water_level || c.preset!=cfg.world_preset || c.seed!=worldSeed || c.generator!=generatorVersion) {
    ws_server.textAll("U|error|World slot or generation settings differ"); return;
  }
  if(!isfinite(x)||!isfinite(y)||!isfinite(z)||!isfinite(yaw)||!isfinite(pitch)||
     x<0||x>=active_world_w||z<0||z>=active_world_d||y<0||y>active_world_h+64||fabsf(pitch)>1.25f||
     c.ox%CHUNK_W||c.oz%CHUNK_W) {
    ws_server.textAll("U|error|Camera coordinates out of range"); return;
  }
  const bool relocate=c.ox!=stream_offset_x || c.oz!=stream_offset_z;
  if(relocate) {
    // Never discard unsaved edits when relocating the streaming window.
    for(int cz=0;cz<active_cols_xz;++cz) for(int cx=0;cx<active_cols_xz;++cx)
      if(getRingColumn(cx,cz).dirty) {
        ws_server.textAll("U|error|Save world via menu before restoring another window"); return;
      }
    releasePlaneLanes();
    stream_offset_x=c.ox; stream_offset_z=c.oz; ring_origin_cx=ring_origin_cz=0;
    resetPoolAndGrid();
  }
  player.x=x; player.y=y; player.z=z; player.yaw=yaw; player.pitch=pitch;
  camera_hold=true; clearCameraInput(); player.target={};
  if(relocate) update3DChunkStreaming(active_cols_xz*active_cols_xz*active_sub_y);
  lcd_interlace_phase=0;
  ws_server.textAll(relocate ? "U|ok|Camera restored and window reloaded; frozen" : "U|ok|Camera restored and frozen");
}

void loop() {
  static uint32_t last_ms = millis();
  static uint32_t last_frame_us = 0;
  static float smooth_frame_us = 0.0f;
  static bool frame_clock_valid = false;

  ws_server.cleanupClients();
  pollWifiStatusAsync();
  serviceAdmin();
  // Remote selection is session-only: avoid flash writes during benchmarking.
  const int8_t wanted = requested_renderer;
  if (wanted >= 0 && wanted <= 2) {
    requested_renderer = -1;
    if (wanted != renderer_mode) {
      renderer_mode = wanted;
      vertical_sweep = renderer_mode == 1;
     
      lcd_interlace_phase = 0;
      frame_clock_valid = false;
      smooth_frame_us = 0.0f;
      menu_dirty = true;
      menu_sync_req = true;
    }
  }
  const unsigned wanted_width=requested_plane_width;
  if(wanted_width) {
    requested_plane_width=0;
    if(!bench_hold && validPlaneWidth(wanted_width) && wanted_width!=plane_width) {
      plane_width=wanted_width;
      menu_dirty=true; menu_sync_req=true;
      lcd_interlace_phase=0; frame_clock_valid=false; smooth_frame_us=0;
    }
  }
  if (requested_stats_toggle) {
    requested_stats_toggle = false;
    sweep_diagnostics = !sweep_diagnostics;
  }

  if(bench_cancel) {bench_cancel=false;bench_active=false;bench_hold=false;bench_requested=false;}
  if(bench_hold && !bench_active && millis()-bench_hold_since>20000) bench_hold=false;
  if(!ws_ctrl.client_count || app_state!=STATE_PLAYING) camera_hold=false;
  handleCameraCommand();
  if(bench_requested) {
    const BenchRequest r=bench_request; bench_requested=false; bench_active=false;
    bool ok=app_state==STATE_PLAYING && cfg.play_mode!=1;
    if(!ok) {
      char b[96]; snprintf(b,sizeof(b),"J|%u|SKIPPED (not LCD play mode)",r.id); ws_server.textAll(b);
    } else {
      renderer_mode=r.mode; vertical_sweep=r.mode==1;
      plane_width=r.width;
      sweep_diagnostics=false; ws_ctrl.key_mask=0; ws_ctrl.pending_dyaw=0; ws_ctrl.pending_dpitch=0;
      ws_ctrl.mine_req=false; ws_ctrl.place_req=false;
      lcd_interlace_phase=0; frame_clock_valid=false; smooth_frame_us=0;
      #if TRAVERSAL_PROFILE
      prof={};
      #endif
      bench_id=r.id; bench_duration=r.ms; bench_frames=0; bench_render_us=0; bench_warmup=true; bench_active=true; bench_hold=true;
    }
  }
  uint32_t now = millis();
  float dt = (now - last_ms) * 0.001f;
  last_ms = now;
  if (dt < 0.001f) dt = 0.001f;
  if (dt > 0.1f)   dt = 0.1f;

  if (app_state == STATE_SPLASH) {
    if ((now - splash_start_ms) >= 2200 || Serial.available() > 0 || ws_ctrl.key_mask != 0) {
      while (Serial.available() > 0) Serial.read();
      app_state = STATE_MENU_MAIN;
      menu_cursor = 0;
      menu_dirty = true;
      menu_sync_req = true;
    }
    yield();
    return;
  }

  if (app_state != STATE_PLAYING) {
    releasePlaneLanes();
    frame_clock_valid = false;
    smooth_frame_us = 0.0f;
    updateMenuInput();
    renderMenuScreen();
    yield();
    return;
  }

  // Measure real frame-to-frame wall time independently of clamped physics dt.
  const uint32_t frame_us = micros();
  if (frame_clock_valid) {
    const uint32_t elapsed_us = frame_us - last_frame_us;
    if (elapsed_us) {
      smooth_frame_us = smooth_frame_us > 0.0f
          ? smooth_frame_us * 0.75f + elapsed_us * 0.25f
          : (float)elapsed_us;
    }
  }
  last_frame_us = frame_us;
  frame_clock_valid = true;
  const float smooth_fps = smooth_frame_us > 0.0f ? 1000000.0f / smooth_frame_us : 0.0f;

  // Resize outside timed rendering. Release before streaming in other modes.
  if(renderer_mode!=2 || cfg.play_mode==1) releasePlaneLanes();
  if(!bench_hold && !camera_hold) updatePlayer(dt);
  if(app_state!=STATE_PLAYING) {
    releasePlaneLanes();
    return;
  }
  if(renderer_mode==2 && cfg.play_mode!=1) preparePlaneLanes(plane_width);
  else releasePlaneLanes();
  bench_render_failed=false;
  const uint32_t render_begin=micros();
  renderFrame(smooth_fps);
  const uint32_t render_elapsed=micros()-render_begin;
  broadcastTelemetry(smooth_fps);
  yield();
  if(bench_active && bench_render_failed) {
    char b[96]; snprintf(b,sizeof(b),"J|%u|SKIPPED (lane allocation failed)",bench_id);
    bench_active=false; bench_hold_since=millis(); ws_server.textAll(b);
  } else if(bench_active) {
    if(bench_warmup) {bench_warmup=false; bench_begin=micros();}
    else {
      ++bench_frames; bench_render_us+=render_elapsed;
      const uint32_t elapsed=micros()-bench_begin;
      if(elapsed>=bench_duration*1000UL) {
#if TRAVERSAL_PROFILE
        char b[640];
#else
        char b[128];
#endif
        snprintf(b,sizeof(b),"J|%u|%.3f|%.2f|%lu|%lu|%u",bench_id,
          bench_frames*1000000.0/elapsed,bench_render_us/(1000.0*bench_frames),
          (unsigned long)bench_frames,(unsigned long)(elapsed/1000),ESP.getFreeHeap());
#if TRAVERSAL_PROFILE
        if(renderer_mode==0) {
          const size_t n=strlen(b);
          snprintf(b+n,sizeof(b)-n,"|PROFILE totals: rows=%u rejected=%u rays=%u visits=%u size0/1/2/4/8=%u/%u/%u/%u/%u cubeBoundaryEvents=%u hits=%u",prof.rows,prof.rejectedRows,prof.rays,prof.visits,prof.size[0],prof.size[1],prof.size[2],prof.size[4],prof.size[8],prof.iterativeEvents,prof.hits);
        } else if(renderer_mode==2) {
          const size_t n=strlen(b);
          snprintf(b+n,sizeof(b)-n,"|PROFILE totals: rows=%u rejected=%u rays=%u visits=%u cacheHit=%u cacheMiss=%u emptyReuse=%u size0/1/2/4/8=%u/%u/%u/%u/%u fast8=%u fallback8=%u iterativeEvents=%u batchedEvents=%u planeIterations=%u planesSkipped=%u hits=%u init_us=%u traversal_us=%u lcd_us=%u",
            prof.rows,prof.rejectedRows,prof.rays,prof.visits,prof.cacheHits,prof.cacheMisses,prof.emptyReuse,
            prof.size[0],prof.size[1],prof.size[2],prof.size[4],prof.size[8],prof.fast8,prof.fallback8,
            prof.iterativeEvents,prof.batchedEvents,prof.planeIterations,prof.planesSkipped,prof.hits,prof.initUs,prof.traverseUs,prof.lcdUs);
        }
#endif
        bench_active=false; bench_hold_since=millis(); ws_ctrl.key_mask=0; ws_ctrl.pending_dyaw=0; ws_ctrl.pending_dpitch=0;
        ws_ctrl.mine_req=false; ws_ctrl.place_req=false;
        ws_server.textAll(b);
      }
    }
  }
}

#pragma once
#include "device_oled_menu.h"
#include "save_map.h"

#ifndef MINESPCLONE_OLED_MENU_PREVIEW
#define MINESPCLONE_OLED_MENU_PREVIEW 0
#endif

static uint8_t save_ui_previous_map[SAVE_MAP_BYTES];
static bool save_ui_map_valid = false;
static unsigned save_ui_previous_side = 0;

static uint16_t saveUiColor(uint8_t status) {
  return status == SAVE_MAP_YELLOW ? rgb565(255, 220, 0) :
         status == SAVE_MAP_ORANGE ? rgb565(255, 135, 0) :
         status == SAVE_MAP_RED ? rgb565(255, 35, 35) :
         status == SAVE_MAP_GREEN ? rgb565(30, 220, 70) : TFT_BLACK;
}

static void saveUiGeometry(unsigned mapSide, int& mapX, int& mapY,
                           int& outerSide, int& titleY, int& barX, int& barY) {
  if (mapSide > SAVE_MAP_MAX) mapSide = SAVE_MAP_MAX;
  outerSide = int(mapSide) + 2;
  const int totalH = outerSide + 28;
  mapY = (SCREEN_H - totalH) / 2 + 12;
  mapX = (SCREEN_W - outerSide) / 2;
  titleY = mapY - 12;
  barX = (SCREEN_W - 100) / 2;
  barY = mapY + outerSide + 4;
}

static void saveUiDrawTextAndBar(const char* label, unsigned percent, uint16_t barColor,
                                 int titleY, int barX, int barY) {
  if (percent > 100) percent = 100;
  lcd.fillRect(0, titleY, SCREEN_W, 8, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_BLACK);
  const int textW = int(strlen(label)) * 6;
  lcd.setCursor((SCREEN_W - textW) / 2, titleY);
  lcd.print(label);
  lcd.fillRect(barX + 1, barY + 1, 98, 10, TFT_BLACK);
  const unsigned fill = (98U * percent) / 100U;
  if (fill) lcd.fillRect(barX + 1, barY + 1, fill, 10, barColor);
}

static void platformSaveUiReset() {
  save_ui_map_valid = false;
  save_ui_previous_side = 0;
}

static void platformSaveUiProgress(const char* label, unsigned percent, uint16_t barColor, unsigned mapSide) {
  int mapX, mapY, outerSide, titleY, barX, barY;
  saveUiGeometry(mapSide, mapX, mapY, outerSide, titleY, barX, barY);
  saveUiDrawTextAndBar(label, percent, barColor, titleY, barX, barY);
}

static void platformSaveUiDraw(const char* label, unsigned percent, uint16_t barColor,
                               const uint8_t* packedMap, unsigned mapSide) {
  if (mapSide > SAVE_MAP_MAX) mapSide = SAVE_MAP_MAX;
  int mapX, mapY, outerSide, titleY, barX, barY;
  saveUiGeometry(mapSide, mapX, mapY, outerSide, titleY, barX, barY);
  const bool fullRedraw = !save_ui_map_valid || save_ui_previous_side != mapSide;
  if (fullRedraw) {
    lcd.fillScreen(TFT_BLACK);
    lcd.fillRect(mapX, mapY, outerSide, outerSide, TFT_BLACK);
    lcd.drawRect(mapX, mapY, outerSide, outerSide, TFT_WHITE);
    static uint16_t row[SAVE_MAP_MAX];
    lcd.startWrite();
    for (unsigned y = 0; y < mapSide; ++y) {
      for (unsigned x = 0; x < mapSide; ++x)
        row[x] = saveUiColor(packedMap ? saveMapGet(packedMap, x, y) : SAVE_MAP_BLACK);
      lcd.pushImage(mapX + 1, mapY + 1 + int(y), mapSide, 1, row);
      yield();
    }
    lcd.endWrite();
  } else if (packedMap) {
    // Compare the new packed map with the last transmitted map and write only
    // contiguous horizontal runs whose status changed.
    lcd.startWrite();
    for (unsigned y = 0; y < mapSide; ++y) {
      unsigned cursor = 0;
      SaveMapDiffRun run;
      while (saveMapNextDiffRun(save_ui_previous_map, packedMap, mapSide, y, cursor, run))
        lcd.fillRect(mapX + 1 + int(run.x), mapY + 1 + int(y),
                     int(run.length), 1, saveUiColor(run.status));
      if ((y & 15U) == 15U) yield();
    }
    lcd.endWrite();
  }
  if (packedMap) memcpy(save_ui_previous_map, packedMap, sizeof(save_ui_previous_map));
  else memset(save_ui_previous_map, 0, sizeof(save_ui_previous_map));
  save_ui_previous_side = mapSide;
  save_ui_map_valid = true;

  // The title and progress bar are independent dirty areas and are refreshed
  // without clearing or retransmitting the map.
  saveUiDrawTextAndBar(label, percent, barColor, titleY, barX, barY);
  if (fullRedraw) lcd.drawRect(barX, barY, 100, 12, TFT_WHITE);
}
// Device menu, input and LCD rendering.
// ============================================================================
// 8. SPLASH SCREEN & INTERACTIVE ST7735 MENU SYSTEM
// ============================================================================
static void drawSplashScreen() {
#if MINESPCLONE_SSD1306_MENU
  if (oled_ready) {
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(12, 2);  oled.print(F("ESP VOXEL ENGINE"));
    oled.setCursor(30, 20); oled.print(F("MINESPCLONE"));
    oled.setCursor(24, 34); oled.print(F("SSD1306 MENU"));
    char ram[20];
    snprintf(ram, sizeof(ram), "RAM %u KB", (unsigned)(ESP.getFreeHeap()/1024));
    oled.setCursor(18, 52); oled.print(ram);
    oled.display();
  }
  return;
#else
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
  lcd.print("Version v61i");

  lcd.setTextColor(TFT_LIGHTGREY, rgb565(8, 12, 21));
  lcd.setCursor(14, 96);
  lcd.printf("Free DRAM: %u KB", ESP.getFreeHeap() / 1024);

  lcd.setTextColor(TFT_YELLOW, rgb565(8, 12, 21));
  lcd.setCursor(22, 114);
  lcd.print("Loading Menu...");
#endif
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

static void renderMenuScreenTftLegacy() {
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
    snprintf(buf, sizeof(buf), "Slot %u", (unsigned)cfg.world_slot + 1U);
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

    char buf[16];

    drawMenuItem(0, 20, "Preset", terrainName(cfg.world_preset));
    snprintf(buf,sizeof(buf),"%08lX",(unsigned long)worldSeed);
    drawMenuItem(1,33,"Seed hex",buf);
    snprintf(buf, sizeof(buf), "%dx%d", cfg.cols_xz * 8, cfg.cols_xz * 8);
    drawMenuItem(2, 46, "Horiz Size", buf);
    snprintf(buf, sizeof(buf), "%d", (unsigned)cfg.base_ground);
    drawMenuItem(3, 59, "Ground Hgt", buf);
    snprintf(buf, sizeof(buf), "%d", (unsigned)cfg.water_level);
    drawMenuItem(4, 72, "Water Level", buf);
    drawMenuItem(5, 86, "START NEW WORLD!");
    drawMenuItem(6, 99, "< Back to Play Menu");

    lcd.setTextColor(TFT_CYAN, rgb565(10, 15, 28));
    lcd.setCursor(6, 114);
    lcd.printf("Sky room: %d blk", cfg.world_h - (unsigned)cfg.base_ground);
  }
  else if (app_state == STATE_MENU_ENGINE) {
    drawMenuHeader("ENGINE / DRAM TWEAK");
    char buf[16];
    if(cfg.max_pool_slots) snprintf(buf, sizeof(buf), "%d slots", (unsigned)cfg.max_pool_slots);
    else snprintf(buf,sizeof(buf),"Auto");
    drawMenuItem(0, 24, "Slab Pool", buf);
    snprintf(buf,sizeof(buf),"%u",(unsigned)regionstore::configuredCache());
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
    snprintf(values[5], sizeof(values[5]), "%s", renderer_mode == 3 ? "Plane AoS" : renderer_mode == 2 ? "Plane SoA" : renderer_mode == 1 ? "V-Sweep" : "HDDA");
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
        else if (renderer_mode >= 2) { h1="Shared ray planes"; h2="True pitch + cache"; h3="Uses packet RAM."; }
        else { h1="Hierarchical DDA"; h2="True pitch; skips"; h3="empty voxel regions"; }
        break;
      case 6:
        snprintf(ram, sizeof(ram), "Lanes: %u B", renderer_mode>=2 ? (unsigned)plane_width*32U : 0U);
        h1=ram; h2=plane_width>=32 ? "Wide packet" : "Narrow packet";
        h3=renderer_mode>=2 ? "Plane +32B cache" : renderer_mode==1 ? "Y packet envelope" : "HDDA ignores width";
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


// SSD1306 menu content is kept separate from input/action handling. The same
// 1-bit framebuffer is sent directly to Adafruit_SSD1306 when enabled; otherwise
// the ST7735 renders a colorized preview of the OLED's physical yellow/blue bands.
#if MINESPCLONE_SSD1306_MENU && MINESPCLONE_SSD1306_MENU_ONLY
// Reuse Adafruit_SSD1306's own framebuffer to save 1 KiB of ESP RAM.
static OledMenuCanvas oled_menu_canvas;
#else
static uint8_t oled_menu_framebuffer[OLED_MENU_FB_SIZE];
static OledMenuCanvas oled_menu_canvas(oled_menu_framebuffer);
#endif
#if !MINESPCLONE_SSD1306_MENU || !MINESPCLONE_SSD1306_MENU_ONLY
static uint16_t oled_preview_row[OLED_MENU_W];
#endif

static void renderOledMenuPreview() {
  OledMenuItem items[8] = {};
  char values[8][20] = {};
  char info1[32] = {}, info2[32] = {};
  const char* title = "MAIN MENU";
  int count = 0;

  if (app_state == STATE_MENU_MAIN) {
    title = "MAIN MENU";
    items[0] = {"PLAY GAME", nullptr};
    items[1] = {"ENGINE SETTINGS", nullptr};
    items[2] = {"RENDER SETTINGS", nullptr};
    items[3] = {"WI-FI SETTINGS", nullptr};
    count = 4;
    snprintf(info1, sizeof(info1), "STA : %s", ws_ctrl.sta_ip_str);
    snprintf(info2, sizeof(info2), "AP : %s", ws_ctrl.ap_ip_str);
  }
  else if (app_state == STATE_MENU_PLAY) {
    title = "PLAY GAME";
    snprintf(values[0], sizeof(values[0]), "S%u", (unsigned)cfg.world_slot + 1U);
    snprintf(values[1], sizeof(values[1]), "%s", cfg.play_mode == 0 ? "LCD" : (cfg.play_mode == 2 ? "LCD+SRV" : "SERVER"));
    items[0] = {"SAVE SLOT", values[0]};
    items[1] = {"RUN MODE", values[1]};
    items[2] = {saved_world_exists ? "CONTINUE WORLD" : "CONTINUE (NEW)", nullptr};
    items[3] = {"NEW WORLD", ">"};
    items[4] = {"BACK TO MAIN", nullptr};
    count = 5;
#if MINESPCLONE_SSD1306_MENU && MINESPCLONE_SSD1306_MENU_ONLY
    snprintf(info1, sizeof(info1), "OLED MENU TEST ONLY");
    snprintf(info2, sizeof(info2), "GAME OUTPUT PENDING");
#else
    snprintf(info1, sizeof(info1), "FLASH %s S%u %s", fs_ready ? "OK" : "NO", (unsigned)cfg.world_slot+1U, saved_world_exists ? "SAVED" : "EMPTY");
    snprintf(info2, sizeof(info2), "%s", cfg.play_mode == 0 ? "LCD + REMOTE CTRL" : "WEBGL 3D + SYNC");
#endif
  }
  else if (app_state == STATE_MENU_NEW_WORLD) {
    title = "NEW WORLD";
    snprintf(values[0], sizeof(values[0]), "%.10s", terrainName(cfg.world_preset));
    snprintf(values[1], sizeof(values[1]), "%08lX", (unsigned long)worldSeed);
    snprintf(values[2], sizeof(values[2]), "%uX%u", (unsigned)cfg.cols_xz*8U, (unsigned)cfg.cols_xz*8U);
    snprintf(values[3], sizeof(values[3]), "%u", (unsigned)cfg.base_ground);
    snprintf(values[4], sizeof(values[4]), "%u", (unsigned)cfg.water_level);
    items[0] = {"PRESET", values[0]};
    items[1] = {"SEED HEX", values[1]};
    items[2] = {"HORIZ SIZE", values[2]};
    items[3] = {"GROUND HGT", values[3]};
    items[4] = {"WATER LEVEL", values[4]};
    items[5] = {"START NEW WORLD!", nullptr};
    items[6] = {"BACK TO PLAY", nullptr};
    count = 7;
#if MINESPCLONE_SSD1306_MENU && MINESPCLONE_SSD1306_MENU_ONLY
    snprintf(info1, sizeof(info1), "OLED MENU TEST ONLY");
    snprintf(info2, sizeof(info2), "GAME OUTPUT PENDING");
#else
    snprintf(info1, sizeof(info1), "SKY ROOM: %u BLK", cfg.world_h-(unsigned)cfg.base_ground);
    snprintf(info2, sizeof(info2), "SELECT TO GENERATE");
#endif
  }
  else if (app_state == STATE_MENU_ENGINE) {
    title = "ENGINE SETTINGS";
    if (cfg.max_pool_slots) snprintf(values[0], sizeof(values[0]), "%u SLOTS", (unsigned)cfg.max_pool_slots);
    else snprintf(values[0], sizeof(values[0]), "AUTO");
    snprintf(values[1], sizeof(values[1]), "%u", (unsigned)regionstore::configuredCache());
    items[0] = {"SLAB POOL", values[0]};
    items[1] = {"REGION CACHE", values[1]};
    items[2] = {"BACK TO MAIN", nullptr};
    count = 3;
    if (cfg.max_pool_slots) snprintf(info1, sizeof(info1), "POOL RAM ~%uKB", (unsigned)((cfg.max_pool_slots*sizeof(SubChunk))/1024));
    else snprintf(info1, sizeof(info1), "POOL RAM ADAPTIVE");
    snprintf(info2, sizeof(info2), "FREE HEAP %uKB", (unsigned)(ESP.getFreeHeap()/1024));
  }
  else if (app_state == STATE_MENU_RENDER) {
    title = "RENDER SETTINGS";
    snprintf(values[0], sizeof(values[0]), "%u%%", (unsigned)cfg.fov_pct);
    snprintf(values[1], sizeof(values[1]), "%u", (unsigned)cfg.max_ray_steps);
    snprintf(values[2], sizeof(values[2]), "%s", cfg.fog_enabled ? "ON" : "OFF");
    snprintf(values[3], sizeof(values[3]), "%s", cfg.show_crosshair ? "ON" : "OFF");
    snprintf(values[4], sizeof(values[4]), "%s", cfg.interlaced_lcd ? "ON" : "OFF");
    snprintf(values[5], sizeof(values[5]), "%s", renderer_mode == 3 ? "PLANE AOS" : renderer_mode == 2 ? "PLANE SOA" : renderer_mode == 1 ? "V-SWEEP" : "HDDA");
    snprintf(values[6], sizeof(values[6]), "%u", (unsigned)plane_width);
    items[0] = {"FOV", values[0]};
    items[1] = {renderer_mode == 1 ? "MAX DEPTH" : "RAY STEPS", values[1]};
    items[2] = {"FOG", values[2]};
    items[3] = {"CROSSHAIR", values[3]};
    items[4] = {"INTERLACE", values[4]};
    items[5] = {"RENDERER", values[5]};
    items[6] = {"PACKET RAYS", values[6]};
    items[7] = {"BACK TO MAIN", nullptr};
    count = 8;
    switch (menu_cursor) {
      case 0: snprintf(info1,sizeof(info1),"WIDER VIEW = MORE"); snprintf(info2,sizeof(info2),"CHANGES PROJECTION"); break;
      case 1: snprintf(info1,sizeof(info1),"HIGHER = FARTHER"); snprintf(info2,sizeof(info2),"LOWER = FASTER"); break;
      case 2: snprintf(info1,sizeof(info1),"BLENDS DISTANT LAND"); snprintf(info2,sizeof(info2),"VISUAL EFFECT"); break;
      case 3: snprintf(info1,sizeof(info1),"SHOWS AIM MARKER"); snprintf(info2,sizeof(info2),"AT VIEW CENTER"); break;
      case 4: snprintf(info1,sizeof(info1),"ALTERNATE SCANLINES"); snprintf(info2,sizeof(info2),"MAY SHOW ARTIFACTS"); break;
      case 5:
        if (renderer_mode == 1) { snprintf(info1,sizeof(info1),"SHARED XZ TRAVERSAL"); snprintf(info2,sizeof(info2),"FAST; FAKE PITCH"); }
        else if (renderer_mode >= 2) { snprintf(info1,sizeof(info1),"SHARED RAY PLANES"); snprintf(info2,sizeof(info2),"TRUE PITCH + CACHE"); }
        else { snprintf(info1,sizeof(info1),"HIERARCHICAL DDA"); snprintf(info2,sizeof(info2),"SKIPS EMPTY REGIONS"); }
        break;
      case 6: snprintf(info1,sizeof(info1),"LANES %u BYTES",renderer_mode>=2 ? (unsigned)plane_width*32U : 0U); snprintf(info2,sizeof(info2),"PACKET MEMORY COST"); break;
      default: snprintf(info1,sizeof(info1),"RETURN TO MAIN MENU"); snprintf(info2,sizeof(info2),"PRESS SELECT"); break;
    }
  }
  else if (app_state == STATE_MENU_WIFI) {
    title = "WI-FI SETTINGS";
    const char* mode = cfg.wifi_mode == 0 ? "AP+STA" : (cfg.wifi_mode == 1 ? "AP ONLY" : "STA ONLY");
    snprintf(values[0], sizeof(values[0]), "%s", mode);
    items[0] = {"WI-FI MODE", values[0]};
    items[1] = {"RECONNECT WI-FI", nullptr};
    items[2] = {"BACK TO MAIN", nullptr};
    count = 3;
    snprintf(info1, sizeof(info1), "AP %s", ws_ctrl.ap_ip_str);
    snprintf(info2, sizeof(info2), "STA %s", ws_ctrl.sta_ip_str);
  }

  renderOledMenu(oled_menu_canvas, title, items, count, menu_cursor, info1, info2);

#if MINESPCLONE_SSD1306_MENU
  // The menu canvas is already SSD1306 page-major 1-bit data.
  if (!platformPresentOledMenu(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE))
    platformLog("[OLED] Menu frame not sent (display unavailable)\n");
#endif

#if !MINESPCLONE_SSD1306_MENU || !MINESPCLONE_SSD1306_MENU_ONLY
  // Optional TFT preview: emulate the physical yellow/blue filter bands.
  lcd.fillScreen(TFT_BLACK);
  lcd.startWrite();
  for (int y = 0; y < OLED_MENU_H; ++y) {
    const uint16_t lit = y < 16 ? rgb565(255, 218, 72) : rgb565(38, 145, 210);
    for (int x = 0; x < OLED_MENU_W; ++x)
      oled_preview_row[x] = oled_menu_canvas.pixel(x, y) ? lit : TFT_BLACK;
    lcd.pushImage(0, 32 + y, OLED_MENU_W, 1, oled_preview_row);
  }
  lcd.endWrite();
  lcd.drawRect(0, 31, OLED_MENU_W, OLED_MENU_H + 2, TFT_DARKGREY);
#endif
}

static void renderMenuScreen() {
  if (!menu_dirty) return;
#if MINESPCLONE_SSD1306_MENU
  menu_dirty = false;
  renderOledMenuPreview();
#elif MINESPCLONE_OLED_MENU_PREVIEW
  menu_dirty = false;
  renderOledMenuPreview();
#else
  renderMenuScreenTftLegacy();
#endif
}

static void handleMenuAction(int nav_dir, int adj_dir, bool select_pressed) {
#if MINESPCLONE_SSD1306_MENU && MINESPCLONE_SSD1306_MENU_ONLY
  // This milestone brings up the OLED menu only. Do not enter gameplay until
  // the 1-bit gameplay framebuffer backend is implemented and validated.
  if (select_pressed &&
      ((app_state == STATE_MENU_PLAY && menu_cursor == 2) ||
       (app_state == STATE_MENU_NEW_WORLD && menu_cursor == 5))) {
    platformLog("[OLED] Gameplay framebuffer backend is not implemented yet\n");
    menu_dirty = true;
    return;
  }
#endif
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
      applyWorldPreset((cfg.world_preset + (delta > 0 ? 1 : PRESET_COUNT-1)) % PRESET_COUNT);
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
      generatorVersion=CURRENT_GENERATOR;
      if(!initNewWorld()) {
        platformLog("Cannot create world: sub-chunk pool or initial streaming failed\n");
        menu_dirty = true; menu_sync_req = true;
      } else {
        saveConfig();
#if !MINESPCLONE_SSD1306_MENU || !MINESPCLONE_SSD1306_MENU_ONLY
        lcd.fillScreen(TFT_BLACK);
#endif
        app_state = STATE_PLAYING; menu_sync_req = true;
      }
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
      renderer_mode = (renderer_mode + (delta < 0 ? 3U : 1U)) % 4U;
      vertical_sweep = renderer_mode == 1; lcd_interlace_phase = 0; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 6) {
      const unsigned w = plane_width;
      plane_width = delta < 0 ? (w == 4 ? 128 : w / 2) : (w == 128 ? 4 : w * 2);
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


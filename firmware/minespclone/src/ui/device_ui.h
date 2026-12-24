#pragma once
#include "../core/platform_flash.h"
#include "../oled/device_oled_menu.h"
#include "../oled/device_oled_screens.h"
#include "menu_database.h"
#include "menu_tft_descriptions.h"
#include "menu_pages.h"
#include "menu_console.h"
#include "../world/save_map.h"
#include "device_font.h"
#include "device_ui_keyboard_renderer.h"
#include "keyboard_layout.h"
#include "about_sprites.h"     // V63cw: pictures on the About screen (Kouzy, Claude's cube)
#include "../log/px1.h"                // V63bk: PX1 session-log compression
#include <stdarg.h>
#include <stdlib.h>  // malloc for the optional OLED preview framebuffer

#ifndef MINESPCLONE_OLED_MENU_PREVIEW
#define MINESPCLONE_OLED_MENU_PREVIEW 0
#endif


// V63cs: device_ui.h holds what the TFT and the OLED share (menu model, settings, Wi-Fi manager logic, input,
// page changes, the splash and the frame dispatchers). Display-specific drawing lives in device_ui_tft.h and
// device_ui_oled.h, the session-log recorder in device_log.h, gameplay input in device_player.h. Everything is one
// translation unit, so the include order below is part of the design: each file uses what the ones before it define.
// Device menu, input and LCD rendering.
// ============================================================================
// 8. SPLASH SCREEN & INTERACTIVE ST7735 MENU SYSTEM
// ============================================================================
static void drawSplashScreen();   // V63bq: defined after the OLED menu canvas (uses it)

#include "menu_model.h"
#include "log_viewer.h"
#include "menu_settings.h"
#include "wifi_manager.h"

// Emit one concise diagnostic when the highlighted menu item changes. The
// renderer calls this repeatedly, so the state/cursor guard prevents log spam.
static void menuLogSelectionHint() {
  static int8_t last_state = -1;
  static int8_t last_cursor = -1;
  if (last_state == (int8_t)app_state && last_cursor == menu_cursor) return;
  last_state = (int8_t)app_state;
  last_cursor = menu_cursor;
  menu_history_scroll = 0;

  const MenuItemId cur_id = menuTftItemIdForIndex(menu_cursor);
  if (app_state == STATE_MENU_PLAY && (menu_cursor == 0 || menu_cursor == 2)) {
    refreshSavedWorldFlag();
    if (!fs_ready) platformLog("[FLASH] ERROR | Flash offline\n");
    else if (saved_world_exists) platformLog("[FLASH] OK | Save exists\n");
    else platformLog("[FLASH] OK | Empty slot\n");
  } else if (app_state == STATE_MENU_NEW_WORLD && cur_id == MENU_ITEM_NEW_WORLD_START) {
    refreshSavedWorldFlag();
    if (!fs_ready) platformLog("[FLASH] ERROR | Flash offline\n");
    else if (saved_world_exists) platformLog("[FLASH] WARN | Slot will be replaced\n");
    else platformLog("[FLASH] OK | New slot\n");
  } else if (app_state == STATE_MENU_ENGINE && cur_id == MENU_ITEM_ENGINE_SLAB_POOL) {
    int heap_slots = 0, win_limit = 0;
    const int loadable = menuPoolCapacity(heap_slots, win_limit);
    const unsigned slot_bytes = (unsigned)sizeof(SubChunk);
    if (cfg.max_pool_slots) {
      const unsigned estimate = (unsigned)cfg.max_pool_slots * slot_bytes;
      platformLog("[MEM] Slab cap: %u KB | max %d/%d slots | heap %u KB\n",
                  (estimate + 1023U) / 1024U, loadable, heap_slots, (unsigned)(platformFreeHeap() / 1024U));
    } else {
      platformLog("[MEM] Slab cap: AUTO | max %d/%d slots | heap %u KB\n",
                  loadable, heap_slots, (unsigned)(platformFreeHeap() / 1024U));
    }
  } else if (app_state == STATE_MENU_ENGINE && cur_id == MENU_ITEM_NEW_WORLD_HORIZ_SIZE) {
    int heap_slots = 0, win_limit = 0;
    const int loadable = menuPoolCapacity(heap_slots, win_limit);
    platformLog("[MEM] Horiz %uX%u | max %d/%d slots (%d in heap)\n",
                (unsigned)cfg.cols_xz * 8U, (unsigned)cfg.cols_xz * 8U, loadable, win_limit, heap_slots);
  } else if (app_state == STATE_MENU_ENGINE && cur_id == MENU_ITEM_ENGINE_REGION_CACHE) {
    platformLog("[MEM] Region cache: %u | %u B\n",
                (unsigned)regionstore::configuredCache(), (unsigned)regionstore::cacheBytes());
  } else if (app_state == STATE_MENU_WIFI && cur_id == MENU_ITEM_WIFI_MODE) {
    if (cfg.wifi_mode == 0) platformLog("[WIFI] Mode: AP+STA\n");
    else if (cfg.wifi_mode == 1) platformLog("[WIFI] Mode: AP only\n");
    else platformLog("[WIFI] Mode: STA only\n");
  } else if (app_state == STATE_MENU_WIFI && cur_id == MENU_ITEM_WIFI_RECONNECT) {
    platformLog("[WIFI] STA: %s\n", ws_ctrl.sta_ip_str);
  }
}

static const char* menuTitleForState() {   // V63dv: titles in flash, copied into one buffer
  static char t[24];   // V63eo: "Minespclone  V63eo" (main), "Minespclone V63eo" (About): the running version at a glance
  const char* p;
  if (menuViewingAbout()) p = platformFlashP("Minespclone " MINESPCLONE_VERSION);
  else p = app_state == STATE_MENU_MAIN ? platformFlashP("Minespclone  " MINESPCLONE_VERSION) :
         app_state == STATE_MENU_PLAY ? platformFlashP("PLAY GAME") :
         app_state == STATE_MENU_NEW_WORLD ? platformFlashP("NEW WORLD") :
         app_state == STATE_MENU_ENGINE ? platformFlashP("ENGINE SETTINGS") :
         app_state == STATE_MENU_RENDER ? platformFlashP("RENDER SETTINGS") :
         app_state == STATE_MENU_DISPLAY ? platformFlashP("DISPLAY SETTINGS") :
         app_state == STATE_MENU_WIFI ? platformFlashP("WI-FI SETTINGS") :
         app_state == STATE_MENU_LOG_SETTINGS ? platformFlashP("LOG SETTINGS") :
         app_state == STATE_MENU_LOG_CATEGORIES ? platformFlashP("LOG CATEGORIES") :
         app_state == STATE_MENU_LOG_STORAGE ? platformFlashP("LOG STORAGE") :
         app_state == STATE_MENU_LOG_TRIM_CONFIRM ? platformFlashP("DELETE OLD LOGS?") :
         app_state == STATE_MENU_LOG_CONVERT ? platformFlashP("CONVERT LOGS") :
         app_state == STATE_MENU_WIFI_MODE ? platformFlashP("WI-FI MODE") :
         app_state == STATE_MENU_OTHERS ? platformFlashP("OTHERS") :
         app_state == STATE_MENU_EXPERIMENTAL ? platformFlashP("EXPERIMENTAL") :
         app_state == STATE_MENU_OLED_SPECIAL ? platformFlashP("OLED SPECIAL") :
         app_state == STATE_MENU_OLED2_SETTINGS ? platformFlashP("GREY SETTINGS") :
         app_state == STATE_MENU_CHUNK_LOADING ? platformFlashP("CHUNK LOADING") :   // V64i
         app_state == STATE_MENU_ERASE_CONFIRM ? (menu_erase_level == 3 ? platformFlashP("FACTORY RESET?") :
                                                  menu_erase_level == 2 ? platformFlashP("SETTINGS+LOGS?") : platformFlashP("RESET SETTINGS?")) :
         app_state == STATE_MENU_LOG_FILES ? (log_pick_mode ? platformFlashP("PICK A LOG") : platformFlashP("SAVED LOGS")) : platformFlashP("WIPE LOGS?");
  platformFlashCopy(t, sizeof t, p);
  if (app_state == STATE_MENU_OLED2_SETTINGS && oled2::menu_page != oled2::PAGE_MAIN)   // V63ia: a plane's page
    snprintf_P(t, sizeof t, PSTR("PLANE %u ROWS"), (unsigned)oled2::menu_page);
  return t;
}

static void menuRenderDiagFinish(uint32_t startedUs, const char* kindP) {   // V63dv: kindP is a flash string
  const uint32_t elapsedUs = (uint32_t)(micros() - startedUs);
  static uint32_t maxElapsedUs = 0;
  static uint32_t lastReportMs = 0;
  if (elapsedUs > maxElapsedUs) maxElapsedUs = elapsedUs;
  const uint32_t nowMs = millis();
  // Keep the diagnostic quiet during rapidly refreshed log/status views while
  // still reporting unusually slow draws immediately.
  if ((uint32_t)(nowMs - lastReportMs) >= 1000U || elapsedUs >= 50000U) {
    char kind[14]; platformFlashCopy(kind, sizeof kind, kindP);
    platformSerialPrintf("[MENU-RENDER] %s total=%lu us max=%lu us heap=%u\n",
                  kind, (unsigned long)elapsedUs, (unsigned long)maxElapsedUs,
                  (unsigned)ESP.getFreeHeap());
    lastReportMs = nowMs;
  }
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_DONE);
}


#include "device_ui_tft.h"   // ST7735 menu, Wi-Fi manager, save progress and gameplay HUD (V63cs)
#include "device_ui_oled.h"  // SSD1306 menu canvas, special screens and gameplay (V63cs)
#include "device_mem_view.h" // V63gd: Others > Memory view pages

static void drawSplashScreen() {
  // V63bq OLED splash: drawn with the menu canvas (same fonts as every other OLED screen; previewable on the host).
  if (displayHasOled() && oled_ready && ensureOledMenuCanvas()) {
    const deviceOledScreens::SplashView v{MINESPCLONE_VERSION, (int)(ESP.getFreeHeap() / 1024U), displayModeName()};
    deviceOledScreens::renderSplash(oled_menu_canvas, v);
    oledMenuPresent();
  }
  if (!displayHasTft()) return;
  {
  // V63bq TFT splash: an isometric grass block, the title, a version pill and a status line.
  const uint16_t bg = rgb565(8, 12, 21);
  lcd.fillScreen(bg);
  {
    tftGrassBlock(64, 6, 24, 26, 0, SCREEN_H);          // V63dd: same block, now shared with the About logo
  }
  {
    // V63br: dim terrain skyline behind the lower text (same profile as the OLED splash, 8 px columns, 5 px steps).
    static const uint8_t h[16] = {3, 3, 4, 4, 3, 2, 2, 3, 4, 5, 5, 4, 3, 3, 4, 3};
    for (int col = 0; col < 16; ++col) {
      const int top = SCREEN_H - h[col] * 5;
      for (int y = top; y < SCREEN_H; ++y) for (int x = col * 8; x < col * 8 + 8; ++x) {
        const unsigned k = (unsigned)((x * 31 + y * 17) ^ (x * y)) & 7U;
        uint16_t c;
        if (y < top + 2) c = k == 0 ? rgb565(28, 62, 30) : rgb565(36, 78, 38);            // grass line
        else c = k == 0 ? rgb565(24, 18, 14) : k == 1 ? rgb565(40, 31, 23) : rgb565(32, 25, 19);   // dirt
        lcd.drawPixel(x, y, c);
      }
    }
  }
  {
    static const char title_P[] PROGMEM = "MINESPCLONE";        // V63dn: flash, copied to the stack to draw
    char title[sizeof title_P]; platformFlashCopy(title, sizeof title, title_P);
    font_load(&font_kouzuNx8, 1);
    const int tw = font_width(title);                       // V63br: title in the bigger Nx8 font
    menuFontDrawTft(title, (SCREEN_W - tw) / 2, 66, TFT_WHITE, bg, 0, SCREEN_W, &font_kouzuNx8);
    static const char ver_P[] PROGMEM = MINESPCLONE_VERSION;
    char ver[sizeof ver_P]; platformFlashCopy(ver, sizeof ver, ver_P);
    const int w = menuFontWidth(ver) + 10, x = (SCREEN_W - w) / 2, y = 80;
    const uint16_t pill = rgb565(34, 197, 94);
    lcd.fillRect(x + 1, y, w - 2, 12, pill); lcd.fillRect(x, y + 1, w, 10, pill);
    deviceUiDrawText(ver, x + 5, y + 2, rgb565(6, 30, 14), pill);
    static const char sub_P[] PROGMEM = "ESP voxel engine";
    char sub[sizeof sub_P]; platformFlashCopy(sub, sizeof sub, sub_P);
    deviceUiDrawText(sub, (SCREEN_W - menuFontWidth(sub)) / 2, 98, rgb565(140, 160, 190), bg);
    char info[32];
    platformSnprintf(info, sizeof info, "%u KB free  loading...", (unsigned)(ESP.getFreeHeap() / 1024));
    deviceUiDrawText(info, (SCREEN_W - menuFontWidth(info)) / 2, 112, rgb565(90, 100, 120), bg);
  }
  }
}

// V63by: caret blink on the password keyboard. Only the caret changes, so the OLED canvas is redrawn (cheap) and the
// TFT gets just the caret column (a full TFT redraw twice a second would flicker).
static void wifiCaretBlinkTick() {
  if (app_state != STATE_MENU_WIFI || wifi_ui_page != 2) return;
  if (wifi_clear_armed && (uint32_t)(millis() - wifi_clear_armed_at) >= WIFI_CLEAR_ARM_MS) {   // V63cb: CLR times out
    wifi_clear_armed = false; menu_dirty = true;
  }
  if (menu_dirty) return;
  const bool on = wifiCaretOn(millis());
  if (wifi_caret_shown == (int8_t)on) return;
  if (menuOnOled() && (oled_ready || !displayHasOled())) renderOledMenuScreen();
  if (displayHasTft() && (!menuOnOled() || displayHasOled())) {
    deviceUiKeyboard::State st = {wifi_keyboard_upper != 0, wifi_keyboard_numbers != 0, wifi_keyboard_symbols != 0,
                                  wifi_password_visible != 0, wifi_keyboard_key, wifi_candidate_ssid, wifi_password_input,
                                  wifi_keyboard_lock, wifi_password_cursor, on, wifi_clear_armed};
    lcd.startWrite(); deviceUiKeyboard::drawCaret(wifiKeyboardTftBackend, st, on); lcd.endWrite();
  }
  wifi_caret_shown = (int8_t)on;
}

static void renderMenuScreen() {
  // V63dz: the 2-bit demo owns the OLED until a key is pressed; any 2-bit gameplay session ends on the first menu frame.
  if (oled2::demoActive() || oled2::probeActive()) { menu_dirty = false; menu_status_dirty = false; menu_console_dirty = false; return; }
  if (oled2::sessionActive()) oled2::sessionEnd();
  const bool oledMenu = menuOnOled();
  wifiCaretBlinkTick();
  if (oledMenu) oledMenuAnimationTick(millis());
  if (!oledMenu) {
    if (!menu_dirty) {
      if (menu_status_dirty || menu_console_dirty) renderMenuScreenTft();
      return;
    }
  } else if (!menu_dirty) return;
  menuLogSelectionHint();
  if (displayHasOled()) {
    if (oled_ready) {
      menu_dirty = false;
      renderOledMenuScreen();
      if (displayHasTft()) {
        // Dual display: each panel gets its native layout, compact OLED menu plus the full TFT menu/footer.
        menu_dirty = true;
        renderMenuScreenTft();
      }
    } else if (displayHasTft()) {
      renderMenuScreenTft();   // the OLED failed to start: keep the TFT menu instead of a blank preview
    } else {
      menu_dirty = false;
    }
    return;
  }
  if (MINESPCLONE_OLED_MENU_PREVIEW) { menu_dirty = false; renderOledMenuScreen(); return; }
  renderMenuScreenTft();
}

#include "menu_input.h"

}

static void renderFrame(float fps) {
  sweep_stats = {};
  if (displayOledOnly()) { renderOledWorld(fps); return; }
  if (cfg.play_mode == 1) renderServerStatsDisplay(fps);
  else renderLcdWorld(fps);
}


#include "device_player.h"   // gameplay input -> engineStepPhysics (V63cs: was here)


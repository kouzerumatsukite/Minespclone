#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#define SIM_UNLOCKED_RAM 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/minespclone_app.h"
#include <cassert>
#include <cstdio>

int main() {
  setDefaultConfig();
  view_selection = viewFreshSelection();
  viewApplyConfig();
  saveConfig();
  assert(view_selection.preset == VIEW_SHORT && cfg.cols_xz == 9 && cfg.max_ray_steps == 64);
  const MenuInput right = {1, 1, false};
  maView(right); maView(right); maView(right); maView(right);
  assert(view_selection.preset == VIEW_CUSTOM && view_selection.has_custom);
  assert(view_selection.custom.cols == 12 && view_selection.custom.steps == 255);
  maRnSteps(right);
  assert(view_selection.custom.steps == 256 && cfg.max_ray_steps == 255);
  maNwSize(right);
  assert(view_selection.custom.cols == 13 && cfg.cols_xz == 12);
  maEnPool(right);
  assert(view_selection.custom.pool == 24);
  maView(right); // Custom -> Tiny
  maRnSteps(right); maNwSize(right); maEnPool(right); maEnOrder(right); maClDemand(right);
  assert(view_selection.preset == VIEW_TINY && view_selection.custom.steps == 256);
  view_selection = viewFreshSelection();
  loadConfig();
  assert(view_selection.preset == VIEW_TINY && view_selection.custom.cols == 13);
  for (int i = 0; i < 5; ++i) maView(right);
  assert(view_selection.preset == VIEW_CUSTOM && view_selection.custom.pool == 24);
  assert(view_selection.custom.steps == 256 && view_selection.custom.cols == 13);
  app_state = STATE_MENU_ENGINE; menu_cursor = 0;
  maView(right); // Custom -> Tiny
  handleMenuAction(1, 0, false);
  assert(menuTftItemIdForIndex(menu_cursor) != MENU_ITEM_ENGINE_SLAB_POOL);
  app_state = STATE_MENU_CHUNK_LOADING; menu_cursor = 0;
  menuEnterPage(MENU_PAGE_CHUNK_LOADING);
  assert(!menuViewLocked(menuTftItemIdForIndex(menu_cursor)));
  // A legacy config has no extension and retains its nonstandard ray count.
  setDefaultConfig(); cfg.cols_xz = 7; cfg.max_ray_steps = 44; cfg.max_pool_slots = 28;
  EEPROM.put(0, cfg);
  for (unsigned i = 26; i < 34; ++i) EEPROM.write(sizeof(EngineConfig) + i, 0xFF);
  loadConfig();
  assert(view_selection.preset == VIEW_CUSTOM && view_selection.custom.steps == 44);
  assert(cfg.cols_xz == 7 && cfg.max_pool_slots == 28);
  maRnSteps(right); assert(view_selection.custom.steps == 64);
  saveConfig(); loadConfig(); assert(view_selection.custom.steps == 64);
  view_selection.preset = VIEW_EXTREME;
  sim_active_max_cols_xz = 16; sim_active_max_pool_slots = 1024;
  viewApplyConfig();
  assert(cfg.cols_xz == 16 && viewDeviceResolution().requested.cols == 63);
  sim_active_max_cols_xz = 12; sim_active_max_pool_slots = 252;
  viewApplyConfig();
  assert(cfg.cols_xz == 12 && view_selection.custom.steps == 64);
  g_mock_free_heap = 100;
  assert(viewDeviceResolution().insufficient);
  g_mock_free_heap = 30000;
  // A corrupt extension falls back to the legacy values.
  saveConfig();
  EEPROM.write(sizeof(EngineConfig) + 27, 0xFE);
  loadConfig();
  assert(view_selection.preset == VIEW_CUSTOM && view_selection.custom.cols == 12);
  std::puts("[VIEW] device persistence and menu OK");
}

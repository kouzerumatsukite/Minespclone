#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#define SIM_UNLOCKED_RAM 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/minespclone_app.h"
#include <cassert>
#include <cstdio>

int main() {
  sim_active_max_cols_xz = 12; // Exercise a constrained renderer capability.
  setDefaultConfig();
  view_selection = viewFreshSelection();
  viewApplyConfig();
  saveConfig();
  assert(view_selection.preset == VIEW_SHORT && cfg.cols_xz == 9 && cfg.max_ray_steps == 64);
  assert(viewRemotePoolAllowed(0) && !viewRemotePoolAllowed(24));
  const MenuInput right = {1, 1, false};
  maView(right); maView(right); maView(right); maView(right);
  assert(view_selection.preset == VIEW_CUSTOM && view_selection.has_custom);
  assert(view_selection.custom.cols == 12 && view_selection.custom.steps == 512);
  maRnSteps(right);
  assert(view_selection.custom.steps == 32 && cfg.max_ray_steps == 32);
  maNwSize(right);
  assert(view_selection.custom.cols == 13 && cfg.cols_xz == 12);
  maEnPool(right);
  assert(view_selection.custom.pool == 24 && viewRemotePoolAllowed(24));
  maView(right); // Custom -> Tiny
  maRnSteps(right); maNwSize(right); maEnPool(right); maEnOrder(right); maClDemand(right);
  assert(view_selection.preset == VIEW_TINY && view_selection.custom.steps == 32);
  view_selection = viewFreshSelection();
  loadConfig();
  assert(view_selection.preset == VIEW_TINY && view_selection.custom.cols == 13);
  for (int i = 0; i < 5; ++i) maView(right);
  assert(view_selection.preset == VIEW_CUSTOM && view_selection.custom.pool == 24);
  assert(view_selection.custom.steps == 32 && view_selection.custom.cols == 13);
  app_state = STATE_MENU_ENGINE; menu_cursor = 0;
  maView(right); // Custom -> Tiny
  handleMenuAction(1, 0, false);
  assert(menuTftItemIdForIndex(menu_cursor) != MENU_ITEM_ENGINE_SLAB_POOL &&
         menuTftItemIdForIndex(menu_cursor) != MENU_ITEM_NEW_WORLD_HORIZ_SIZE);
  app_state = STATE_MENU_CHUNK_LOADING; menu_cursor = 0;
  menuEnterPage(MENU_PAGE_CHUNK_LOADING);
  assert(!menuViewLocked(menuTftItemIdForIndex(menu_cursor)));
  // A legacy config has no extension and retains its nonstandard ray count.
  setDefaultConfig(); cfg.cols_xz = 7; cfg.max_ray_steps = 44; cfg.max_pool_slots = 28;
  EEPROM.put(0, encodeDeviceConfig(cfg));
  for (unsigned i = 26; i < 34; ++i) EEPROM.write(sizeof(DeviceConfigV1) + i, 0xFF);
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
  // Pool requests above the legacy byte survive on larger devices and downgrade safely.
  view_selection = {VIEW_CUSTOM, true, {512, 33, 1024, true, true, true}};
  saveConfig(); view_selection = viewFreshSelection(); loadConfig();
  assert(view_selection.custom.pool == 1024 && view_selection.custom.steps == 512);
  assert(viewPrepareWorld()); // Simulated 252-slot capability clamps the engine request.
  assert(world_requested_pool_slots == 252 && view_selection.custom.pool == 1024);
  // Agent 1's previous 16-bit step extension migrates without losing its value.
  setDefaultConfig(); cfg.max_ray_steps = 255; cfg.cols_xz = 9;
  EEPROM.put(0, encodeDeviceConfig(cfg));
  EEPROM.write(sizeof(DeviceConfigV1)+26, 0x71);
  EEPROM.write(sizeof(DeviceConfigV1)+27, 0);
  EEPROM.write(sizeof(DeviceConfigV1)+28, 2);
  loadConfig();
  assert(view_selection.preset == VIEW_CUSTOM && view_selection.custom.steps == 512);
  saveConfig(); loadConfig();
  assert(view_selection.custom.steps == 512);
  // Renderer state and Y-Sweep width share the original EEPROM extension.
  deviceSelectRenderer(1); saved_sweep_width = 64; deviceSelectRenderer(1);
  saveConfig(); deviceSelectRenderer(3); loadConfig();
  assert(renderer_mode == 1 && plane_width == 64);
  // A corrupt extension falls back to the legacy values.
  const uint8_t legacy_cols = cfg.cols_xz;
  saveConfig();
  EEPROM.write(sizeof(DeviceConfigV1) + 27, 0xFE);
  loadConfig();
  assert(view_selection.preset == VIEW_CUSTOM && view_selection.custom.cols == legacy_cols);
  std::puts("[VIEW] device persistence and menu OK");
}

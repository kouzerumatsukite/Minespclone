#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#define MINESPCLONE_VERSION "VTEST"
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/minespclone_app.h"
#include <cassert>

int main() {
  loadConfig();
  assert(renderer_mode == 3 && plane_width == 16 && !vertical_sweep);
  for (int oldMode : {0, 1, 0xB2, 0xB3, 0xB4}) {
    EEPROM.write(sizeof(DeviceConfigV1), oldMode);
    EEPROM.write(sizeof(DeviceConfigV1) + 2, 128);
    EEPROM.write(sizeof(DeviceConfigV1) + 3, 0xD5);
    loadConfig();
    const int expectedMode = oldMode <= 1 ? oldMode : oldMode - 0xB0;
    assert(renderer_mode == expectedMode && vertical_sweep == (expectedMode == 1));
    assert(plane_width == (expectedMode == 1 ? 128 : 16));
    app_state = STATE_MENU_RENDER;
    assert((menuRowOfItem(MENU_ITEM_RENDER_PACKET_RAYS) > 0) == (expectedMode == 1));
    if (expectedMode < 2) continue;
    assert(preparePlaneLanes(plane_width));
    assert((renderer_mode == 2 ? plane_lane_capacitySoA : plane_lane_capacityAoS) == 16);
  }
  view_selection = {VIEW_CUSTOM, true, {512, 9, 0, true, true, true}};
  viewApplyConfig();
  saveConfig();
  cfg.max_ray_steps=44;
  loadConfig();
  assert(cfg.max_ray_steps==512);
  EEPROM.write(sizeof(DeviceConfigV1)+26,0xFF);
  DeviceConfigV1 legacy=encodeDeviceConfig(cfg);
  legacy.max_ray_steps=44;
  EEPROM.put(0,legacy);
  loadConfig();
  assert(cfg.max_ray_steps==44);
  bool mine=false, place=false, stop=false, home=false;
  auto packet=[&](const char* cmd) { dispatchSerialRemotePacket(cmd, 0, false, mine, place, stop, home); };
  for (int m=0; m<5; ++m) {
    char cmd[]="R:0"; cmd[2]+=m;
    packet(cmd);
    assert(requested_renderer == m);
  }
  packet("W:64");
  assert(requested_sweep_width == 64);
  assert(!deviceSetSweepWidth(requested_sweep_width) && plane_width == 16);
  deviceSelectRenderer(1);
  assert(deviceSetSweepWidth(requested_sweep_width) && plane_width == 64);
  deviceSelectRenderer(2);
  assert(plane_width == 16 && !vertical_sweep);
  assert(deviceBenchWidthAllowed(1, 64) && !deviceBenchWidthAllowed(2, 64));
  releasePlaneLanes();
  puts("PASS fixed Plane width, legacy config migration, and serial choices");
}

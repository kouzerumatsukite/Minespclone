#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#define MINESPCLONE_VERSION "VTEST"
#include "mock/Arduino.h"
#include "../../firmware/minespclone/minespclone_app.h"
#include <cassert>

int main() {
  loadConfig();
  assert(renderer_mode == 3 && plane_width == 16 && !vertical_sweep);
  for (int oldMode : {0, 1, 0xB2, 0xB3}) {
    EEPROM.write(sizeof(DeviceConfigV1), oldMode);
    EEPROM.write(sizeof(DeviceConfigV1) + 2, 128);
    EEPROM.write(sizeof(DeviceConfigV1) + 3, 0xD5);
    loadConfig();
    assert(renderer_mode == (oldMode == 0xB2 ? 2 : 3));
    assert(plane_width == 16 && !vertical_sweep);
    assert(preparePlaneLanes(plane_width));
    assert((renderer_mode == 2 ? plane_lane_capacitySoA : plane_lane_capacityAoS) == 16);
  }
  cfg.max_ray_steps=512;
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
  packet("R:2");
  assert(requested_renderer == 2);
  packet("R:0");
  packet("R:1");
  packet("W:128");
  assert(requested_renderer == 2 && plane_width == 16);
  packet("R:3");
  assert(requested_renderer == 3);
  releasePlaneLanes();
  puts("PASS fixed Plane width, legacy config migration, and serial choices");
}

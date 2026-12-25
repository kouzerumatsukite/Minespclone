// V63gm: the USB keyboard switch end to end on the host: Others > Experimental > USB keyboard turns the host on
// (saved in EEPROM +19), a simulated keyboard+mouse is found through usbhost::service() (the driver's mock path
// answers each transaction from tests/ui/usb_fake_device.h), its keys move the menu cursor like the web
// controller, and turning it off frees everything.
// Run from tests/ui/run.sh, or:
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/usb_menu_test.cpp -o /tmp/usbmenu && /tmp/usbmenu
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include "../../firmware/minespclone/src/app/device_app.h"
#include "usb_fake_device.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static FakeDevice dev;
static bool fakeXfer(const usbls::Xfer& x, usbls::XResult& r) { r = dev.handle(x); return true; }
static void fakeReset() { dev.addr = 0; dev.configured = 0; dev.ep_toggle[1] = dev.ep_toggle[2] = 0; }
static std::string usbValue() {
  DeviceMenuItem items[8] = {}; char values[8][20] = {}; int cnt = 0; menuBuildItems(items, values, cnt);
  return values[menuRowOfItem(MENU_ITEM_EXP_USB_HOST)];
}
static void pump(uint32_t ms) { for (uint32_t i = 0; i < ms; ++i) { ++g_mock_millis; usbhost::service(); } }

int main() {
  setDefaultConfig();
  usbhost::g_usb.mock_xfer = fakeXfer; usbhost::g_usb.mock_reset = fakeReset;
  g_mock_millis = 1000;

  // 1. Off by default; the row says OFF; Select turns it on and saves 0xD1 at EEPROM +19.
  app_state = STATE_MENU_EXPERIMENTAL; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_EXP_USB_HOST);
  CHECK(!usb_host_enabled && usbhost::state() == 0 && usbValue() == "OFF");
  handleMenuAction(0, 0, true);
  CHECK(usb_host_enabled && usbhost::g_usb.active && usbhost::state() == 1 && usbValue() == "ON");
  CHECK(EEPROM.read(sizeof(DeviceConfigV1) + 19) == 0xD1);

  // 2. The simulated keyboard+mouse is reset, enumerated and polled: the row says KB+MS.
  pump(1500);
  CHECK(usbhost::state() == 4 && usbValue() == "KB+MS" && dev.addr == usbls::DEV_ADDR && dev.configured == 1);

  // 3. Its Down arrow moves the menu cursor, like the web controller's ArrowDown; Up moves it back.
  const int8_t row = menu_cursor;
  dev.kbd_q.push_back({0, 0, 0x51, 0, 0, 0, 0, 0}); pump(40);
  CHECK(usbhost::keys() == usbls::KEYBIT_DOWN);
  g_mock_millis += 200; updateMenuInput();
  CHECK(menu_cursor == row + 1);
  dev.kbd_q.push_back({0, 0, 0, 0, 0, 0, 0, 0}); pump(40); g_mock_millis += 200; updateMenuInput();
  dev.kbd_q.push_back({0, 0, 0x52, 0, 0, 0, 0, 0}); pump(40); g_mock_millis += 200; updateMenuInput();
  CHECK(menu_cursor == row);
  dev.kbd_q.push_back({0, 0, 0, 0, 0, 0, 0, 0}); pump(40); g_mock_millis += 200; updateMenuInput();
  CHECK(usbhost::keys() == 0);
  // presses and mouse motion seen in a menu are dropped (they must not fire when the game starts)
  dev.kbd_q.push_back({0, 0, 0x08, 0, 0, 0, 0, 0}); dev.mouse_q.push_back({1, 9, 9, 0}); pump(60);
  g_mock_millis += 200; updateMenuInput();
  { int32_t dx, dy; usbhost::takeMouse(dx, dy); CHECK(dx == 0 && dy == 0 && usbhost::takePresses() == 0); }
  dev.kbd_q.push_back({0, 0, 0, 0, 0, 0, 0, 0}); pump(40);

  // 4. Unplugged: the row goes back to ON (looking); plugged back: found again.
  dev.present = false; pump(400); CHECK(usbhost::state() == 1 && usbValue() == "ON");
  dev.present = true; pump(2500); CHECK(usbhost::state() == 4);

  // 5. Turned off: freed, keys read 0, 0xD0 saved; a saved "on" is picked up by loadConfig.
  menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_EXP_USB_HOST); handleMenuAction(0, 0, true);
  CHECK(!usb_host_enabled && !usbhost::g_usb.active && usbhost::g_usb.mem == nullptr && usbhost::keys() == 0 && usbValue() == "OFF");
  CHECK(EEPROM.read(sizeof(DeviceConfigV1) + 19) == 0xD0);
  EEPROM.write(sizeof(DeviceConfigV1) + 19, 0xD1); loadConfig(); CHECK(usb_host_enabled);
  EEPROM.write(sizeof(DeviceConfigV1) + 19, 0xFF); loadConfig(); CHECK(!usb_host_enabled);   // erased = off
  usb_host_enabled = false;

  printf("[USB-MENU] %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}

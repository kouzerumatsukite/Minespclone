#pragma once
// V63dz/V63ea: Experimental > OLED Special Mode (OLED-only boards). Settings and declarations used by the menu; the
// implementation is device_oled_2bit_impl.h, included after device_ui_oled.h (it needs the menu canvas).
// The menu always stays ordinary 1-bit. Grey levels (1..4 bit planes) are used only by the tuning demo and, when
// switched on, gameplay. The demo changes a working copy (`live`); "Apply settings? Yes" saves it to /oled2.cfg and
// makes it the copy gameplay uses (`saved`); "No" drops the changes.
// The SPI Async transport calls the stream producer from a Timer1 interrupt: keep it in IRAM on the device.
#if defined(ESP8266) && !defined(MINESPCLONE_HOST_MOCK) && !defined(OLED2_ISR)
#define OLED2_ISR IRAM_ATTR
#define OLED2_PAGED_ONLY 1
#endif
#include "oled_2bit_core.h"

namespace oled2 {
static bool gameplay = false;                 // grey levels in gameplay (saved with the settings)
static bool gameplay_failed = false;          // the last gameplay session could not start (retry after a toggle)
static Settings saved = settingsDefault();    // what gameplay uses; written by "Apply settings? Yes"
static Settings live = settingsDefault();     // the demo's working copy
static const char CFG_PATH[] = "/oled2.cfg";  // saved settings (removed by Reset settings)

static bool sessionActive();
static bool sessionBegin(const Settings& s, bool forDemo);
static void sessionEnd();
static void present();
static Planes drawPlanes();                   // planes to draw the next frame into
static void clearAllPlanes();
static bool demoActive();
static bool demoStart();
static void demoInput(int nav, int adj, bool select, uint16_t repeat = 0);   // repeat: 0 = key press, n = n-th auto-repeat
static void service();
static bool spiAvailable();
static bool probeActive();                    // V63ee: SPI Probe running (the SPI owns the OLED pins)
static bool probeAvailable();                 // V63fm: ESP8266 SPI header wiring only
static bool probeStart();
static void probeStop();                   // SPI transports need the OLED on the SPI header (D7/D6) and an ESP8266
static void settingsLoad();
static bool settingsSave();
static const char* transportName(uint8_t t);
static const char* transportTag(uint8_t t);

// V63ia: Grey Settings, the tuning rows as an ordinary menu page (OLED Special Mode > Grey Settings), so they can be
// changed without starting grey mode. The page walks the same row list as the demo HUD (rowVisible / rowText /
// rowAdjust in oled_2bit_core.h): a row added there shows on both, with nothing to keep in step here. Like the demo
// it edits `live`; Apply settings saves it (saved = live, /oled2.cfg), Back drops what was not applied.
// V63ia: like the demo, the page shows one list at a time: the main list (PAGE_MAIN) or plane k's page (V63hv rows).
static uint8_t menu_page = PAGE_MAIN;
static int menuRowCount() {                   // rows shown for the current settings (fewer bits hide plane rows)
  int n = 0;
  for (uint8_t r = 0; r < R_COUNT; ++r) n += rowVisible(r, live, menu_page) ? 1 : 0;
  return n;
}
static uint8_t menuRowAt(int index) {         // the index-th shown row, R_COUNT past the end
  for (uint8_t r = 0; r < R_COUNT; ++r)
    if (rowVisible(r, live, menu_page) && index-- == 0) return r;
  return R_COUNT;
}
static int menuIndexOfRow(uint8_t row) {      // where a row is in the list; -1 when it is hidden
  int i = 0;
  for (uint8_t r = 0; r < R_COUNT; ++r) {
    if (!rowVisible(r, live, menu_page)) continue;
    if (r == row) return i;
    ++i;
  }
  return -1;
}
static inline bool liveChanged() { return memcmp(&live, &saved, sizeof(Settings)) != 0; }
}  // namespace oled2

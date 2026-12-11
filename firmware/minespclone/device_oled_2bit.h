#pragma once
// V63dz/V63ea: Experimental > OLED Special Mode (OLED-only boards). Settings and declarations used by the menu; the
// implementation is device_oled_2bit_impl.h, included after device_ui_oled.h (it needs the menu canvas).
// The menu always stays ordinary 1-bit. Grey levels (1..4 bit planes) are used only by the tuning demo and, when
// switched on, gameplay. The demo changes a working copy (`live`); "Apply settings? Yes" saves it to /oled2.cfg and
// makes it the copy gameplay uses (`saved`); "No" drops the changes.
// The SPI Async transport calls the stream producer from a Timer1 interrupt: keep it in IRAM on the device.
#if defined(ESP8266) && !defined(MINESPCLONE_HOST_MOCK) && !defined(OLED2_ISR)
#define OLED2_ISR IRAM_ATTR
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
}  // namespace oled2

#pragma once
// V63dz: Experimental > OLED Special Mode (OLED-only boards). Settings and declarations used by the menu; the
// implementation is device_oled_2bit_impl.h, included after device_ui_oled.h (it needs the menu canvas).
// The menu always stays ordinary 1-bit. 2-bit is used only by the demo (gradient test) and, when switched on, gameplay.
// Settings live in RAM only: a restart goes back to normal 1-bit, so a transport that upsets the panel is undone by
// a reset.
// The SPI Async transport calls the stream producer from a Timer1 interrupt: keep it in IRAM on the device.
#if defined(ESP8266) && !defined(MINESPCLONE_HOST_MOCK) && !defined(OLED2_ISR)
#define OLED2_ISR IRAM_ATTR
#endif
#include "oled_2bit_core.h"

namespace oled2 {
enum Transport : uint8_t { T_I2C = 0, T_SPI, T_SPI_ASYNC, T_COUNT };
static bool gameplay = false;                 // 2-bit in gameplay
static bool gameplay_failed = false;          // the last gameplay session could not start (retry after a toggle)
static uint8_t transport = T_I2C;
static uint8_t spi_clock_index = 1;           // SPI_CLOCKS: phase clock; I2C bit rate = clock / 3
static const uint32_t SPI_CLOCKS[4] = {1000000UL, 2000000UL, 4000000UL, 8000000UL};
static const uint8_t CONTRAST_HI = 0xCF;      // plane H (bit 1)
static uint8_t contrast_lo = 0x68;            // plane L (bit 0), about half; tune by eye in the demo
static bool mux_sync = true;                  // SPI heads re-send 0xA8 0x3F before each plane (possible scan restart)

static bool sessionActive();
static bool sessionBegin(uint8_t t, bool forDemo);
static void present();
static OledMenuCanvas& loCanvas();
static bool demoActive();
static bool demoStart();
static void demoStop();
static void sessionEnd();
static void service();
static bool spiAvailable();
static const char* transportName(uint8_t t);                   // SPI transports need the OLED on the SPI header (D7/D6) and an ESP8266
}  // namespace oled2

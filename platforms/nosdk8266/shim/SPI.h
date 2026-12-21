#pragma once
// HSPI (SPI1) master for nosdk8266, written to match the Arduino ESP8266 core's SPIClass for the calls
// the firmware makes (the grey OLED's dual-SPI transport, device_oled_2bit_impl.h).
// V64m: was all no-op stubs, so on OLED-only boards GPIO12/13/14 never switched to HSPI and nothing was sent.
#include <stdint.h>
#include <Arduino.h>   // V64p: <> so the nonos8266 build (platforms/nonos8266/shim first on -I) gets its own Arduino.h, not nosdk8266's
#define SPI_MODE0 0x00
#define LSBFIRST  0
#define MSBFIRST  1
struct NosdkSPI {
  // SCK 14, MISO 12, MOSI 13 to their HSPI function (IOMUX function 2), as the core's pinSet(SPI_PINS_HSPI).
  void begin() {
    for (int pin = 12; pin <= 14; ++pin) nosdk_pin_function(pin, 2u);   // V64x: whole pin setup as the core's SPECIAL
    SPI1C = 0;
    setFrequency(1000000u);
    SPI1U = (1u << 27) | (1u << 0) | (1u << 6);          // SPIUMOSI | SPIUDUPLEX | SPIUSSE (as the core)
    SPI1U1 = (7u << SPILMOSI) | (7u << SPILMISO);
    SPI1C1 = 0;
  }
  void end() { pinMode(14, INPUT); pinMode(12, INPUT); pinMode(13, INPUT); }
  void setFrequency(uint32_t hz) { nosdk_spi1_clock(nosdk_spi_clk_reg(hz)); }   // V64x: + IO_MUX_CONF bit 9 as the core
  void setDataMode(uint8_t mode) {
    if (mode & 0x01u) SPI1U |= (1u << 7); else SPI1U &= ~(1u << 7);   // CPHA: SPIUSME
    if (mode & 0x10u) SPI1P |= (1u << 29); else SPI1P &= ~(1u << 29); // CPOL
  }
  void setBitOrder(uint8_t order) {
    if (order == MSBFIRST) SPI1C &= ~((1u << 26) | (1u << 25));       // SPICWBO | SPICRBO
    else SPI1C |= (1u << 26) | (1u << 25);
  }
};
static NosdkSPI SPI;

#pragma once
// HSPI (SPI1) master for nosdk8266, written to match the Arduino ESP8266 core's SPIClass for the calls
// the firmware makes (the grey OLED's dual-SPI transport, device_oled_2bit_impl.h).
// V64m: was all no-op stubs, so on OLED-only boards GPIO12/13/14 never switched to HSPI and nothing was sent.
#include <stdint.h>
#include <Arduino.h>   // VNEXT: <> so the nonos8266 build (nonos8266/shim first on -I) gets its own Arduino.h, not nosdk8266's
#define SPI_MODE0 0x00
#define LSBFIRST  0
#define MSBFIRST  1
struct NosdkSPI {
  // SCK 14, MISO 12, MOSI 13 to their HSPI function (IOMUX function 2), as the core's pinSet(SPI_PINS_HSPI).
  void begin() {
    for (int pin = 12; pin <= 14; ++pin) {
      volatile uint32_t* mux = nosdk_iomux_reg(pin);
      *mux = (*mux & ~0x1B0u) | (2u << 4);
    }
    SPI1C = 0;
    setFrequency(1000000u);
    SPI1U = (1u << 27) | (1u << 0) | (1u << 6);          // SPIUMOSI | SPIUDUPLEX | SPIUSSE (as the core)
    SPI1U1 = (7u << SPILMOSI) | (7u << SPILMISO);
    SPI1C1 = 0;
  }
  void end() { pinMode(14, INPUT); pinMode(12, INPUT); pinMode(13, INPUT); }
  void setFrequency(uint32_t hz) { SPI1CLK = nosdk_spi_clk_reg(hz); }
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

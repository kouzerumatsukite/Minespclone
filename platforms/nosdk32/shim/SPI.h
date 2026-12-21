#pragma once
#include <stdint.h>
#define SPI_MODE0 0
#define MSBFIRST  1
struct NosdkSPI {
  void begin() {}
  void end() {}
  void setFrequency(uint32_t) {}
  void setDataMode(uint8_t) {}
  void setBitOrder(uint8_t) {}
};
static NosdkSPI SPI;

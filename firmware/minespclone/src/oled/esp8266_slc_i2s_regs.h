#pragma once
// V64ab: SLC (DMA) + I2S registers for the bare-metal targets (nosdk8266, nonos8266), for the grey OLED's I2S transports.
// Names and offsets are those of the Arduino ESP8266 core's esp8266_peri.h (the Arduino build uses that header itself).
// Register layout, the I2S audio-clock enable through the ROM's i2c writer, and the SLC interrupt number (1) follow
// cnlohr/nosdk8266 (include/dmastuff.h) and the SDK's ets_sys.h.
#include <stdint.h>
// Declared under private names bound to the ROM symbols, so they cannot clash with the SDK's own prototypes (nonos8266).
extern "C" {
void oled2_isr_attach(int i, void (*func)(void*), void* arg) __asm__("ets_isr_attach");
void oled2_isr_mask(uint32_t mask) __asm__("ets_isr_mask");
void oled2_isr_unmask(uint32_t unmask) __asm__("ets_isr_unmask");
void oled2_i2c_write_mask(uint32_t block, uint32_t host_id, uint32_t reg_add, uint32_t msb, uint32_t lsb, uint32_t data) __asm__("rom_i2c_writeReg_Mask");
}
#define OLED2_REG(off) (*(volatile uint32_t*)(0x60000000u + (off)))
#define SLCC0   OLED2_REG(0xB00)
#define SLCIS   OLED2_REG(0xB08)
#define SLCIE   OLED2_REG(0xB0C)
#define SLCIC   OLED2_REG(0xB10)
#define SLCRXL  OLED2_REG(0xB24)
#define SLCTXL  OLED2_REG(0xB28)
#define SLCRXEDA OLED2_REG(0xB48)
#define SLCRXDC OLED2_REG(0xB5C)
#define SLCMM   (0x3)
#define SLCM    (12)
#define SLCRXLR (1u << 1)
#define SLCTXLR (1u << 0)
#define SLCIRXEOF (1u << 17)
#define SLCRXLS (1u << 29)
#define SLCRXLAM (0xFFFF)
#define SLCRXLA (0)
#define SLCTXLS (1u << 29)
#define SLCTXLAM (0xFFFF)
#define SLCTXLA (0)
#define SLCBRXFE (1u << 20)
#define SLCBRXEM (1u << 19)
#define SLCBRXFM (1u << 18)
#define SLCBINR (1u << 17)
#define SLCBTNR (1u << 16)
#define I2SC    OLED2_REG(0xe08)
#define I2SIE   OLED2_REG(0xe14)
#define I2SIC   OLED2_REG(0xe18)
#define I2SFC   OLED2_REG(0xe20)
#define I2SCC   OLED2_REG(0xe2C)
#define I2SBDM  (0x3F)
#define I2SBD   (22)
#define I2SCDM  (0x3F)
#define I2SCD   (16)
#define I2SBMM  (0xF)
#define I2SBM   (12)
#define I2SRMS  (1u << 11)
#define I2STMS  (1u << 10)
#define I2STXS  (1u << 8)
#define I2SMR   (1u << 7)
#define I2SRF   (1u << 6)
#define I2SRSM  (1u << 5)
#define I2STSM  (1u << 4)
#define I2STXR  (1u << 0)
#define I2SRST  (0xF)
#define I2SRXFMM (0x7)
#define I2SRXFM  (16)
#define I2STXFMM (0x7)
#define I2STXFM  (13)
#define I2SDE    (1u << 12)
#define I2SRXCMM (0x3)
#define I2SRXCM  (3)
#define I2STXCMM (0x7)
#define I2STXCM  (0)
#ifndef ETS_SLC_INUM
#define ETS_SLC_INUM 1
#endif
#ifndef ETS_SLC_INTR_ATTACH
#define ETS_SLC_INTR_ATTACH(func, arg) oled2_isr_attach(ETS_SLC_INUM, (void (*)(void*))(func), (void*)(arg))
#endif
#ifndef ETS_SLC_INTR_ENABLE
#define ETS_SLC_INTR_ENABLE()  oled2_isr_unmask(1u << ETS_SLC_INUM)
#endif
#ifndef ETS_SLC_INTR_DISABLE
#define ETS_SLC_INTR_DISABLE() oled2_isr_mask(1u << ETS_SLC_INUM)
#endif
#define I2S_CLK_ENABLE() oled2_i2c_write_mask(0x67, 4, 4, 7, 7, 1)   // i2c_bbpll, hostid 4, en_audio_clock_out bit 7:7

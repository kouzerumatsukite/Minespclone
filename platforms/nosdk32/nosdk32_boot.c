// Bare-metal classic ESP32 runtime for Minespclone offline rendering (nosdk32).
// Boots straight from call_start_cpu0() with zero FreeRTOS, zero ESP-IDF, zero Wi-Fi.
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifndef MAIN_MHZ
#define MAIN_MHZ 240
#endif
#if MAIN_MHZ != 80 && MAIN_MHZ != 160 && MAIN_MHZ != 240
#error "nosdk32: MAIN_MHZ must be 80, 160 or 240 (PLL-derived CPU clocks)"
#endif

// ---- Classic ESP32 peripheral MMIO registers ----
#define REG32(addr) (*(volatile uint32_t*)(uintptr_t)(addr))

// Watchdogs (TIMG0, TIMG1, RTC_CNTL)
#define TIMG0_WDTCONFIG0_REG    REG32(0x3FF5F048u)
#define TIMG0_WDTWPROTECT_REG   REG32(0x3FF5F064u)
#define TIMG1_WDTCONFIG0_REG    REG32(0x3FF60048u)
#define TIMG1_WDTWPROTECT_REG   REG32(0x3FF60064u)
#define RTC_CNTL_WDTCONFIG0_REG REG32(0x3FF4808Cu)
#define RTC_CNTL_WDTWPROTECT_REG REG32(0x3FF480A4u)
#define WDT_UNLOCK_KEY          0x50D83AA1u

// UART0
#define UART0_FIFO_REG          REG32(0x3FF40000u)
#define UART0_STATUS_REG        REG32(0x3FF4001Cu)

// GPIO (0..31 and 32..39)
#define GPIO_OUT_W1TS_REG       REG32(0x3FF44008u)
#define GPIO_OUT_W1TC_REG       REG32(0x3FF4400Cu)
#define GPIO_OUT1_W1TS_REG      REG32(0x3FF44014u)
#define GPIO_OUT1_W1TC_REG      REG32(0x3FF44018u)
#define GPIO_ENABLE_W1TS_REG    REG32(0x3FF44024u)
#define GPIO_ENABLE_W1TC_REG    REG32(0x3FF44028u)
#define GPIO_ENABLE1_W1TS_REG   REG32(0x3FF44030u)
#define GPIO_ENABLE1_W1TC_REG   REG32(0x3FF44034u)
#define GPIO_IN_REG             REG32(0x3FF4403Cu)
#define GPIO_IN1_REG            REG32(0x3FF44040u)
#define GPIO_FUNC_OUT_SEL_BASE  0x3FF44530u

// DPORT peripheral clock enable / reset
#define DPORT_PERIP_CLK_EN_REG  REG32(0x3FF000C0u)
#define DPORT_PERIP_RST_EN_REG  REG32(0x3FF000C4u)
#define DPORT_SPI3_CLK_EN       (1u << 16)

// VSPI (SPI3 @ 0x3FF65000)
#define SPI3_BASE               0x3FF65000u
#define SPI3_CMD_REG            REG32(SPI3_BASE + 0x00u)
#define SPI3_CTRL_REG           REG32(SPI3_BASE + 0x08u)
#define SPI3_CLOCK_REG          REG32(SPI3_BASE + 0x18u)
#define SPI3_USER_REG           REG32(SPI3_BASE + 0x1Cu)
#define SPI3_USER1_REG          REG32(SPI3_BASE + 0x20u)
#define SPI3_MOSI_DLEN_REG      REG32(SPI3_BASE + 0x28u)
#define SPI3_PIN_REG            REG32(SPI3_BASE + 0x34u)
#define SPI3_W0_ADDR            (SPI3_BASE + 0x80u)
#define SPI_USR_BIT             (1u << 18)

// Classic ESP32 GPIO matrix signal indices for VSPI (SPI3)
#define VSPICLK_OUT_IDX         63u
#define VSPID_OUT_IDX           65u
#define SIG_GPIO_OUT_IDX        256u

// ---- CPU clock (BBPLL) ----
// Register values follow ESP-IDF v4.4 components/esp_hw_support/port/esp32/rtc_clk.c
// (rtc_clk_cpu_freq_set_config / rtc_clk_bbpll_configure / rtc_clk_cpu_freq_to_pll_mhz).
#define RTC_CNTL_OPTIONS0_REG     REG32(0x3FF48000u)
#define RTC_CNTL_CLK_CONF_REG     REG32(0x3FF48070u)
#define RTC_CNTL_REG              REG32(0x3FF4807Cu)
#define RTC_CNTL_STORE4_REG       REG32(0x3FF480B0u)   /* RTC_XTAL_FREQ_REG (bootloader) */
#define RTC_CNTL_STORE5_REG       REG32(0x3FF480B4u)   /* RTC_APB_FREQ_REG */
#define DPORT_CPU_PER_CONF_REG    REG32(0x3FF0003Cu)
#define APB_CTRL_SYSCLK_CONF_REG  REG32(0x3FF66000u)
#define APB_CTRL_XTAL_TICK_CONF_REG REG32(0x3FF66004u)
#define EFUSE_BLK0_RDATA5_REG     REG32(0x3FF5A014u)

#define RTC_CNTL_BIAS_I2C_FORCE_PD  (1u << 18)
#define RTC_CNTL_BBPLL_FORCE_PD     (1u << 10)
#define RTC_CNTL_BBPLL_I2C_FORCE_PD (1u << 8)
#define RTC_CNTL_BB_I2C_FORCE_PD    (1u << 6)
#define RTC_CNTL_SOC_CLK_SEL_S      27
#define RTC_CNTL_SOC_CLK_SEL_M      (3u << RTC_CNTL_SOC_CLK_SEL_S)
#define RTC_CNTL_SOC_CLK_SEL_XTL    0u
#define RTC_CNTL_SOC_CLK_SEL_PLL    1u
#define RTC_CNTL_DIG_DBIAS_WAK_S    11
#define RTC_CNTL_DIG_DBIAS_WAK_M    (7u << RTC_CNTL_DIG_DBIAS_WAK_S)
#define RTC_CNTL_DBIAS_1V10         4u
#define RTC_CNTL_DBIAS_1V25         7u
#define APB_CTRL_PRE_DIV_CNT_M      0x3FFu

#define I2C_BBPLL                   0x66u
#define I2C_BBPLL_HOSTID            4u
#define I2C_BBPLL_IR_CAL_DELAY      0u
#define I2C_BBPLL_IR_CAL_EXT_CAP    1u
#define I2C_BBPLL_OC_LREF           2u
#define I2C_BBPLL_OC_DIV_7_0        3u
#define I2C_BBPLL_OC_ENB_FCAL       4u
#define I2C_BBPLL_OC_DCUR           5u
#define I2C_BBPLL_BBADC_DSMP        9u
#define I2C_BBPLL_OC_ENB_VCON       10u
#define I2C_BBPLL_ENDIV5            11u
#define I2C_BBPLL_BBADC_CAL_7_0     12u

#define NOSDK32_IRAM __attribute__((section(".iram1.nosdk32_clk"), noinline))

// Linker symbols & ROM functions
extern uint8_t _bss_start[], _bss_end[], _heap_start[], _heap_end[];
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

extern void setup(void);
extern void loop(void);

#ifdef __XTENSA__
extern int SPIRead(uint32_t addr, void* dst, uint32_t size);
extern int SPIWrite(uint32_t addr, const void* src, uint32_t size);
extern int SPIEraseSector(uint32_t sec);
extern void software_reset(void);
extern void rom_i2c_writeReg(uint8_t block, uint8_t host_id, uint8_t reg_add, uint8_t data);
extern void ets_update_cpu_frequency_rom(uint32_t ticks_per_us);
extern void ets_delay_us(uint32_t us);
extern int ets_printf(const char* fmt, ...);
#endif

static inline uint32_t read_ccount(void) {
#ifdef __XTENSA__
  uint32_t c;
  __asm__ volatile("rsr.ccount %0" : "=a"(c));
  return c;
#else
  static uint32_t fake_ccount = 0;
  return fake_ccount += 240u;
#endif
}

// ---- Timing (64-bit cycle accumulator over 32-bit CCOUNT) ----
// Real CPU clock in MHz. Starts at MAIN_MHZ for host builds; on the chip nosdk32_clock_init()
// sets it to what the clock registers report after the switch, so millis()/micros() stay
// correct even if the PLL switch is skipped (unknown crystal).
uint32_t nosdk_cpu_mhz = MAIN_MHZ;
static uint32_t s_last_ccount = 0;
static uint64_t s_total_cycles = 0;

uint32_t nosdk_cycles(void) {
  uint32_t now = read_ccount();
  s_total_cycles += (uint32_t)(now - s_last_ccount);
  s_last_ccount = now;
  return now;
}

uint32_t nosdk_micros(void) {
  nosdk_cycles();
  return (uint32_t)(s_total_cycles / (uint64_t)nosdk_cpu_mhz);
}

uint32_t nosdk_millis(void) {
  nosdk_cycles();
  return (uint32_t)(s_total_cycles / ((uint64_t)nosdk_cpu_mhz * 1000ULL));
}

void nosdk_delay_us(uint32_t us) {
  uint32_t start = nosdk_micros();
  while ((uint32_t)(nosdk_micros() - start) < us) {}
}

void nosdk_delay_ms(uint32_t ms) {
  while (ms--) nosdk_delay_us(1000u);
}

void nosdk_yield(void) {
  nosdk_cycles();
}

// ---- UART0 (115200 baud, polled) ----
void nosdk_uart_putc(char c) {
#ifdef __XTENSA__
  while (((UART0_STATUS_REG >> 16) & 0xFFu) >= 120u) {}
  UART0_FIFO_REG = (uint32_t)(uint8_t)c;
#else
  (void)c;
#endif
}

void nosdk_uart_write(const uint8_t* p, size_t n) {
  for (size_t i = 0; i < n; ++i) nosdk_uart_putc((char)p[i]);
}

int nosdk_uart_available(void) {
#ifdef __XTENSA__
  return (int)(UART0_STATUS_REG & 0xFFu);
#else
  return 0;
#endif
}

int nosdk_uart_read(void) {
#ifdef __XTENSA__
  if ((UART0_STATUS_REG & 0xFFu) == 0u) return -1;
  return (int)(UART0_FIFO_REG & 0xFFu);
#else
  return -1;
#endif
}

// ---- GPIO (classic ESP32 0..39) ----
void nosdk_pin_mode(int pin, int mode) {
#ifdef __XTENSA__
  if (pin < 0 || pin > 39) return;
  if (pin < 32) {
    REG32(GPIO_FUNC_OUT_SEL_BASE + (uint32_t)pin * 4u) = SIG_GPIO_OUT_IDX;
    if (mode == 1) GPIO_ENABLE_W1TS_REG = (1u << pin);
    else           GPIO_ENABLE_W1TC_REG = (1u << pin);
  } else {
    if (mode == 1 && pin <= 33) GPIO_ENABLE1_W1TS_REG = (1u << (pin - 32));
    else                        GPIO_ENABLE1_W1TC_REG = (1u << (pin - 32));
  }
#else
  (void)pin; (void)mode;
#endif
}

void nosdk_digital_write(int pin, int val) {
#ifdef __XTENSA__
  if (pin < 0 || pin > 33) return;
  if (pin < 32) {
    if (val) GPIO_OUT_W1TS_REG = (1u << pin);
    else     GPIO_OUT_W1TC_REG = (1u << pin);
  } else {
    if (val) GPIO_OUT1_W1TS_REG = (1u << (pin - 32));
    else     GPIO_OUT1_W1TC_REG = (1u << (pin - 32));
  }
#else
  (void)pin; (void)val;
#endif
}

int nosdk_digital_read(int pin) {
#ifdef __XTENSA__
  if (pin < 0 || pin > 39) return 0;
  if (pin < 32) return (int)((GPIO_IN_REG >> pin) & 1u);
  return (int)((GPIO_IN1_REG >> (pin - 32)) & 1u);
#else
  (void)pin;
  return 0;
#endif
}

// ---- Hardware VSPI (SPI3) polled master for ST7735 ----
void nosdk32_vspi_wait(void) {
#ifdef __XTENSA__
  while (SPI3_CMD_REG & SPI_USR_BIT) {}
#endif
}

void nosdk32_vspi_init(int sck, int mosi, int cs, uint32_t hz) {
#ifdef __XTENSA__
  (void)cs;
  DPORT_PERIP_CLK_EN_REG |= DPORT_SPI3_CLK_EN;
  DPORT_PERIP_RST_EN_REG &= ~DPORT_SPI3_CLK_EN;
  if (sck >= 0 && sck < 32) {
    GPIO_ENABLE_W1TS_REG = (1u << sck);
    REG32(GPIO_FUNC_OUT_SEL_BASE + (uint32_t)sck * 4u) = VSPICLK_OUT_IDX;
  }
  if (mosi >= 0 && mosi < 32) {
    GPIO_ENABLE_W1TS_REG = (1u << mosi);
    REG32(GPIO_FUNC_OUT_SEL_BASE + (uint32_t)mosi * 4u) = VSPID_OUT_IDX;
  }
  // APB = 80 MHz; compute integer clock divider
  uint32_t div = hz ? (80000000u / hz) : 2u;
  if (div < 1u) div = 1u;
  if (div > 64u) div = 64u;
  SPI3_CTRL_REG = 0;
  SPI3_PIN_REG = 0;
  if (div == 1u) {
    SPI3_CLOCK_REG = (1u << 31); // EQU_SYSCLK (80 MHz)
  } else {
    uint32_t n = div - 1u;
    uint32_t h = (div / 2u) - 1u;
    SPI3_CLOCK_REG = (n << 12) | (h << 6) | n;
  }
  SPI3_USER_REG = (1u << 27); // SPI_USR_MOSI
  SPI3_USER1_REG = 0;
#else
  (void)sck; (void)mosi; (void)cs; (void)hz;
#endif
}

void nosdk32_vspi_write_bytes(const uint8_t* data, size_t len) {
#ifdef __XTENSA__
  while (len > 0) {
    size_t chunk = len > 64u ? 64u : len;
    nosdk32_vspi_wait();
    volatile uint32_t* w = (volatile uint32_t*)(uintptr_t)SPI3_W0_ADDR;
    size_t words = (chunk + 3u) >> 2;
    for (size_t i = 0; i < words; ++i) {
      uint32_t v = 0;
      size_t off = i * 4u;
      if (off + 0u < chunk) v |= (uint32_t)data[off + 0u];
      if (off + 1u < chunk) v |= (uint32_t)data[off + 1u] << 8;
      if (off + 2u < chunk) v |= (uint32_t)data[off + 2u] << 16;
      if (off + 3u < chunk) v |= (uint32_t)data[off + 3u] << 24;
      w[i] = v;
    }
    SPI3_MOSI_DLEN_REG = (uint32_t)(chunk * 8u - 1u);
    SPI3_CMD_REG = SPI_USR_BIT;
    data += chunk;
    len -= chunk;
  }
#else
  (void)data; (void)len;
#endif
}

void nosdk32_vspi_write_byte(uint8_t b) {
  nosdk32_vspi_write_bytes(&b, 1u);
}

// ---- Flash backend (ROM SPI flash on ESP32) ----
int nosdk_flash_read(uint32_t addr, void* dst, size_t len) {
#ifdef __XTENSA__
  return SPIRead(addr, dst, (uint32_t)len);
#else
  memset(dst, 0xFF, len);
  return 0;
#endif
}

int nosdk_flash_write(uint32_t addr, const void* src, size_t len) {
#ifdef __XTENSA__
  return SPIWrite(addr, src, (uint32_t)len);
#else
  (void)addr; (void)src; (void)len;
  return 0;
#endif
}

int nosdk_flash_erase_sector(uint32_t sector) {
#ifdef __XTENSA__
  return SPIEraseSector(sector);
#else
  (void)sector;
  return 0;
#endif
}

void nosdk_restart(void) {
#ifdef __XTENSA__
  software_reset();
  for (;;) {}
#endif
}

// ---- CPU clock switch to MAIN_MHZ ----
// The 2nd-stage bootloader hands over at 80 MHz (PLL 320 MHz, CPUPERIOD_SEL_80). This runs the
// same sequence as IDF's rtc_clk_cpu_freq_set_config(): drop to XTAL, power-cycle and reset the
// BBPLL, program it for 320 MHz (80/160) or 480 MHz (240), raise the core voltage, select PLL.
// It lives in IRAM and only calls mask-ROM functions, because the flash cache clock (APB)
// changes while it runs.
#ifdef __XTENSA__
static inline void reg_set_field(volatile uint32_t* r, uint32_t mask, uint32_t shift, uint32_t v) {
  *r = (*r & ~mask) | ((v << shift) & mask);
}

static uint32_t nosdk32_xtal_mhz(void) {
  const uint32_t v = RTC_CNTL_STORE4_REG;
  if ((v & 0xFFFFu) == ((v >> 16) & 0xFFFFu) && v != 0u && v != 0xFFFFFFFFu) return v & 0xFFFFu;
  return 40u;  // bootloader did not record it: classic DevKits use 40 MHz
}

// What the clock registers say the CPU runs at now.
static uint32_t nosdk32_cpu_mhz_from_regs(void) {
  const uint32_t sel = (RTC_CNTL_CLK_CONF_REG & RTC_CNTL_SOC_CLK_SEL_M) >> RTC_CNTL_SOC_CLK_SEL_S;
  if (sel == RTC_CNTL_SOC_CLK_SEL_PLL) {
    switch (DPORT_CPU_PER_CONF_REG & 3u) {
      case 1u: return 160u;
      case 2u: return 240u;
      default: return 80u;
    }
  }
  if (sel == RTC_CNTL_SOC_CLK_SEL_XTL) {
    return nosdk32_xtal_mhz() / ((APB_CTRL_SYSCLK_CONF_REG & APB_CTRL_PRE_DIV_CNT_M) + 1u);
  }
  return 8u;  // RC_FAST / APLL: not used by the bootloader
}

static void NOSDK32_IRAM nosdk32_set_cpu_pll(uint32_t mhz, uint32_t xtal) {
  volatile uint32_t* rtc = &RTC_CNTL_REG;
  volatile uint32_t* clk = &RTC_CNTL_CLK_CONF_REG;
  const uint32_t hp_inv = (EFUSE_BLK0_RDATA5_REG >> 22) & 3u;
  const uint32_t dbias_hp = RTC_CNTL_DBIAS_1V25 - hp_inv;   // RTC_CNTL_DBIAS_HP_VOLT
  const uint32_t dbias_pll = (mhz == 240u) ? dbias_hp : RTC_CNTL_DBIAS_1V10;

  // 1. CPU/APB to XTAL (rtc_clk_cpu_freq_to_xtal(xtal, 1))
  ets_update_cpu_frequency_rom(xtal);
  APB_CTRL_SYSCLK_CONF_REG &= ~APB_CTRL_PRE_DIV_CNT_M;
  APB_CTRL_XTAL_TICK_CONF_REG = xtal - 1u;                     // 1 MHz REF_TICK
  reg_set_field(clk, RTC_CNTL_SOC_CLK_SEL_M, RTC_CNTL_SOC_CLK_SEL_S, RTC_CNTL_SOC_CLK_SEL_XTL);
  RTC_CNTL_STORE5_REG = ((xtal * 1000000u) >> 12) | (((xtal * 1000000u) >> 12) << 16);
  reg_set_field(rtc, RTC_CNTL_DIG_DBIAS_WAK_M, RTC_CNTL_DIG_DBIAS_WAK_S, RTC_CNTL_DBIAS_1V10);
  ets_delay_us(20u);                                           // > 1 slow-clock cycle

  // 2. BBPLL power cycle + reset (rtc_clk_bbpll_disable / rtc_clk_bbpll_enable)
  RTC_CNTL_OPTIONS0_REG |= RTC_CNTL_BB_I2C_FORCE_PD | RTC_CNTL_BBPLL_FORCE_PD | RTC_CNTL_BBPLL_I2C_FORCE_PD;
  RTC_CNTL_OPTIONS0_REG &= ~(RTC_CNTL_BIAS_I2C_FORCE_PD | RTC_CNTL_BB_I2C_FORCE_PD |
                             RTC_CNTL_BBPLL_FORCE_PD | RTC_CNTL_BBPLL_I2C_FORCE_PD);
  rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_IR_CAL_DELAY, 0x18);
  rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_IR_CAL_EXT_CAP, 0x20);
  rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_OC_ENB_FCAL, 0x9A);
  rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_OC_ENB_VCON, 0x00);
  rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_BBADC_CAL_7_0, 0x00);
  ets_delay_us(20u);

  // 3. BBPLL frequency (rtc_clk_bbpll_configure)
  uint32_t div_ref, div7_0, div10_8, lref, dcur, bw;
  if (mhz == 240u) {
    reg_set_field(rtc, RTC_CNTL_DIG_DBIAS_WAK_M, RTC_CNTL_DIG_DBIAS_WAK_S, dbias_hp);
    ets_delay_us(3u);
    if (xtal == 40u)      { div_ref = 0;  div7_0 = 28;  div10_8 = 0; lref = 0; dcur = 6; bw = 3; }
    else if (xtal == 26u) { div_ref = 12; div7_0 = 144; div10_8 = 4; lref = 1; dcur = 0; bw = 1; }
    else                  { div_ref = 11; div7_0 = 144; div10_8 = 4; lref = 1; dcur = 0; bw = 1; }  // 24 MHz
    rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_ENDIV5, 0xC3);
    rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_BBADC_DSMP, 0x74);
  } else {
    reg_set_field(rtc, RTC_CNTL_DIG_DBIAS_WAK_M, RTC_CNTL_DIG_DBIAS_WAK_S, RTC_CNTL_DBIAS_1V10);
    if (xtal == 40u)      { div_ref = 0;  div7_0 = 32;  div10_8 = 0; lref = 0; dcur = 6; bw = 3; }
    else if (xtal == 26u) { div_ref = 12; div7_0 = 224; div10_8 = 4; lref = 1; dcur = 0; bw = 1; }
    else                  { div_ref = 11; div7_0 = 224; div10_8 = 4; lref = 1; dcur = 0; bw = 1; }  // 24 MHz
    rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_ENDIV5, 0x43);
    rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_BBADC_DSMP, 0x84);
  }
  rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_OC_LREF, (uint8_t)((lref << 7) | (div10_8 << 4) | div_ref));
  rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_OC_DIV_7_0, (uint8_t)div7_0);
  rom_i2c_writeReg(I2C_BBPLL, I2C_BBPLL_HOSTID, I2C_BBPLL_OC_DCUR, (uint8_t)((bw << 6) | dcur));
  ets_delay_us(160u);                                          // PLL lock (DELAY_PLL_ENABLE_WITH_32K)

  // 4. CPU to PLL (rtc_clk_cpu_freq_to_pll_mhz); APB stays 80 MHz
  DPORT_CPU_PER_CONF_REG = (mhz == 240u) ? 2u : (mhz == 160u) ? 1u : 0u;
  reg_set_field(rtc, RTC_CNTL_DIG_DBIAS_WAK_M, RTC_CNTL_DIG_DBIAS_WAK_S, dbias_pll);
  reg_set_field(clk, RTC_CNTL_SOC_CLK_SEL_M, RTC_CNTL_SOC_CLK_SEL_S, RTC_CNTL_SOC_CLK_SEL_PLL);
  RTC_CNTL_STORE5_REG = (80000000u >> 12) | ((80000000u >> 12) << 16);
  ets_update_cpu_frequency_rom(mhz);
  ets_delay_us(20u);
}

static void nosdk32_clock_init(void) {
  const uint32_t xtal = nosdk32_xtal_mhz();
  if (nosdk32_cpu_mhz_from_regs() != MAIN_MHZ && (xtal == 40u || xtal == 26u || xtal == 24u)) {
    // Let the bootloader's last log lines leave the UART at the old baud clock.
    while (((UART0_STATUS_REG >> 16) & 0xFFu) != 0u) {}
    ets_delay_us(200u);
    nosdk32_set_cpu_pll(MAIN_MHZ, xtal);
  }
  nosdk_cpu_mhz = nosdk32_cpu_mhz_from_regs();
  s_last_ccount = read_ccount();
  s_total_cycles = 0;
}
#endif

// ---- Flash layout from the ESP32 partition table (0x8000) ----
// Defaults are the old fixed layout, used when the table is missing or has no usable partition.
uint32_t nosdk32_fs_base_sector = 512u;    // 0x200000
uint32_t nosdk32_fs_block_count = 504u;    // 0x200000..0x3F7FFF
uint32_t nosdk32_eeprom_sector  = 0x3FBu;  // 0x3FB000
static const char* s_layout_src = "fixed (no partition table)";

#define PART_TABLE_ADDR   0x8000u
#define PART_TABLE_MAX    95u               // 0xC00 / 32, last slot is the MD5 row
#define PART_TYPE_DATA    0x01u
#define PART_SUB_COREDUMP 0x03u
#define PART_SUB_SPIFFS   0x82u
#define PART_SUB_LITTLEFS 0x83u

#ifdef __XTENSA__
extern uint32_t g_rom_flashchip[];         // esp_rom_spiflash_chip_t: [1] = chip size in bytes
#endif

static void nosdk32_partitions_init(void) {
#ifdef __XTENSA__
  const uint32_t chip = g_rom_flashchip[1] ? g_rom_flashchip[1] : 0x400000u;
  uint32_t fs_off = 0, fs_size = 0, ee_named = 0, coredump = 0;
  for (uint32_t i = 0; i < PART_TABLE_MAX; ++i) {
    uint32_t e[8];                          // 32-byte entry, word aligned for SPIRead
    if (nosdk_flash_read(PART_TABLE_ADDR + i * 32u, e, 32u) != 0) return;
    const uint8_t* b = (const uint8_t*)e;
    if (b[0] != 0xAAu || b[1] != 0x50u) break;   // end of table (0xEBEB MD5 row or erased)
    const uint8_t type = b[2], sub = b[3];
    const uint32_t off = e[1], size = e[2];
    const char* label = (const char*)&b[12];
    if (type != PART_TYPE_DATA || (off & 0xFFFu) || off < 0x10000u || off + size > chip) continue;
    if ((sub == PART_SUB_SPIFFS || sub == PART_SUB_LITTLEFS) && fs_size == 0 && size >= 8u * 4096u) {
      fs_off = off; fs_size = size;
    } else if (memcmp(label, "eeprom", 7) == 0 && size >= 4096u && ee_named == 0) {
      ee_named = off;
    } else if (sub == PART_SUB_COREDUMP && size >= 4096u && coredump == 0) {
      coredump = off;
    }
  }
  if (fs_size == 0) return;                 // keep the fixed layout
  nosdk32_fs_base_sector = fs_off / 4096u;
  nosdk32_fs_block_count = fs_size / 4096u;
  if (ee_named) {
    nosdk32_eeprom_sector = ee_named / 4096u; s_layout_src = "partition table, EEPROM in \"eeprom\"";
  } else if (coredump) {
    nosdk32_eeprom_sector = coredump / 4096u; s_layout_src = "partition table, EEPROM in coredump";
  } else {
    nosdk32_fs_block_count -= 1u;           // last FS sector becomes the EEPROM sector
    nosdk32_eeprom_sector = nosdk32_fs_base_sector + nosdk32_fs_block_count;
    s_layout_src = "partition table, EEPROM at end of FS";
  }
#endif
}

// ---- Simple free-list heap over remaining DRAM (_heap_start.._heap_end) ----
#ifdef __XTENSA__
typedef struct heap_blk {
  uint32_t size;
  uint32_t used;
  struct heap_blk* next;
} heap_blk_t;

static heap_blk_t* s_heap_head = NULL;

static void heap_init(void) {
  uintptr_t start = ((uintptr_t)_heap_start + 7u) & ~(uintptr_t)7u;
  uintptr_t end   = (uintptr_t)_heap_end & ~(uintptr_t)7u;
  if (end <= start + sizeof(heap_blk_t) + 16u) return;
  s_heap_head = (heap_blk_t*)start;
  s_heap_head->size = (uint32_t)(end - start - sizeof(heap_blk_t));
  s_heap_head->used = 0;
  s_heap_head->next = NULL;
}

void* malloc(size_t n) {
  if (!s_heap_head) heap_init();
  n = (n + 7u) & ~(size_t)7u;
  if (n == 0) n = 8u;
  for (heap_blk_t* b = s_heap_head; b; b = b->next) {
    if (!b->used && b->size >= n) {
      if (b->size >= n + sizeof(heap_blk_t) + 16u) {
        heap_blk_t* nxt = (heap_blk_t*)((uint8_t*)(b + 1) + n);
        nxt->size = b->size - (uint32_t)n - (uint32_t)sizeof(heap_blk_t);
        nxt->used = 0;
        nxt->next = b->next;
        b->size = (uint32_t)n;
        b->next = nxt;
      }
      b->used = 1;
      return (void*)(b + 1);
    }
  }
  return NULL;
}

void free(void* p) {
  if (!p) return;
  heap_blk_t* b = ((heap_blk_t*)p) - 1;
  b->used = 0;
  for (heap_blk_t* cur = s_heap_head; cur && cur->next; ) {
    if (!cur->used && !cur->next->used) {
      cur->size += (uint32_t)sizeof(heap_blk_t) + cur->next->size;
      cur->next = cur->next->next;
    } else {
      cur = cur->next;
    }
  }
}

void* calloc(size_t nmemb, size_t sz) {
  size_t total = nmemb * sz;
  void* p = malloc(total);
  if (p) memset(p, 0, total);
  return p;
}

void* realloc(void* p, size_t n) {
  if (!p) return malloc(n);
  if (!n) { free(p); return NULL; }
  heap_blk_t* b = ((heap_blk_t*)p) - 1;
  if (b->size >= n) return p;
  void* np = malloc(n);
  if (!np) return NULL;
  memcpy(np, p, b->size);
  free(p);
  return np;
}

uint32_t nosdk_heap_total(void) {
  return (uint32_t)((uintptr_t)_heap_end - (uintptr_t)_heap_start);
}

uint32_t nosdk_free_heap(void) {
  uint32_t total = 0;
  for (heap_blk_t* b = s_heap_head; b; b = b->next) if (!b->used) total += b->size;
  return total;
}

uint32_t nosdk_max_free_block(void) {
  uint32_t best = 0;
  for (heap_blk_t* b = s_heap_head; b; b = b->next) if (!b->used && b->size > best) best = b->size;
  return best;
}

// ---- Bare-metal entry point (invoked by ESP32 ROM / 2nd-stage bootloader) ----
void call_start_cpu0(void) {
  // 0. Turn on the FPU (coprocessor 0). Neither the ROM nor the ESP-IDF 2nd-stage bootloader sets CPENABLE (ESP-IDF
  // apps enable it lazily per FreeRTOS task), so the first float instruction would raise Coprocessor0Disabled.
  // Set before anything that may use float, C++ constructors included. There are no interrupt handlers here, so
  // the FPU registers need no saving.
  __asm__ __volatile__("movi a2, 1\n\twsr a2, cpenable\n\trsync" ::: "a2", "memory");

  // 1. Disable RTC, TIMG0, and TIMG1 watchdogs
  RTC_CNTL_WDTWPROTECT_REG = WDT_UNLOCK_KEY;
  RTC_CNTL_WDTCONFIG0_REG = 0;
  RTC_CNTL_WDTWPROTECT_REG = 0;
  TIMG0_WDTWPROTECT_REG = WDT_UNLOCK_KEY;
  TIMG0_WDTCONFIG0_REG = 0;
  TIMG0_WDTWPROTECT_REG = 0;
  TIMG1_WDTWPROTECT_REG = WDT_UNLOCK_KEY;
  TIMG1_WDTCONFIG0_REG = 0;
  TIMG1_WDTWPROTECT_REG = 0;

  // 2. Zero .bss
  for (uint8_t* p = _bss_start; p < _bss_end; ++p) *p = 0;

  // 3. CPU clock to MAIN_MHZ (bootloader leaves 80 MHz); sets nosdk_cpu_mhz from the registers
  nosdk32_clock_init();

  // 4. Flash layout (LittleFS + EEPROM) from the partition table; init DRAM heap & run C++ constructors
  nosdk32_partitions_init();
  heap_init();
  for (void (**fn)(void) = __init_array_start; fn < __init_array_end; ++fn) {
    if (*fn) (*fn)();
  }

  // 5. Boot Minespclone offline loop
  const char banner[] = "\r\n[nosdk32] Minespclone bare-metal ESP32 offline boot\r\n";
  nosdk_uart_write((const uint8_t*)banner, sizeof(banner) - 1u);
  ets_printf("[nosdk32] CPU %u MHz (MAIN_MHZ %u, XTAL %u MHz)\r\n",
             (unsigned)nosdk_cpu_mhz, (unsigned)MAIN_MHZ, (unsigned)nosdk32_xtal_mhz());
  ets_printf("[nosdk32] LittleFS 0x%06x, %u blocks (%u KB); EEPROM 0x%06x; %s\r\n",
             (unsigned)(nosdk32_fs_base_sector * 4096u), (unsigned)nosdk32_fs_block_count,
             (unsigned)(nosdk32_fs_block_count * 4u), (unsigned)(nosdk32_eeprom_sector * 4096u), s_layout_src);
  setup();
  for (;;) {
    loop();
  }
}
#else
uint32_t nosdk_heap_total(void)     { return 262144u; }
uint32_t nosdk_free_heap(void)      { return 200000u; }
uint32_t nosdk_max_free_block(void) { return 180000u; }
#endif

// ---- Symbol aliases expected by Arduino.h / EEPROM.h / FS.h shims ----
int nosdk_uart_getc(void) { return nosdk_uart_read(); }
uint32_t nosdk_free_heap_bytes(void) { return nosdk_free_heap(); }
void nosdk_reboot(void) { nosdk_restart(); }
int nosdk_flash_write_sector(uint32_t sector, const void* data, size_t len) {
  if (nosdk_flash_erase_sector(sector) != 0) return -1;
  return nosdk_flash_write(sector * 4096u, data, len);
}

// ---- Newlib dynamic reent & bare-metal syscall stubs for xtensa-esp32-elf ----
#include <sys/reent.h>
#include <sys/stat.h>

static struct _reent s_nosdk32_reent = _REENT_INIT(s_nosdk32_reent);

struct _reent* __getreent(void) {
  return &s_nosdk32_reent;
}

int pthread_setcancelstate(int state, int* oldstate) {
  (void)state;
  if (oldstate) *oldstate = 0;
  return 0;
}

void* _malloc_r(struct _reent* r, size_t n) { (void)r; return malloc(n); }
void* _calloc_r(struct _reent* r, size_t c, size_t n) { (void)r; return calloc(c, n); }
void* _realloc_r(struct _reent* r, void* p, size_t n) { (void)r; return realloc(p, n); }
void  _free_r(struct _reent* r, void* p) { (void)r; free(p); }
void* _sbrk_r(struct _reent* r, ptrdiff_t incr) { (void)r; (void)incr; return (void*)-1; }

int _write_r(struct _reent* r, int fd, const void* ptr, size_t len) {
  (void)r;
  if (fd == 1 || fd == 2) {
    const uint8_t* p = (const uint8_t*)ptr;
    for (size_t i = 0; i < len; ++i) nosdk_uart_putc((char)p[i]);
    return (int)len;
  }
  return -1;
}

int _read_r(struct _reent* r, int fd, void* ptr, size_t len) {
  (void)r; (void)fd; (void)ptr; (void)len;
  return 0;
}

int _close_r(struct _reent* r, int fd) {
  (void)r; (void)fd;
  return -1;
}

off_t _lseek_r(struct _reent* r, int fd, off_t ptr, int dir) {
  (void)r; (void)fd; (void)ptr; (void)dir;
  return 0;
}

int _fstat_r(struct _reent* r, int fd, struct stat* st) {
  (void)r; (void)fd;
  if (st) {
    memset(st, 0, sizeof(*st));
    st->st_mode = S_IFCHR;
  }
  return 0;
}

int _getpid_r(struct _reent* r) {
  (void)r;
  return 1;
}

int _kill_r(struct _reent* r, int pid, int sig) {
  (void)r; (void)pid; (void)sig;
  return -1;
}

void _exit(int status) {
  (void)status;
  nosdk_restart();
  for (;;) {}
}

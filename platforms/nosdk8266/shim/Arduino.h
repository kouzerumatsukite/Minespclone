#pragma once
// Bare-metal ESP8266 Arduino-compatible shim for Minespclone on cnlohr/nosdk8266.
// Provides real ESP8266 GPIO registers, Timer0 (CCOMPARE0) for usb_host.h,
// 32-bit-aligned PROGMEM reads, UART0 Serial, ccount() millis/micros, and heap metrics.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <math.h>
#include <initializer_list>
#ifndef F_CPU
#define F_CPU ((unsigned long)(MAIN_MHZ) * 1000000UL)
#endif
// HSPI (SPI1) registers, same offsets as the Arduino core's esp8266_peri.h.
// V64m: SPI1CLK was 0x114 (that is SPI1C2), so the clock never changed and SPI1C2 got the divider bits.
#define SPI1CMD  (*(volatile uint32_t*)0x60000100u)
#define SPI1C    (*(volatile uint32_t*)0x60000108u)
#define SPI1C1   (*(volatile uint32_t*)0x6000010Cu)
#define SPI1C2   (*(volatile uint32_t*)0x60000114u)
#define SPI1CLK  (*(volatile uint32_t*)0x60000118u)
#define SPI1U    (*(volatile uint32_t*)0x6000011Cu)
#define SPI1U1   (*(volatile uint32_t*)0x60000120u)
#define SPI1P    (*(volatile uint32_t*)0x6000012Cu)
#define SPI1W0   (*(volatile uint32_t*)0x60000140u)
#define SPIBUSY  (1u << 18)
#define SPIMMOSI 0x1FFu
#define SPILMOSI 17u
#define SPILMISO 8u
#define TIM_DIV1 0
#define TIM_EDGE 0
#define TIM_LOOP 1

extern "C" {
extern uint32_t nosdk_periph_mhz;                       // APB clock: 80 MHz at MAIN_MHZ 80/160 (see nosdk_boot.c)
void nosdk_timer1_attach(void (*fn)(void));
void nosdk_timer1_detach(void);
void nosdk_timer1_enable(uint32_t divider, uint32_t int_type, uint32_t reload);
void nosdk_timer1_disable(void);
void nosdk_timer1_write(uint32_t ticks);
}
// V64m: real FRC1 Timer1 (was empty stubs, so the grey OLED's double-buffered SPI never ran).
// The firmware writes ticks of an 80 MHz timer clock; at other APB clocks they are rescaled.
static inline void timer1_attachInterrupt(void (*fn)(void)) { nosdk_timer1_attach(fn); }
static inline void timer1_detachInterrupt() { nosdk_timer1_detach(); }
static inline void timer1_enable(int div, int type, int reload) { nosdk_timer1_enable((uint32_t)div, (uint32_t)type, (uint32_t)reload); }
static inline void timer1_disable() { nosdk_timer1_disable(); }
static inline void timer1_write(uint32_t ticks) {
  nosdk_timer1_write(nosdk_periph_mhz == 80u ? ticks : (uint32_t)((uint64_t)ticks * nosdk_periph_mhz / 80u));
}

// V64m: SPI1CLK value for the APB clock / n closest to hz (n = 1 -> the "equal to system clock" bit).
// Same fields as the ESP8266 SDK: pre (13 bits) * N (2..64), CLKCNT_H = N/2 - 1, CLKCNT_L = N - 1.
static inline uint32_t nosdk_spi_clk_reg(uint32_t hz) {
  // V64v: the Arduino ESP8266 core's SPIClass::setFrequency, so the clock is the same one the core makes (the capture
  // showed SCK at 27 % duty with the old H = N/2-1, L = N-1 fields; the core's SCK is 50 %): smallest N (regN) whose
  // prescaler gives the exact (else closest not-above) frequency, regL = (regN+1)/2, regH = 0.
  const uint32_t apb = nosdk_periph_mhz * 1000000u;
  if (!hz || hz >= apb) return 0x80000000u;
  uint32_t bestReg = 0; int32_t bestFreq = 0;
  for (uint32_t calN = 1; calN <= 63u; ++calN) {
    bool exact = false;
    for (int vari = -1; vari <= 2; ++vari) {
      int32_t pre = (int32_t)(apb / (calN + 1u) / hz) - 1 + vari;
      if (pre > 8191) pre = 8191; else if (pre <= 0) pre = 0;
      const uint32_t reg = ((uint32_t)pre << 18) | (calN << 12) | (((calN + 1u) / 2u) & 0x3Fu);   // regH = 0
      const int32_t f = (int32_t)(apb / (((uint32_t)pre + 1u) * (calN + 1u)));
      if (f == (int32_t)hz) { bestReg = reg; exact = true; break; }
      if (f < (int32_t)hz && (int32_t)hz - f < (int32_t)hz - bestFreq) { bestFreq = f; bestReg = reg; }
    }
    if (exact) break;
  }
  return bestReg ? bestReg : 0x7FFFF020u;               // nothing at or below hz: the core's slowest clock
}

#ifndef ESP8266
#define ESP8266 1
#endif
#ifndef ARDUINO_ARCH_ESP8266
#define ARDUINO_ARCH_ESP8266 1
#endif
#ifndef MINESPCLONE_NOSDK8266
#define MINESPCLONE_NOSDK8266 1
#endif

// ---- Flash / IRAM section attributes -------------------------------------------------------
#define _NOSDK_STR2(x) #x
#define _NOSDK_STR(x)  _NOSDK_STR2(x)
#define PROGMEM           __attribute__((section(".irom.text." _NOSDK_STR(__COUNTER__))))
#define IRAM_ATTR         __attribute__((section(".iram.text." _NOSDK_STR(__COUNTER__))))
#define ICACHE_RAM_ATTR   __attribute__((section(".iram.text." _NOSDK_STR(__COUNTER__))))
#define ICACHE_FLASH_ATTR __attribute__((section(".irom.text." _NOSDK_STR(__COUNTER__))))
#define PSTR(s) (__extension__({static const char __c[] PROGMEM = (s); &__c[0];}))

class __FlashStringHelper;
#define F(s) (reinterpret_cast<const __FlashStringHelper*>(PSTR(s)))
typedef const char* PGM_P;

// ESP8266 flash only permits 32-bit aligned loads; read one aligned word and shift.
static inline __attribute__((always_inline)) uint8_t pgm_read_byte(const void* addr) {
  const uintptr_t p = (uintptr_t)addr;
  const uint32_t w = *(const volatile uint32_t*)(p & ~(uintptr_t)3u);
  return (uint8_t)(w >> ((p & 3u) * 8u));
}
static inline __attribute__((always_inline)) uint16_t pgm_read_word(const void* addr) {
  const uint8_t* p = (const uint8_t*)addr;
  return (uint16_t)((uint16_t)pgm_read_byte(p) | ((uint16_t)pgm_read_byte(p + 1) << 8));
}
static inline __attribute__((always_inline)) uint32_t pgm_read_dword(const void* addr) {
  const uintptr_t p = (uintptr_t)addr;
  if (__builtin_expect((p & 3u) == 0u, 1)) return *(const volatile uint32_t*)p;
  const uint8_t* b = (const uint8_t*)addr;
  return (uint32_t)pgm_read_byte(b)
       | ((uint32_t)pgm_read_byte(b + 1) << 8)
       | ((uint32_t)pgm_read_byte(b + 2) << 16)
       | ((uint32_t)pgm_read_byte(b + 3) << 24);
}
static inline const void* pgm_read_ptr(const void* addr) {
  return (const void*)(uintptr_t)pgm_read_dword(addr);
}
static inline void* memcpy_P(void* dst, const void* src, size_t n) {
  uint8_t* d = (uint8_t*)dst;
  const uint8_t* s = (const uint8_t*)src;
  for (size_t i = 0; i < n; ++i) d[i] = pgm_read_byte(s + i);
  return dst;
}
static inline size_t strlen_P(const char* s) {
  size_t n = 0;
  while (pgm_read_byte(s + n) != 0) ++n;
  return n;
}
static inline char* strcpy_P(char* dst, const char* src) {
  size_t i = 0;
  for (;;) { char c = (char)pgm_read_byte(src + i); dst[i] = c; if (!c) break; ++i; }
  return dst;
}
static inline char* strncpy_P(char* dst, const char* src, size_t n) {
  size_t i = 0;
  for (; i < n; ++i) { char c = (char)pgm_read_byte(src + i); dst[i] = c; if (!c) break; }
  for (; i < n; ++i) dst[i] = '\0';
  return dst;
}
static inline int strcmp_P(const char* a, const char* b) {
  for (size_t i = 0;; ++i) {
    uint8_t ca = (uint8_t)a[i], cb = pgm_read_byte(b + i);
    if (ca != cb || ca == 0) return (int)ca - (int)cb;
  }
}
static inline int vsnprintf_P(char* buf, size_t n, const char* fmt_p, va_list ap) {
  char fmt[192];
  strncpy_P(fmt, fmt_p, sizeof(fmt) - 1);
  fmt[sizeof(fmt) - 1] = '\0';
  return vsnprintf(buf, n, fmt, ap);
}
static inline int snprintf_P(char* buf, size_t n, const char* fmt_p, ...) {
  va_list ap; va_start(ap, fmt_p);
  int r = vsnprintf_P(buf, n, fmt_p, ap);
  va_end(ap);
  return r;
}

// ---- Arduino utility macros ----------------------------------------------------------------
#define DEC 10
#define HEX 16
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
#define bit(b) (1UL << (b))
#define _BV(b) (1UL << (b))
#define lowByte(w) ((uint8_t)((w) & 0xff))
#define highByte(w) ((uint8_t)((w) >> 8))
#define bitRead(value, b) (((value) >> (b)) & 0x01)
#define bitSet(value, b) ((value) |= (1UL << (b)))
#define bitClear(value, b) ((value) &= ~(1UL << (b)))
#define bitWrite(value, b, v) ((v) ? bitSet(value, b) : bitClear(value, b))
#ifndef constrain
#define constrain(a, lo, hi) ((a) < (lo) ? (lo) : ((a) > (hi) ? (hi) : (a)))
#endif

// ---- ESP8266 GPIO & Timer0 hardware registers (used directly by usb_host.h) ----------------
#define GPO   (*(volatile uint32_t*)0x60000300u)
#define GPOS  (*(volatile uint32_t*)0x60000304u)
#define GPOC  (*(volatile uint32_t*)0x60000308u)
#define GPE   (*(volatile uint32_t*)0x6000030Cu)
#define GPES  (*(volatile uint32_t*)0x60000310u)
#define GPEC  (*(volatile uint32_t*)0x60000314u)
#define GPI   (*(volatile uint32_t*)0x60000318u)
#define GP16O (*(volatile uint32_t*)0x60000768u)
#define GP16E (*(volatile uint32_t*)0x60000774u)
#define GP16I (*(volatile uint32_t*)0x6000078Cu)
#define GP16C (*(volatile uint32_t*)0x60000790u)
#define GP16P (*(volatile uint32_t*)0x600007A0u)

extern "C" {
extern uint32_t nosdk_cpu_mhz;
void     nosdk_uart_putc(char c);
void     nosdk_uart_pump(void);   // V64ap: move buffered TX bytes into the UART FIFO, never waits
void     nosdk_uart_flush(void);  // V64ap: wait until every buffered TX byte is in the FIFO
int      nosdk_uart_available(void);
int      nosdk_uart_getc(void);
void     nosdk_timer0_init(void);
void     nosdk_timer0_attach(void (*fn)(void));
void     nosdk_timer0_detach(void);
uint32_t nosdk_free_heap_bytes(void);
void     nosdk_reboot(void);
int      nosdk_flash_read(uint32_t addr, void* dst, uint32_t size);
int      nosdk_flash_write_sector(uint32_t sector, const void* src, uint32_t size);
int      nosdk_flash_write(uint32_t addr, const void* src, uint32_t size);
int      nosdk_flash_erase_sector(uint32_t sector);
}

static inline void noInterrupts() { __asm__ __volatile__("rsil a2, 15" ::: "a2", "memory"); }
static inline void interrupts()   { __asm__ __volatile__("rsil a2, 0"  ::: "a2", "memory"); }
static inline void timer0_isr_init()                 { nosdk_timer0_init(); }
static inline void timer0_attachInterrupt(void (*fn)(void)) { nosdk_timer0_attach(fn); }
static inline void timer0_detachInterrupt()          { nosdk_timer0_detach(); }
static inline void IRAM_ATTR timer0_write(uint32_t v) { __asm__ __volatile__("wsr %0, ccompare0; esync" :: "a"(v)); }

static inline uint32_t IRAM_ATTR nosdk_ccount() {
  uint32_t c; __asm__ __volatile__("rsr %0, ccount" : "=a"(c)); return c;
}

static uint32_t g_nosdk_last_cc = 0;
static uint64_t g_nosdk_total_cc = 0;

static inline uint64_t nosdk_cycles64() {
  const uint32_t now = nosdk_ccount();
  g_nosdk_total_cc += (uint32_t)(now - g_nosdk_last_cc);
  g_nosdk_last_cc = now;
  return g_nosdk_total_cc;
}
static inline uint32_t micros() { return (uint32_t)(nosdk_cycles64() / nosdk_cpu_mhz); }
static inline uint32_t millis() { return (uint32_t)(nosdk_cycles64() / (nosdk_cpu_mhz * 1000u)); }
static inline void delayMicroseconds(uint32_t us) {
  const uint32_t start = nosdk_ccount();
  const uint32_t wait = us * nosdk_cpu_mhz;
  while ((uint32_t)(nosdk_ccount() - start) < wait) {}
}
static inline void delay(uint32_t ms) {
  while (ms--) delayMicroseconds(1000u);
}
static inline void yield() { nosdk_uart_pump(); }
static inline void optimistic_yield(uint32_t) { nosdk_uart_pump(); }

// IOMUX register offset for GPIO 0..15 (ESP8266 TRM)
static inline volatile uint32_t* nosdk_iomux_reg(int pin) {
  static const uint8_t off[16] = {
    0x34, 0x18, 0x38, 0x14, 0x3C, 0x40, 0x1C, 0x20,
    0x24, 0x28, 0x2C, 0x30, 0x04, 0x08, 0x0C, 0x10
  };
  return (volatile uint32_t*)(0x60000800u + off[pin & 15]);
}

// V64x: pinMode(pin, SPECIAL) of the Arduino ESP8266 core (core_esp8266_wiring_digital.cpp) for an IOMUX function:
// GPC(pin) keeps only its interrupt-type bits (clears the open-drain pad driver), the GPIO output enable is cleared,
// and the IOMUX register is written whole, so pull-up, pull-down (bit 6) and the sleep bits are all off. Before this the
// bare-metal builds only swapped the function bits, so whatever the bit-banged I2C or the boot ROM left on GPIO12..14
// stayed on, and SCK on the analyzer looked weak.
static inline void nosdk_pin_function(int pin, uint32_t func) {
  volatile uint32_t* gpc = (volatile uint32_t*)(0x60000328u + 4u * (uint32_t)(pin & 15));
  *gpc &= (0xFu << 7);
  GPEC = (1u << pin);
  *nosdk_iomux_reg(pin) = ((func & 3u) << 4) | ((func & 4u) << 6);
}
// SPI1 clock = system clock (IO_MUX_CONF bit 9), as SPIClass::setClockDivider: on only for 0x80000000, else off.
static inline void nosdk_spi1_clock(uint32_t reg) {
  volatile uint32_t* conf = (volatile uint32_t*)0x60000800u;
  if (reg == 0x80000000u) *conf |= (1u << 9); else *conf &= ~(1u << 9);
  SPI1CLK = reg;
}

static inline void pinMode(int pin, int mode) {
  if (pin == 16) {
    GP16P = 1u;   // VNEXT: pad function GPIO (0 = XPD_DCDC, the deep-sleep wake output); these two values were swapped
    GP16C = 0u;
    if (mode == OUTPUT) GP16E |= 1u; else GP16E &= ~1u;
    return;
  }
  if (pin < 0 || pin > 15) return;
  volatile uint32_t* mux = nosdk_iomux_reg(pin);
  uint32_t func = (pin == 0 || pin == 2 || pin == 4 || pin == 5) ? 0u : 3u;
  uint32_t v = (*mux & ~0x1B0u) | ((func & 3u) << 4) | ((func & 4u) << 6);
  if (mode == INPUT_PULLUP) v |= (1u << 7);
  *mux = v;
  if (mode == OUTPUT) GPES = (1u << pin);
  else GPEC = (1u << pin);
}

static inline void digitalWrite(int pin, int val) {
  if (pin == 16) { if (val) GP16O |= 1u; else GP16O &= ~1u; return; }
  if (pin < 0 || pin > 15) return;
  if (val) GPOS = (1u << pin); else GPOC = (1u << pin);
}

static inline int digitalRead(int pin) {
  if (pin == 16) return (int)(GP16I & 1u);
  if (pin < 0 || pin > 15) return 0;
  return (int)((GPI >> pin) & 1u);
}

// ---- Lightweight String (no libstdc++) -----------------------------------------------------
class String {
  char* buf_ = nullptr;
  size_t len_ = 0;
  size_t cap_ = 0;
  void ensure(size_t need) {
    if (need <= cap_) return;
    size_t nc = cap_ ? cap_ * 2 : 24;
    while (nc < need) nc *= 2;
    char* nb = (char*)realloc(buf_, nc);
    if (!nb) return;
    buf_ = nb; cap_ = nc;
  }
  void assign(const char* s, size_t n) {
    ensure(n + 1);
    if (!buf_) { len_ = 0; return; }
    if (n) memcpy(buf_, s, n);
    buf_[n] = '\0'; len_ = n;
  }
public:
  String() = default;
  String(const char* c) { if (c) assign(c, strlen(c)); }
  String(char c) { assign(&c, 1); }
  String(int v) { char t[16]; snprintf(t, sizeof(t), "%d", v); assign(t, strlen(t)); }
  String(unsigned v) { char t[16]; snprintf(t, sizeof(t), "%u", v); assign(t, strlen(t)); }
  String(long v) { char t[24]; snprintf(t, sizeof(t), "%ld", v); assign(t, strlen(t)); }
  String(unsigned long v) { char t[24]; snprintf(t, sizeof(t), "%lu", v); assign(t, strlen(t)); }
  String(const __FlashStringHelper* f) {
    if (!f) return;
    const char* p = (const char*)f;
    size_t n = strlen_P(p);
    ensure(n + 1);
    if (!buf_) return;
    memcpy_P(buf_, p, n + 1); len_ = n;
  }
  String(const String& o) { if (o.len_) assign(o.buf_, o.len_); }
  String(String&& o) noexcept : buf_(o.buf_), len_(o.len_), cap_(o.cap_) { o.buf_ = nullptr; o.len_ = o.cap_ = 0; }
  ~String() { free(buf_); }
  String& operator=(const String& o) { if (this != &o) assign(o.c_str(), o.len_); return *this; }
  String& operator=(String&& o) noexcept {
    if (this != &o) { free(buf_); buf_ = o.buf_; len_ = o.len_; cap_ = o.cap_; o.buf_ = nullptr; o.len_ = o.cap_ = 0; }
    return *this;
  }
  const char* c_str() const { return buf_ ? buf_ : ""; }
  size_t length() const { return len_; }
  char operator[](size_t i) const { return i < len_ ? buf_[i] : '\0'; }
  String& operator+=(const char* o) {
    if (!o) return *this;
    size_t n = strlen(o);
    ensure(len_ + n + 1);
    if (!buf_) return *this;
    memcpy(buf_ + len_, o, n + 1); len_ += n;
    return *this;
  }
  String& operator+=(const String& o) { return (*this) += o.c_str(); }
  String& operator+=(char c) { char t[2] = {c, 0}; return (*this) += t; }
  String operator+(const String& o) const { String r(*this); r += o; return r; }
  String operator+(const char* o) const { String r(*this); r += o; return r; }
  bool operator==(const String& o) const { return strcmp(c_str(), o.c_str()) == 0; }
  bool operator==(const char* o) const { return strcmp(c_str(), o ? o : "") == 0; }
  bool operator!=(const String& o) const { return !(*this == o); }
  bool operator!=(const char* o) const { return !(*this == o); }
  operator const char*() const { return c_str(); }
  bool equals(const char* o) const { return *this == o; }
  bool startsWith(const char* p) const { return p && strncmp(c_str(), p, strlen(p)) == 0; }
  bool endsWith(const char* p) const {
    if (!p) return false;
    size_t n = strlen(p);
    return len_ >= n && strcmp(c_str() + len_ - n, p) == 0;
  }
  int indexOf(char c) const { const char* p = strchr(c_str(), c); return p ? (int)(p - c_str()) : -1; }
  int lastIndexOf(char c) const { const char* p = strrchr(c_str(), c); return p ? (int)(p - c_str()) : -1; }
  String substring(size_t a) const { return a < len_ ? String(c_str() + a) : String(); }
  String substring(size_t a, size_t b) const {
    if (a >= len_ || b <= a) return String();
    if (b > len_) b = len_;
    String r; r.assign(c_str() + a, b - a); return r;
  }
  void remove(size_t i) { if (i < len_ && buf_) { buf_[i] = '\0'; len_ = i; } }
  void remove(size_t i, size_t n) {
    if (i >= len_ || !buf_) return;
    if (i + n >= len_) { buf_[i] = '\0'; len_ = i; return; }
    memmove(buf_ + i, buf_ + i + n, len_ - i - n + 1); len_ -= n;
  }
  void trim() {
    if (!buf_ || !len_) return;
    size_t a = 0; while (a < len_ && isspace((unsigned char)buf_[a])) ++a;
    size_t b = len_; while (b > a && isspace((unsigned char)buf_[b - 1])) --b;
    if (a) memmove(buf_, buf_ + a, b - a);
    buf_[b - a] = '\0'; len_ = b - a;
  }
  void toLowerCase() { for (size_t i = 0; i < len_; ++i) buf_[i] = (char)tolower((unsigned char)buf_[i]); }
  long toInt() const { return atol(c_str()); }
  bool reserve(size_t n) { ensure(n + 1); return buf_ != nullptr; }
};
static inline String operator+(const char* a, const String& b) { String r(a); r += b; return r; }

// ---- Stream / HardwareSerial (UART0) -------------------------------------------------------
class Print {
public:
  virtual ~Print() = default;
  virtual size_t write(uint8_t c) { nosdk_uart_putc((char)c); return 1; }
  virtual size_t write(const uint8_t* p, size_t n) {
    for (size_t i = 0; i < n; ++i) write(p[i]);
    return n;
  }
  size_t print(const char* s) { return s ? write((const uint8_t*)s, strlen(s)) : 0; }
  size_t print(char c) { return write((uint8_t)c); }
  size_t print(int v, int base = 10) { char b[16]; snprintf(b, sizeof(b), base == 16 ? "%x" : "%d", v); return print(b); }
  size_t print(unsigned v, int base = 10) { char b[16]; snprintf(b, sizeof(b), base == 16 ? "%x" : "%u", v); return print(b); }
  size_t print(long v, int base = 10) { char b[24]; snprintf(b, sizeof(b), base == 16 ? "%lx" : "%ld", v); return print(b); }
  size_t print(unsigned long v, int base = 10) { char b[24]; snprintf(b, sizeof(b), base == 16 ? "%lx" : "%lu", v); return print(b); }
  size_t print(const String& s) { return print(s.c_str()); }
  size_t print(const __FlashStringHelper* f) {
    if (!f) return 0;
    const char* p = (const char*)f;
    size_t n = 0;
    while (uint8_t c = pgm_read_byte(p + n)) { write(c); ++n; }
    return n;
  }
  size_t println() { return print("\r\n"); }
  template <typename T> size_t println(T v) { size_t n = print(v); return n + println(); }
  size_t printf(const char* fmt, ...) {
    char b[256];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    return n > 0 ? write((const uint8_t*)b, (size_t)(n < (int)sizeof(b) ? n : (int)sizeof(b) - 1)) : 0;
  }
  size_t printf_P(const char* fmt_p, ...) {
    char b[256];
    va_list ap; va_start(ap, fmt_p);
    int n = vsnprintf_P(b, sizeof(b), fmt_p, ap);
    va_end(ap);
    return n > 0 ? write((const uint8_t*)b, (size_t)(n < (int)sizeof(b) ? n : (int)sizeof(b) - 1)) : 0;
  }
};

class Stream : public Print {
public:
  virtual int available() { return 0; }
  virtual int read() { return -1; }
  virtual int peek() { return -1; }
  virtual void flush() {}
};

struct NosdkSerial : public Stream {
  void begin(unsigned long) {}
  int available() override { return nosdk_uart_available(); }
  int read() override { return nosdk_uart_getc(); }
  void flush() override { nosdk_uart_flush(); }
  String readStringUntil(char term) {
    String out;
    const uint32_t start = millis();
    while (millis() - start < 20u) {
      int c = read();
      if (c < 0) continue;
      if ((char)c == term) break;
      out += (char)c;
    }
    return out;
  }
};
static NosdkSerial Serial;

// ---- ESP class (real free heap, real MHz, real reboot) -------------------------------------
struct NosdkESP {
  uint32_t getFreeHeap() const { return nosdk_free_heap_bytes(); }
  uint32_t getMaxFreeBlockSize() const { return nosdk_free_heap_bytes(); }
  uint32_t getFreeContStack() const { return 4096u; }
  void     resetFreeContStack() const {}
  uint32_t getCpuFreqMHz() const { return nosdk_cpu_mhz; }
  uint32_t getCycleCount() const { return nosdk_ccount(); }
  uint32_t getFlashChipRealSize() const { return 4u * 1024u * 1024u; }
  uint32_t getFlashChipSize() const { return 4u * 1024u * 1024u; }
  // V64ap: the clock the boot code set (FLASH_MHZ: 80 = APB/1, 40 = APB/2, lower = left at the ROM's APB/4), not a fixed 40.
  uint32_t getFlashChipSpeed() const {
#if defined(FLASH_MHZ) && FLASH_MHZ >= 80
    return 80000000u;
#elif defined(FLASH_MHZ) && FLASH_MHZ >= 40
    return 40000000u;
#else
    return 20000000u;
#endif
  }
  uint32_t getSketchSize() const { return 0u; }
  uint32_t getFreeSketchSpace() const { return 0u; }
  uint32_t getChipId() const { return 0x8266u; }
  uint8_t  getHeapFragmentation() const { return 0u; }
  String   getResetReason() const { return String("nosdk8266"); }
  String   getResetInfo() const { return String("nosdk8266 bare-metal"); }
  bool     rtcUserMemoryRead(uint32_t offset, uint32_t* data, size_t size) const {
    if (!data || offset >= 128u || offset * 4u + size > 512u) return false;
    volatile uint32_t* rtc = (volatile uint32_t*)0x60001200u;
    size_t words = (size + 3u) / 4u;
    for (size_t i = 0; i < words; ++i) data[i] = rtc[offset + i];
    return true;
  }
  bool     rtcUserMemoryWrite(uint32_t offset, uint32_t* data, size_t size) const {
    if (!data || offset >= 128u || offset * 4u + size > 512u) return false;
    volatile uint32_t* rtc = (volatile uint32_t*)0x60001200u;
    size_t words = (size + 3u) / 4u;
    for (size_t i = 0; i < words; ++i) rtc[offset + i] = data[i];
    return true;
  }
  String   getCoreVersion() const { return String("nosdk8266"); }
  void     wdtFeed() const {}
  void     restart() const { nosdk_reboot(); }
};
static NosdkESP ESP;

static inline uint32_t random(uint32_t hi) { return hi ? ((uint32_t)rand() % hi) : 0u; }
static inline uint32_t random(uint32_t lo, uint32_t hi) { return lo + random(hi > lo ? hi - lo : 0u); }
static inline void randomSeed(uint32_t s) { srand(s); }

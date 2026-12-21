#pragma once
// Bare-metal ESP32 (nosdk32) Arduino compatibility shim for offline Minespclone rendering.
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <initializer_list>

#ifndef MAIN_MHZ
#define MAIN_MHZ 240
#endif
#define F_CPU ((unsigned long)(MAIN_MHZ) * 1000000UL)

#ifndef ESP32
#define ESP32 1
#endif
#ifndef ARDUINO_ARCH_ESP32
#define ARDUINO_ARCH_ESP32 1
#endif
#ifndef MINESPCLONE_NOSDK
#define MINESPCLONE_NOSDK 1
#endif
#ifndef MINESPCLONE_NOSDK32
#define MINESPCLONE_NOSDK32 1
#endif

// On classic ESP32, flash DROM (0x3F400000) is directly byte-addressable via cache,
// so PROGMEM / pgm_read_* are plain loads with zero alignment traps.
#define PROGMEM
#define IRAM_ATTR         __attribute__((section(".iram0.text")))
#define ICACHE_RAM_ATTR   IRAM_ATTR
#define ICACHE_FLASH_ATTR
#define PSTR(s) (s)

class __FlashStringHelper;
#define F(s) (reinterpret_cast<const __FlashStringHelper*>(s))
typedef const char* PGM_P;

static inline uint8_t  pgm_read_byte(const void* addr)  { return *(const uint8_t*)addr; }
static inline uint16_t pgm_read_word(const void* addr)  { uint16_t v; memcpy(&v, addr, 2); return v; }
static inline uint32_t pgm_read_dword(const void* addr) { uint32_t v; memcpy(&v, addr, 4); return v; }
static inline const void* pgm_read_ptr(const void* addr){ const void* v; memcpy(&v, addr, sizeof(v)); return v; }
static inline void*  memcpy_P(void* d, const void* s, size_t n) { return memcpy(d, s, n); }
static inline size_t strlen_P(const char* s) { return strlen(s); }
static inline char*  strcpy_P(char* d, const char* s) { return strcpy(d, s); }
static inline char*  strncpy_P(char* d, const char* s, size_t n) { return strncpy(d, s, n); }
static inline int    strcmp_P(const char* a, const char* b) { return strcmp(a, b); }
static inline int    vsnprintf_P(char* b, size_t n, const char* fmt, va_list ap) { return vsnprintf(b, n, fmt, ap); }
static inline int    snprintf_P(char* b, size_t n, const char* fmt, ...) {
  va_list ap; va_start(ap, fmt); int r = vsnprintf(b, n, fmt, ap); va_end(ap); return r;
}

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
#define constrain(a, lo, hi) ((a) < (lo) ? (lo) : ((a) > (hi) ? (hi) : (a)))

// Minimal FreeRTOS / heap_caps stubs for single-core bare-metal ESP32
typedef void* TaskHandle_t;
typedef uint32_t TickType_t;
typedef int BaseType_t;
#define portMAX_DELAY 0xFFFFFFFFu
#define portTICK_PERIOD_MS 1u
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define pdPASS 1
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) ((void)(m))
#define portEXIT_CRITICAL(m)  ((void)(m))
#define MALLOC_CAP_DMA (1u << 3)
static inline void* heap_caps_malloc(size_t n, uint32_t) { return malloc(n); }
static inline void  heap_caps_free(void* p) { free(p); }
static inline uint32_t uxTaskGetStackHighWaterMark(TaskHandle_t) { return 4096u; }
static inline void vTaskDelay(TickType_t) {}
static inline void vTaskDelete(TaskHandle_t) {}
static inline BaseType_t xTaskCreatePinnedToCore(void (*)(void*), const char*, uint32_t, void*, uint32_t, TaskHandle_t*, BaseType_t) { return 0; }

extern "C" {
void nosdk_pin_mode(int pin, int mode);
void nosdk_digital_write(int pin, int val);
int  nosdk_digital_read(int pin);
uint32_t nosdk_cycles(void);
uint32_t nosdk_heap_total(void);
uint32_t nosdk_max_free_block(void);

extern uint32_t nosdk_cpu_mhz;
void     nosdk_uart_putc(char c);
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
// Flash layout chosen at boot from the ESP32 partition table at 0x8000 (nosdk32_boot.c).
extern uint32_t nosdk32_fs_base_sector;
extern uint32_t nosdk32_fs_block_count;
extern uint32_t nosdk32_eeprom_sector;
}

static inline void noInterrupts() { __asm__ __volatile__("rsil a2, 15" ::: "a2", "memory"); }
static inline void interrupts()   { __asm__ __volatile__("rsil a2, 0"  ::: "a2", "memory"); }
static inline void timer0_isr_init()                 { nosdk_timer0_init(); }
static inline void timer0_attachInterrupt(void (*fn)(void)) { nosdk_timer0_attach(fn); }
static inline void timer0_detachInterrupt()          { nosdk_timer0_detach(); }
static inline void IRAM_ATTR timer0_write(uint32_t v) {
#ifdef __XTENSA__
  __asm__ __volatile__("wsr %0, ccompare0; esync" :: "a"(v));
#else
  (void)v;
#endif
}

static inline uint32_t IRAM_ATTR nosdk_ccount() {
  uint32_t c;
#ifdef __XTENSA__
  __asm__ __volatile__("rsr %0, ccount" : "=a"(c));
#else
  c = nosdk_cycles();
#endif
  return c;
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
static inline void yield() {}
static inline void optimistic_yield(uint32_t) {}

// IOMUX register offset for GPIO 0..15 (ESP8266 TRM)
static inline void pinMode(int pin, int mode) { nosdk_pin_mode(pin, mode); }
static inline void digitalWrite(int pin, int val) { nosdk_digital_write(pin, val); }
static inline int  digitalRead(int pin) { return nosdk_digital_read(pin); }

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
  void flush() override {}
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
  uint32_t getHeapSize() const { return nosdk_heap_total(); }
  uint32_t getMaxAllocHeap() const { return nosdk_max_free_block(); }

  uint32_t getFlashChipSpeed() const { return 40000000u; }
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

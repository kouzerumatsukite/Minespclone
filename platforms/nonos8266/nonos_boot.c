// Minimal ESP8266_NONOS_SDK boot, unified coalescing heap allocator, UART0, Timer0 ISR,
// and Wi-Fi-safe SPI flash hooks for Minespclone (nonos8266 target).
//
// Links directly against Espressif's NONOSDK22x_190703 + liblwip2-536 (v2 Lower Memory)
// without Arduino core.a, LovyanGFX, ESPAsyncWebServer, ESPAsyncTCP, mDNS, or DNSServer.
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>

#include "c_types.h"
#include "ets_sys.h"
#include "osapi.h"
#include "spi_flash.h"
#include "user_interface.h"

#ifndef ICACHE_RODATA_ATTR  // not defined by the SDK headers in esp8266 core 3.1.x
#define ICACHE_RODATA_ATTR __attribute__((section(".irom.text")))
#endif

#ifndef MAIN_MHZ
#define MAIN_MHZ 160
#endif

// Boot ROM & SDK symbols
extern void call_user_start(void);
// uart_div_modify() is declared by user_interface.h (uint32 = unsigned int there).

extern uint8_t _heap_start;
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

extern void setup(void);
extern void loop(void);

// dram0_0_seg is 0x3FFE8000..0x3FFFC000 (80 KiB); 0x3FFFC000..0x40000000 is ETS/ROM RAM + stack.
#define NONOS_HEAP_END ((uint8_t*)0x3FFFC000u)

static volatile uint32_t* const UART0_REG = (volatile uint32_t*)0x60000000;
static volatile uint32_t* const IOMUX_REG = (volatile uint32_t*)0x60000800;

uint32_t nosdk_cpu_mhz = (MAIN_MHZ >= 160) ? 160u : 80u;

// Entry symbol expected by eagle.app.v6.common.ld.h (ENTRY(app_entry)).
void __attribute__((section(".iram.text.entry"), noreturn)) app_entry(void) {
  call_user_start();
  for (;;) {}
}

// ---- Nested interrupt lock/unlock required by libpp / libnet80211 / libmain ---------------
static uint16_t g_intr_ps_stack[16];
static uint8_t  g_intr_sp = 0;

void __attribute__((section(".iram.text"))) ets_intr_lock(void) {
  uint32_t ps;
  __asm__ volatile("rsil %0, 3" : "=a"(ps) :: "memory");
  if (g_intr_sp < 16u) g_intr_ps_stack[g_intr_sp++] = (uint16_t)ps;
}

void __attribute__((section(".iram.text"))) ets_intr_unlock(void) {
  if (g_intr_sp > 0u) {
    uint32_t ps = g_intr_ps_stack[--g_intr_sp];
    __asm__ volatile("wsr %0, ps; rsync" :: "a"(ps) : "memory");
  }
}

// ---- Compact coalescing free-list heap allocator (shared by C/C++ & NONOS SDK) ------------
typedef struct HeapBlock {
  uint32_t size;           // Payload bytes (4-byte aligned); bit 0 = allocated flag
  struct HeapBlock* next;  // Next physical block in heap (or NULL at tail)
} HeapBlock;

#define HB_ALLOC_BIT 1u
#define HB_SIZE(b)   ((b)->size & ~HB_ALLOC_BIT)
#define HB_USED(b)   (((b)->size & HB_ALLOC_BIT) != 0u)

static HeapBlock* g_heap_head = 0;
static size_t     g_heap_free = 0;

static void __attribute__((section(".iram.text"))) heap_init_if_needed(void) {
  if (g_heap_head) return;
  uintptr_t start = ((uintptr_t)&_heap_start + 3u) & ~(uintptr_t)3u;
  uintptr_t end   = (uintptr_t)NONOS_HEAP_END & ~(uintptr_t)3u;
  if (end <= start + sizeof(HeapBlock) + 16u) return;
  g_heap_head = (HeapBlock*)start;
  g_heap_head->size = (uint32_t)(end - start - sizeof(HeapBlock));
  g_heap_head->next = 0;
  g_heap_free = g_heap_head->size;
}

void* __attribute__((section(".iram.text"))) malloc(size_t size) {
  if (size == 0u) size = 4u;
  size = (size + 3u) & ~(size_t)3u;
  ets_intr_lock();
  heap_init_if_needed();
  HeapBlock* cur = g_heap_head;
  while (cur) {
    if (!HB_USED(cur) && HB_SIZE(cur) >= size) {
      uint32_t rem = HB_SIZE(cur) - (uint32_t)size;
      if (rem >= sizeof(HeapBlock) + 8u) {
        HeapBlock* split = (HeapBlock*)((uint8_t*)(cur + 1) + size);
        split->size = rem - (uint32_t)sizeof(HeapBlock);
        split->next = cur->next;
        cur->next = split;
        cur->size = (uint32_t)size | HB_ALLOC_BIT;
        g_heap_free -= (size + sizeof(HeapBlock));
      } else {
        g_heap_free -= HB_SIZE(cur);
        cur->size |= HB_ALLOC_BIT;
      }
      ets_intr_unlock();
      return (void*)(cur + 1);
    }
    cur = cur->next;
  }
  ets_intr_unlock();
  return 0;
}

void __attribute__((section(".iram.text"))) free(void* ptr) {
  if (!ptr) return;
  ets_intr_lock();
  HeapBlock* blk = ((HeapBlock*)ptr) - 1;
  if (!HB_USED(blk)) { ets_intr_unlock(); return; }
  blk->size &= ~HB_ALLOC_BIT;
  g_heap_free += HB_SIZE(blk);
  // Coalesce adjacent free blocks in a single linear pass
  HeapBlock* cur = g_heap_head;
  while (cur && cur->next) {
    if (!HB_USED(cur) && !HB_USED(cur->next)) {
      cur->size += (uint32_t)sizeof(HeapBlock) + HB_SIZE(cur->next);
      cur->next = cur->next->next;
      g_heap_free += sizeof(HeapBlock);
    } else {
      cur = cur->next;
    }
  }
  ets_intr_unlock();
}

void* __attribute__((section(".iram.text"))) calloc(size_t count, size_t size) {
  size_t total = count * size;
  void* p = malloc(total);
  if (p) memset(p, 0, total);
  return p;
}

void* __attribute__((section(".iram.text"))) realloc(void* ptr, size_t size) {
  if (!ptr) return malloc(size);
  if (size == 0u) { free(ptr); return 0; }
  HeapBlock* blk = ((HeapBlock*)ptr) - 1;
  size_t old_sz = HB_SIZE(blk);
  if (old_sz >= size) return ptr;
  void* np = malloc(size);
  if (!np) return 0;
  memcpy(np, ptr, old_sz);
  free(ptr);
  return np;
}

// Reentrant newlib allocator hooks
void* _malloc_r(struct _reent* r, size_t sz) { (void)r; return malloc(sz); }
void  _free_r(struct _reent* r, void* p) { (void)r; free(p); }
void* _calloc_r(struct _reent* r, size_t n, size_t sz) { (void)r; return calloc(n, sz); }
void* _realloc_r(struct _reent* r, void* p, size_t sz) { (void)r; return realloc(p, sz); }

// NONOS SDK allocator hooks
size_t xPortWantedSizeAlign(size_t size) { return (size + 3u) & ~(size_t)3u; }

void* __attribute__((section(".iram.text"))) pvPortMalloc(size_t size, const char* file, int line) {
  (void)file; (void)line; return malloc(size);
}
void* __attribute__((section(".iram.text"))) pvPortZalloc(size_t size, const char* file, int line) {
  (void)file; (void)line; return calloc(1, size);
}
void* __attribute__((section(".iram.text"))) pvPortCalloc(size_t count, size_t size, const char* file, int line) {
  (void)file; (void)line; return calloc(count, size);
}
void* __attribute__((section(".iram.text"))) pvPortRealloc(void* ptr, size_t size, const char* file, int line) {
  (void)file; (void)line; return realloc(ptr, size);
}
void __attribute__((section(".iram.text"))) vPortFree(void* ptr, const char* file, int line) {
  (void)file; (void)line; free(ptr);
}

size_t xPortGetFreeHeapSize(void) {
  heap_init_if_needed();
  return g_heap_free;
}

uint32_t nosdk_free_heap_bytes(void) {
  return (uint32_t)xPortGetFreeHeapSize();
}

// ---- UART0 raw TX/RX (IRAM-safe) -----------------------------------------------------------
// V64ap: UART0 TX ring. Logging used to busy-wait on the 128-byte TX FIFO (4-9 % of frame time in espemu's CPU
// profiler: ~600 B of [FPS]/[RESIDENCY]/[POOL] lines per second at 115200 baud). Bytes now go to the FIFO while it has
// room and to this RAM ring otherwise; nosdk_uart_pump() (called from putc, yield()/esp_yield() and the render loops'
// platformYield) moves the ring into the FIFO without waiting. Only a full ring waits, so no byte is dropped.
#ifndef NOSDK_UART_TX_RING
#define NOSDK_UART_TX_RING 1024u   // power of two
#endif
static uint8_t s_uart_tx_ring[NOSDK_UART_TX_RING];
static volatile uint16_t s_uart_tx_head, s_uart_tx_tail;   // head = next write, tail = next read

static inline __attribute__((always_inline)) uint32_t uart_tx_fifo_room(void) {
  return 126u - ((UART0_REG[0x1C / 4] >> 16) & 0xFFu);
}

void __attribute__((section(".iram.text"))) nosdk_uart_pump(void) {
  uint32_t ps;
  __asm__ volatile("rsil %0, 15" : "=a"(ps));
  uint32_t tail = s_uart_tx_tail;
  const uint32_t head = s_uart_tx_head;
  if (tail != head) {
    uint32_t room = ((UART0_REG[0x1C / 4] >> 16) & 0xFFu) >= 126u ? 0u : uart_tx_fifo_room();
    while (room-- && tail != head) {
      UART0_REG[0] = s_uart_tx_ring[tail];
      tail = (tail + 1u) & (NOSDK_UART_TX_RING - 1u);
    }
    s_uart_tx_tail = (uint16_t)tail;
  }
  __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
}

void __attribute__((section(".iram.text"))) nosdk_uart_putc(char c) {
  for (;;) {
    uint32_t ps;
    __asm__ volatile("rsil %0, 15" : "=a"(ps));
    const uint32_t head = s_uart_tx_head;
    if (head == s_uart_tx_tail && ((UART0_REG[0x1C / 4] >> 16) & 0xFFu) < 126u) {
      UART0_REG[0] = (uint8_t)c;                          // ring empty, FIFO has room: straight out
      __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
      return;
    }
    const uint32_t next = (head + 1u) & (NOSDK_UART_TX_RING - 1u);
    if (next != s_uart_tx_tail) {
      s_uart_tx_ring[head] = (uint8_t)c;
      s_uart_tx_head = (uint16_t)next;
      __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
      nosdk_uart_pump();
      return;
    }
    __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
    nosdk_uart_pump();                                    // ring full: wait for the FIFO, as before
  }
}

// Blocking drain (Serial.flush(), before a restart).
void __attribute__((section(".iram.text"))) nosdk_uart_flush(void) {
  while (s_uart_tx_head != s_uart_tx_tail) nosdk_uart_pump();
}

int __attribute__((section(".iram.text"))) nosdk_uart_available(void) {
  return (int)(UART0_REG[0x1C / 4] & 0xFFu);
}

int __attribute__((section(".iram.text"))) nosdk_uart_getc(void) {
  if ((UART0_REG[0x1C / 4] & 0xFFu) == 0u) return -1;
  return (int)(UART0_REG[0] & 0xFFu);
}

// ---- Wi-Fi-safe SPI flash hooks (delegating to NONOS SDK spi_flash_*) ----------------------
int nosdk_flash_read(uint32_t addr, void* dst, uint32_t size) {
  return (spi_flash_read(addr, (uint32*)dst, size) == SPI_FLASH_RESULT_OK) ? 0 : -1;
}

int nosdk_flash_write(uint32_t addr, const void* src, uint32_t size) {
  return (spi_flash_write(addr, (uint32*)src, size) == SPI_FLASH_RESULT_OK) ? 0 : -1;
}

int nosdk_flash_erase_sector(uint32_t sector) {
  return (spi_flash_erase_sector((uint16)sector) == SPI_FLASH_RESULT_OK) ? 0 : -1;
}

int nosdk_flash_write_sector(uint32_t sector, const void* src, uint32_t size) {
  if (spi_flash_erase_sector((uint16)sector) != SPI_FLASH_RESULT_OK) return -1;
  return (spi_flash_write(sector * 4096u, (uint32*)src, size) == SPI_FLASH_RESULT_OK) ? 0 : -1;
}

// ---- Xtensa Timer0 (CCOMPARE0, IRQ 6) for usb_host.h ---------------------------------------
static void (*nosdk_t0_cb)(void) = 0;

static void __attribute__((section(".iram.text"))) nosdk_t0_trampoline(void* arg, void* frame) {
  (void)arg; (void)frame;
  if (nosdk_t0_cb) nosdk_t0_cb();
}

void __attribute__((section(".iram.text"))) nosdk_timer0_init(void) {
  ets_isr_attach(6, (int_handler_t)nosdk_t0_trampoline, 0);
}

void __attribute__((section(".iram.text"))) nosdk_timer0_attach(void (*fn)(void)) {
  nosdk_t0_cb = fn;
  ets_isr_unmask(1u << 6);
}

void __attribute__((section(".iram.text"))) nosdk_timer0_detach(void) {
  ets_isr_mask(1u << 6);
  nosdk_t0_cb = 0;
}

// ---- FRC1 Timer1 (IRQ 9) for the grey OLED's async SPI transport (V64v) -------------------
// Same registers as the Arduino core's core_esp8266_timer.cpp and platforms/nosdk8266/nosdk_boot.c: T1L load, T1C control,
// T1I clear, TEIE (DPORT 0x3FF00004 bit 1) = edge interrupt enable. nonos8266 had empty stubs, so "SPI Async" never ran.
#define NONOS_FRC1_BASE ((volatile uint32_t*)0x60000600)
#define NONOS_T1L  NONOS_FRC1_BASE[0x00 / 4]
#define NONOS_T1C  NONOS_FRC1_BASE[0x08 / 4]
#define NONOS_T1I  NONOS_FRC1_BASE[0x0C / 4]
#define NONOS_TEIE (*(volatile uint32_t*)0x3FF00004)
static void (*nosdk_t1_cb)(void) = 0;

static void __attribute__((section(".iram.text"))) nosdk_t1_trampoline(void* arg) {
  (void)arg;
  if ((NONOS_T1C & ((1u << 6) | (1u << 0))) == 0) NONOS_TEIE &= ~2u;   // one-shot edge timer: stop after it fires
  NONOS_T1I = 0;
  if (nosdk_t1_cb) nosdk_t1_cb();
}

void nosdk_timer1_attach(void (*fn)(void)) {
  nosdk_t1_cb = fn;
  ets_isr_attach(9, (int_handler_t)nosdk_t1_trampoline, 0);
  ets_isr_unmask(1u << 9);
}

void nosdk_timer1_detach(void) {
  nosdk_t1_cb = 0;
  NONOS_TEIE &= ~2u;
  ets_isr_mask(1u << 9);
}

void nosdk_timer1_enable(uint32_t divider, uint32_t int_type, uint32_t reload) {
  NONOS_T1C = (1u << 7) | ((divider & 3u) << 2) | ((int_type & 1u) << 0) | ((reload & 1u) << 6);
  NONOS_T1I = 0;
}

void nosdk_timer1_disable(void) {
  NONOS_T1C = 0;
  NONOS_T1I = 0;
}

void __attribute__((section(".iram.text"))) nosdk_timer1_write(uint32_t ticks) {
  NONOS_T1L = ticks & 0x7FFFFFu;
  if ((NONOS_T1C & 1u) == 0) NONOS_TEIE |= 2u;
}

// ---- Timing, watchdog, lwIP glue stubs, and newlib syscalls --------------------------------
unsigned long millis(void) {
  return (unsigned long)(system_get_time() / 1000u);
}

void nosdk_yield(void) {
  nosdk_uart_pump();
  system_soft_wdt_feed();
}

void nosdk_reboot(void) {
  nosdk_uart_flush();
  system_restart();
  for (;;) {}
}

// V64z: -u _printf_float pulls newlib's __assert_func, which calls abort(); the Arduino core supplies abort()
// (core_esp8266_postmortem.cpp), the NONOS SDK does not. Log and restart, as the core's panic path ends.
void abort(void) {
  nosdk_uart_flush();
  os_printf("\n[ABORT] abort() called, restarting\n");
  system_restart();
  for (;;) {}
}

uint32_t nonos_chip_id(void) {
  return (uint32_t)system_get_chip_id();
}

// Minimal lwIP2/SNTP/SoftAP DHCP glue symbols expected by liblwip2-536.a / libmain.a
int __attribute__((weak)) settimeofday(const struct timeval* tv, const struct timezone* tz) {
  (void)tv; (void)tz; return 0;
}
void __attribute__((weak)) dhcps_start_LWIP2(struct ip_info* info) { (void)info; }
void __attribute__((weak)) dhcps_stop(void) {}

// Reentrant newlib stdio hooks
_ssize_t _write_r(struct _reent* r, int fd, const void* buf, size_t count) {
  (void)r; (void)fd;
  const char* s = (const char*)buf;
  for (size_t i = 0; i < count; ++i) nosdk_uart_putc(s[i]);
  return (_ssize_t)count;
}
_ssize_t _read_r(struct _reent* r, int fd, void* ptr, size_t len) { (void)r; (void)fd; (void)ptr; (void)len; return 0; }
int _close_r(struct _reent* r, int fd) { (void)r; (void)fd; return -1; }
off_t _lseek_r(struct _reent* r, int fd, off_t ptr, int dir) { (void)r; (void)fd; (void)ptr; (void)dir; return 0; }
int _fstat_r(struct _reent* r, int fd, struct stat* st) { (void)r; (void)fd; if (st) memset(st, 0, sizeof(*st)); return 0; }
void __attribute__((weak)) _exit(int status) { (void)status; nosdk_uart_flush(); for (;;) {} }

// ---- Default 128-byte RF/PHY init data (spoofed during boot like Arduino core_esp8266_phy) --
static const uint8_t __attribute__((aligned(4))) ICACHE_RODATA_ATTR g_phy_init_data[128] = {
  5, 8, 4, 2, 5, 5, 5, 2, 5, 0, 4, 5, 5, 4, 5, 5,
  4, (uint8_t)-2, (uint8_t)-3, (uint8_t)-1, (uint8_t)-16, (uint8_t)-16, (uint8_t)-16,
  (uint8_t)-32, (uint8_t)-32, (uint8_t)-32,
  225, 10, 0xff, 0xff, 0xf8, 0, 0xf8, 0xf8,
  78, 74, 70, 64, 60, 56, 0, 0, 1, 1, 2, 3, 4, 5,
  1, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  225, 10, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0x93, 0x43, 0x00, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 33, 0, 0, 0, 0,
  0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static uint8_t g_spoof_phy_init_data = 0;
extern SpiFlashOpResult __real_spi_flash_read(uint32 src_addr, uint32* des_addr, uint32 size);

SpiFlashOpResult __attribute__((section(".iram.text.__wrap_spi_flash_read")))
__wrap_spi_flash_read(uint32 src_addr, uint32* des_addr, uint32 size) {
  if (g_spoof_phy_init_data && size == 128u) {
    const uint32_t* src = (const uint32_t*)g_phy_init_data;
    for (uint32_t i = 0; i < 32u; ++i) des_addr[i] = src[i];
    return SPI_FLASH_RESULT_OK;
  }
  return __real_spi_flash_read(src_addr, des_addr, size);
}

// ---- NONOS SDK required callbacks + cooperative loop task ----------------------------------
uint32 ICACHE_FLASH_ATTR user_rf_cal_sector_set(void) {
  g_spoof_phy_init_data = 1;
  enum flash_size_map size_map = system_get_flash_size_map();
  switch (size_map) {
    case FLASH_SIZE_4M_MAP_256_256:    return 128 - 4;
    case FLASH_SIZE_8M_MAP_512_512:    return 256 - 4;
    case FLASH_SIZE_16M_MAP_512_512:
    case FLASH_SIZE_16M_MAP_1024_1024: return 512 - 4;
    case FLASH_SIZE_32M_MAP_512_512:
    case FLASH_SIZE_32M_MAP_1024_1024: return 1024 - 4;
    case FLASH_SIZE_64M_MAP_1024_1024: return 2048 - 4;
    case FLASH_SIZE_128M_MAP_1024_1024: return 4096 - 4;
    default: return 1024 - 4;
  }
}

void ICACHE_FLASH_ATTR user_rf_pre_init(void) {
  g_spoof_phy_init_data = 0;
}

#define NONOS_LOOP_TASK_PRIO USER_TASK_PRIO_0
#define NONOS_LOOP_QUEUE_LEN 2
static os_event_t g_loop_queue[NONOS_LOOP_QUEUE_LEN];
static uint8_t g_setup_done = 0;

static void ICACHE_FLASH_ATTR nonos_loop_task(os_event_t* ev) {
  (void)ev;
  if (!g_setup_done) {
    g_setup_done = 1;
    setup();
  } else {
    loop();
  }
  nosdk_uart_pump();
  system_soft_wdt_feed();
  system_os_post(NONOS_LOOP_TASK_PRIO, 0, 0);
}

static void ICACHE_FLASH_ATTR nonos_init_done(void) {
  system_os_task(nonos_loop_task, NONOS_LOOP_TASK_PRIO, g_loop_queue, NONOS_LOOP_QUEUE_LEN);
  system_os_post(NONOS_LOOP_TASK_PRIO, 0, 0);
}

extern void Cache_Read_Enable(uint32_t odd_even, uint32_t mb_count, uint32_t no_idea);
extern void Cache_Read_Disable(void);

// V64o: SPI0 (flash) clock. Set explicitly (same as nosdk8266) so the flash runs at the highest clock.
// FLASH_MHZ: 80 = APB/1 (default, "highest"), 40 = APB/2, anything lower = leave as is (ROM default APB/4).
#ifndef FLASH_MHZ
#define FLASH_MHZ 80
#endif
static void __attribute__((section(".iram.text"), noinline)) nonos_set_flash_clock(void) {
#if FLASH_MHZ >= 40
  volatile uint32_t* const spi0_clock = (volatile uint32_t*)0x60000218;  // SPI0 base 0x60000200 + 0x18
  // VNEXT: SPI0_CLK_EQU_SYSCLK. At 80 MHz the pin clock needs this bit too, or every flash read returns garbage
  // (seen on a real board); Espressif's esp_spi_flash_init() sets it for 80 MHz and clears it for every divider.
  volatile uint32_t* const io_mux_conf = (volatile uint32_t*)0x60000800;
#if FLASH_MHZ >= 80
  const uint32_t v = 0x80000000u;  // SPI_CLK_EQU_SYSCLK
#else
  const uint32_t v = 0x00001001u;  // /2
#endif
  uint32_t ps;
  __asm__ volatile("rsil %0, 15" : "=a"(ps));
  Cache_Read_Disable();
#if FLASH_MHZ >= 80
  *io_mux_conf |= 1u << 8;
#else
  *io_mux_conf &= ~(1u << 8);
#endif
  *spi0_clock = v;
  Cache_Read_Enable(0, 0, 1);
  __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
#endif
}

void ICACHE_FLASH_ATTR user_init(void) {
  system_update_cpu_freq((MAIN_MHZ >= 160) ? SYS_CPU_160MHZ : SYS_CPU_80MHZ);
  nosdk_cpu_mhz = (MAIN_MHZ >= 160) ? 160u : 80u;
  nonos_set_flash_clock();

  // Configure UART0 TX pin and 115200 baud (80 MHz peripheral clock)
  IOMUX_REG[0x18 / 4] = (IOMUX_REG[0x18 / 4] & ~0x130u);
  uart_div_modify(0, 80000000u / 115200u);

  // Run C++ global constructors
  for (void (**ctor)(void) = __init_array_start; ctor < __init_array_end; ++ctor) {
    if (*ctor) (*ctor)();
  }

  system_init_done_cb(nonos_init_done);
}

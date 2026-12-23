// Bare-metal ESP8266 boot, PLL overclock (from cnlohr/nosdk8266), flash cache enable,
// UART0 console, Timer0 (CCOMPARE0) ISR plumbing for usb_host.h, and heap sbrk.
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <malloc.h>
#include <unistd.h>

#ifndef MAIN_MHZ
#define MAIN_MHZ 160
#endif

// ESP8266 Boot ROM symbols (provided by platforms/nosdk8266/ld/rom_addresses.ld)
extern void rom_i2c_writeReg(uint8_t block, uint8_t host_id, uint8_t reg_add, uint8_t data);
extern void Cache_Read_Enable(uint32_t odd_even, uint32_t mb_count, uint32_t no_idea);
extern void Cache_Read_Disable(void);
extern void uart_div_modify(uint8_t uart_no, uint32_t div);
extern void ets_isr_attach(int i, void (*func)(void*), void* arg);
extern void ets_isr_unmask(uint32_t unmask);
extern void ets_isr_mask(uint32_t mask);
extern void software_reset(void);
extern int  SPIRead(uint32_t addr, void* dst, uint32_t size);
extern int  SPIWrite(uint32_t addr, const void* src, uint32_t size);
extern int  SPIEraseSector(uint32_t sector);

extern uint32_t _bss_start, _bss_end;
extern uint8_t  _heap_start, _heap_end;
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

extern void setup(void);
extern void loop(void);

static volatile uint32_t* const DPORT_REG  = (volatile uint32_t*)0x3FF00000;
static volatile uint32_t* const UART0_REG  = (volatile uint32_t*)0x60000000;
static volatile uint32_t* const IOMUX_REG  = (volatile uint32_t*)0x60000800;

uint32_t nosdk_cpu_mhz = MAIN_MHZ;
// V64m: APB clock (UART, HSPI and FRC1 run from it); set by nosdk_init_clocks(), see the MAIN_MHZ table.
uint32_t nosdk_periph_mhz = 80;

// ---- UART0 raw TX/RX (IRAM-safe) ----------------------------------------------------------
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

// ---- Flash sector helpers (IRAM + IRQ-masked while flash cache is disabled) ---------------
int __attribute__((section(".iram.text"))) nosdk_flash_read(uint32_t addr, void* dst, uint32_t size) {
  uint32_t ps;
  __asm__ volatile("rsil %0, 15" : "=a"(ps));
  Cache_Read_Disable();
  int rc = SPIRead(addr, dst, size);
  Cache_Read_Enable(0, 0, 1);
  __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
  return rc;
}

int __attribute__((section(".iram.text"))) nosdk_flash_write_sector(uint32_t sector, const void* src, uint32_t size) {
  uint32_t ps;
  __asm__ volatile("rsil %0, 15" : "=a"(ps));
  Cache_Read_Disable();
  int rc = SPIEraseSector(sector);
  if (rc == 0) rc = SPIWrite(sector * 4096u, src, size);
  Cache_Read_Enable(0, 0, 1);
  __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
  return rc;
}

int __attribute__((section(".iram.text"))) nosdk_flash_write(uint32_t addr, const void* src, uint32_t size) {
  uint32_t ps;
  __asm__ volatile("rsil %0, 15" : "=a"(ps));
  Cache_Read_Disable();
  int rc = SPIWrite(addr, src, size);
  Cache_Read_Enable(0, 0, 1);
  __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
  return rc;
}

int __attribute__((section(".iram.text"))) nosdk_flash_erase_sector(uint32_t sector) {
  uint32_t ps;
  __asm__ volatile("rsil %0, 15" : "=a"(ps));
  Cache_Read_Disable();
  int rc = SPIEraseSector(sector);
  Cache_Read_Enable(0, 0, 1);
  __asm__ volatile("wsr %0, ps; isync" :: "a"(ps));
  return rc;
}

// ---- Xtensa Timer0 (CCOMPARE0, IRQ 6) for usb_host.h --------------------------------------
static void (*nosdk_t0_cb)(void) = 0;

static void __attribute__((section(".iram.text"))) nosdk_t0_trampoline(void* arg) {
  (void)arg;
  if (nosdk_t0_cb) nosdk_t0_cb();
}

void __attribute__((section(".iram.text"))) nosdk_timer0_init(void) {
  ets_isr_attach(6, nosdk_t0_trampoline, 0);
}

void __attribute__((section(".iram.text"))) nosdk_timer0_attach(void (*fn)(void)) {
  nosdk_t0_cb = fn;
  ets_isr_unmask(1u << 6);
}

void __attribute__((section(".iram.text"))) nosdk_timer0_detach(void) {
  ets_isr_mask(1u << 6);
  nosdk_t0_cb = 0;
}

// ---- FRC1 Timer1 (IRQ 9) for the grey OLED's async SPI transport (V64m) -----------------
// Same register use as the Arduino core's core_esp8266_timer.cpp: T1L load, T1C control, T1I clear,
// TEIE bit 1 = edge interrupt enable in DPORT.
static volatile uint32_t* const FRC1_REG = (volatile uint32_t*)0x60000600;
#define NOSDK_T1L  FRC1_REG[0x00 / 4]
#define NOSDK_T1C  FRC1_REG[0x08 / 4]
#define NOSDK_T1I  FRC1_REG[0x0C / 4]
#define NOSDK_TEIE DPORT_REG[0x04 / 4]
static void (*nosdk_t1_cb)(void) = 0;

static void __attribute__((section(".iram.text"))) nosdk_t1_trampoline(void* arg) {
  (void)arg;
  if ((NOSDK_T1C & ((1u << 6) | (1u << 0))) == 0) NOSDK_TEIE &= ~2u;   // one-shot edge timer: stop after it fires
  NOSDK_T1I = 0;
  if (nosdk_t1_cb) nosdk_t1_cb();
}

void nosdk_timer1_attach(void (*fn)(void)) {
  nosdk_t1_cb = fn;
  ets_isr_attach(9, nosdk_t1_trampoline, 0);
  ets_isr_unmask(1u << 9);
}

void nosdk_timer1_detach(void) {
  nosdk_t1_cb = 0;
  NOSDK_TEIE &= ~2u;
  ets_isr_mask(1u << 9);
}

void nosdk_timer1_enable(uint32_t divider, uint32_t int_type, uint32_t reload) {
  NOSDK_T1C = (1u << 7) | ((divider & 3u) << 2) | ((int_type & 1u) << 0) | ((reload & 1u) << 6);
  NOSDK_T1I = 0;
}

void nosdk_timer1_disable(void) {
  NOSDK_T1C = 0;
  NOSDK_T1I = 0;
}

// ticks are APB clocks (the firmware counts them at 80 MHz; the shim rescales for other MAIN_MHZ).
void __attribute__((section(".iram.text"))) nosdk_timer1_write(uint32_t ticks) {
  NOSDK_T1L = ticks & 0x7FFFFFu;
  if ((NOSDK_T1C & 1u) == 0) NOSDK_TEIE |= 2u;
}

// ---- Heap sbrk over the full 80 KiB DRAM --------------------------------------------------
static uint8_t* heap_brk = 0;

void* _sbrk(ptrdiff_t incr) {
  if (!heap_brk) heap_brk = &_heap_start;
  uint8_t* prev = heap_brk;
  uint8_t* next = prev + incr;
  if (next > &_heap_end || next < &_heap_start) return (void*)-1;
  heap_brk = next;
  return prev;
}

// Free heap = the unclaimed tail plus blocks returned to libc with free().
uint32_t nosdk_free_heap_bytes(void) {
  // Picolibc provides its own sbrk and never touches heap_brk. Newlib's sbrk
  // uses the _sbrk hook above. Query the same break the allocator actually uses.
  const uintptr_t cur = (uintptr_t)sbrk(0);
  const uintptr_t start = (uintptr_t)&_heap_start;
  const uintptr_t end = (uintptr_t)&_heap_end;
  const uint32_t tail = (cur >= start && cur <= end) ? (uint32_t)(end - cur) : 0u;
  const struct mallinfo mi = mallinfo();
  return tail + (uint32_t)mi.fordblks;
}

// Minimal picolibc stdio hook (routes printf/stdout to UART0)
int _write(int fd, const void* buf, size_t count) {
  (void)fd;
  const char* s = (const char*)buf;
  for (size_t i = 0; i < count; ++i) nosdk_uart_putc(s[i]);
  return (int)count;
}

// Minimal weak POSIX syscall stubs so both picolibc and Arduino's newlib link cleanly
int __attribute__((weak)) _close(int fd) { (void)fd; return -1; }
int __attribute__((weak)) _lseek(int fd, int ptr, int dir) { (void)fd; (void)ptr; (void)dir; return 0; }
int __attribute__((weak)) _read(int fd, char* ptr, int len) { (void)fd; (void)ptr; (void)len; return 0; }
int __attribute__((weak)) _fstat(int fd, void* st) { (void)fd; (void)st; return 0; }
int __attribute__((weak)) _isatty(int fd) { (void)fd; return 1; }
void __attribute__((weak)) _exit(int status) { (void)status; nosdk_uart_flush(); for (;;) {} }

void nosdk_reboot(void) {
  nosdk_uart_flush();
  software_reset();
  for (;;) {}
}

// ---- PLL setup (cnlohr/nosdk8266) + flash cache + C++ ctors + setup()/loop() --------------
static void __attribute__((section(".iram.text"))) nosdk_init_clocks(void) {
  uint32_t periph_mhz = 80;
#if MAIN_MHZ == 52
  periph_mhz = 52;
#elif MAIN_MHZ == 80
  rom_i2c_writeReg(103, 4, 1, 0x88);
  rom_i2c_writeReg(103, 4, 2, 0x91);
  periph_mhz = 80;
#elif MAIN_MHZ == 115
  rom_i2c_writeReg(103, 4, 1, 0x88);
  rom_i2c_writeReg(103, 4, 2, 0x11);
  periph_mhz = 115;
#elif MAIN_MHZ == 160
  rom_i2c_writeReg(103, 4, 1, 0x88);
  rom_i2c_writeReg(103, 4, 2, 0x91);
  DPORT_REG[0x14 / 4] |= 0x01u;
  periph_mhz = 80;
#elif MAIN_MHZ == 173
  rom_i2c_writeReg(103, 4, 1, 0x88);
  rom_i2c_writeReg(103, 4, 2, 0xA1);
  periph_mhz = 173;
#elif MAIN_MHZ == 231
  rom_i2c_writeReg(103, 4, 1, 0x88);
  rom_i2c_writeReg(103, 4, 2, 0x11);
  DPORT_REG[0x14 / 4] |= 0x01u;
  periph_mhz = 115;
#elif MAIN_MHZ == 320
  rom_i2c_writeReg(103, 4, 1, 0xC8);
  rom_i2c_writeReg(103, 4, 2, 0x91);
  DPORT_REG[0x14 / 4] |= 0x01u;
  periph_mhz = 160;
#else
#error "Unsupported MAIN_MHZ (use 52, 80, 115, 160, 173, 231, or 320)"
#endif
  nosdk_periph_mhz = periph_mhz;
  // Configure U0TXD pin function and 115200 baud
  IOMUX_REG[0x18 / 4] = (IOMUX_REG[0x18 / 4] & ~0x130u);
  uart_div_modify(0, (periph_mhz * 1000000u) / 115200u);
}


// V64o: SPI0 (flash) clock. The boot ROM leaves it at APB/4 (the header's 40 MHz is only
// applied by the SDK startup, which bare-metal images skip).
// FLASH_MHZ: 80 = APB/1 (default, "highest"), 40 = APB/2, anything lower = leave as is (ROM default APB/4).
#ifndef FLASH_MHZ
#define FLASH_MHZ 80
#endif
static void __attribute__((section(".iram.text"), noinline)) nosdk_set_flash_clock(void) {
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

// ---- LoadStoreError (EXCCAUSE 3) emulation ---------------------------------------------------
// On the ESP8266 the flash cache window (0x40200000..) and IRAM only allow 32-bit loads/stores.
// Byte/halfword reads of string literals, rodata or PROGMEM (e.g. memcpy of an odd-aligned
// literal) raise EXCCAUSE 3 ("Fatal exception (3)"). The Arduino core and the NonOS SDK emulate
// those accesses in an exception handler; this is the same approach (cf. esp8266/Arduino
// core_esp8266_non32xfer.cpp, LGPL-2.1+), registered through the Boot ROM xtos table.
struct nosdk_exc_frame {
  uint32_t epc, ps, sar, unused;
  uint32_t a_reg[15];  // a0, a2..a15 (no a1)
  uint32_t cause;
};
extern void _xtos_unhandled_exception(void);
extern void* _xtos_set_exception_handler(int cause, void (*fn)(struct nosdk_exc_frame*, int));

static void __attribute__((section(".iram.text"), optimize("O2")))
nosdk_non32xfer_handler(struct nosdk_exc_frame* ef, int cause) {
  // Read EXCVADDR first: the ROM wrapper re-enables interrupts before calling us.
  uint32_t excvaddr;
  __asm__ volatile("rsr.excvaddr %0" : "=a"(excvaddr));

  // Fetch the 24-bit instruction at EPC with aligned word loads (EPC may be in flash cache or IRAM).
  const volatile uint32_t* w = (const volatile uint32_t*)(ef->epc & ~3u);
  uint32_t lo = w[0], hi = w[1];
  uint32_t sh = (ef->epc & 3u) * 8u;
  uint32_t insn = (sh ? ((lo >> sh) | (hi << (32u - sh))) : lo) & 0xFFFFFFu;

  uint32_t what = insn & 0x00F00Fu;
  uint32_t valmask, is_read = 1;
  if (what == 0x000002u) valmask = 0xFFu;                                   // l8ui
  else if (what == 0x004002u) { valmask = 0xFFu; is_read = 0; }             // s8i
  else if (what == 0x001002u || what == 0x009002u) valmask = 0xFFFFu;       // l16ui / l16si
  else if (what == 0x005002u) { valmask = 0xFFFFu; is_read = 0; }           // s16i
  else { _xtos_unhandled_exception(); return; }

  int regno = (int)((insn & 0xF0u) >> 4);
  if (regno == 1) { _xtos_unhandled_exception(); return; }  // a1 is not in the frame
  if (regno != 0) --regno;

  volatile uint32_t* pw = (volatile uint32_t*)(excvaddr & ~3u);
  uint32_t pos = (excvaddr & 3u) * 8u;
  uint32_t mem = *pw;
  if (is_read) {
    mem = (mem >> pos) & valmask;
    if (what == 0x009002u && (mem & 0x8000u)) mem |= 0xFFFF0000u;
    ef->a_reg[regno] = mem;
  } else {
    uint32_t v = (ef->a_reg[regno] << pos) & (valmask << pos);
    *pw = (mem & ~(valmask << pos)) | v;
  }
  ef->epc += 3;  // resume after the 3-byte load/store
  (void)cause;
}

void __attribute__((section(".iram.text"))) nosdk_install_non32xfer_handler(void) {
  _xtos_set_exception_handler(3, nosdk_non32xfer_handler);
}

void __attribute__((section(".nosdk.entry"), noreturn)) nosdk_entry(void) {
  // Zero .bss before touching any static C/C++ globals
  for (uint32_t* p = &_bss_start; p < &_bss_end; ++p) *p = 0;

  // Emulate byte/halfword loads from flash/IRAM (fixes "Fatal exception (3)" at boot)
  nosdk_install_non32xfer_handler();

  nosdk_init_clocks();
  nosdk_set_flash_clock();

  // Map SPI flash (0x40210000..) into the 32 KiB instruction cache
  Cache_Read_Enable(0, 0, 1);

  // Run C++ global constructors
  for (void (**ctor)(void) = __init_array_start; ctor < __init_array_end; ++ctor) {
    if (*ctor) (*ctor)();
  }

  setup();
  for (;;) {
    loop();
    nosdk_uart_pump();
  }
}

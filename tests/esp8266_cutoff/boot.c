#include <stdint.h>

extern uint32_t _bss_start, _bss_end, _stack_top;
extern void cutoff_run(void);
extern void nosdk_install_non32xfer_handler(void);

void __attribute__((noinline)) bench_putc(char c) {
  volatile uint32_t *uart = (volatile uint32_t *)0x60000000;
  while (((uart[0x1c / 4] >> 16) & 255) >= 126) {}
  uart[0] = (uint8_t)c;
}
void bench_print(const char *s) {
  while (*s) bench_putc(*s++);
}
void bench_hex(uint32_t x) {
  for (int n = 28; n >= 0; n -= 4) {
    unsigned v = (x >> n) & 15;
    bench_putc((char)(v < 10 ? '0' + v : 'a' + v - 10));
  }
}

void __attribute__((noreturn)) boot_main(void) {
  for (uint32_t *p = &_bss_start; p < &_bss_end; ++p) *p = 0;
  ((void (*)(unsigned, unsigned, unsigned))0x40004678)(0, 0, 1);
  nosdk_install_non32xfer_handler();
  uint32_t sp;
  __asm__ volatile("mov %0, a1" : "=a"(sp));
  uint32_t *bottom = &_stack_top - 1024;
  for (volatile uint32_t *p = bottom; (uintptr_t)p + 64 < sp; ++p) *p = 0xa55ac33c;
  cutoff_run();
  volatile uint32_t *p = bottom;
  while ((uintptr_t)p + 64 < sp && *p == 0xa55ac33c) ++p;
  bench_print("stack_high_water_bytes=");
  bench_hex((uint32_t)((uintptr_t)&_stack_top - (uintptr_t)p));
  bench_print("\nDONE\n");
  for (;;) __asm__ volatile("nop");
}

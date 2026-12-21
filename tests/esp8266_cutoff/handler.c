// From platforms/nosdk8266/nosdk_boot.c.
#include <stdint.h>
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

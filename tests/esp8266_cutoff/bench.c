#include <stdint.h>

extern void bench_print(const char *);
extern void bench_hex(uint32_t);
static uint8_t masks[8];
struct Column {
  uint8_t heights[32], y4[4], y2[16], l3, ysummary, pal[2], reserved[4];
};
_Static_assert(sizeof(struct Column) == 60, "column record size");
static struct Column nibble[256];
static uint8_t radix[256][26], tags2[64], tags3[97];
static uint8_t compact[256], compact4[256], palette_word[256], palette[32];
static uint16_t wide[256];
static uint32_t pool_words[212 * 4];
static volatile uint32_t sink;
static const uint32_t pow9[5] = {1, 9, 81, 729, 6561};
static const uint8_t flash_data[4] __attribute__((section(".flashdata"), aligned(4))) = {17, 31, 73, 99};
#define NOINLINE __attribute__((noinline, noclone))
static inline uint32_t cycles(void) {
  uint32_t v;
  __asm__ volatile("rsr %0, ccount" : "=a"(v) :: "memory");
  return v;
}
static uint32_t NOINLINE direct4(unsigned i) {
  unsigned w = compact4[i & 255];
  return (w >> 4) * 16 + (w & 15);
}
static uint32_t NOINLINE direct5(unsigned i) {
  unsigned w = compact[i & 255];
  return (w >> 3) * 16 + (w & 7) + 1;
}
static uint32_t NOINLINE palette5(unsigned i) {
  unsigned w = palette_word[i & 255];
  return palette[w >> 3] * 16 + (w & 7) + 1;
}
static uint32_t NOINLINE nibble_height(unsigned i) {
  unsigned col = (i >> 8) & 63;
  unsigned w = nibble[i & 255].heights[col >> 1];
  return (w >> ((col & 1) * 4)) & 15;
}
static uint32_t NOINLINE radix_height(unsigned i) {
  unsigned col = (i >> 8) & 63;
  unsigned off = (col / 5) * 2;
  const uint8_t *p = &radix[i & 255][off];
  unsigned w = p[0] | (p[1] << 8);
  return (w / pow9[col % 5]) % 9;
}
static uint32_t NOINLINE ref2(unsigned i) {
  unsigned n = i & 255;
  unsigned tag = (tags2[n >> 2] >> ((n & 3) * 2)) & 3;
  unsigned w = compact[n];
  if (tag == 3) return ((w >> 3) << 4) | ((w & 7) + 1);
  return w < 212 ? (tag << 16) | w : 0xffffffffu;
}
static uint32_t NOINLINE ref3(unsigned i) {
  unsigned n = i & 255, bit = n * 3;
  unsigned tag = ((tags3[bit >> 3] | (tags3[(bit >> 3) + 1] << 8)) >> (bit & 7)) & 7;
  unsigned w = compact[n];
  if (tag == 7) return ((w >> 3) << 4) | ((w & 7) + 1);
  return w < 212 ? (tag << 16) | w : 0xffffffffu;
}
static uint32_t NOINLINE ref16(unsigned i) {
  unsigned w = wide[i & 255], tag = w >> 13, index = w & 8191;
  if (tag == 7) return ((w & 255) << 4) | (((w >> 8) & 7) + 1);
  return index < 212 ? (tag << 16) | index : 0xffffffffu;
}
static uint32_t NOINLINE lookup2(unsigned i) {
  unsigned n = i & 255, tag = (tags2[n >> 2] >> ((n & 3) * 2)) & 3;
  unsigned w = compact[n];
  if (tag == 3) return ((w >> 3) << 4) | ((w & 7) + 1);
  if (w >= 212) return 0xffffffffu;
  return pool_words[w * 4 + (tag == 2 ? 2 : 0)];
}
static uint32_t NOINLINE lookup3(unsigned i) {
  unsigned n = i & 255, bit = n * 3;
  unsigned tag = ((tags3[bit >> 3] | (tags3[(bit >> 3) + 1] << 8)) >> (bit & 7)) & 7;
  unsigned w = compact[n];
  if (tag == 7) return ((w >> 3) << 4) | ((w & 7) + 1);
  if (w >= 212) return 0xffffffffu;
  unsigned quarter = tag == 2 ? 2 : tag >= 3 ? tag - 3 : 0;
  return pool_words[w * 4 + quarter];
}
static uint32_t NOINLINE lookup16(unsigned i) {
  unsigned w = wide[i & 255], tag = w >> 13, index = w & 8191;
  if (tag == 7) return ((w & 255) << 4) | (((w >> 8) & 7) + 1);
  if (index >= 212) return 0xffffffffu;
  unsigned quarter = tag == 2 ? 2 : tag >= 3 ? tag - 3 : 0;
  return pool_words[index * 4 + quarter];
}
static uint32_t NOINLINE column_voxel(unsigned i) {
  unsigned col = (i >> 8) & 63;
  const struct Column *c = &nibble[i & 255];
  unsigned h = (c->heights[col >> 1] >> ((col & 1) * 4)) & 15;
  return ((i >> 5) & 7) < h ? c->pal[1] : 0;
}
static uint32_t NOINLINE flash_byte(unsigned i) {
  return ((volatile const uint8_t *)flash_data)[i & 3];
}
static uint32_t NOINLINE flash_word(unsigned i) {
  uintptr_t addr = (uintptr_t)flash_data + (i & 3);
  uint32_t w = *(volatile const uint32_t *)(addr & ~(uintptr_t)3);
  return (w >> ((addr & 3) * 8)) & 255;
}
static uint32_t NOINLINE control(unsigned i) { return i & 255; }
// Each mask describes four 60 B quarters in one 240 B pair.
static int NOINLINE take(unsigned units, unsigned reserve) {
  unsigned free = 0;
  for (unsigned p = 0; p < 8; ++p) free += masks[p] == 0;
  for (unsigned pass = 0; pass < 2; ++pass) for (unsigned p = 0; p < 8; ++p) {
    unsigned old = masks[p];
    if ((old == 0) != (pass == 1) || (!old && free <= reserve)) continue;
    for (unsigned q = 0; q + units <= 4; q += units) {
      unsigned bits = ((1u << units) - 1) << q;
      if (!(old & bits)) { masks[p] = old | bits; return (int)(p * 4 + q); }
    }
  }
  return -1;
}
static void release(unsigned pos, unsigned units) {
  masks[pos >> 2] &= (uint8_t)~(((1u << units) - 1) << (pos & 3));
}
static void clear_masks(void) {
  for (unsigned p = 0; p < 8; ++p) masks[p] = 0;
}
static uint32_t NOINLINE allocator_cycle(unsigned i) {
  clear_masks();
  int a = take(2, i & 3), b = take(1, i & 3), c = take(4, i & 3);
  if (a >= 0) release((unsigned)a, 2);
  if (b >= 0) release((unsigned)b, 1);
  if (c >= 0) release((unsigned)c, 4);
  return (uint32_t)(a + b + c);
}
static void pressure(void) {
  int halves[16];
  clear_masks();
  for (unsigned i = 0; i < 16; ++i) halves[i] = take(2, 0);
  for (unsigned i = 0; i < 16; i += 2) release((unsigned)halves[i], 2);
  int blocked = take(4, 0);
  release((unsigned)halves[1], 2);
  int promoted = take(4, 0);
  bench_print("fragmented_full_pair_blocked="); bench_hex(blocked < 0);
  bench_print(" after_sibling_release="); bench_hex(promoted >= 0); bench_print("\n");
  for (unsigned reserve = 1; reserve <= 4; reserve *= 2) {
    clear_masks();
    unsigned loaded = 0;
    while (take(4, reserve) >= 0) ++loaded;
    int edit = take(4, 0);
    bench_print("reserve="); bench_hex(reserve); bench_print(" full_pairs_loaded=");
    bench_hex(loaded); bench_print(" edit_pair_available="); bench_hex(edit >= 0); bench_print("\n");
  }
}
static void measure(const char *name, uint32_t (*fn)(unsigned), unsigned count) {
  uint32_t sum = 0, start = cycles();
  for (unsigned i = 0; i < count; ++i) sum += fn(i);
  uint32_t elapsed = cycles() - start;
  sink = sum;
  bench_print(name); bench_print(" cycles="); bench_hex(elapsed);
  bench_print(" count="); bench_hex(count); bench_print(" sum="); bench_hex(sum); bench_print("\n");
}
void cutoff_run(void) {
  uint32_t seed = 0x12345678;
  for (unsigned i = 0; i < 212 * 4; ++i) pool_words[i] = i + 1;
  for (unsigned n = 0; n < 256; ++n) {
    palette[n & 31] = (uint8_t)(1 + (n & 31));
    compact[n] = (uint8_t)(8 + n % 120);
    compact4[n] = (uint8_t)(((compact[n] >> 3) << 4) | ((compact[n] & 7) + 1));
    palette_word[n] = (uint8_t)(compact[n] - 8);
    unsigned tag = n % 8;
    tags2[n >> 2] |= (uint8_t)((tag & 3) << ((n & 3) * 2));
    unsigned bit = n * 3;
    unsigned t = tag << (bit & 7);
    tags3[bit >> 3] |= (uint8_t)t;
    tags3[(bit >> 3) + 1] |= (uint8_t)(t >> 8);
    wide[n] = tag == 7 ? (uint16_t)(0xe000 | ((n & 7) << 8) | (1 + n % 15))
                      : (uint16_t)((tag << 13) | (compact[n] % 212));
    for (unsigned col = 0; col < 64; ++col) {
      seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
      unsigned h = seed % 9;
      nibble[n].pal[1] = 1 + n % 15;
      nibble[n].heights[col >> 1] |= (uint8_t)(h << ((col & 1) * 4));
      unsigned off = (col / 5) * 2;
      unsigned w = radix[n][off] | (radix[n][off + 1] << 8);
      w += h * pow9[col % 5];
      radix[n][off] = (uint8_t)w; radix[n][off + 1] = (uint8_t)(w >> 8);
    }
  }
  for (unsigned i = 0; i < 16384; ++i) {
    if (nibble_height(i) != radix_height(i) || direct4(i) != direct5(i) || direct5(i) != palette5(i)) {
      bench_print("HEIGHT_MISMATCH\n");
      return;
    }
  }
  measure("control", control, 16384);
  measure("direct4", direct4, 16384);
  measure("direct5", direct5, 16384);
  measure("palette5", palette5, 16384);
  measure("nibble", nibble_height, 16384);
  measure("base9", radix_height, 16384);
  measure("column_voxel", column_voxel, 16384);
  measure("ref2", ref2, 16384);
  measure("ref3", ref3, 16384);
  measure("ref16", ref16, 16384);
  measure("lookup2", lookup2, 16384);
  measure("lookup3", lookup3, 16384);
  measure("lookup16", lookup16, 16384);
  measure("allocator_cycle", allocator_cycle, 1024);
  pressure();
  measure("flash_word", flash_word, 256);
  measure("flash_byte_exception", flash_byte, 256);
}

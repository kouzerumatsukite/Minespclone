#include <stdint.h>

extern void bench_print(const char *);
extern void bench_hex(uint32_t);
typedef struct { uint8_t b[120]; } Record;
_Static_assert(sizeof(Record) == 120, "half record");
static Record records[6];
static volatile uint32_t sink;
#define NOINLINE __attribute__((noinline, noclone))
static inline uint32_t cycles(void) {
  uint32_t v;
  __asm__ volatile("rsr %0, ccount" : "=a"(v) :: "memory");
  return v;
}
static unsigned NOINLINE lookup(const Record *r, unsigned i) {
  unsigned control=r->b[119], surface=control>>7, n=(control>>3)&15;
  for (unsigned k=0;k<n;++k) {
    unsigned bit=k*17, offset=(surface?96:88)+(bit>>3);
    unsigned w=r->b[offset] | ((unsigned)r->b[offset+1]<<8) |
               ((unsigned)r->b[offset+2]<<16);
    w >>= bit&7;
    unsigned index=w&511;
    if (index==i) return (w>>9)&255;
    if (index>i) break;
  }
  if (!surface) return r->b[86+((r->b[i>>3]>>(i&7))&1)];
  unsigned col=i&63, y=i>>6, mask=r->b[col];
  if (!(mask & (1u<<y))) return 0;
  unsigned secondary=!(mask>>(y+1)) && ((r->b[88+(col>>3)]>>(col&7))&1);
  return r->b[86+secondary];
}
static void put(Record *r, unsigned bit, unsigned word) {
  for (unsigned j=0;j<17;++j) {
    unsigned p=bit+j;
    r->b[p>>3]=(uint8_t)((r->b[p>>3]&~(1u<<(p&7))) | (((word>>j)&1)<<(p&7)));
  }
}
static void init(Record *r, unsigned surface, unsigned n) {
  r->b[86]=1; r->b[87]=2;
  if (surface) {
    for (unsigned c=0;c<64;++c) r->b[c]=255;
    for (unsigned c=0;c<8;++c) r->b[88+c]=255;
  } else {
    for (unsigned c=56;c<64;++c) r->b[c]=255;
  }
  for (unsigned k=0;k<n;++k) put(r,(surface?96:88)*8+k*17,(k*3)|(3u<<9));
  r->b[119]=(r->b[119]&7)|(surface<<7)|(n<<3);
}
static void measure(const char *name, const Record *r, unsigned hit, unsigned n) {
  const unsigned count=16384;
  uint32_t sum=0, start=cycles();
  for (unsigned i=0;i<count;++i) {
    unsigned index=hit && n ? (i%n)*3 : (i*73)&511;
    sum+=lookup(r,index);
  }
  uint32_t elapsed=cycles()-start; sink=sum;
  bench_print(name); bench_print(" cycles="); bench_hex(elapsed);
  bench_print(" count="); bench_hex(count); bench_print(" sum="); bench_hex(sum); bench_print("\n");
}
void cutoff_run(void) {
  for (unsigned k=0;k<6;++k) {
    unsigned surface=k/3, n=k%3==0?0:k%3==1?3:surface?11:14;
    init(&records[k],surface,n);
    for (unsigned i=0;i<512;++i) {
      unsigned expected=i>=448?2:1;
      for (unsigned j=0;j<n;++j) if (i==j*3) expected=3;
      if (lookup(&records[k],i)!=expected) { bench_print("SURFACE_MISMATCH\n"); return; }
    }
  }
  static const char *const names[]={"ordinary0","ordinary3","ordinary14","surface0","surface3","surface11"};
  static const char *const hits[]={"ordinary0_hit","ordinary3_hit","ordinary14_hit","surface0_hit","surface3_hit","surface11_hit"};
  for (unsigned k=0;k<6;++k) {
    unsigned n=k%3==0?0:k%3==1?3:k/3?11:14;
    measure(names[k],&records[k],0,n); measure(hits[k],&records[k],1,n);
  }
}

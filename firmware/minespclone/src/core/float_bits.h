#pragma once
// Reads a float by its IEEE 754 bits into fixed point with integer instructions only. The renderer uses it so
// that the render path runs no FPU instruction on the ESP32 and no soft-float helper on the ESP8266, while the
// player state it reads (physics, input, saves) stays float.

// 64-bit shifts by a variable count, built from 32-bit shifts: a plain `v << s` on a uint64_t calls libgcc's
// __ashldi3 / __lshrdi3, which the Arduino ESP8266 core links into its nearly full IRAM. s must be below 64.
static inline uint64_t u64Shl(uint64_t v, unsigned s) {
  uint32_t lo = (uint32_t)v, hi = (uint32_t)(v >> 32);
  if (s >= 32) { hi = lo << (s - 32); lo = 0; }
  else if (s) { hi = (hi << s) | (lo >> (32 - s)); lo <<= s; }
  return ((uint64_t)hi << 32) | lo;
}
static inline uint64_t u64Shr(uint64_t v, unsigned s) {
  uint32_t lo = (uint32_t)v, hi = (uint32_t)(v >> 32);
  if (s >= 32) { lo = hi >> (s - 32); hi = 0; }
  else if (s) { lo = (lo >> s) | (hi << (32 - s)); hi >>= s; }
  return ((uint64_t)hi << 32) | lo;
}

static inline uint32_t floatBits(const float& f) { uint32_t u; __builtin_memcpy(&u, &f, sizeof u); return u; }

// f * 2^frac_bits truncated toward zero, like (int64_t)(f * 2^frac_bits); saturates near +-2^61, NaN reads as 0.
static inline int64_t floatBitsToFixed(const float& f, int frac_bits) {
  const uint32_t u = floatBits(f);
  const int exp = (int)((u >> 23) & 0xFFu);
  if (exp == 0) return 0;                                   // zero and subnormals (far below one step)
  const uint32_t mant = (u & 0x7FFFFFu) | 0x800000u;
  int64_t mag;
  if (exp == 0xFF) mag = (u & 0x7FFFFFu) ? 0 : ((int64_t)1 << 61);
  else {
    const int shift = exp - 150 + frac_bits;                // value = mant * 2^(exp - 150)
    if (shift >= 38) mag = (int64_t)1 << 61;
    else if (shift >= 0) mag = (int64_t)u64Shl(mant, (unsigned)shift);
    else if (shift > -24) mag = (int64_t)(mant >> -shift);
    else mag = 0;
  }
  return (u >> 31) ? -mag : mag;
}

// Reduces an angle (any fixed-point scale, two_pi in the same scale) to [-pi, pi] by subtracting two_pi * 2^k,
// largest k first, so there is no 64-bit divide. |a| must be below 2^62.
static inline int64_t fixedWrapAngle(int64_t a, int64_t two_pi) {
  const bool neg = a < 0;
  uint64_t m = neg ? (uint64_t)-a : (uint64_t)a;
  uint64_t step = (uint64_t)two_pi;
  int k = 0;
  while (step + step <= m && step < ((uint64_t)1 << 61)) { step += step; ++k; }
  for (; k >= 0; --k, step >>= 1) while (m >= step) m -= step;
  a = neg ? -(int64_t)m : (int64_t)m;
  const int64_t half = two_pi / 2;
  if (a > half) a -= two_pi; else if (a < -half) a += two_pi;
  return a;
}

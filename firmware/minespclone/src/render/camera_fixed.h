#pragma once
// Integer camera set-up for the renderer: no float or double, so the render path never runs an FPU instruction on
// the ESP32 (nosdk32 and the Arduino core) and pulls in no soft-float helpers on the ESP8266.
// Included only by renderer.h, in order; do not include elsewhere.
//
// The player state (physics, input, saves) stays float. The renderer reads those floats by their IEEE 754 bits
// (core/float_bits.h) and works in fixed point from there:
//   eye position   Q20 (FP_SHIFT), bit-exact with the old (int32_t)((player.y + 1.62f) * FP_ONE) forms
//   sin / cos      Q30, CORDIC with a 15-entry arctangent table (60 B of DRAM, read once per frame)
//   ray directions Q16, truncated toward zero like the old (int32_t)(f * 65536.0f) casts
// sin and cos differ from libm sinf/cosf by about 3e-8, so a direction can move by one Q16 step when the exact
// value sits on a step boundary.

struct RenderCamera {
  int32_t eye_x, eye_y, eye_z;                   // Q20 world position of the eye
  int32_t sin_yaw, cos_yaw, sin_pitch, cos_pitch;   // Q30
  int32_t fwd_x, fwd_y, fwd_z;                   // Q16 view direction at the screen centre
  int32_t right_x, right_z;                      // Q16 direction change per screen column
  int32_t up_x, up_y, up_z;                      // Q16 direction change per view row
  int32_t tan_pitch;                             // Q16, V-Sweep
  int32_t slope_step;                            // Q16 vertical slope change per view row, rounded (V-Sweep)
};

// Rounds v (any fixed-point scale) to 24 significant bits, half to even: the rounding of a float add.
static inline int64_t camRoundLikeFloat(int64_t v) {
  const bool neg = v < 0;
  uint64_t m = neg ? (uint64_t)-v : (uint64_t)v;
  int len = 0;
  for (uint64_t t = m; t; t >>= 1) ++len;
  if (len > 24) {
    const int drop = len - 24;
    const uint64_t one = u64Shl(1, (unsigned)drop), half = one >> 1, rest = m & (one - 1);
    m = u64Shr(m, (unsigned)drop);
    if (rest > half || (rest == half && (m & 1))) ++m;
    m = u64Shl(m, (unsigned)drop);
  }
  return neg ? -(int64_t)m : (int64_t)m;
}

// arctan(2^-i) in Q30 for i < 15; past that arctan(2^-i) equals 2^-i to well under one Q30 step.
static const int32_t CAM_ATAN_Q30[15] = {
  843314857, 497837829, 263043837, 133525159, 67021687, 33543516, 16775851, 8388437,
  4194283, 2097149, 1048576, 524288, 262144, 131072, 65536 };

// sin and cos of an angle given as a float in radians, both Q30.
static void camSinCos(const float& angle, int32_t& s, int32_t& c) {
  static constexpr int64_t PI_Q30 = 3373259426LL, TWO_PI_Q30 = 6746518852LL, HALF_PI_Q30 = 1686629713LL;
  int64_t a = fixedWrapAngle(floatBitsToFixed(angle, 30), TWO_PI_Q30);   // [-pi, pi]
  // Fold to [-pi/2, pi/2], where CORDIC converges: sin and cos both change sign across a half turn.
  bool flip = false;
  if (a > HALF_PI_Q30) { a -= PI_Q30; flip = true; }
  else if (a < -HALF_PI_Q30) { a += PI_Q30; flip = true; }
  int32_t x = 652032874, y = 0, z = (int32_t)a;              // x starts at the CORDIC gain 0.60725...
  for (int i = 0; i < 30; ++i) {
    const int32_t t = i < 15 ? CAM_ATAN_Q30[i] : (int32_t)(1 << (30 - i));
    const int32_t xs = x >> i, ys = y >> i;
    if (z >= 0) { x -= ys; y += xs; z -= t; } else { x += ys; y -= xs; z += t; }
  }
  // CORDIC lands within about 32 Q30 steps; snap the ends so cos(0) is exactly 1 as cosf gives.
  static constexpr int32_t ONE_Q30 = 1 << 30, SNAP = 64;
  if (x > ONE_Q30 - SNAP) x = ONE_Q30;
  if (y > ONE_Q30 - SNAP) y = ONE_Q30; else if (y < -ONE_Q30 + SNAP) y = -ONE_Q30;
  if (x < SNAP && x > -SNAP) x = 0;
  if (y < SNAP && y > -SNAP) y = 0;
  s = flip ? -y : y;
  c = flip ? -x : x;
}

// v (Q30) * num / den, as Q16 truncated toward zero.
static inline int32_t camScaleQ30(int64_t v, uint32_t num, uint32_t den) {
  const bool neg = v < 0;
  const uint64_t m = neg ? (uint64_t)-v : (uint64_t)v;
  const int32_t r = (int32_t)(((m * num) / den) >> 14);
  return neg ? -r : r;
}
// a * b for two Q30 values, as Q30 truncated toward zero.
static inline int64_t camMulQ30(int32_t a, int32_t b) {
  const int64_t p = (int64_t)a * b;
  return p < 0 ? -(int64_t)((uint64_t)-p >> 30) : (int64_t)((uint64_t)p >> 30);
}

static RenderCamera renderCameraFromPlayer() {
  RenderCamera cam;
  camSinCos(player.pitch, cam.sin_pitch, cam.cos_pitch);
  camSinCos(player.yaw, cam.sin_yaw, cam.cos_yaw);
  const int32_t sp = cam.sin_pitch, cp = cam.cos_pitch, sy = cam.sin_yaw, cy = cam.cos_yaw;

  cam.eye_x = (int32_t)floatBitsToFixed(player.x, FP_SHIFT);
  cam.eye_z = (int32_t)floatBitsToFixed(player.z, FP_SHIFT);
  // player.y + 1.62f is a float add, so round the exact sum the way it does before truncating to Q20.
  static constexpr int64_t EYE_HEIGHT_Q40 = (int64_t)13589545 << 17;   // 1.62f = 13589545 * 2^-23
  {
    const int64_t v = camRoundLikeFloat(floatBitsToFixed(player.y, 40) + EYE_HEIGHT_Q40);
    const int32_t m = (int32_t)((uint64_t)(v < 0 ? -v : v) >> (40 - FP_SHIFT));   // truncate toward zero
    cam.eye_y = v < 0 ? -m : m;
  }

  // Forward = (cp*cy, sp, cp*sy). Right and up are scaled by fov_pct / 100 (and the aspect ratio for right);
  // the per-pixel steps multiply by 2 / SCREEN_W or 2 / VIEW_H, so both reduce to * 2 * fov_pct / (100 * VIEW_H).
  const uint32_t fov_num = 2u * (uint32_t)cfg.fov_pct, fov_den = 100u * (uint32_t)VIEW_H;
  cam.fwd_x = camScaleQ30(camMulQ30(cp, cy), 1, 1);
  cam.fwd_y = camScaleQ30(sp, 1, 1);
  cam.fwd_z = camScaleQ30(camMulQ30(cp, sy), 1, 1);
  cam.right_x = camScaleQ30(-(int64_t)sy, fov_num, fov_den);
  cam.right_z = camScaleQ30(cy, fov_num, fov_den);
  cam.up_x = camScaleQ30(-camMulQ30(sp, cy), fov_num, fov_den);
  cam.up_y = camScaleQ30(cp, fov_num, fov_den);
  cam.up_z = camScaleQ30(-camMulQ30(sp, sy), fov_num, fov_den);

  // tan(pitch) in Q16; cos(pitch) stays above 0.3 at the 1.25 rad pitch limit, the clamp only guards odd input.
  {
    const uint32_t as = (uint32_t)(sp < 0 ? -sp : sp), ac = (uint32_t)(cp < 0 ? -cp : cp);
    const uint64_t t = ac ? ((uint64_t)as << 16) / ac : 0x7FFFFFFFu;
    const int32_t tq = t > 0x7FFFFFFu ? 0x7FFFFFF : (int32_t)t;
    cam.tan_pitch = ((sp < 0) != (cp < 0)) ? -tq : tq;
  }
  cam.slope_step = (int32_t)(((fov_num << 16) + fov_den / 2u) / fov_den);
  return cam;
}

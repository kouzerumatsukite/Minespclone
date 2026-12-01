#pragma once
// Deterministic integer hash, seed derivation and value noise.
// No engine state or platform dependencies. Scales must be positive.
#include <stdint.h>

static uint32_t deriveSeed(uint32_t parent,uint32_t tag){
  uint32_t h=parent^tag; h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16);
}

static inline uint32_t hash2d(uint32_t x, uint32_t y, uint32_t seed) {
  uint32_t h = x * 374761393U + y * 668265263U + seed * 1442695041U;
  h = (h ^ (h >> 13)) * 1274126177U;
  return h ^ (h >> 16);
}

// V59 deterministic integer value noise. Floor division is explicit for negative coordinates.
static int noiseCell(int x,int scale){int q=x/scale;return q-(x%scale<0);}
static int noiseLerp(int a,int b,int t){return a+(b-a)*t/256;}
static int noiseFade(int t){return t*t*(768-2*t)/65536;}
static int noise2(int x,int z,int scale,uint32_t seed){
  int ix=noiseCell(x,scale),iz=noiseCell(z,scale);
  int u=noiseFade((x-ix*scale)*256/scale),v=noiseFade((z-iz*scale)*256/scale);
  auto n=[&](int a,int b){return int(hash2d(a,b,seed)&255)-128;};
  return noiseLerp(noiseLerp(n(ix,iz),n(ix+1,iz),u),noiseLerp(n(ix,iz+1),n(ix+1,iz+1),u),v);
}
static int noise3(int x,int y,int z,int scale,uint32_t seed){
  int iy=noiseCell(y,scale),t=noiseFade((y-iy*scale)*256/scale);
  return noiseLerp(noise2(x,z,scale,seed+uint32_t(iy)*719U),noise2(x,z,scale,seed+uint32_t(iy+1)*719U),t);
}

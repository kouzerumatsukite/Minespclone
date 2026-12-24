#include "../../firmware/minespclone/src/core/noise.h"
#include <cassert>
#include <cstdio>
int main(){
 assert(noiseCell(-1,8)==-1 && noiseCell(-8,8)==-1 && noiseCell(-9,8)==-2);
 assert(noiseCell(7,8)==0 && noiseCell(8,8)==1);
 assert(noiseFade(0)==0 && noiseFade(256)==256);
 for(int s=8;s<=1024;s*=2) for(int x=-32;x<=32;++x) for(int z=-32;z<=32;++z){
  uint32_t seed=deriveSeed(12345,6789);
  assert(noise2(x*s,z*s,s,seed)==int(hash2d(x,z,seed)&255)-128);
  int a=noise3(x,7,z,s,seed);assert(a>=-128 && a<=127);
 }
 puts("Standalone noise header: negative coordinates, interpolation endpoints, lattice samples and noise range passed");
}

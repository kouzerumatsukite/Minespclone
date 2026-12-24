#include "../../firmware/minespclone/src/core/codec.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){uint8_t raw[256],enc[260],dec[256];unsigned seed=1;for(int t=0;t<20000;t++){for(int i=0;i<256;i++){seed=seed*1664525u+1013904223u;raw[i]=t<16?t*17:t<32?(seed>>24)&0x11:seed>>24;}unsigned n=voxelcodec::encode(raw,enc),c[3];assert(n<=260&&n>0);assert(voxelcodec::decode(enc,n,dec,c)&&!memcmp(raw,dec,256));assert(c[0]+c[1]+c[2]==512);assert(!voxelcodec::decode(enc,n-1,dec));}puts("20000 codec round trips and truncated stream checks passed");}

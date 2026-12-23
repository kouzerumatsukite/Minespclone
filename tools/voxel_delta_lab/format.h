#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include "../../firmware/minespclone/codec.h"

namespace delta_lab {
using Raw = std::array<uint8_t, 256>;
struct Frame {
  uint8_t header[10], payload[260];
  unsigned size;
};
inline void full(Frame& f, unsigned key, const Raw& raw) {
  regionstore::Record r;
  regionstore::encodeRecord(r, key, raw.data());
  std::memcpy(f.header, r.h, 10);
  std::memcpy(f.payload, r.buf, r.n);
  f.size = r.n;
}
inline void delta(Frame& f, unsigned key, unsigned voxel, unsigned material) {
  f.header[0]='M'; f.header[1]='D'; f.header[2]=key; f.header[3]=1;
  f.header[4]=3; f.header[5]=0;
  f.payload[0]=voxel; f.payload[1]=voxel>>8; f.payload[2]=material;
  f.size=3;
  regionstore::put32(f.header+6, regionstore::checksum(key, f.payload, 3));
}
// Returns 0 for an incomplete tail, -1 for corruption, 1 for a valid frame.
inline int parse(const uint8_t* h, unsigned available, unsigned& size) {
  if (available<10) return 0;
  if(h[0]!='M' || (h[1]!='R' && h[1]!='D') || h[2]>=64 || h[3]!=1) return -1;
  size=h[4]|unsigned(h[5])<<8;
  if(size>260 || (h[1]=='D' && size!=3)) return -1;
  if(available<10+size) return 0;
  if(regionstore::checksum(h[2],h+10,size)!=regionstore::read32(h+6)) return -1;
  if(h[1]=='D' && (h[11]>1 || h[12]>15)) return -1;
  return 1;
}
inline void setVoxel(Raw& raw,unsigned index,unsigned value) {
  unsigned shift=4*(index&1);
  raw[index/2]=uint8_t((raw[index/2]&~(15u<<shift))|((value&15u)<<shift));
}
inline bool apply(const uint8_t* h, unsigned size, Raw& raw, bool& present) {
  if(h[1]=='D') {
    if(!present) return false;
    setVoxel(raw,h[10]|unsigned(h[11])<<8,h[12]);
    return true;
  }
  if(!size) raw.fill(0);
  else if(!voxelcodec::decode(h+10,size,raw.data())) return false;
  present=true;
  return true;
}
// Select a delta only for an exact single-voxel change with a known base.
inline bool singleChange(const Raw& before,const Raw& after,unsigned& index,unsigned& value) {
  unsigned found=0;
  for(unsigned i=0;i<512;++i) {
    unsigned a=voxelcodec::get(before.data(),i), b=voxelcodec::get(after.data(),i);
    if(a!=b) {if(found++) return false; index=i; value=b;}
  }
  return found==1;
}
}

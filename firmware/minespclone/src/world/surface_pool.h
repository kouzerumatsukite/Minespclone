#pragma once
// Exact half-record extension, selected solely by the record's own mode byte.
// No per-column tag or extra allocation. Included after BinarySubChunk.
struct SurfacePoolChoice {
  uint8_t a,b,count;
  bool surface;
  constexpr SurfacePoolChoice(uint8_t a_=0,uint8_t b_=0,uint8_t n_=0,bool s_=false)
    : a(a_),b(b_),count(n_),surface(s_) {}
};
static inline unsigned surfacePoolCount(const BinarySubChunk &b) {return (b.mode>>3)&15U;}
// Sorted overrides store a 9-bit raw voxel index and 8-bit material.
// Both maximum lists end before the mode flags; use byte accesses on Xtensa.
static inline unsigned surfacePoolException(const BinarySubChunk &b,unsigned k,bool surface) {
  const unsigned bit=17*k, pos=(surface?8U:0U)+(bit>>3);
  const uint8_t *p=reinterpret_cast<const uint8_t*>(&b)+88+pos;
  return ((unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16))>>(bit&7))&0x1FFFFU;
}
static inline uint8_t surfacePoolDefault(const BinarySubChunk &b,int c,int y,bool surface) {
  const unsigned mask=b.bits[c];
  if(!surface)return b.pal[(mask>>y)&1U];
  if(!(mask&(1U<<y)))return 0;
  // Top is the highest occupied bit, not the end of a solid column.
  return b.pal[!(mask>>(y+1)) && ((b.payload[c>>3]>>(c&7))&1U)];
}
static uint8_t __attribute__((noinline)) surfacePoolVoxel(const BinarySubChunk &b,int c,int y) {
  const bool surface=(b.mode&128U)!=0;
  const unsigned n=surfacePoolCount(b);
  const uint8_t base=surfacePoolDefault(b,c,y,surface);
  if(!n || !base)return base;
  const unsigned index=(y<<6)|c;
  // Small lists are cheap to scan; larger lists use a bounded binary search.
  if(n<=3) {
    for(unsigned k=0;k<n;++k) {
      const unsigned w=surfacePoolException(b,k,surface), at=w&511U;
      if(at==index)return uint8_t(w>>9);
      if(at>index)break;
    }
  } else {
    unsigned lo=0,hi=n;
    while(lo<hi) {
      unsigned mid=(lo+hi)>>1,w=surfacePoolException(b,mid,surface),at=w&511U;
      if(at==index)return uint8_t(w>>9);
      if(at<index)lo=mid+1;else hi=mid;
    }
  }
  return base;
}
// Raw engine codec has 16 material values, unlike the host survey's 256.
// 32 B histogram + 16 B top histogram, no 512-byte material expansion.
// Ordinary must preserve air with its selector; exceptions are always solid.
static bool __attribute__((noinline)) surfacePoolChoose(const uint8_t raw[256],int cap,SurfacePoolChoice &out) {
  uint16_t hist[16]={}; uint8_t tops[16]={};
  for(unsigned i=0;i<256;++i){++hist[raw[i]&15U];++hist[raw[i]>>4];}
  int best=cap+1;
  for(unsigned a=0;a<16;++a)if(hist[a]&&(!hist[0]||a==0))
    for(unsigned b=a+1;b<16;++b)if(hist[b]) {
      int miss=512-hist[a]-hist[b];
      if(miss<best){best=miss;out={uint8_t(a),uint8_t(b),uint8_t(miss),false};}
    }
  if(best==0)return true;
  for(int c=0;c<64;++c)for(int y=7;y>=0;--y) {
    uint8_t id=rawVoxelAt(raw,(y<<6)|c);
    if(id){++tops[id];break;}
  }
  for(unsigned a=1;a<16;++a)if(hist[a])
    for(unsigned b=1;b<16;++b)if(a!=b&&tops[b]) {
      int miss=512-hist[0]-hist[a]-tops[b];
      if(miss<best && miss<=11) {
        best=miss;out={uint8_t(a),uint8_t(b),uint8_t(miss),true};
        if(!best)return true;
      }
    }
  return best<=cap;
}
// Only called after classification of the same immutable raw bytes and
// allocation success. All exceptions have nonzero base and material;
// no encoding failure can occur after ownership commits.
static void __attribute__((noinline)) surfacePoolStore(BinarySubChunk &b,const uint8_t raw[256],const SurfacePoolChoice &choice) {
  memset(&b,0,sizeof b);b.pal[0]=choice.a;b.pal[1]=choice.b;
  for(int i=0;i<512;++i) {
    const uint8_t id=rawVoxelAt(raw,i);
    const int c=i&63,x=c&7,z=c>>3,y=i>>6;
    const uint8_t mask=uint8_t(1U<<y);
    if(choice.surface?id!=0:(id==choice.b || (!choice.a&&id)))b.bits[c]|=mask;
    if(id){b.y4[(z>>2)*2+(x>>2)]|=mask;b.y2[(z>>1)*4+(x>>1)]|=mask;b.y_summary|=mask;b.l3=1;}
  }
  if(choice.surface)for(int c=0;c<64;++c)if(b.bits[c]) {
    const int y=31-__builtin_clz(unsigned(b.bits[c]));
    if(rawVoxelAt(raw,(y<<6)|c)==choice.b)b.payload[c>>3]|=uint8_t(1U<<(c&7));
  }
  unsigned n=0;
  for(int i=0;i<512;++i) {
    const uint8_t id=rawVoxelAt(raw,i);
    if(id==surfacePoolDefault(b,i&63,i>>6,choice.surface))continue;
    // An exception may cross into the final mode byte, whose low three
    // bits are reserved for data (11th surface entry).
    const unsigned bit=17*n++,pos=(choice.surface?8U:0U)+(bit>>3);
    const unsigned w=(unsigned(i)|(unsigned(id)<<9))<<(bit&7);
    // Last entry may end in byte 119. Access via the object representation
    // rather than indexing outside the payload array.
    uint8_t *bytes=reinterpret_cast<uint8_t*>(&b);
    const unsigned offset=88+pos;
    bytes[offset]|=uint8_t(w);
    bytes[offset+1]|=uint8_t(w>>8);
    bytes[offset+2]|=uint8_t(w>>16);
  }
  b.mode=uint8_t((b.mode&7U)|(choice.surface?128U:0U)|(n<<3));
}

#pragma once
// Included inside regionstore, after CacheEntry and regionReadScratch.
// Experimental 4 KiB logical segments, only for NEW tall-world dirty files.
// Older R55 readers reject their non-MR magic in the tall namespace.
namespace segment {
static constexpr uint32_t span=4096, headerBytes=20;
static constexpr uint8_t sparse=4, relative=8;
static uint32_t crc(const uint8_t* p,unsigned n){
 uint32_t c=0xffffffffU;
 while(n--){c^=*p++;for(unsigned j=0;j<8;++j)c=(c>>1)^(0xedb88320U&uint32_t(0U-(c&1U)));}
 return ~c;
}
static bool magicPrefix(const uint8_t* p,unsigned n){
 const uint8_t magic[5]={'R','5','S','1',1};
 if(n>5)n=5;return !memcmp(p,magic,n);
}
static unsigned widthFor(uint32_t value){return value<=0xffU?1:value<=0xffffU?2:value<=0xffffffU?3:4;}
static unsigned makePayload(const uint32_t* offsets,uint8_t* out,uint8_t& mode){
 uint32_t lo=0xffffffffU,hi=0;unsigned count=0;
 for(unsigned k=0;k<64;++k)if(offsets[k]){uint32_t v=offsets[k];if(v<lo)lo=v;if(v>hi)hi=v;++count;}
 if(!count){mode=0;return 0;}
 unsigned best=257;mode=0;
 // Direct and dense win ties; 1–4 byte widths plus optional base.
 for(unsigned rel=0;rel<2;++rel)for(unsigned sp=0;sp<2;++sp){
  unsigned w=widthFor(rel?hi-lo+1:hi);
  unsigned bytes=(rel?4:0)+(sp?8:0)+(sp?count:64)*w;
  if(bytes<best){best=bytes;mode=uint8_t((w-1)|(sp?sparse:0)|(rel?relative:0));}
 }
 unsigned pos=0,w=(mode&3)+1;
 if(mode&relative){put32(out,lo);pos=4;}
 unsigned bitmap=pos;if(mode&sparse){memset(out+pos,0,8);pos+=8;}
 for(unsigned k=0;k<64;++k){
  uint32_t v=offsets[k];if(mode&sparse){if(!v)continue;out[bitmap+k/8]|=uint8_t(1U<<(k&7));}
  if(v&&(mode&relative))v=v-lo+1;
  for(unsigned b=0;b<w;++b)out[pos++]=uint8_t(v>>(8*b));
 }
 return pos;
}
static bool restorePayload(const uint8_t* in,unsigned n,uint8_t mode,uint32_t covered,uint32_t* out){
 memset(out,0,64*sizeof(uint32_t));if(!n)return mode==0&&covered==0;
 if(mode&~15U)return false;unsigned w=(mode&3)+1,pos=0,bitmap=0;uint32_t base=0;
 if(mode&relative){if(n<4)return false;base=read32(in);if(!base||base>covered)return false;pos=4;}
 if(mode&sparse){if(n-pos<8)return false;bitmap=pos;pos+=8;}
 for(unsigned k=0;k<64;++k){
  if((mode&sparse)&&!(in[bitmap+k/8]&(1U<<(k&7))))continue;
  if(n-pos<w)return false;uint32_t v=0;
  for(unsigned b=0;b<w;++b)v|=uint32_t(in[pos++])<<(8*b);
  if(!v){if(mode&sparse)return false;continue;}
  if(mode&relative){if(v-1>0xffffffffU-base)return false;v=base+v-1;}
  // Stored offsets are physical position + 1. Checkpoint framing and the
  // referenced record's key, length and checksum are checked at lookup.
  if(v<=headerBytes||v>covered||covered-(v-1)<10)return false;
  out[k]=v;
 }
 return pos==n;
}
static bool writeCheckpoint(PlatformFile& f,const char* path,uint32_t start,const uint32_t* offsets){
 uint8_t h[headerBytes]={ 'R','5','S','1',1 },mode=0;
 uint8_t* payload=regionReadScratch.table;
 unsigned n=makePayload(offsets,payload,mode);
 // The initial segment must be empty; subsequent checkpoints cover all
 // previous segments. The header CRC separately authenticates framing.
 if((start==0&&n)||(start!=0&&!n)||n>256)return false;
 h[5]=mode;h[6]=uint8_t(n);h[7]=uint8_t(n>>8);put32(h+8,start);
 put32(h+12,crc(payload,n));put32(h+16,crc(h,16));
 return platformFileWrite(f,h,headerBytes,path)==headerBytes&&(!n||platformFileWrite(f,payload,n,path)==n);
}
enum HeaderResult { Good, Torn, DamagedPayload, Bad };
struct OpenRead {
 PlatformFile f;const char* path;
 explicit OpenRead(const char* p):f(platformOpen(p,"r")),path(p){}
 ~OpenRead(){if(f)platformFileClose(f,path);}
};
static HeaderResult checkpoint(OpenRead& r,uint32_t start,uint32_t end,uint32_t& cursor,uint32_t* offsets){
 if(!r.f||start>end||(start&&!platformFileSeek(r.f,start,PLATFORM_SEEK_CUR,r.path)))return Bad;
 uint8_t h[headerBytes];unsigned avail=end-start<headerBytes?end-start:headerBytes;
 if(!avail||platformFileRead(r.f,h,avail,r.path)!=int(avail))return Bad;
 if(!magicPrefix(h,avail))return Bad;
 if(avail<headerBytes)return Torn;
 unsigned n=unsigned(h[6])|(unsigned(h[7])<<8);
 if(read32(h+16)!=crc(h,16)||read32(h+8)!=start||n>256||(h[5]&~15U)||(!start&&(n||h[5]))||(start&&!n))return Bad;
 if(end-start-headerBytes<n)return Torn;
 uint8_t* payload=regionReadScratch.table;
 if(n&&platformFileRead(r.f,payload,n,r.path)!=int(n))return Bad;
 cursor=start+headerBytes+n;
 if(read32(h+12)!=crc(payload,n))return DamagedPayload;
 if(!restorePayload(payload,n,h[5],start,offsets))return Bad;
 return Good;
}
// The file is already positioned at cursor. Read only inside this segment.
// Incomplete physical EOF is repairable; short I/O with bytes still promised
// by the file size is not, nor is an invalid complete header/payload.
static bool tail(OpenRead& f,CacheEntry& e,uint32_t cursor,uint32_t end){
 Record& r=regionReadScratch.record;
 uint32_t limit=(cursor&~(span-1))+span;
 // Handle the exact 4 GiB endpoint without unsigned wrapping.
 if(limit<cursor)limit=0xffffffffU;
 uint32_t stop=end<limit?end:limit;
 while(cursor<stop){
  unsigned avail=stop-cursor<10?stop-cursor:10;
  if(platformFileRead(f.f,r.h,avail,f.path)!=int(avail))return false;
  if(!r.h[0]){
   uint32_t gap=limit-cursor;
   // Padding is allowed only where a maximum-size MR record would not fit.
   if(gap>=270)return false;
   for(unsigned i=0;i<avail;++i)if(r.h[i])return false;
   uint32_t count=stop-cursor-avail;
   uint8_t* pad=regionReadScratch.table;
   if(count&&platformFileRead(f.f,pad,count,f.path)!=int(count))return false;
   for(unsigned i=0;i<count;++i)if(pad[i])return false;
   e.end=stop==limit?limit:cursor;e.torn=stop!=limit;e.clean=!e.torn;return true;
  }
  if(r.h[0]!='M'||(avail>=2&&r.h[1]!='R'))return false;
  if(avail<10){if(stop!=end||stop==limit)return false;e.end=cursor;e.torn=true;e.clean=false;return true;}
  readRecordLength(r);
  if(!validRecordHeader(r)||10U+r.n>limit-cursor)return false;
  if(10U+r.n>stop-cursor){if(stop!=end||stop==limit)return false;e.end=cursor;e.torn=true;e.clean=false;return true;}
  if(platformFileRead(f.f,r.buf,r.n,f.path)!=int(r.n)||checksum(r.h[2],r.buf,r.n,platformYield)!=read32(r.h+6))return false;
  e.offsets[r.h[2]]=cursor+1;cursor+=10U+r.n;++cacheStats.records;platformYield();
 }
 e.end=stop;e.clean=true;e.torn=false;return true;
}
static bool rebuild(const char* p,uint32_t end,CacheEntry& e){
 uint32_t start=(end-1)&~(span-1),cursor=0;
 HeaderResult result=Bad;
 {
  OpenRead f(p);result=checkpoint(f,start,end,cursor,e.offsets);
  if(result==Good)return tail(f,e,cursor,end);
  if(result==Bad)return false;
 }
 if(!start){if(result!=Torn)return false;e.end=0;e.clean=false;e.torn=true;return true;}
 // A partial newest header/payload cannot have acknowledged following
 // edits. With independently protected framing, an intact header whose
 // payload CRC failed can instead be skipped and ALL actual edits replayed.
 {
  OpenRead prev(p);uint32_t previous=start-span;
  if(checkpoint(prev,previous,start,cursor,e.offsets)!=Good||!tail(prev,e,cursor,start)||!e.clean||e.end!=start)return false;
 }
 if(result==Torn){e.end=start;e.clean=false;e.torn=true;return true;}
 {
  OpenRead f(p);uint32_t after=0;
  // No offset table writes occur for DamagedPayload.
  if(checkpoint(f,start,end,after,e.offsets)!=DamagedPayload)return false;
  return tail(f,e,after,end);
 }
}
static bool prepareAppend(PlatformFile& f,const char* p,CacheEntry& e,unsigned recordBytes,uint32_t& pos){
 RegionScratchLock lock(regionReadScratchBusy);if(!lock.acquired)return false;
 uint32_t rem=span-(pos&(span-1));
 if(rem<recordBytes){
  if(pos>0xfffffffeU-rem)return false;
  // rem < 270; table holds 260, so write a bounded second piece if needed.
  uint8_t* pad=regionReadScratch.table;memset(pad,0,HEAD);
  unsigned first=rem>HEAD?HEAD:rem;
  if(platformFileWrite(f,pad,first,p)!=first)return false;
  if(rem>first&&platformFileWrite(f,pad,rem-first,p)!=rem-first)return false;
  pos+=rem;
 }
 if(!(pos&(span-1))){
  if(pos>0xfffffffeU-headerBytes-256-recordBytes)return false;
  if(!writeCheckpoint(f,p,pos,e.offsets))return false;
  uint8_t mode=0;pos+=headerBytes+makePayload(e.offsets,regionReadScratch.table,mode);
 }
 return pos<=0xfffffffeU-recordBytes;
}
} // namespace segment

#pragma once
// Standalone #151 format. Uses the measured file API and codec from Luna's harness.
namespace bank64 {
using namespace lab;
using lab::Raw;
using lab::get;
using lab::put;
static constexpr unsigned rootBytes = 28, prefix = 8 + 2 * rootBytes;
static constexpr unsigned header = 16, maxPayload = 270 + 64 * 5;
static constexpr uint32_t magic = 0x32423652U; // R6B2, experiment only
struct Root {
 uint32_t sequence = 0, end = prefix;
 uint32_t head[4] = {};
};
struct Index {
 uint32_t offset[64] = {};
 uint8_t key[64] = {};
 unsigned count = 0;
 uint32_t find(unsigned k) const {
  for (unsigned i=0;i<count && key[i]<=k;++i) if (key[i]==k) return offset[i];
  return 0;
 }
 void set(unsigned k,uint32_t at) {
  unsigned i=0;
  while(i<count && key[i]<k) ++i;
  if(i==count || key[i]!=k) {
   assert(count<64);
   for(unsigned j=count;j>i;--j){key[j]=key[j-1];offset[j]=offset[j-1];}
   key[i]=uint8_t(k);++count;
  }
  offset[i]=at;
 }
};
struct Scratch {
 uint8_t frame[header+maxPayload];
 regionstore::Record record;
};
static uint32_t checksum(const uint8_t* p,unsigned n,uint32_t v=2166136261U) {
 for(unsigned i=0;i<n;++i) v=(v^p[i])*16777619U;
 return v;
}
static bool at(PlatformFile& f,uint32_t pos) {
 return measuredSeek(f,pos,SEEK_SET);
}
static void packRoot(uint8_t* p,const Root& r) {
 put(p,r.sequence);put(p+4,r.end);
 for(unsigned i=0;i<4;++i) put(p+8+4*i,r.head[i]);
 put(p+24,checksum(p,24));
}
static bool unpackRoot(const uint8_t* p,uint32_t size,Root& r) {
 if(get(p+24)!=checksum(p,24))return false;
 r.sequence=get(p);r.end=get(p+4);
 if(r.end<prefix || r.end>size)return false;
 for(unsigned i=0;i<4;++i) {
  r.head[i]=get(p+8+4*i);
  if(r.head[i] && (r.head[i]<prefix || r.head[i]>=r.end))return false;
 }
 return true;
}
static uint32_t frameChecksum(const uint8_t* p,unsigned n) {
 return checksum(p+12,n+4,checksum(p,8));
}
static constexpr unsigned maxInterval=16;
struct Store {
 Scratch* work;
 Root root;
 Index index;
 int indexed=-1;
 bool opened=false;
 unsigned interval, depth=0;
 explicit Store(Scratch* scratch,unsigned every=8):work(scratch),interval(every) {
  assert(interval>=1&&interval<=maxInterval);
 }
 void cold(){opened=false;indexed=-1;}
 // 0 means incomplete suffix, -1 means malformed or unreadable.
 int frame(PlatformFile& f,uint32_t pos,uint32_t end) {
  auto* p=work->frame;
  if(pos>end)return -1;
  if(end-pos<header)return 0;
  if(!at(f,pos)||measuredRead(f,p,header)!=int(header))return -1;
  const unsigned n=get(p),bank=p[4],count=p[5],rec=p[6]|(unsigned(p[7])<<8);
  if(bank>=4 || count>64 || rec<10 || rec>270 || n!=rec+5*count)return -1;
  if(end-pos-header<n)return 0;
  if(measuredRead(f,p+header,n)!=int(n) ||
     get(p+8)!=frameChecksum(p,n))return -1;
  ++io.scanned;
  return 1;
 }
 bool recover(PlatformFile& f) {
  const size_t size=measuredSize(f);
  uint8_t bytes[prefix];
  if(size<prefix || size>UINT32_MAX || !at(f,0) ||
     measuredRead(f,bytes,prefix)!=int(prefix) || get(bytes)!=magic || get(bytes+4)!=1)return false;
  Root a,b;
  const bool va=unpackRoot(bytes+8,uint32_t(size),a);
  const bool vb=unpackRoot(bytes+8+rootBytes,uint32_t(size),b);
  root=va&&(!vb||a.sequence>=b.sequence)?a:vb?b:Root{};
  while(root.end<size) {
   const int state=frame(f,root.end,uint32_t(size));
   if(state<0)return false;
   if(!state)break;
   const auto* p=work->frame;
   root.head[p[4]]=root.end;
   root.end+=header+get(p);
   if(root.sequence==UINT32_MAX)return false;
   ++root.sequence;
  }
  opened=true;
  return true;
 }
 bool loadIndex(PlatformFile& f,unsigned bank) {
  if(indexed==int(bank))return true;
  indexed=-1;index.count=0;depth=0;
  uint32_t pos=root.head[bank];
  uint32_t offsets[maxInterval-1];
  uint8_t keys[maxInterval-1];
  while(pos) {
   if(frame(f,pos,root.end)!=1 || work->frame[4]!=bank)return false;
   const auto* p=work->frame;
   const unsigned rec=p[6]|(unsigned(p[7])<<8);
   const auto* voxel=p+header;
   if(voxel[0]!='M'||voxel[1]!='R'||voxel[3]!=1||voxel[2]>>6!=bank||
      10U+voxel[4]+256U*voxel[5]!=rec)return false;
   const uint32_t prev=get(p+12);
   if(p[5]) {
    if(prev)return false;
    index.count=p[5];
    const auto* entries=voxel+rec;
    for(unsigned i=0;i<index.count;++i){
     const uint8_t k=entries[5*i];
     const uint32_t where=get(entries+5*i+1);
     if(k>=64 || (i&&index.key[i-1]>=k) || where<prefix || where>pos)return false;
     index.key[i]=k;index.offset[i]=where;
    }
    if(index.find(voxel[2]&63U)!=pos)return false;
    break;
   }
   if(depth>=maxInterval-1||prev<prefix||prev>=pos)return false;
   keys[depth]=voxel[2]&63U;offsets[depth]=pos;++depth;
   pos=prev;
  }
  for(unsigned i=depth;i>0;--i)index.set(keys[i-1],offsets[i-1]);
  indexed=int(bank);
  return true;
 }
 static void side(char* dst,const char* path,const char* extension) {
  snprintf(dst,96,"%s%s",path,extension);
 }
 static PlatformFile openRead(const char* path) {
  if(measuredExists(path))return measuredOpen(path,"r");
  char bak[96];side(bak,path,".bak");
  return measuredOpen(bak,"r");
 }
 int read(const char* path,unsigned k,Raw& out) {
  if(!work || k>=256)return -1;
  auto f=openRead(path);
  if(!f) {
   char bak[96];side(bak,path,".bak");
   return measuredExists(path)||measuredExists(bak)?-1:0;
  }
  int result=-1;
  if((opened||recover(f))&&loadIndex(f,k>>6)) {
   const uint32_t pos=index.find(k&63U);
   if(!pos) result=0;
   else {
    auto& r=work->record;
    if(at(f,pos+header)&&measuredRead(f,r.h,10)==10) {
     regionstore::readRecordLength(r);
     if(r.h[0]=='M'&&r.h[1]=='R'&&r.h[2]==k&&r.h[3]==1&&r.n<=260 &&
        uint64_t(pos)+header+10+r.n<=root.end &&
        (!r.n||measuredRead(f,r.buf,r.n)==int(r.n)) &&
        regionstore::checksum(k,r.buf,r.n)==get(r.h+6) &&
        regionstore::decode(r,out.data())) result=1;
    }
   }
  }
  measuredClose(f);
  if(result<0)cold();
  return result;
 }
 static bool initialize(const char* path) {
  auto f=measuredOpen(path,"w");
  if(!f)return false;
  uint8_t bytes[prefix]={};
  put(bytes,magic);put(bytes+4,1);packRoot(bytes+8,Root{});
  const bool wrote=measuredWrite(f,bytes,prefix)==prefix;
  return measuredFinish(f)&&wrote;
 }
 bool writeFrame(PlatformFile& f,unsigned k,const Raw& raw,bool forceCheckpoint=false) {
  auto& r=work->record;
  bool air=true;for(unsigned i=0;i<sizeof(raw.bytes);++i)if(raw.bytes[i]){air=false;break;}
  regionstore::encodeRecord(r,k,air?nullptr:raw.data());
  index.set(k&63U,root.end);
  auto* p=work->frame;
  const unsigned bank=k>>6;
  const bool checkpoint=forceCheckpoint||!root.head[bank]||depth+1>=interval;
  const unsigned entries=checkpoint?index.count:0;
  const unsigned rec=10+r.n,n=rec+5*entries;
  if(root.end>UINT32_MAX-header-n||root.sequence==UINT32_MAX)return false;
  put(p,n);p[4]=uint8_t(bank);p[5]=uint8_t(entries);p[6]=uint8_t(rec);p[7]=uint8_t(rec>>8);
  memcpy(p+header,r.h,10);
  memcpy(p+header+10,r.buf,r.n);
  for(unsigned i=0;i<entries;++i) {
   auto* entry=p+header+rec+5*i;
   entry[0]=index.key[i];put(entry+1,index.offset[i]);
  }
  put(p+12,checkpoint?0:root.head[bank]);
  put(p+8,frameChecksum(p,n));
  if(!at(f,root.end)||measuredWrite(f,p,header+n)!=header+n)return false;
  root.head[bank]=root.end;root.end+=header+n;++root.sequence;
  depth=checkpoint?0:depth+1;
  return true;
 }
 static bool publish(PlatformFile& f,const Root& r) {
  uint8_t bytes[rootBytes];packRoot(bytes,r);
  return at(f,8+(r.sequence&1U)*rootBytes)&&measuredWrite(f,bytes,rootBytes)==rootBytes;
 }
 bool append(const char* path,unsigned k,const Raw& raw) {
  if(!work||k>=256)return false;
  if(!measuredExists(path)) {
   char bak[96];side(bak,path,".bak");
   cold();
   if(measuredExists(bak)) {
    auto old=measuredOpen(bak,"r");
    if(!old)return false;
    const bool ok=recover(old);
    measuredClose(old);
    if(!ok||!measuredRename(bak,path)){cold();return false;}
   } else {
    char tmp[96];side(tmp,path,".tmp");
    if(!initialize(tmp)||!measuredRename(tmp,path))return false;
   }
  }
  auto f=measuredOpen(path,"r+");
  if(!f)return false;
  bool ok=(opened||recover(f))&&loadIndex(f,k>>6);
  if(ok&&measuredSize(f)!=root.end)ok=platformFileTruncate(f,root.end,path);
  if(ok)ok=writeFrame(f,k,raw);
  const bool durable=measuredFinish(f);
  if(!ok||!durable){cold();return false;}
  // A locator is a hint. Data is already durable and tail replay can find it.
  auto locator=measuredOpen(path,"r+");
  if(locator) {
   const bool published=publish(locator,root);
   const bool synced=measuredFinish(locator);
   if(!published||!synced)cold();
  } else cold();
  return true;
 }
 // Build the replacement with the same scratch buffer. During this phase
 // the source file and its selected index stay intact.
 bool compact(const char* path) {
  if(!work||!measuredExists(path))return false;
  char tmp[96],bak[96];side(tmp,path,".tmp");side(bak,path,".bak");
  auto src=measuredOpen(path,"r");
  cold();
  if(!src)return false;
  if(!recover(src)){measuredClose(src);return false;}
  if(!initialize(tmp)){measuredClose(src);return false;}
  auto dst=measuredOpen(tmp,"r+");
  if(!dst){measuredClose(src);return false;}
  Store output(work,interval);
  Raw raw;
  bool ok=true;
  for(unsigned bank=0;bank<4&&ok;++bank) {
   ok=loadIndex(src,bank);
   output.index.count=0;output.depth=0;
   for(unsigned i=0;ok&&i<index.count;++i) {
    const unsigned k=bank*64+index.key[i];
    ok=read(path,k,raw)==1&&output.writeFrame(dst,k,raw,i+1==index.count);
   }
  }
  measuredClose(src);
  if(ok)ok=publish(dst,output.root);
  const bool durable=measuredFinish(dst);
  cold();
  if(!ok||!durable)return false;
  if(measuredExists(bak)&&!measuredRemove(bak))return false;
  if(!measuredRename(path,bak))return false;
  if(!measuredRename(tmp,path))return false; // committed original is still available via .bak
  return measuredRemove(bak);
 }
};
static constexpr size_t workingPeak=sizeof(Scratch)+2*sizeof(Store)+sizeof(Raw)+prefix+192+maxInterval*5;
} // namespace bank64

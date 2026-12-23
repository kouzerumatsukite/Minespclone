#pragma once
// Standalone #157 format "R6T1": bank-local R64 with delta frames, periodic
// bank index frames and a periodic locator. Experimental, host harness only.
// Uses the measured file API, codec and record format from Luna's harness.
//
// File: [magic 'R6T1' u32][version u32][locator slot 0][locator slot 1][frames...]
// Locator slot (28 B): sequence, end, head[4], FNV checksum. A locator is only a
// hint: it always describes a state that an earlier edit already made durable,
// so it never needs its own sync and can never claim bytes that are not on disk.
// Frame (12 B header): n u32, bank u8, count u8, rec u16, checksum u32, then
//   payload n = rec + 5*count + 4: [record (rec B)] [count x (key u8, offset u32)] [idxPos u32]
//   data frame  (rec > 0): entries are the *delta* (keys changed since the bank's
//                          last index frame, including this frame), idxPos points
//                          to that index frame (0 = none yet, delta is complete).
//   index frame (rec = 0): entries are the full sparse index, idxPos = 0.
//   compaction frame (rec > 0, count 0): bare record, never a bank head.
// A bank is reopened from the head frame of that bank only: head (delta) + the one
// index frame it points to. The head is found from the locator plus a forward
// replay of at most limitLocator edits written after that locator.
namespace bank64t {
using lab::Raw;
using lab::get;
using lab::put;
static constexpr unsigned rootBytes = 28, prefix = 8 + 2 * rootBytes;
static constexpr unsigned header = 12, maxEntries = 64;
static constexpr unsigned maxPayload = 270 + maxEntries * 5 + 4;
static constexpr uint32_t magic = 0x31543652U; // R6T1, experiment only
struct Root {
 uint32_t sequence = 0, end = prefix;
 uint32_t head[4] = {};
};
struct Index {
 uint32_t offset[maxEntries] = {};
 uint8_t key[maxEntries] = {};
 unsigned count = 0;
 uint64_t dirty = 0; // local keys changed since the last index frame
 uint32_t idxPos = 0;
 uint32_t find(unsigned k) const {
  for (unsigned i=0;i<count && key[i]<=k;++i) if (key[i]==k) return offset[i];
  return 0;
 }
 void set(unsigned k,uint32_t at,bool mark) {
  unsigned i=0;
  while(i<count && key[i]<k) ++i;
  if(i==count || key[i]!=k) {
   assert(count<maxEntries);
   for(unsigned j=count;j>i;--j){key[j]=key[j-1];offset[j]=offset[j-1];}
   key[i]=uint8_t(k);++count;
  }
  offset[i]=at;
  if(mark) dirty|=1ULL<<k;
 }
 unsigned dirtyCount() const {return unsigned(__builtin_popcountll(dirty));}
 void reset(){count=0;dirty=0;idxPos=0;}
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
struct Store {
 Scratch* work;
 unsigned limitIndex, limitLocator; // I: distinct dirty keys per bank, P: edits per locator
 Root root;
 Index index;
 int indexed=-1;
 bool opened=false;
 unsigned tail=0;     // edits replayed or written since the locator on disk
 unsigned nextSlot=0; // locator slot that a publication overwrites
 Store(Scratch* scratch,unsigned i,unsigned p):work(scratch),limitIndex(i),limitLocator(p){
  assert(i>=1&&i<=maxEntries&&p>=1);
 }
 void cold(){opened=false;indexed=-1;tail=0;}
 // 1 valid, 0 incomplete suffix, -1 malformed or unreadable. Payload is left in work->frame.
 int frame(PlatformFile& f,uint32_t pos,uint32_t end) {
  auto* p=work->frame;
  if(pos>end)return -1;
  if(end-pos<header)return 0;
  if(!at(f,pos)||measuredRead(f,p,header)!=int(header))return -1;
  const unsigned n=get(p),bank=p[4],count=p[5],rec=p[6]|(unsigned(p[7])<<8);
  if(bank>=4 || count>maxEntries || (rec?(rec<10||rec>270):!count) || n!=rec+5*count+4)return -1;
  if(end-pos-header<n)return 0;
  if(measuredRead(f,p+header,n)!=int(n) ||
     get(p+8)!=checksum(p+header,n,checksum(p,8)))return -1;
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
  if(va&&(!vb||a.sequence>=b.sequence)){root=a;nextSlot=1;}
  else if(vb){root=b;nextSlot=0;}
  else {root=Root{};nextSlot=0;}
  tail=0;
  while(root.end<size) {
   const int state=frame(f,root.end,uint32_t(size));
   if(state<0)return false;
   if(!state)break;
   const auto* p=work->frame;
   root.head[p[4]]=root.end;
   root.end+=header+get(p);
   if(p[6]|p[7])++tail; // only record-carrying frames count as edits
  }
  opened=true;
  return true;
 }
 // Reads the bank's head frame and at most one index frame.
 bool loadIndex(PlatformFile& f,unsigned bank) {
  if(indexed==int(bank))return true;
  index.reset();
  const uint32_t pos=root.head[bank];
  if(pos) {
   if(frame(f,pos,root.end)!=1 || work->frame[4]!=bank)return false;
   const auto* p=work->frame;
   const unsigned count=p[5],rec=p[6]|(unsigned(p[7])<<8);
   const auto* entries=p+header+rec;
   const uint32_t idx=get(entries+5*count);
   for(unsigned i=0;i<count;++i){
    const uint8_t k=entries[5*i];
    const uint32_t where=get(entries+5*i+1);
    if(k>=64 || (i && entries[5*(i-1)]>=k) || where<prefix || where>pos)return false;
    index.set(k,where,rec!=0);
   }
   if(!rec) {
    if(idx)return false;
    index.idxPos=pos; // a bank head that is an index frame is complete
   } else if(idx) {
    if(idx<prefix || idx>=pos)return false;
    if(frame(f,idx,root.end)!=1)return false;
    const auto* q=work->frame;
    if(q[4]!=bank || (q[6]|q[7]) || get(q+header+5*q[5])!=0)return false;
    const unsigned n=q[5];
    for(unsigned i=0;i<n;++i){
     const uint8_t k=q[header+5*i];
     const uint32_t where=get(q+header+5*i+1);
     if(k>=64 || (i && q[header+5*(i-1)]>=k) || where<prefix || where>=idx)return false;
     if(!index.find(k))index.set(k,where,false); // a delta entry is newer
    }
    index.idxPos=idx;
   } else if(rec && !count) return false; // bare compaction frame is never a head
  }
  indexed=int(bank);
  return true;
 }
 static void side(char* dst,const char* path,const char* extension) {
  std::snprintf(dst,96,"%s%s",path,extension);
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
 // bare=true writes a compaction frame: record only, no delta.
 bool writeFrame(PlatformFile& f,unsigned k,const Raw& raw,bool bare=false) {
  auto& r=work->record;
  const bool air=std::all_of(raw.begin(),raw.end(),[](uint8_t v){return v==0;});
  regionstore::encodeRecord(r,k,air?nullptr:raw.data());
  const unsigned bank=k>>6,local=k&63U;
  const uint32_t pos=root.end;
  index.set(local,pos,!bare);
  auto* p=work->frame;
  const unsigned rec=10+r.n,count=bare?0:index.dirtyCount(),n=rec+5*count+4;
  if(pos>UINT32_MAX-header-n)return false;
  put(p,n);p[4]=uint8_t(bank);p[5]=uint8_t(count);p[6]=uint8_t(rec);p[7]=uint8_t(rec>>8);
  std::memcpy(p+header,r.h,10);
  std::memcpy(p+header+10,r.buf,r.n);
  auto* entry=p+header+rec;
  if(!bare)for(unsigned i=0;i<index.count;++i) {
   if(!((index.dirty>>index.key[i])&1))continue;
   entry[0]=index.key[i];put(entry+1,index.offset[i]);entry+=5;
  }
  put(entry,bare?0:index.idxPos);
  put(p+8,checksum(p+header,n,checksum(p,8)));
  if(!at(f,pos)||measuredWrite(f,p,header+n)!=header+n)return false;
  root.head[bank]=pos;root.end+=header+n;
  if(!bare&&index.dirtyCount()>=limitIndex)return writeIndexFrame(f,bank);
  return true;
 }
 bool writeIndexFrame(PlatformFile& f,unsigned bank) {
  auto* p=work->frame;
  const uint32_t pos=root.end;
  const unsigned count=index.count,n=5*count+4;
  if(!count||pos>UINT32_MAX-header-n)return false;
  put(p,n);p[4]=uint8_t(bank);p[5]=uint8_t(count);p[6]=0;p[7]=0;
  for(unsigned i=0;i<count;++i){
   auto* entry=p+header+5*i;
   entry[0]=index.key[i];put(entry+1,index.offset[i]);
  }
  put(p+header+5*count,0);
  put(p+8,checksum(p+header,n,checksum(p,8)));
  if(!at(f,pos)||measuredWrite(f,p,header+n)!=header+n)return false;
  root.head[bank]=pos;root.end+=header+n;
  index.idxPos=pos;index.dirty=0;
  return true;
 }
 // Publishes the state that the previous edit made durable. It rides in the
 // same sync as the next frame, so it adds bytes but no sync.
 bool publishLocator(PlatformFile& f,unsigned slot) {
  Root r=root;
  if(r.sequence==UINT32_MAX)return false;
  ++r.sequence;
  uint8_t bytes[rootBytes];packRoot(bytes,r);
  if(!at(f,8+slot*rootBytes)||measuredWrite(f,bytes,rootBytes)!=rootBytes)return false;
  root=r;nextSlot=slot^1U;tail=0;
  return true;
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
  if(ok&&tail>=limitLocator)ok=publishLocator(f,nextSlot);
  if(ok)ok=writeFrame(f,k,raw);
  const bool durable=measuredFinish(f);
  if(!ok||!durable){cold();return false;}
  ++tail;
  return true;
 }
 // Streams one bank at a time through the shared scratch. The source stays intact
 // until the synced replacement is renamed into place.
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
  Store output(work,limitIndex,limitLocator);
  Raw raw;
  bool ok=true;
  for(unsigned bank=0;bank<4&&ok;++bank) {
   ok=loadIndex(src,bank);
   output.index.reset();
   for(unsigned i=0;ok&&i<index.count;++i) {
    const unsigned k=bank*64+index.key[i];
    ok=read(path,k,raw)==1&&output.writeFrame(dst,k,raw,true);
   }
   if(ok&&output.index.count)ok=output.writeIndexFrame(dst,bank);
  }
  measuredClose(src);
  if(ok)ok=output.publishLocator(dst,1);
  const bool durable=measuredFinish(dst);
  cold();
  if(!ok||!durable)return false;
  if(measuredExists(bak)&&!measuredRemove(bak))return false;
  if(!measuredRename(path,bak))return false;
  if(!measuredRename(tmp,path))return false; // committed original is still available via .bak
  return measuredRemove(bak);
 }
};
static constexpr size_t workingPeak=sizeof(Scratch)+2*sizeof(Store)+sizeof(Raw)+prefix+192;
} // namespace bank64t

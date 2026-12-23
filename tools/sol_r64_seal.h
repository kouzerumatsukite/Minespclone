#pragma once
// Standalone #168 candidate "R6C2": R6C1 plus a seal frame after every edit and
// strict I/O-error handling (an unreadable file is never treated as a damaged one).
// Experimental, host harness only. Uses the measured file API, codec and record
// format from Luna's harness. Nothing in this file ever rewrites a byte in place.
//
// File: [magic 'R6C2' u32][version u32][frames...]   (8-byte prefix, written once)
// Frame: [12 B header][payload n bytes][trailer u32 = total frame length]
//   header: n u32, bank u8, count u8, rec u16, checksum u32 (FNV over header[0..8) + payload)
//   data frame   (bank 0-3, rec > 0): record, delta list (count x (key u8, offset u32)), idxPos u32.
//                 The delta holds the keys changed in this bank since its last index frame.
//   index frame  (bank 0-3, rec = 0, count > 0): the full sparse index of the bank, idxPos 0.
//   compaction   (bank 0-3, rec > 0, count 0): bare record, never a bank head.
//   checkpoint   (bank 4, rec 0, count 0, n 16): head[4] u32, the head frame of every bank.
//   seal         (bank 5, rec 0, count 0, n 0): 16 bytes, no payload. Written in the same write and
//                sync as every edit that is not followed by a checkpoint, so the last frame of the
//                file is never an edit and a damaged edit always has a valid frame after it.
// The trailer lets a reader walk backwards from the end of the file. A checkpoint is
// appended in the SAME write and sync as an edit, once every P edits, so it always
// describes a state that is durable together with it.
// Cold open: walk back from EOF over at most 2P-1 frames until a checkpoint (or the
// file prefix) is found. Fallback after a damaged tail: forward scan of the whole file.
namespace bank64s {
using lab::Raw;
using lab::get;
using lab::put;
static constexpr unsigned prefix = 8, header = 12, trailer = 4, maxEntries = 64;
static constexpr unsigned maxPayload = 270 + maxEntries * 5 + 4;
static constexpr unsigned maxFrame = header + maxPayload + trailer;
static constexpr unsigned sealBank = 5, sealFrame = header + trailer;
static constexpr unsigned ckptBank = 4, ckptPayload = 16, ckptFrame = header + ckptPayload + trailer;
// One edit writes at most: data frame, index frame, checkpoint. A torn tail can never be longer.
static constexpr unsigned maxWrite = 2 * maxFrame + ckptFrame;
static constexpr uint32_t magic = 0x32433652U; // R6C2, experiment only
struct Index {
 uint32_t offset[maxEntries] = {};
 uint8_t key[maxEntries] = {};
 unsigned count = 0;
 uint64_t dirty = 0;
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
 uint8_t frame[maxFrame];
 regionstore::Record record;
};
static uint32_t checksum(const uint8_t* p,unsigned n,uint32_t v=2166136261U) {
 for(unsigned i=0;i<n;++i) v=(v^p[i])*16777619U;
 return v;
}
// Test hook: fail the Nth seek or read (transient) or every one from the Nth on (persistent).
struct ReadFault {int at=0;bool persistent=false;int n=0;};
static ReadFault readFault;
static bool injected(){
 if(!readFault.at)return false;
 ++readFault.n;
 return readFault.persistent?readFault.n>=readFault.at:readFault.n==readFault.at;
}
static bool at(PlatformFile& f,uint32_t pos) {return measuredSeek(f,pos,SEEK_SET);}
static bool rat(PlatformFile& f,uint32_t pos) {return !injected()&&measuredSeek(f,pos,SEEK_SET);} // seek before a read
static int rd(PlatformFile& f,uint8_t* p,unsigned n) {return injected()?-1:measuredRead(f,p,n);}
// Structural check of a header already in p[0..header). total receives the whole frame size.
static bool plausible(const uint8_t* p,unsigned& total) {
 const unsigned n=get(p),bank=p[4],count=p[5],rec=p[6]|(unsigned(p[7])<<8);
 if(bank>sealBank)return false;
 if(bank==sealBank){if(count||rec||n)return false;}
 else if(bank==ckptBank){if(count||rec||n!=ckptPayload)return false;}
 else if(count>maxEntries || (rec?(rec<10||rec>270):!count) || n!=rec+5*count+4)return false;
 total=header+n+trailer;
 return true;
}
struct Store {
 Scratch* work;
 unsigned limitIndex, limitCheckpoint; // I: distinct dirty keys per bank, P: edits per checkpoint
 uint32_t end=prefix;                  // end of the last valid frame
 uint32_t head[4]={};
 Index index;
 int indexed=-1;
 bool opened=false;
 unsigned tail=0; // edits since the last checkpoint
 uint32_t chainLow=0; // lowest frame start that the backward walk validated from EOF (size if none)
 Store(Scratch* scratch,unsigned i,unsigned p):work(scratch),limitIndex(i),limitCheckpoint(p){
  assert(i>=1&&i<=maxEntries&&p>=1);
 }
 void cold(){opened=false;indexed=-1;tail=0;}
 // 1 valid, 0 incomplete (not enough bytes before limit), -1 malformed, -2 I/O error.
 // An I/O error says nothing about the file and must never lead to a truncate or rewrite.
 // Whole frame is left in work->frame. total receives its length when the header was plausible.
 int frame(PlatformFile& f,uint32_t pos,uint32_t limit,unsigned* totalOut=nullptr) {
  auto* p=work->frame;
  unsigned total=0;
  if(totalOut)*totalOut=0;
  if(pos>limit)return -1;
  if(limit-pos<header)return 0;
  if(!rat(f,pos)||rd(f,p,header)!=int(header))return -2;
  if(!plausible(p,total))return -1;
  if(totalOut)*totalOut=total;
  if(limit-pos<total)return 0;
  const unsigned n=get(p);
  if(rd(f,p+header,n+trailer)!=int(n+trailer))return -2;
  if(get(p+8)!=checksum(p+header,n,checksum(p,8)) || get(p+header+n)!=total)return -1;
  ++io.scanned;
  return 1;
 }
 // Fast path: walk back from EOF until a checkpoint or the prefix. 1 ok, 0 damaged tail (use the
 // fallback), -2 I/O error (give up, touch nothing).
 int walkBack(PlatformFile& f,uint32_t size) {
  uint32_t pos=size,found[4]={};
  chainLow=size;
  bool seen[4]={};
  unsigned edits=0;
  while(pos>prefix) {
   uint8_t t[4];
   if(pos-prefix<header+trailer)return 0;
   if(!rat(f,pos-trailer)||rd(f,t,trailer)!=int(trailer))return -2;
   const uint32_t len=get(t);
   if(len<header+trailer || len>maxFrame || len>pos-prefix)return 0;
   const uint32_t start=pos-len;
   const int state=frame(f,start,pos);
   if(state==-2)return -2;
   if(state!=1)return 0;
   const auto* p=work->frame;
   if(header+get(p)+trailer!=len)return 0; // the frame must end exactly at pos
   if(p[4]==ckptBank){
    const auto* c=p+header;
    uint32_t h[4];
    for(unsigned i=0;i<4;++i){h[i]=get(c+4*i);if(h[i]&&(h[i]<prefix||h[i]>=start))return 0;}
    chainLow=start;
    for(unsigned i=0;i<4;++i)if(!seen[i])found[i]=h[i];
    for(unsigned i=0;i<4;++i)head[i]=found[i];
    end=size;tail=edits;
    return 1;
   }
   if(p[4]==sealBank){pos=start;chainLow=start;continue;}
   if(!seen[p[4]]){seen[p[4]]=true;found[p[4]]=start;}
   if(p[6]|p[7])++edits;
   pos=start;chainLow=start;
  }
  for(unsigned i=0;i<4;++i)head[i]=found[i];
  end=size;tail=edits;
  return 1;
 }
 // Fallback: validate every frame from the start. A damaged tail no longer than one edit's
 // write is cut off; anything else (a bad frame with valid bytes after it) fails closed.
 int scanForward(PlatformFile& f,uint32_t size) {
  uint32_t pos=prefix;
  for(unsigned i=0;i<4;++i)head[i]=0;
  tail=0;
  while(pos<size) {
   unsigned total=0;
   const int state=frame(f,pos,size,&total);
   if(state==1) {
    const auto* p=work->frame;
    if(p[4]==ckptBank)tail=0; // a hint only: the scan already knows every head
    else if(p[4]==sealBank){}
    else {head[p[4]]=pos;if(p[6]|p[7])++tail;}
    pos+=total;
    continue;
   }
   if(state==-2)return -2;
   if(state<0&&total&&pos+total<size) { // a complete bad frame with bytes after it
    const auto* p=work->frame;
    if(p[6]|p[7])return 0;                  // damaged data frame: fail closed
    pos+=total;                             // damaged index or checkpoint frame: redundant, skip
    continue;
   }
   if(state<0&&!total&&chainLow<size&&chainLow>pos&&chainLow-pos==sealFrame) {
    pos=chainLow;continue;                  // a 16-byte gap before valid frames can only be a damaged seal
   }
   if(size-pos>maxWrite)return 0;           // too long to be one torn edit
   if(chainLow<size&&chainLow>pos)return 0; // valid frames follow the damage: mid-file, not a torn tail
   break;                                    // torn or bad final frame: discard it
  }
  end=pos;
  return 1;
 }
 bool recover(PlatformFile& f) {
  const size_t size=measuredSize(f);
  uint8_t bytes[prefix];
  if(size<prefix || size>UINT32_MAX || !rat(f,0) ||
     rd(f,bytes,prefix)!=int(prefix) || get(bytes)!=magic || get(bytes+4)!=1)return false;
  int state=walkBack(f,uint32_t(size));
  if(state==0)state=scanForward(f,uint32_t(size));
  if(state!=1)return false; // damaged beyond repair or unreadable: nothing is written either way
  opened=true;
  return true;
 }
 // Rebuilds one bank's index by validating every frame. Index and checkpoint frames are
 // redundant and may be skipped when damaged; a damaged data frame fails closed.
 bool rebuildBank(PlatformFile& f,unsigned bank) {
  index.reset();
  uint32_t pos=prefix;
  while(pos<end) {
   unsigned total=0;
   const int state=frame(f,pos,end,&total);
   if(state==1) {
    const auto* p=work->frame;
    if(p[4]==bank&&(p[6]|p[7])) {
     const unsigned key=p[header+2];
     if((key>>6)!=bank)return false;
     index.set(key&63U,pos,true);
    }
    pos+=total;
    continue;
   }
   if(state==-2)return false;
   if(state<0&&!total&&chainLow<end&&chainLow>pos&&chainLow-pos==sealFrame){pos=chainLow;continue;} // damaged seal
   if(state<0&&total) {
    const auto* p=work->frame;
    if(!(p[6]|p[7])){pos+=total;continue;} // damaged index or checkpoint frame
   }
   return false;
  }
  index.idxPos=0;
  indexed=int(bank);
  return true;
 }
 bool loadIndexFast(PlatformFile& f,unsigned bank) {
  index.reset();
  const uint32_t pos=head[bank];
  if(!pos)return true;
  if(frame(f,pos,end)!=1 || work->frame[4]!=bank)return false;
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
   index.idxPos=pos;
  } else if(idx) {
   if(idx<prefix || idx>=pos)return false;
   if(frame(f,idx,end)!=1)return false;
   const auto* q=work->frame;
   if(q[4]!=bank || (q[6]|q[7]) || get(q+header+5*q[5])!=0)return false;
   const unsigned n=q[5];
   for(unsigned i=0;i<n;++i){
    const uint8_t k=q[header+5*i];
    const uint32_t where=get(q+header+5*i+1);
    if(k>=64 || (i && q[header+5*(i-1)]>=k) || where<prefix || where>=idx)return false;
    if(!index.find(k))index.set(k,where,false);
   }
   index.idxPos=idx;
  } else if(rec && !count) return false;
  return true;
 }
 bool loadIndex(PlatformFile& f,unsigned bank) {
  if(indexed==int(bank))return true;
  if(loadIndexFast(f,bank)){indexed=int(bank);return true;}
  return rebuildBank(f,bank);
 }
 // test hook: opens the file cold and returns frames validated by recovery alone, or -1
 int recover_for_test(const char* path) {
  auto f=measuredOpen(path,"r");
  if(!f)return -1;
  cold();
  const bool ok=recover(f);
  measuredClose(f);
  return ok?0:-1;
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
    if(rat(f,pos+header)&&rd(f,r.h,10)==10) {
     regionstore::readRecordLength(r);
     if(r.h[0]=='M'&&r.h[1]=='R'&&r.h[2]==k&&r.h[3]==1&&r.n<=260 &&
        uint64_t(pos)+header+10+r.n<=end &&
        (!r.n||rd(f,r.buf,r.n)==int(r.n)) &&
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
  lab::put(bytes,magic);lab::put(bytes+4,1);
  const bool wrote=measuredWrite(f,bytes,prefix)==prefix;
  return measuredFinish(f)&&wrote;
 }
 bool emit(PlatformFile& f,unsigned n) {
  auto* p=work->frame;
  const unsigned total=header+n+trailer;
  const uint32_t pos=end;
  if(pos>UINT32_MAX-total)return false;
  lab::put(p+header+n,total);
  lab::put(p+8,checksum(p+header,n,checksum(p,8)));
  if(!at(f,pos)||measuredWrite(f,p,total)!=int(total))return false;
  end+=total;
  return true;
 }
 // bare=true writes a compaction frame: record only, no delta.
 bool writeFrame(PlatformFile& f,unsigned k,const Raw& raw,bool bare=false) {
  auto& r=work->record;
  const bool air=std::all_of(raw.begin(),raw.end(),[](uint8_t v){return v==0;});
  regionstore::encodeRecord(r,k,air?nullptr:raw.data());
  const unsigned bank=k>>6,local=k&63U;
  const uint32_t pos=end;
  index.set(local,pos,!bare);
  auto* p=work->frame;
  const unsigned rec=10+r.n,count=bare?0:index.dirtyCount(),n=rec+5*count+4;
  lab::put(p,n);p[4]=uint8_t(bank);p[5]=uint8_t(count);p[6]=uint8_t(rec);p[7]=uint8_t(rec>>8);
  std::memcpy(p+header,r.h,10);
  std::memcpy(p+header+10,r.buf,r.n);
  auto* entry=p+header+rec;
  if(!bare)for(unsigned i=0;i<index.count;++i) {
   if(!((index.dirty>>index.key[i])&1))continue;
   entry[0]=index.key[i];lab::put(entry+1,index.offset[i]);entry+=5;
  }
  lab::put(entry,bare?0:index.idxPos);
  if(!emit(f,n))return false;
  head[bank]=pos;
  if(!bare&&index.dirtyCount()>=limitIndex)return writeIndexFrame(f,bank);
  return true;
 }
 bool writeIndexFrame(PlatformFile& f,unsigned bank) {
  auto* p=work->frame;
  const uint32_t pos=end;
  const unsigned count=index.count,n=5*count+4;
  if(!count)return false;
  lab::put(p,n);p[4]=uint8_t(bank);p[5]=uint8_t(count);p[6]=0;p[7]=0;
  for(unsigned i=0;i<count;++i){
   auto* entry=p+header+5*i;
   entry[0]=index.key[i];lab::put(entry+1,index.offset[i]);
  }
  lab::put(p+header+5*count,0);
  if(!emit(f,n))return false;
  head[bank]=pos;
  index.idxPos=pos;index.dirty=0;
  return true;
 }
 bool writeCheckpoint(PlatformFile& f) {
  auto* p=work->frame;
  lab::put(p,ckptPayload);p[4]=ckptBank;p[5]=0;p[6]=0;p[7]=0;
  for(unsigned i=0;i<4;++i)lab::put(p+header+4*i,head[i]);
  if(!emit(f,ckptPayload))return false;
  tail=0;
  return true;
 }
 bool writeSeal(PlatformFile& f) {
  auto* p=work->frame;
  lab::put(p,0);p[4]=sealBank;p[5]=0;p[6]=0;p[7]=0;
  return emit(f,0);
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
  if(ok){const size_t sz=measuredSize(f);if(sz>end)ok=platformFileTruncate(f,end,path);else if(sz<end)ok=false;} // never extend, never trim on doubt
  const unsigned before=tail;
  if(ok)ok=writeFrame(f,k,raw);
  if(ok){ // the last frame of every write is a checkpoint or a seal, never an edit
   if(before+1>=limitCheckpoint)ok=writeCheckpoint(f);
   else ok=writeSeal(f);
  }
  const bool durable=measuredFinish(f);
  if(!ok||!durable){cold();return false;}
  if(before+1<limitCheckpoint)tail=before+1;
  return true;
 }
 // Streams one bank at a time through the shared scratch. The source stays intact
 // until the synced replacement is renamed into place.
 bool compact(const char* path) {
  if(!work)return false;
  char tmp[96],bak[96];side(tmp,path,".tmp");side(bak,path,".bak");
  if(!measuredExists(path))return !measuredExists(bak); // never created: nothing to compact, like R55
  auto src=measuredOpen(path,"r");
  cold();
  if(!src)return false;
  if(!recover(src)){measuredClose(src);return false;}
  if(!initialize(tmp)){measuredClose(src);return false;}
  auto dst=measuredOpen(tmp,"r+");
  if(!dst){measuredClose(src);return false;}
  Store output(work,limitIndex,limitCheckpoint);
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
  if(ok)ok=output.writeCheckpoint(dst);
  const bool durable=measuredFinish(dst);
  cold();
  if(!ok||!durable)return false;
  if(measuredExists(bak)&&!measuredRemove(bak))return false;
  if(!measuredRename(path,bak))return false;
  if(!measuredRename(tmp,path))return false;
  return measuredRemove(bak);
 }
};
static constexpr size_t workingPeak=sizeof(Scratch)+2*sizeof(Store)+sizeof(Raw)+prefix+192;
} // namespace bank64s

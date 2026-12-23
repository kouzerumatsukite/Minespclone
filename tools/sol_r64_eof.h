#pragma once
// Experimental R6E1 region format for #168. Include after Luna's I/O adapter.
namespace sol_eof {
using lab::Raw;
using lab::get;
using lab::put;
constexpr unsigned prefix=8, header=12, footer=20, period=32;
constexpr unsigned maxBody=270+5*256, maxTxn=header+maxBody+footer;
constexpr uint32_t fileMagic=0x31453652, footerMagic=0x46543652;
struct Scratch { uint8_t bytes[maxTxn+footer]; };
struct Footer { uint32_t start=prefix, checkpoint=0, sequence=0, end=prefix; };

inline uint32_t digest(const uint8_t* p,unsigned n,uint32_t v=2166136261u) {
 for(unsigned i=0;i<n;++i)v=(v^p[i])*16777619u;
 return v;
}
inline bool at(PlatformFile& f,uint32_t off){return measuredSeek(f,off,SEEK_SET);}
inline void side(char* out,const char* path,const char* suffix){snprintf(out,96,"%s%s",path,suffix);}
inline bool decodeFooter(const uint8_t* p,uint32_t off,Footer& loc){
 if(get(p)!=footerMagic||get(p+16)!=digest(p,16))return false;
 loc={get(p+4),get(p+8),get(p+12),off+footer};
 return loc.start>=prefix&&loc.start<=off&&off-loc.start>=header+10&&
        loc.end-loc.start<=maxTxn&&loc.sequence&&
        (!loc.checkpoint||(loc.checkpoint>=prefix&&loc.checkpoint<=loc.start));
}
inline unsigned recordBytes(const uint8_t* p){return p[4]|(unsigned(p[5])<<8);}
inline unsigned entries(const uint8_t* p){return p[6]|(unsigned(p[7])<<8);}
inline bool validHeader(const uint8_t* p){
 const unsigned r=recordBytes(p), n=entries(p);
 return r>=10&&r<=270&&n<=256&&!p[8]&&!p[9]&&!p[10]&&!p[11];
}
inline unsigned payload(const uint8_t* p){return recordBytes(p)+5*entries(p);}
inline uint32_t payloadSum(const uint8_t* p){return digest(p+header,payload(p),digest(p+4,8));}

struct Store {
 Scratch* scratch;
 uint32_t offsets[256]={};
 Footer latest;
 bool opened=false;
 unsigned replay=0;
 explicit Store(Scratch* work):scratch(work){}
 void cold(){opened=false;}
 bool readTxn(PlatformFile& f,uint32_t pos,uint32_t stop,Footer& loc){
  auto* b=scratch->bytes;
  if(pos>stop||stop-pos<header||!at(f,pos)||measuredRead(f,b,header)!=int(header)||!validHeader(b))return false;
  const unsigned n=payload(b);
  if(stop-pos<header+n+footer||measuredRead(f,b+header,n+footer)!=int(n+footer))return false;
  if(get(b)!=payloadSum(b)||!decodeFooter(b+header+n,pos+header+n,loc)||loc.start!=pos)return false;
  const auto* r=b+header;
  if(r[0]!='M'||r[1]!='R'||r[3]!=1||10U+r[4]+256U*r[5]!=recordBytes(b))return false;
  return true;
 }
 bool recover(PlatformFile& f) {
  const size_t length=measuredSize(f);
  auto* b=scratch->bytes;
  if(length<prefix||length>UINT32_MAX||!at(f,0)||measuredRead(f,b,prefix)!=int(prefix)||
     get(b)!=fileMagic||get(b+4)!=1)return false;
  const uint32_t size=uint32_t(length);
  Footer tip{};
  if(size>=prefix+footer){
   if(!at(f,size-footer)||measuredRead(f,b,footer)!=int(footer))return false;
   if(!decodeFooter(b,size-footer,tip)){
    tip={};
    const uint32_t span=size-prefix<maxTxn+footer?size-prefix:maxTxn+footer;
    if(!at(f,size-span)||measuredRead(f,b,span)!=int(span))return false;
    for(unsigned i=span-footer+1;i>0;--i){
     Footer trial;
     if(decodeFooter(b+i-1,size-span+i-1,trial)){tip=trial;break;}
    }
   }
  }
  // With one unacknowledged append in flight, the suffix is either empty or
  // strictly shorter than its declared transaction. A complete invalid tail
  // is corruption and cannot justify falling back to the previous version.
  const unsigned trailing=size-tip.end;
  if(trailing>=header){
   if(!at(f,tip.end)||measuredRead(f,b,header)!=int(header)||!validHeader(b)||
      trailing>=header+payload(b)+footer)return false;
  }
  memset(offsets,0,sizeof offsets);replay=0;
  if(tip.sequence){
   uint32_t pos=tip.checkpoint?tip.checkpoint:prefix;
   Footer current;
   unsigned prior=0;
   uint32_t checkpoint=0;
   while(pos<tip.end){
    if(replay==period||!readTxn(f,pos,tip.end,current))return false;
    const unsigned n=entries(b), key=b[header+2];
    if(n){
     if(replay||pos!=tip.checkpoint||current.checkpoint!=pos)return false;
     checkpoint=pos;
     const uint8_t* list=b+header+recordBytes(b);
     for(unsigned i=0;i<n;++i){
      const unsigned k=list[5*i];const uint32_t where=get(list+5*i+1);
      if((i&&list[5*(i-1)]>=k)||where<prefix||where>pos)return false;
      offsets[k]=where;
     }
     if(offsets[key]!=pos)return false;
    }else{
     if(current.checkpoint!=checkpoint||current.sequence!=prior+1||
        current.sequence%period==0)return false;
     offsets[key]=pos;
    }
    prior=current.sequence;pos=current.end;++replay;
   }
   if(pos!=tip.end||current.start!=tip.start||current.checkpoint!=tip.checkpoint||
      current.sequence!=tip.sequence)return false;
  }
  latest=tip;opened=true;
  return true;
 }
 int lookup(PlatformFile& f,unsigned key,Raw& raw){
  const uint32_t pos=offsets[key];
  if(!pos)return 0;
  lab::Rec rec;
  if(!at(f,pos+header)||lab::readRec(f,rec,nullptr)!=1||rec.h[2]!=key||
     !regionstore::decode(rec,raw.data()))return -1;
  return 1;
 }
 int read(const char* path,unsigned key,Raw& raw){
  if(!scratch||key>=256)return -1;
  char backup[96];side(backup,path,".bak");
  const char* source=measuredExists(path)?path:backup;
  auto f=measuredOpen(source,"r");
  if(!f)return measuredExists(source)?-1:0;
  const int result=(opened||recover(f))?lookup(f,key,raw):-1;
  measuredClose(f);
  if(result<0)cold();
  return result;
 }
 static bool initialize(const char* path){
  auto f=measuredOpen(path,"w");
  if(!f)return false;
  uint8_t bytes[prefix];put(bytes,fileMagic);put(bytes+4,1);
  const bool ok=measuredWrite(f,bytes,prefix)==prefix;
  return measuredFinish(f)&&ok;
 }
 bool appendTxn(PlatformFile& f,unsigned key,const Raw& raw,bool forceCheckpoint=false){
  auto* b=scratch->bytes;
  lab::Rec rec;
  bool air=true;for(unsigned i=0;i<256;++i)if(raw.data()[i]){air=false;break;}
  regionstore::encodeRecord(rec,key,air?nullptr:raw.data());
  if(latest.sequence==UINT32_MAX||latest.end>UINT32_MAX-maxTxn)return false;
  Footer next={latest.end,latest.checkpoint,latest.sequence+1,0};
  offsets[key]=next.start;
  const bool checkpoint=forceCheckpoint||next.sequence%period==0;
  unsigned count=0;
  const unsigned record=10+rec.n;
  memset(b,0,header);b[4]=uint8_t(record);b[5]=uint8_t(record>>8);
  memcpy(b+header,rec.h,10);memcpy(b+header+10,rec.buf,rec.n);
  if(checkpoint){
   next.checkpoint=next.start;
   auto* list=b+header+record;
   for(unsigned k=0;k<256;++k)if(offsets[k]){
    list[5*count]=uint8_t(k);put(list+5*count+1,offsets[k]);++count;
   }
  }
  b[6]=uint8_t(count);b[7]=uint8_t(count>>8);put(b,payloadSum(b));
  auto* foot=b+header+record+5*count;
  put(foot,footerMagic);put(foot+4,next.start);put(foot+8,next.checkpoint);
  put(foot+12,next.sequence);put(foot+16,digest(foot,16));
  const unsigned bytes=header+record+5*count+footer;
  if(!at(f,next.start)||measuredWrite(f,b,bytes)!=bytes)return false;
  next.end=next.start+bytes;latest=next;
  return true;
 }
 bool append(const char* path,unsigned key,const Raw& raw){
  if(!scratch||key>=256)return false;
  if(!measuredExists(path)){
   char bak[96],temp[96];side(bak,path,".bak");side(temp,path,".tmp");
   cold();
   if(measuredExists(bak)){
    auto prev=measuredOpen(bak,"r");
    if(!prev)return false;
    const bool valid=recover(prev);measuredClose(prev);
    if(!valid||!measuredRename(bak,path)){cold();return false;}
   }else if(!initialize(temp)||!measuredRename(temp,path))return false;
  }
  auto f=measuredOpen(path,"r+");
  if(!f)return false;
  bool ok=opened||recover(f);
  if(ok){ // trim a torn suffix only. A file shorter than expected is damage, never extended or rewritten
   const size_t length=measuredSize(f);
   if(length>latest.end)ok=platformFileTruncate(f,latest.end,path);
   else if(length<latest.end)ok=false;
  }
  if(ok)ok=appendTxn(f,key,raw);
  const bool synced=measuredFinish(f);
  if(!ok||!synced){cold();return false;}
  return true;
 }
 bool compact(const char* path){
  if(!scratch)return false;
  char temp[96],bak[96];side(temp,path,".tmp");side(bak,path,".bak");
  if(!measuredExists(path))return !measuredExists(bak); // never created: nothing to compact, like R55
  auto src=measuredOpen(path,"r");
  if(!src)return false;
  cold();
  if(!recover(src)||!initialize(temp)){measuredClose(src);return false;}
  auto dst=measuredOpen(temp,"r+");
  if(!dst){measuredClose(src);return false;}
  Store output(scratch);
  unsigned remaining=0;for(uint32_t at:offsets)if(at)++remaining;
  bool ok=true;
  for(unsigned key=0;key<256&&ok;++key)if(offsets[key]){
   Raw raw;
   ok=lookup(src,key,raw)==1&&output.appendTxn(dst,key,raw,--remaining==0);
  }
  measuredClose(src);
  const bool synced=measuredFinish(dst);
  cold();
  if(!ok||!synced)return false;
  if(measuredExists(bak)&&!measuredRemove(bak))return false;
  if(!measuredRename(path,bak)||!measuredRename(temp,path))return false;
  return measuredRemove(bak);
 }
};
} // namespace sol_eof

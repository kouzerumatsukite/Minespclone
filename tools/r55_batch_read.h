#pragma once
// Research-only R55 same-bank batched reads. Include after the engine.
// No new on-disk records or persistent RAM. The caller owns the batch's
// transaction: collect deliveries in provisional storage and publish only
// after success; on failure discard them. Callback must not mutate, yield,
// or re-enter regionstore. Delivery order is by source/physical offset,
// not request order. At most one filesystem handle is open at a time.
namespace regionstore {
namespace batchprobe {
struct Entry { uint32_t offset; uint8_t key, source; };
struct ReadFile {
  PlatformFile f;
  const char* path;
  explicit ReadFile(const char* p):f(platformOpen(p,"r")),path(p){}
  ~ReadFile(){if(f)platformFileClose(f,path);}
  ReadFile(const ReadFile&)=delete;ReadFile& operator=(const ReadFile&)=delete;
};
static void sortEntries(Entry* e,unsigned n,bool byOffset){
 for(unsigned i=1;i<n;++i){Entry v=e[i];unsigned j=i;
  while(j&&(byOffset?e[j-1].offset>v.offset:e[j-1].key>v.key)){e[j]=e[j-1];--j;}e[j]=v;}
}
// Exactly one unique bank-local key per requested subchunk, up to four.
// The current default R55 format has 64 keys per physical bank.
template<class Deliver>
static bool read(const char* p,const uint8_t* keys,unsigned n,Deliver deliver){
 if(!p||!keys||!n||n>4)return false;
 for(unsigned i=0;i<n;++i){if(keys[i]>=64)return false;for(unsigned j=0;j<i;++j)if(keys[i]==keys[j])return false;}
 char dirty[64],bak[64];variant(dirty,p,"_dirty.r55");variant(bak,p,"_bak.r55");
 CacheEntry* e=indexDirty(dirty);
 // A genuinely incomplete suffix is allowed as in the current reader; an
 // unreadable or malformed complete record is never repaired by this reader.
 if(!e||!e->valid||(!e->clean&&!e->torn))return false;
 Entry overlays[4],bases[4];unsigned no=0,nb=0;
 for(unsigned i=0;i<n;++i){uint32_t off=e->offsets[keys[i]];
  if(off)overlays[no++]={off-1,keys[i],SCAN_SOURCE_OVERLAY};
  else bases[nb++]={0,keys[i],SCAN_SOURCE_NONE};}
 // Confirm the selected snapshot namespace before any callback; missing
 // primary + present backup is recovery, a corrupt primary fails closed.
 const char* bp=nullptr;uint8_t bs=SCAN_SOURCE_NONE;
 if(nb&&e->baseState!=1){
  if(platformExists(p)){bp=p;bs=SCAN_SOURCE_SNAPSHOT;}
  else if(platformExists(bak)){bp=bak;bs=SCAN_SOURCE_BACKUP;}
  else e->baseState=1;
 }
 RegionScratchLock lock(regionReadScratchBusy);if(!lock.acquired)return false;
 Record& r=regionReadScratch.record;
 uint8_t raw[256];
 auto records=[&](ReadFile& f,Entry* a,unsigned count,uint32_t cursor)->bool{
   sortEntries(a,count,true);
   for(unsigned i=0;i<count;++i){
    const Entry& q=a[i];
    if(q.offset<cursor||!platformFileSeek(f.f,q.offset-cursor,PLATFORM_SEEK_CUR,f.path)||
       !readRecord(f.f,r,f.path)||r.h[2]!=q.key){invalidatePath(dirty);return false;}
    cursor=q.offset+10U+r.n;
    if(!decode(r,raw))return false;
    if(!deliver(q.key,SCAN_FOUND,raw,ScanInfo{uint16_t(10U+r.n),q.source}))return false;
   }
   return true;
 };
 if(no){ReadFile f(dirty);if(!f.f||!records(f,overlays,no,0)){invalidatePath(dirty);return false;}}
 if(!nb)return true;
 if(!bp){for(unsigned i=0;i<nb;++i)if(!deliver(bases[i].key,SCAN_ABSENT,nullptr,ScanInfo{0,SCAN_SOURCE_NONE}))return false;return true;}
 ReadFile f(bp);if(!f.f)return false;
 const size_t size=platformFileSize(f.f,bp);
 uint8_t word[4];if(size<HEAD||platformFileRead(f.f,word,4,bp)!=4||read32(word)!=0x3535524dU)return false;
 sortEntries(bases,nb,false);uint32_t cursor=4;
 unsigned found=0;
 for(unsigned i=0;i<nb;++i){
  Entry q=bases[i];uint32_t target=4U+4U*q.key;
  if(!platformFileSeek(f.f,target-cursor,PLATFORM_SEEK_CUR,bp)||platformFileRead(f.f,word,4,bp)!=4)return false;
  cursor=target+4;
  const uint32_t off=read32(word);
  if(!off){if(!deliver(q.key,SCAN_ABSENT,nullptr,ScanInfo{0,SCAN_SOURCE_NONE}))return false;continue;}
  if(off<HEAD||off>=size||size-off<10)return false;
  bases[found++]={off,q.key,bs};
 }
 return records(f,bases,found,cursor);
}
} // namespace batchprobe
} // namespace regionstore

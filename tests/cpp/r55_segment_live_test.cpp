// Default R55 regionstore through the production codec and mock file API.
#define MINESPCLONE_R55_BATCH_COUNTERS 1
#define main old_native_test_main
#include "native_test.cpp"
#undef main
#include <array>
using Vox=std::array<uint8_t,256>;
struct State {std::array<Vox,64> val{};std::array<bool,64> present{};};
static const char* path="/t0/r_0_0_b0.r55";
static const char* dirty="/t0/r_0_0_b0_dirty.r55";
static Vox pattern(unsigned i){
 Vox raw{};uint32_t v=i+1234567U;
 for(auto& b:raw){v^=v<<13;v^=v>>17;v^=v<<5;b=uint8_t(v);}
 return raw;
}
static void expect(const State& s){
 uint8_t raw[256];
 for(unsigned k=0;k<64;++k){int got=regionstore::scan(path,k,raw);assert(got==(s.present[k]?1:0));if(got==1)assert(!memcmp(raw,s.val[k].data(),256));}
}
static void reset(const std::vector<uint8_t>& bytes){files.clear();files[dirty]=bytes;regionstore::invalidateCache();}
int main(){
 static_assert(MINESPCLONE_R55_SEGMENT_CHECKPOINTS==1,"new tall dirty logs must be segmented by default");
 setDefaultConfig();fs_ready=true;assert(regionstore::resizeCache(2));State s;
 unsigned cuts=0,segments=0;size_t legacyBytes=0,firstBoundary=0,latestBoundary=0;
 for(unsigned i=0;i<340;++i){
  unsigned key=(i*29)%64;Vox raw=pattern(i);if(i%13==0)raw.fill(0);
  State before=s;auto old=files[dirty];uint16_t stored=0;
  assert(regionstore::append(path,key,raw.data(),&stored));legacyBytes+=stored;
  s.present[key]=true;s.val[key]=raw;
  auto after=files[dirty];assert(after.size()>old.size());assert(!memcmp(after.data(),"R5S1",4));
  bool crossed=(old.size()/4096!=((after.size()-1)/4096));
  if(crossed||i==0){
   if(crossed){++segments;latestBoundary=(after.size()-1)&~4095U;if(!firstBoundary)firstBoundary=latestBoundary;}
   // Every byte cut of the append, including padding, header, payload, and
   // the following MR record. Completed prior edits must survive.
   for(size_t cut=old.size();cut<after.size();++cut){
    reset(std::vector<uint8_t>(after.begin(),after.begin()+cut));expect(before);
    // Retry a different edit after recovering. The torn suffix is trimmed only
    // in append, not during reads; this exercises actual repair.
    unsigned next=(key+1)%64;Vox v=pattern(999999+unsigned(cut));
    assert(regionstore::append(path,next,v.data()));
    State retry=before;retry.present[next]=true;retry.val[next]=v;
    regionstore::invalidateCache();expect(retry);++cuts;
   }
   reset(after);expect(s);
  }
  if(i%17==0){regionstore::invalidateCache();expect(s);}
 }
 assert(segments>15&&cuts>3000&&firstBoundary>0);auto complete=files[dirty];regionstore::invalidateCache();r55probe={};expect(s);
 // A normal cold index read consumes the newest checkpoint and <4 KiB tail.
 regionstore::invalidateCache();r55probe={};auto e=regionstore::indexDirty(dirty);assert(e&&e->valid&&e->clean);unsigned indexedBytes=r55probe.bytes;assert(indexedBytes<=4100&&indexedBytes<complete.size());
 printf("segments=%u byteCuts=%u legacy=%zu segmented=%zu coldIndexBytes=%u\n",segments,cuts,legacyBytes,complete.size(),indexedBytes);
 // Bad payload CRC with independently checked framing: replay the prior
 // checkpoint + both tails, preserve all edits (including the latest one).
 auto corrupt=complete;assert(latestBoundary+20<corrupt.size());corrupt[latestBoundary+20]^=1;reset(corrupt);expect(s);assert(files[dirty]==corrupt);
 // Bad header framing rejects the region instead of returning stale data.
 corrupt=complete;corrupt[latestBoundary+6]^=1;reset(corrupt);
 for(unsigned k=0;k<64;++k){Vox r;assert(regionstore::scan(path,k,r.data())==regionstore::SCAN_IO_ERROR);}
 assert(!regionstore::append(path,1,s.val[1].data()));assert(files[dirty]==corrupt);
 // Full file with injected I/O failures must never invoke truncation.
 reset(complete);r55probe={};e=regionstore::indexDirty(dirty);assert(e&&e->clean);unsigned calls=r55probe.ordinal;
 for(unsigned fail=0;fail<calls;++fail){
  reset(complete);r55probe={};r55readFailAt=int(fail);r55readPersistent=true;r55shortRead=true;
  e=regionstore::indexDirty(dirty);assert(!e||!e->valid||!e->torn);
  assert(!regionstore::append(path,0,s.val[0].data()));r55readFailAt=-1;r55readPersistent=r55shortRead=false;
  assert(files[dirty]==complete);
 }
 reset(complete);expect(s);
 // Existing dirty record format in a tall world is kept as-is.
 const char* legacy="/t0/r_1_0_b0.r55";const char* legacyDirty="/t0/r_1_0_b0_dirty.r55";
 regionstore::Record r;regionstore::encodeRecord(r,0,s.val[0].data());files[legacyDirty].assign(r.h,r.h+10);files[legacyDirty].insert(files[legacyDirty].end(),r.buf,r.buf+r.n);
 assert(regionstore::append(legacy,1,s.val[1].data()));assert(files[legacyDirty][0]=='M'&&files[legacyDirty][1]=='R');
 // Ordinary 32-block namespaces never receive a versioned overlay.
 assert(regionstore::append("/w0/r_0_0.r55",0,s.val[0].data()));assert(files["/w0/r_0_0_dirty.r55"][0]=='M');
 reset(complete);assert(regionstore::compact(path));assert(!files.count(dirty));regionstore::invalidateCache();expect(s);
 // After snapshot compaction, newly edited data begins a new segmented log.
 assert(regionstore::append(path,3,nullptr));s.present[3]=true;s.val[3].fill(0);regionstore::invalidateCache();expect(s);
 puts("PASS segmented R55 boundary cuts, sparse checkpoints, cold reads, fallback, fail-closed, legacy and compaction");
}

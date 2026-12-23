// Segment byte model using real R55 encoded records; never modifies disk format.
#define main old_native_test_main
#include "native_test.cpp"
#undef main
#include "../../tools/r55_segment_checkpoint_model.h"
using namespace r55segment;
struct Edit { unsigned key,bytes; };
struct Result {
 unsigned segment=0,writes=0,cpBytes=0,padBytes=0,originalBytes=0,tailMax=0,segmentCount=0;
 unsigned minCp=UINT32_MAX,maxCp=0,relative=0,sparse=0,packed=0;
 bool possible=true;
};
static const char* policyName(Policy p){
 switch(p){case Policy::FULL32:return "full32";case Policy::ABS16_32:return "sparse16_32";case Policy::BYTE_ADAPT:return "byte_adaptive";default:return "bit_adaptive";}
}
static void codecTests(){
 // Empty, hot sparse, full, mixed offset magnitudes; compare all encodings.
 uint32_t state=0x5555;
 for(unsigned n=0;n<=64;n++)for(unsigned rep=0;rep<8;rep++){
   Index idx={};
   for(unsigned i=0;i<n;i++){
     state=state*1664525U+1013904223U;
     uint32_t absolute=rep%2?10000000U+(state&65535U):16U+(state&0xfffffU);
     idx[(i*29)%64]=absolute;
   }
   for(auto mode:{Policy::FULL32,Policy::ABS16_32,Policy::BYTE_ADAPT,Policy::BIT_ADAPT}){
     auto c=encode(idx,20000000,mode);Index out={};assert(decode(c,20000000,out)&&out==idx);
     // Every byte-prefix must be invalid; each single bit flip is caught by CRC
     // (or field validation). No output on failed decoding.
     for(unsigned len=0;len<c.size();len++){std::vector<uint8_t> torn(c.begin(),c.begin()+len);out=idx;assert(!decode(torn,20000000,out)&&out==idx);}
     for(unsigned k=0;k<c.size();k++){
       c[k]^=1U<<(k&7U);out=idx;assert(!decode(c,20000000,out)&&out==idx);c[k]^=1U<<(k&7U);
     }
   }
 }
}
static Result model(const std::vector<Edit>& edits,unsigned size,Policy policy){
 Result r;r.segment=size;Index idx={},checkpoint={};unsigned cursor=FILE_HEADER,segmentEnd=size,lastRecordEnd=FILE_HEADER;
 unsigned tailBytes=0;std::vector<std::pair<unsigned,Edit>> tail;
 for(Edit edit:edits)r.originalBytes+=edit.bytes;
 // Data offsets are explicitly checked against the modeled location.
 std::map<unsigned,unsigned> locations;
 for(Edit edit:edits){
   if(cursor+edit.bytes>segmentEnd){
     // Pad only the remainder of a completed segment. The final partial
     // segment grows by append and is never prefilled.
     r.padBytes+=segmentEnd-cursor;cursor=segmentEnd;segmentEnd+=size;
     Format f;auto bytes=encode(idx,lastRecordEnd,policy,&f);
     if(bytes.size()+edit.bytes>size){r.possible=false;return r;}
     Index restored={};assert(decode(bytes,cursor,restored)&&restored==idx);
     for(unsigned k=0;k<64;k++)if(restored[k])assert(locations[restored[k]]==k);
     checkpoint=restored;tail.clear();tailBytes=0;
     r.writes++;r.cpBytes+=bytes.size();r.minCp=std::min(r.minCp,unsigned(bytes.size()));r.maxCp=std::max(r.maxCp,unsigned(bytes.size()));
     r.relative+=f.relative;r.sparse+=f.sparse;r.packed+=(f.width&7U)!=0;
     cursor+=bytes.size();
   }
   locations[cursor]=edit.key;idx[edit.key]=cursor;tail.push_back({cursor,edit});
   cursor+=edit.bytes;lastRecordEnd=cursor;tailBytes+=edit.bytes;
   r.tailMax=std::max(r.tailMax,tailBytes);
   // Simulate cold index reconstruction from the latest segment's cumulative
   // checkpoint + the complete overlay records in its open tail, every edit.
   Index restored=checkpoint;for(auto& e:tail)restored[e.second.key]=e.first;
   assert(restored==idx);
 }
 r.segmentCount=r.writes+1;
 assert(cursor==FILE_HEADER+r.cpBytes+r.padBytes+r.originalBytes);return r;
}
static std::vector<Edit> r55Edits(unsigned keys,bool clustered,bool noisy){
 files.clear();regionstore::invalidateCache();const char* p="/w0/r_-1_-1.r55";char dirty[64];regionstore::variant(dirty,p,"_dirty.r55");
 std::vector<Edit> edits;uint8_t raw[256];unsigned prev=0;uint32_t rng=0x124578;
 for(unsigned i=0;i<4096;++i){
   unsigned k=clustered?(i/64)%keys:(i*29)%keys;
   for(unsigned j=0;j<256;j++){
     unsigned y=j/32,z=(j/4)&7,x=(j&3)*2,h=2+((k+z+x/4+i)%5);
     unsigned lo=y<h?2:y==h?4:0,hi=y<h?2:y==h&&((x+z+i)&3)?4:0;raw[j]=uint8_t(lo|(hi<<4));
     if(noisy){rng=rng*1664525U+1013904223U;raw[j]=uint8_t(rng>>24);}
   }
   assert(regionstore::append(p,k,i%9?raw:nullptr));unsigned now=files[dirty].size();
   assert(now>prev&&now-prev<=270);edits.push_back({k,now-prev});prev=now;
 }
 return edits;
}
int main(){
 setDefaultConfig();fs_ready=true;assert(regionstore::resizeCache(2));codecTests();
 printf("workload,segment,policy,possible,original,checkpoints,checkpoint_bytes,pad_bytes,overhead_pct,min_checkpoint,max_checkpoint,max_tail,relative,sparse,bitpacked\n");
 for(unsigned keys:{4u,8u,16u,64u})for(unsigned workload=0;workload<3;++workload){
   bool clustered=workload==1,noisy=workload==2;
   if(workload&&keys!=64)continue;
   auto edits=r55Edits(keys,clustered,noisy);
   for(unsigned size:{256u,512u,1024u,2048u,4096u,8192u})for(auto policy:{Policy::FULL32,Policy::ABS16_32,Policy::BYTE_ADAPT,Policy::BIT_ADAPT}){
     auto r=model(edits,size,policy);
     printf("%s%u,%u,%s,%d,%u,%u,%u,%u,%.4f,%u,%u,%u,%u,%u,%u\n",noisy?"noisy":clustered?"cluster":"round",keys,size,policyName(policy),r.possible,r.originalBytes,r.writes,r.cpBytes,r.padBytes,
       100.0*(r.cpBytes+r.padBytes+FILE_HEADER)/r.originalBytes,r.minCp==UINT32_MAX?0:r.minCp,r.maxCp,r.tailMax,r.relative,r.sparse,r.packed);
   }
 }
 fprintf(stderr,"PASS: sorted checkpoint roundtrip, all byte prefixes, sampled bit flips, per-edit cold index parity. Host/model only.\n");
}

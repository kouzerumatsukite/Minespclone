#define main luna_benchmark_main
#include "luna_r64_bench.cpp"
#undef main
#include "sol_r64_eof.h"

using namespace lab;
using EofStore=sol_eof::Store;
constexpr const char* region="/t0/r_-1_0_b0.r6e";
constexpr const char* backup="/t0/r_-1_0_b0.r6e.bak";
constexpr const char* temporary="/t0/r_-1_0_b0.r6e.tmp";
static std::vector<uint8_t> bytes(const char* p){
 auto f=measuredOpen(p,"r");assert(f);
 std::vector<uint8_t> data(measuredSize(f));
 assert(measuredRead(f,data.data(),data.size())==int(data.size()));
 measuredClose(f);return data;
}
static void restore(const std::vector<uint8_t>& data){
 fault={};
 for(const char* p:{backup,temporary})if(platformExists(p))assert(platformRemove(p));
 auto f=measuredOpen(region,"w");assert(f);
 assert(measuredWrite(f,data.data(),data.size())==data.size()&&measuredFinish(f));
}
static void verify(EofStore& store,const Ref& ref,bool all=true){
 store.cold();
 for(unsigned k=0;k<256;++k){
  if(!all&&!ref.present[k]&&k!=1)continue;
  Raw raw;
  assert(store.read(region,k,raw)==int(ref.present[k]));
  if(ref.present[k])assert(raw==ref.raw[k]);
 }
 assert(store.replay<=sol_eof::period);
}
static void faultTests(const std::filesystem::path& root){
 beginCase(root,"faults");
 sol_eof::Scratch work;
 EofStore store(&work);
 Ref ref;
 const unsigned key=255;
 const Raw air={};
 for(unsigned k:{0U,63U,64U,127U,128U,191U,192U,255U}){
  ref.present[k]=true;ref.raw[k]=makeRaw(k,10);
  assert(store.append(region,k,ref.raw[k]));
 }
 unsigned prefixes=0;
 for(unsigned step=8;step<=sol_eof::period;++step){
  const auto before=bytes(region);
  const Raw next=(step&1)?makeRaw(key,step):air;
  assert(store.append(region,key,next));
  const auto after=bytes(region);
  if(step==8||step==30||step==31||step==32){
   for(size_t cut=before.size();cut<after.size();++cut){
    restore({after.begin(),after.begin()+cut});
    verify(store,ref,false);
    assert(store.append(region,key,next));
    Ref expected=ref;expected.raw[key]=next;verify(store,expected,false);
    ++prefixes;
   }
   restore(after);store.cold();
  }
  ref.raw[key]=next;verify(store,ref);
 }
 const auto stable=bytes(region);
 for(int kind=0;kind<4;++kind)for(int cut=1;cut<=10;++cut){
  restore(stable);store.cold();fault={};
  if(kind==0)fault.write=cut;
  if(kind==1)fault.finish=cut;
  if(kind==2)fault.rename=cut;
  if(kind==3)fault.remove=cut;
  (void)store.compact(region);fault={};verify(store,ref);
  assert(store.append(region,key,air));Ref expected=ref;expected.raw[key]=air;verify(store,expected);
 }
 restore(stable);store.cold();verify(store,ref);
 for(int kind=0;kind<2;++kind){
  restore(stable);store.cold();fault={};
  if(kind==0)fault.write=1;else fault.finish=1;
  assert(!store.append(region,key,air));fault={};
  if(kind==1){Raw got;assert(store.read(region,key,got)==1);assert(got==air||got==ref.raw[key]);}
  else verify(store,ref);
  assert(store.append(region,key,air));Ref expected=ref;expected.raw[key]=air;verify(store,expected);
 }
 auto corrupt=stable;corrupt.back()^=1;
 restore(corrupt);store.cold();
 Raw got;
 assert(store.read(region,key,got)<0&&!store.append(region,key,air));
 assert(bytes(region)==corrupt);
 EofStore noMemory(nullptr);
 assert(noMemory.read(region,key,got)<0&&!noMemory.append(region,key,air)&&!noMemory.compact(region));
 assert(bytes(region)==corrupt);
 std::fprintf(stderr,"PASS %u byte-prefix cuts, 40 compaction fault settings, write/sync failure, corruption and no-scratch refusal\n",prefixes);
}
struct EofAdapter {
 sol_eof::Scratch work;
 EofStore store{&work};
 bool append(unsigned k,const Raw& raw){Raw got;return store.append(region,k,raw)&&read(k,got)==1&&got==raw;}
 int read(unsigned k,Raw& raw){return store.read(region,k,raw);}
 void cold(){store.cold();}
 bool compact(){return store.compact(region);}
};
struct SortedAdapter {
 Adapter baseline{Sorted,Direct,0,1};
 bool append(unsigned k,const Raw& raw){return baseline.append(0,0,0,k,raw);}
 int read(unsigned k,Raw& raw){return baseline.read(0,0,0,k,raw);}
 void cold(){baseline.cold();}
 bool compact(){return baseline.compact(0,0,0);}
};
template<class A> void bench(const std::filesystem::path& root,const char* layout,A& store){
 beginCase(root,layout);
 Ref ref;
 const auto keys=order(128,42);
 std::array<std::vector<unsigned>,4> banks;
 unsigned versions[256]={};
 for(unsigned k:keys){ref.present[k]=true;ref.raw[k]=makeRaw(k,0);assert(store.append(k,ref.raw[k]));banks[k>>6].push_back(k);}
 auto row=[&](const char* phase,Times& times){
  printf("%s,%s,%zu,%.3f,%.3f,%.3f,%llu,%llu,%llu,%llu\n",layout,phase,times.v.size(),
   times.pct(.5),times.pct(.95),times.pct(1),
   (unsigned long long)io.reads,(unsigned long long)io.readBytes,
   (unsigned long long)io.writeBytes,(unsigned long long)io.syncs);
 };
 auto checked=[&](unsigned k){Raw v;assert(store.read(k,v)==int(ref.present[k]));if(ref.present[k])assert(v==ref.raw[k]);};
 unsigned start=0;
 for(const unsigned end:{128U,512U,1024U,4096U}){
  clearIO();Times times;
  for(unsigned i=start;i<end;++i){
   const auto& bank=banks[i%4];const unsigned k=bank[(i/4)%bank.size()];
   ref.raw[k]=makeRaw(k,++versions[k]);const auto t=Clock::now();assert(store.append(k,ref.raw[k]));times.add(t);
  }
  char phase[32];snprintf(phase,sizeof phase,"edits_%u",end);row(phase,times);
  for(unsigned four:{0U,1U}){
   clearIO();times={};
   for(unsigned i=0;i<16;++i){
    store.cold();const auto t=Clock::now();
    if(four)for(auto& b:banks)checked(b[i]);else checked(keys[i]);
    times.add(t);
   }
   snprintf(phase,sizeof phase,"cold%u_%u",four?4:1,end);row(phase,times);
  }
  start=end;
 }
 // Preserve a host region fixture with an uncheckpointed tail before compaction.
 if constexpr (std::is_same<A,EofAdapter>::value){
  const unsigned k=keys[0];ref.raw[k]=makeRaw(k,++versions[k]);assert(store.append(k,ref.raw[k]));
  const auto output=std::filesystem::absolute("r64e-sample.r6e");
  auto* file=std::fopen(output.string().c_str(),"wb");assert(file);
  const auto data=bytes(region);
  assert(std::fwrite(data.data(),1,data.size(),file)==data.size()&&std::fclose(file)==0);
 }
 clearIO();Times times;const auto t=Clock::now();assert(store.compact());times.add(t);row("compact",times);
 store.cold();for(unsigned k=0;k<256;++k)checked(k);
}
int main(int argc,char** argv){
#ifdef _WIN32
 _set_fmode(_O_BINARY);
#endif
 if(argc!=2)return 2;
 const auto root=std::filesystem::absolute(argv[1]);
 if(std::filesystem::exists(root))return 2;
 std::filesystem::create_directories(root);initTerrain();
 faultTests(root);
 puts("layout,phase,samples,p50_us,p95_us,worst_us,reads,read_bytes,write_bytes,syncs");
 {SortedAdapter adapter;bench(root,"R64_sorted",adapter);}
 {EofAdapter adapter;bench(root,"R64_EOF",adapter);}
 return 0;
}

// Standalone benchmark for #151, using Luna's exact R55 adapter and trace.
#define main luna_r64_main
#include "luna_r64_bench.cpp"
#undef main
#include "sol_r64_recovery.h"
#include <optional>

using namespace lab;
using BankStore = bank64::Store;
using bank64::Scratch;
static constexpr const char* path="/t0/r_-1_0_b0.r6b";

struct Pair {
 bool r55;
 std::optional<Adapter> baseline;
 Scratch scratch;
 BankStore banked;
 explicit Pair(bool useR55,unsigned interval):r55(useR55),banked(&scratch,interval){if(r55)baseline.emplace(R55);}
 void cold(){if(baseline)baseline->cold();banked.cold();}
 int read(unsigned k,Raw& raw){return r55?baseline->read(-1,0,0,k,raw):banked.read(path,k,raw);}
 bool edit(unsigned k,const Raw& raw) {
  if(r55)return baseline->append(-1,0,0,k,raw);
  Raw got;
  return banked.append(path,k,raw)&&read(k,got)==1&&got==raw;
 }
 bool compact(){return r55?baseline->compact(-1,0,0):banked.compact(path);}
 std::uintmax_t fileBytes() {
  std::uintmax_t total=0;
  for(const auto& e:std::filesystem::directory_iterator("saves/t0"))if(e.is_regular_file())total+=e.file_size();
  return total;
 }
 void emit(const char* phase,Times& t) {
  if(baseline)baseline->counts();
  auto count=[](uint64_t v){return static_cast<unsigned long long>(v);};
  std::printf("%s,%s,%zu,%.3f,%.3f,%.3f,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%zu,%llu\n",
   r55?"R55":banked.interval==8?"R64_delta8":"R64_delta16",phase,t.v.size(),t.pct(.5),t.pct(.95),t.pct(1),
   count(io.opens),count(io.seeks),count(io.reads),count(io.writes),count(io.syncs),
   count(io.readBytes),count(io.writeBytes),count(io.scanned),
   r55?budget():bank64::workingPeak,count(fileBytes()));
 }
};
static void checkedRead(Pair& a,const Ref& ref,unsigned key) {
 Raw got={};assert(a.read(key,got)==int(ref.present[key]));
 if(ref.present[key])assert(got==ref.raw[key]);
}
static void run(const std::filesystem::path& root,bool useR55,unsigned interval) {
 beginCase(root,useR55?"r55":interval==8?"delta8":"delta16");
 Pair pair(useR55,interval);Ref ref;
 auto keys=order(128,42);
 Times times;clearIO();
 auto edit=[&](unsigned k,unsigned version) {
  const Raw raw=makeRaw(k,version);const auto start=Clock::now();
  assert(pair.edit(k,raw));times.add(start);ref.present[k]=true;ref.raw[k]=raw;
 };
 for(unsigned k:keys)edit(k,0);
 pair.emit("hills_build",times);
 std::array<std::vector<unsigned>,4> byBank;
 for(unsigned k:keys)byBank[k>>6].push_back(k);
 auto reads=[&](const char* phase,bool all) {
  times={};clearIO();
  for(unsigned sample=0;sample<16;++sample) {
   pair.cold();const auto start=Clock::now();
   if(all)for(auto& bank:byBank)checkedRead(pair,ref,bank[sample]);
   else checkedRead(pair,ref,keys[sample]);
   times.add(start);
  }
  pair.emit(phase,times);
 };
 reads("hills_cold_one",false);reads("hills_cold_four",true);
 times={};clearIO();
 for(unsigned i=0;i<64;++i) {
  const auto start=Clock::now();checkedRead(pair,ref,keys[i]);times.add(start);
 }
 pair.emit("hills_warm",times);
 times={};clearIO();
 // Rotate banks on every edit. Change the touched key and version per round.
 for(unsigned i=0;i<4096;++i) {
  const auto& bank=byBank[i%4];
  edit(bank[(i/4)%bank.size()],1+(i/4)/bank.size());
 }
 pair.emit("interleaved_4096",times);
 reads("long_cold_one",false);reads("long_cold_four",true);
 times={};clearIO();
 {
  const auto start=Clock::now();assert(pair.compact());times.add(start);
 }
 pair.emit("compact_first",times);
 pair.cold();
 for(unsigned k=0;k<256;++k)checkedRead(pair,ref,k);
 reads("compact_cold_one",false);reads("compact_cold_four",true);
}
static std::vector<uint8_t> contents(const char* p) {
 auto f=measuredOpen(p,"r");assert(f);
 std::vector<uint8_t> bytes(measuredSize(f));
 assert(measuredRead(f,bytes.data(),bytes.size())==int(bytes.size()));
 measuredClose(f);return bytes;
}
static void writeBytes(const char* p,const std::vector<uint8_t>& bytes) {
 auto f=measuredOpen(p,"w");assert(f);
 assert(measuredWrite(f,bytes.data(),bytes.size())==bytes.size());assert(measuredFinish(f));
}
static void recoveryTests(const std::filesystem::path& root) {
 beginCase(root,"faults");
 Scratch scratch;
 BankStore store(&scratch);
 const std::array<unsigned,8> keys={63,64,127,128,191,192,255,0};
 Raw air={}, got, edit=makeRaw(255,11);
 for(unsigned k:keys)assert(store.append(path,k,air));
 const auto source=contents(path);
 auto reload=[&](bool maybeNew,bool mustBeNew) {
  BankStore cold(&scratch);
  for(unsigned k:keys) {
   assert(cold.read(path,k,got)==1);
   if(k==255&&maybeNew)assert(got==edit||(!mustBeNew&&got==air));
   else assert(got==air);
  }
  assert(cold.read(path,1,got)==0);
 };
 for(int kind=0;kind<2;++kind)for(int cut=1;cut<=2;++cut) {
  fault={};writeBytes(path,source);store.cold();fault={};
  if(kind==0)fault.write=cut;else fault.finish=cut;
  const bool ack=store.append(path,255,edit);
  fault={};reload(true,ack);
  BankStore retry(&scratch);assert(retry.append(path,255,edit));reload(true,true);
 }
 // Preserve the stale root while changing the durable file length.
 fault={};writeBytes(path,source);store.cold();assert(store.append(path,255,edit));
 auto latest=contents(path);
 std::copy_n(source.begin(),bank64::prefix,latest.begin());writeBytes(path,latest);reload(true,true);
 // Both slot checksums fail. Fall back to a validated full replay.
 latest[8+24]^=1;latest[8+bank64::rootBytes+24]^=1;
 writeBytes(path,latest);reload(true,true);
 // An intact prefix plus a corrupt full frame must yield an error.
 latest.back()^=1;writeBytes(path,latest);store.cold();assert(store.read(path,255,got)<0);
 for(int kind=0;kind<4;++kind)for(int cut=1;cut<=12;++cut) {
  fault={};
  for(const char* p:{"/t0/r_-1_0_b0.r6b.bak","/t0/r_-1_0_b0.r6b.tmp"})if(platformExists(p))assert(platformRemove(p));
  writeBytes(path,source);store.cold();fault={};
  if(kind==0)fault.write=cut;
  if(kind==1)fault.finish=cut;
  if(kind==2)fault.rename=cut;
  if(kind==3)fault.remove=cut;
  (void)store.compact(path);
  fault={};reload(false,false);
  BankStore retry(&scratch);assert(retry.append(path,255,edit));reload(true,true);
 }
 // Failed first publication must leave no malformed active file.
 const char* fresh="/t0/r_-2_0_b0.r6b";
 for(int kind=0;kind<3;++kind) {
  fault={};
  if(kind==0)fault.write=1;
  if(kind==1)fault.finish=1;
  if(kind==2)fault.rename=1;
  BankStore empty(&scratch);
  assert(!empty.append(fresh,255,edit));
  fault={};
  assert(!platformExists(fresh)&&empty.read(fresh,255,got)==0);
  assert(empty.append(fresh,255,edit)&&empty.read(fresh,255,got)==1&&got==edit);
  assert(platformRemove(fresh));
 }
 auto before=contents(path);
 BankStore noMemory(nullptr);
 assert(noMemory.read(path,255,got)<0&&!noMemory.append(path,255,air)&&!noMemory.compact(path));
 assert(before==contents(path));
 // A second physical bank can reuse the exact same key.
 const char* other="/t0/r_-1_0_b1.r6b";
 BankStore separate(&scratch);assert(separate.append(other,255,air));
 store.cold();assert(store.read(path,255,got)==1&&got==edit);
 assert(separate.read(other,255,got)==1&&got==air);
 std::fprintf(stderr,"PASS boundary keys, explicit air, stale/damaged locator, allocation refusal, 3 creation, 4 append and 48 compaction fault cases\n");
}
static void checkpointTests(const std::filesystem::path& root) {
 beginCase(root,"checkpoint-faults");
 Scratch scratch;
 const char* test="/t0/r_4_0_b0.r6b";
 const unsigned k=255;
 Raw got;
 for(unsigned interval:{8U,16U}) {
  if(platformExists(test))assert(platformRemove(test));
  BankStore writer(&scratch,interval);
  for(unsigned i=0;i<interval;++i)assert(writer.append(test,k,makeRaw(k,i)));
  const Raw old=makeRaw(k,interval-1),next=makeRaw(k,interval);
  const auto before=contents(test);
  clearIO();
  BankStore cold(&scratch,interval);
  assert(cold.read(test,k,got)==1&&got==old&&io.scanned==interval);
  for(int kind=0;kind<2;++kind)for(int cut=1;cut<=2;++cut) {
   fault={};writeBytes(test,before);writer.cold();fault={};
   if(kind==0)fault.write=cut;else fault.finish=cut;
   const bool ack=writer.append(test,k,next);
   fault={};cold.cold();
   assert(cold.read(test,k,got)==1&&(got==next||(!ack&&got==old)));
   assert(cold.append(test,k,next));cold.cold();
   assert(cold.read(test,k,got)==1&&got==next);
  }
  // A correctly checksummed frame with a self-link must still fail closed.
  writeBytes(test,before);cold.cold();
  assert(cold.read(test,k,got)==1);
  auto bad=contents(test);
  const auto head=cold.root.head[k>>6];
  auto* frame=bad.data()+head;
  lab::put(frame+12,head);
  lab::put(frame+8,bank64::frameChecksum(frame,lab::get(frame)));
  writeBytes(test,bad);cold.cold();assert(cold.read(test,k,got)<0);
 }
 std::fprintf(stderr,"PASS 8 checkpoint interruption cases, bank replay bounds at 8/16, self-link rejection\n");
}
int main(int argc,char** argv) {
#ifdef _WIN32
 _set_fmode(_O_BINARY);
#endif
 if(argc!=2){std::fprintf(stderr,"usage: sol_r64_recovery NEW_EMPTY_OUTPUT_DIRECTORY\n");return 2;}
 auto root=std::filesystem::absolute(argv[1]);
 if(std::filesystem::exists(root)){std::fprintf(stderr,"Output directory must not exist\n");return 2;}
 std::filesystem::create_directories(root);initTerrain();
 recoveryTests(root);
 checkpointTests(root);
 std::puts("layout,phase,samples,p50_us,p95_us,worst_us,opens,seeks,reads,writes,syncs,read_bytes,write_bytes,frames_scanned,modeled_peak_bytes,region_file_bytes");
 run(root,true,8);
 regionstore::invalidateCache();
 std::free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
 run(root,false,8);
 run(root,false,16);
 return 0;
}

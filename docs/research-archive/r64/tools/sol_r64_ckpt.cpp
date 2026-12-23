// Standalone benchmark and fault suite for #157. Compares R55, #151 R6B1 and R6T1.
// Does not modify Luna's harness or the frozen #151 prototype; both are included as is.
#define main luna_r64_main
#include "luna_r64_bench.cpp"
#undef main
#include "sol_r64_recovery.h"
#include "sol_r64_tail.h"
#include "sol_r64_ckpt.h"
#include <optional>
#include <fstream>

using namespace lab;
static constexpr const char* pathB1="/t0/r_-1_0_b0.r6b";
static constexpr const char* pathT1="/t0/r_-1_0_b0.r6t";
static constexpr const char* fileB1="saves/t0/r_-1_0_b0.r6b";
static constexpr const char* fileT1="saves/t0/r_-1_0_b0.r6t";
static constexpr const char* pathC1="/t0/r_-1_0_b0.r6c";
static constexpr const char* fileC1="saves/t0/r_-1_0_b0.r6c";
enum Kind { K_R55, K_R6B1, K_R6T1, K_R6C1 };

struct Pair {
 Kind kind; unsigned I,P;
 std::optional<Adapter> baseline;
 bank64::Scratch s1; bank64t::Scratch s2; bank64c::Scratch s3;
 bank64::Store b1{&s1};
 bank64t::Store b2;
 bank64c::Store b3;
 Pair(Kind k,unsigned i,unsigned p):kind(k),I(i),P(p),b2(&s2,i?i:1,p?p:1),b3(&s3,i?i:1,p?p:1){if(k==K_R55)baseline.emplace(R55);}
 std::string label() const {
  if(kind==K_R55)return "R55";
  if(kind==K_R6B1)return "R6B1_151";
  if(kind==K_R6C1)return "R6C1_I"+std::to_string(I)+"_P"+std::to_string(P);
  return "R6T1_I"+std::to_string(I)+"_P"+std::to_string(P);
 }
 const char* file() const {return kind==K_R6B1?fileB1:kind==K_R6C1?fileC1:fileT1;}
 void cold(){if(baseline)baseline->cold();b1.cold();b2.cold();b3.cold();}
 int read(unsigned k,Raw& raw){
  if(kind==K_R55)return baseline->read(-1,0,0,k,raw);
  if(kind==K_R6C1)return b3.read(pathC1,k,raw);
  return kind==K_R6B1?b1.read(pathB1,k,raw):b2.read(pathT1,k,raw);
 }
 bool edit(unsigned k,const Raw& raw) {
  if(kind==K_R55)return baseline->append(-1,0,0,k,raw);
  Raw got;
  const bool ok=kind==K_R6C1?b3.append(pathC1,k,raw):kind==K_R6B1?b1.append(pathB1,k,raw):b2.append(pathT1,k,raw);
  return ok&&read(k,got)==1&&got==raw;
 }
 bool compact(){if(kind==K_R6C1)return b3.compact(pathC1);return kind==K_R55?baseline->compact(-1,0,0):kind==K_R6B1?b1.compact(pathB1):b2.compact(pathT1);}
 size_t peak() const {if(kind==K_R6C1)return bank64c::workingPeak;return kind==K_R55?budget():kind==K_R6B1?bank64::workingPeak:bank64t::workingPeak;}
 std::uintmax_t fileBytes() {
  std::uintmax_t total=0;
  for(const auto& e:std::filesystem::directory_iterator("saves/t0"))if(e.is_regular_file())total+=e.file_size();
  return total;
 }
};
static void checkedRead(Pair& a,const Ref& ref,unsigned key) {
 Raw got={};assert(a.read(key,got)==int(ref.present[key]));
 if(ref.present[key])assert(got==ref.raw[key]);
}
static double pct(std::vector<double> v,double q){
 if(v.empty())return 0;std::sort(v.begin(),v.end());return v[size_t(std::ceil(q*v.size()))-1];
}
static unsigned long long cnt(uint64_t v){return static_cast<unsigned long long>(v);}
struct Summary {
 std::string label;double p50=0,p95=0,p99=0,worst=0;
 double bytesPerEdit=0,syncsPerEdit=0,writesPerEdit=0,readsPerEdit=0;
 double coldOneReads=0,coldOneBytes=0,coldFourReads=0,coldFourBytes=0;
 double longOneReads=0,longOneBytes=0,longFourReads=0,longFourBytes=0;
 unsigned scanMaxReads=0,scanMaxBytes=0,scanMaxFrames=0;double scanP50Reads=0,scanMaxUs=0;
 double compactUs=0,compactWrite=0,compactFile=0;size_t peak=0;
 uint64_t cat[6]={}; // record, header, delta entries, index-frame entries, trailer, locator
};
struct Out {FILE* phases=nullptr; FILE* cats=nullptr;};
static void phaseRow(FILE* o,Pair& pr,const char* phase,Times& t){
 if(pr.baseline)pr.baseline->counts();
 std::fprintf(o,"%s,%s,%zu,%.3f,%.3f,%.3f,%.3f,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%zu,%llu\n",
  pr.label().c_str(),phase,t.v.size(),t.pct(.5),t.pct(.95),pct(t.v,.99),t.pct(1),
  cnt(io.opens),cnt(io.seeks),cnt(io.reads),cnt(io.writes),cnt(io.syncs),
  cnt(io.readBytes),cnt(io.writeBytes),cnt(io.scanned),pr.peak(),cnt(pr.fileBytes()));
}
// Scans frames written between two file offsets. extra = 4 for R6T1 (idxPos trailer), 0 for R6B1.
static void classify(const char* file,uint64_t from,uint64_t to,unsigned extra,uint64_t cat[6],bool t1){
 std::ifstream in(file,std::ios::binary);std::vector<uint8_t> b((std::istreambuf_iterator<char>(in)),{});
 uint64_t pos=from;
 while(pos+12<=to&&pos+12<=b.size()){
  const uint8_t* p=&b[pos];const unsigned n=get(p),count=p[5],rec=p[6]|(unsigned(p[7])<<8);
  cat[1]+=12;
  if(t1&&!rec){cat[3]+=5*count;cat[4]+=extra;}
  else {cat[0]+=rec;cat[2]+=5*count;cat[4]+=extra;}
  pos+=12+n;
 }
}
static Summary run(const std::filesystem::path& root,Kind kind,unsigned I,unsigned P,Out out,bool detail,const char* tag){
 beginCase(root,tag);
 Pair pair(kind,I,P);Ref ref;Summary s;s.label=pair.label();s.peak=pair.peak();
 auto keys=order(128,42);
 Times times;clearIO();
 auto edit=[&](unsigned k,unsigned version) {
  const Raw raw=makeRaw(k,version);const auto start=Clock::now();
  assert(pair.edit(k,raw));times.add(start);ref.present[k]=true;ref.raw[k]=raw;
 };
 for(unsigned k:keys)edit(k,0);
 if(detail)phaseRow(out.phases,pair,"hills_build",times);
 std::array<std::vector<unsigned>,4> byBank;
 for(unsigned k:keys)byBank[k>>6].push_back(k);
 auto reads=[&](const char* phase,bool all,int only,double* rr,double* rb) {
  times={};clearIO();
  for(unsigned sample=0;sample<16;++sample) {
   pair.cold();const auto start=Clock::now();
   if(all)for(auto& bank:byBank)checkedRead(pair,ref,bank[sample]);
   else if(only>=0)checkedRead(pair,ref,byBank[only][sample]);
   else checkedRead(pair,ref,keys[sample]);
   times.add(start);
  }
  if(rr)*rr=double(io.reads)/16;
  if(rb)*rb=double(io.readBytes)/16;
  if(detail)phaseRow(out.phases,pair,phase,times);
 };
 reads("hills_cold_one",false,-1,&s.coldOneReads,&s.coldOneBytes);
 reads("hills_cold_four",true,-1,&s.coldFourReads,&s.coldFourBytes);
 if(detail){
  const char* names[4]={"hills_cold_bank0","hills_cold_bank1","hills_cold_bank2","hills_cold_bank3"};
  for(int b=0;b<4;++b)reads(names[b],false,b,nullptr,nullptr);
 }
 times={};clearIO();
 for(unsigned i=0;i<64;++i){const auto start=Clock::now();checkedRead(pair,ref,keys[i]);times.add(start);}
 if(detail)phaseRow(out.phases,pair,"hills_warm",times);
 const auto before=std::filesystem::exists(pair.file())?std::filesystem::file_size(pair.file()):0;
 times={};clearIO();
 for(unsigned i=0;i<4096;++i) {
  const auto& bank=byBank[i%4];
  edit(bank[(i/4)%bank.size()],1+(i/4)/bank.size());
 }
 s.p50=times.pct(.5);s.p95=times.pct(.95);s.p99=pct(times.v,.99);s.worst=times.pct(1);
 s.bytesPerEdit=double(io.writeBytes)/4096;s.syncsPerEdit=double(io.syncs)/4096;
 s.writesPerEdit=double(io.writes)/4096;s.readsPerEdit=double(io.reads)/4096;
 if(detail)phaseRow(out.phases,pair,"interleaved_4096",times);
 if(kind!=K_R55){
  const auto after=std::filesystem::file_size(pair.file());
  uint64_t frames=io.writeBytes;
  if(kind!=K_R6C1)classify(pair.file(),before,after,kind==K_R6T1?4:0,s.cat,kind==K_R6T1);
  uint64_t framed=s.cat[0]+s.cat[1]+s.cat[2]+s.cat[3]+s.cat[4];
  if(kind==K_R6C1){s.cat[0]=0;framed=0;}
  s.cat[5]=frames-framed; // everything else written is locator slots
  if(out.cats&&kind!=K_R6C1)std::fprintf(out.cats,"%s,4096,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",s.label.c_str(),
   double(s.cat[0])/4096,double(s.cat[1])/4096,double(s.cat[2])/4096,double(s.cat[3])/4096,
   double(s.cat[4])/4096,double(s.cat[5])/4096,double(frames)/4096);
 }
 reads("long_cold_one",false,-1,&s.longOneReads,&s.longOneBytes);
 reads("long_cold_four",true,-1,&s.longFourReads,&s.longFourBytes);
 // Worst recovery scan: cold lookup after each of 80 further edits, so every
 // locator/tail phase is visited. The lookup targets the other bank.
 {
  std::vector<double> rr,rb,rf,ru;
  for(unsigned i=0;i<80;++i){
   const auto& bank=byBank[i%4];const unsigned k=bank[(i/4*3+1)%bank.size()];
   const Raw raw=makeRaw(k,40+i);assert(pair.edit(k,raw));ref.raw[k]=raw;
   pair.cold();clearIO();const auto start=Clock::now();
   checkedRead(pair,ref,byBank[(i+1)%4][i%byBank[(i+1)%4].size()]);
   ru.push_back(us(start));rr.push_back(double(io.reads));rb.push_back(double(io.readBytes));rf.push_back(double(io.scanned));
  }
  s.scanMaxReads=unsigned(pct(rr,1));s.scanMaxBytes=unsigned(pct(rb,1));s.scanMaxFrames=unsigned(pct(rf,1));
  s.scanP50Reads=pct(rr,.5);s.scanMaxUs=pct(ru,1);
  if(detail)std::fprintf(out.phases,"%s,recovery_scan_max_of_80,80,%.3f,%.3f,%.3f,%.3f,0,0,%u,0,0,%u,0,%u,%zu,0\n",
   pair.label().c_str(),pct(ru,.5),pct(ru,.95),pct(ru,.99),pct(ru,1),s.scanMaxReads,s.scanMaxBytes,s.scanMaxFrames,pair.peak());
 }
 times={};clearIO();
 {const auto start=Clock::now();assert(pair.compact());times.add(start);}
 s.compactUs=times.v[0];s.compactWrite=double(io.writeBytes);s.compactFile=double(pair.fileBytes());
 if(detail)phaseRow(out.phases,pair,"compact_first",times);
 pair.cold();
 for(unsigned k=0;k<256;++k)checkedRead(pair,ref,k);
 reads("compact_cold_one",false,-1,nullptr,nullptr);
 reads("compact_cold_four",true,-1,nullptr,nullptr);
 std::filesystem::current_path(root);std::filesystem::remove_all(root/tag);
 return s;
}

// ---------------- correctness and fault suite for R6C1 ----------------
using TStore=bank64c::Store;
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
static void clean() {
 for(const char* e:{"",".bak",".tmp"}){std::string p=std::string(pathC1)+e;if(platformExists(p.c_str()))assert(platformRemove(p.c_str()));}
}
struct Model {std::array<Raw,256> raw;std::array<bool,256> present={};};
static const Raw airRaw={};
// A deterministic edit script that hits boundaries, explicit air, overwrites and every bank.
struct Edit {unsigned key;Raw raw;};
static std::vector<Edit> script(unsigned count,unsigned seed) {
 std::vector<Edit> v;std::mt19937 g(seed);
 const unsigned fixed[]={63,64,127,128,191,192,255,0,17,34,255,64,0,128,63,192};
 unsigned ver[256]={};
 for(unsigned i=0;i<count;++i) {
  unsigned k=i<16?fixed[i]:(g()%5==0?fixed[g()%16]:g()%256);
  Raw r=makeRaw(k,++ver[k]);
  if(g()%6==0)r=airRaw; // overwrite a live key with explicit air
  v.push_back({k,r});
 }
 return v;
}
static unsigned verifyAll(TStore& s,const Model& m,int tolerate,const Raw* alt,bool altPresent,const char* where) {
 Raw got;unsigned bad=0;
 for(unsigned k=0;k<256;++k) {
  const int r=s.read(pathC1,k,got);
  if(r<0){std::fprintf(stderr,"%s: key %u unreadable\n",where,k);std::_Exit(1);}
  const bool okOld=(r==int(m.present[k]))&&(!r||got==m.raw[k]);
  const bool okNew=int(k)==tolerate&&(r==int(altPresent))&&(!r||got==*alt);
  if(!okOld&&!okNew){std::fprintf(stderr,"%s: key %u mismatch r=%d expectPresent=%d tail=%u end=%u heads=%u,%u,%u,%u\n",where,k,r,int(m.present[k]),s.tail,s.end,s.head[0],s.head[1],s.head[2],s.head[3]);std::_Exit(1);}
  bad+=!okOld;
 }
 return bad;
}
static void apply(Model& m,const Edit& e){m.present[e.key]=true;m.raw[e.key]=e.raw;}
static unsigned long long casesRun=0;
// Inject a failure at every write and sync call of an edit script, reopen cold, retry.
static void faultSweep(unsigned I,unsigned P,unsigned edits,unsigned seed) {
 const auto sc=script(edits,seed);
 for(int kind=0;kind<3;++kind) for(int m=1;;++m) {
  clean();fault={};
  if(kind==0)fault.write=m;
  if(kind==1)fault.finish=m;
  if(kind==2)fault.rename=m;
  bank64c::Scratch scratch;TStore st(&scratch,I,P);Model ref;
  unsigned done=0;bool failed=false;
  for(;done<sc.size();++done){
   if(!st.append(pathC1,sc[done].key,sc[done].raw)){failed=true;break;}
   apply(ref,sc[done]);
  }
  fault={};
  if(!failed){break;} // injection point beyond the script: this kind is exhausted
  ++casesRun;
  {
   bank64c::Scratch s2;TStore cold(&s2,I,P);
   const Edit& e=sc[done];
   verifyAll(cold,ref,int(e.key),&e.raw,true,"after-fault cold read");
   // The failed edit is either absent or whole. Retry it, then finish the script.
   assert(cold.append(pathC1,e.key,e.raw));apply(ref,e);
   verifyAll(cold,ref,-1,nullptr,false,"after retry");
   for(unsigned i=done+1;i<sc.size();++i){assert(cold.append(pathC1,sc[i].key,sc[i].raw));apply(ref,sc[i]);}
   bank64c::Scratch s3;TStore again(&s3,I,P);verifyAll(again,ref,-1,nullptr,false,"after script");
   assert(again.compact(pathC1));
   bank64c::Scratch s4;TStore post(&s4,I,P);verifyAll(post,ref,-1,nullptr,false,"after compaction");
  }
 }
}
// Frame positions of an image, parsed independently of the store under test.
struct Fr {size_t pos,total;unsigned bank,rec;};
static std::vector<Fr> frames(const std::vector<uint8_t>& im) {
 std::vector<Fr> v;size_t pos=bank64c::prefix;
 while(pos+bank64c::header<=im.size()){
  const unsigned n=get(&im[pos]);const size_t total=bank64c::header+n+bank64c::trailer;
  if(pos+total>im.size())break;
  v.push_back({pos,total,im[pos+4],unsigned(im[pos+6]|(im[pos+7]<<8))});pos+=total;
 }
 return v;
}
static void refix(std::vector<uint8_t>& im,const Fr& f) { // recompute checksum and trailer after a deliberate edit
 const unsigned n=unsigned(f.total-bank64c::header-bank64c::trailer);
 put(&im[f.pos+f.total-4],uint32_t(f.total));
 put(&im[f.pos+8],bank64c::checksum(&im[f.pos+bank64c::header],n,bank64c::checksum(&im[f.pos],8)));
}
struct Outcome {unsigned ok=0,refused=0,wrong=0,alt=0;};
// Reads every key cold. Allowed answers: the model, the model with the last (possibly torn) edit applied,
// or a refusal (-1). Anything else is a wrong answer: stale or invented data.
static Outcome probe(const std::vector<uint8_t>& im,const Model& m,const Edit* last,const Model* newer=nullptr) {
 writeBytes(pathC1,im);bank64c::Scratch s;TStore cold(&s,3,3);Outcome o;Raw got;
 for(unsigned k=0;k<256;++k){
  const int r=cold.read(pathC1,k,got);
  if(r<0){++o.refused;cold.cold();continue;}
  const bool good=r==int(m.present[k])&&(!r||got==m.raw[k]);
  const bool next=newer&&r==int(newer->present[k])&&(!r||got==newer->raw[k]);
  const bool tolerated=last&&k==last->key&&r==1&&got==last->raw;
  if(good)++o.ok;else if(next||tolerated)++o.alt;else {++o.wrong;if(std::getenv("DBG2"))std::fprintf(stderr,"  wrong key %u r=%d present=%d\n",k,r,int(m.present[k]));}
 }
 return o;
}
static unsigned long long headerRefusals=0,fuzzFlips=0,fuzzRefusedBanks=0,fuzzSurvivedAll=0;
// Cut the file at every byte of every edit, then damage it in many ways. Never a wrong answer.
static void prefixSweep(unsigned I,unsigned P,unsigned edits,unsigned seed) {
 const auto sc=script(edits,seed);
 clean();fault={};
 bank64c::Scratch scratch;TStore st(&scratch,I,P);
 std::vector<std::vector<uint8_t>> img;std::vector<Model> state;Model ref;
 img.push_back({});
 state.push_back(ref);
 for(const auto& e:sc){
  assert(st.append(pathC1,e.key,e.raw));apply(ref,e);
  img.push_back(contents(pathC1));state.push_back(ref);
 }
 for(unsigned j=1;j<img.size();++j){
  const auto& prev=img[j-1],&cur=img[j];
  const size_t from=prev.empty()?bank64c::prefix:prev.size();
  for(size_t L=from;L<=cur.size();++L){
   std::vector<uint8_t> cut(cur.begin(),cur.begin()+L);
   writeBytes(pathC1,cut);
   bank64c::Scratch s;TStore cold(&s,I,P);
   const Edit& e=sc[j-1];
   verifyAll(cold,state[j-1],int(e.key),&e.raw,true,"byte-prefix cut");
   { // a different, shorter edit must not leave remnants of the torn frame behind
    bank64c::Scratch sz;TStore other(&sz,I,P);const Edit z{(e.key+64U)&255U,airRaw};Model m=state[j-1];apply(m,z);
    assert(other.append(pathC1,z.key,z.raw));
    bank64c::Scratch sy;TStore chk(&sy,I,P);verifyAll(chk,m,int(e.key),&e.raw,true,"short edit after torn cut");
    { // the torn suffix must be gone: a cold open is back on the bounded fast path
     bank64c::Scratch s5;TStore fast(&s5,I,P);clearIO();assert(fast.recover_for_test(pathC1)==0&&io.scanned<=2*P);
    }
    writeBytes(pathC1,cut);
   }
   assert(cold.append(pathC1,e.key,e.raw)); // trims any torn suffix, then appends
   bank64c::Scratch s2;TStore again(&s2,I,P);verifyAll(again,state[j],-1,nullptr,false,"after cut and retry");
   ++casesRun;
  }
 }
 const auto& last=img.back();const Model& m=state.back();const Model& m1=state[state.size()-2];const Edit& le=sc.back();
 // Garbage after the last durable frame, shorter than one edit's write: cut off, nothing lost.
 for(unsigned extra:{1u,3u,11u,12u,13u,40u,64u,300u,1000u}){
  for(int fill=0;fill<3;++fill){
   auto g=last;for(unsigned i=0;i<extra;++i)g.push_back(fill==0?0:fill==1?0xFF:uint8_t(i*37+5));
   auto o=probe(g,m,nullptr);assert(o.refused==0&&o.wrong==0&&o.ok==256);
   writeBytes(pathC1,g);bank64c::Scratch s;TStore t(&s,I,P);assert(t.append(pathC1,le.key,le.raw));
   ++casesRun;
  }
 }
 { // damage longer than any single edit write must fail closed, not truncate silently
  auto g=last;for(unsigned i=0;i<bank64c::maxWrite+200;++i)g.push_back(uint8_t(i*7+1));
  writeBytes(pathC1,g);bank64c::Scratch s;TStore t(&s,I,P);Raw got;
  assert(t.read(pathC1,le.key,got)<0&&!t.append(pathC1,le.key,le.raw));++casesRun;
 }
 { // last frame complete but wrong checksum: treated as torn, previous state intact, append works
  auto fr=frames(last);auto g=last;g[fr.back().pos+bank64c::header]^=1;
  auto o=probe(g,m1,&le,&m);assert(o.wrong==0&&o.refused==0);
  writeBytes(pathC1,g);bank64c::Scratch s;TStore t(&s,I,P);assert(t.append(pathC1,le.key,le.raw));
  bank64c::Scratch s2;TStore again(&s2,I,P);verifyAll(again,m,-1,nullptr,false,"retry after bad last frame");++casesRun;
 }
 { // second half of the last frame zeroed with size intact (torn page)
  auto fr=frames(last);auto g=last;const auto& f=fr.back();
  std::fill(g.begin()+f.pos+f.total/2,g.begin()+f.pos+f.total,0);
  auto o=probe(g,m1,&le,&m);assert(o.wrong==0&&o.refused==0);++casesRun;
 }
 // Forged checkpoints with valid checksums: head in the wrong bank, head past EOF, head at the prefix.
 for(int forge=0;forge<4;++forge) for(unsigned j=img.size()/2;j<img.size();++j){
  auto g=img[j];auto fr=frames(g);const Fr* ck=nullptr;
  for(auto& f:fr)if(f.bank==bank64c::ckptBank)ck=&f;
  if(!ck)continue;
  const size_t at=ck->pos+bank64c::header;
  uint32_t other=0;for(auto& f:fr)if(f.bank==1&&f.rec)other=uint32_t(f.pos);
  if(forge==0&&other)put(&g[at],other);
  if(forge==1)put(&g[at+4],uint32_t(g.size()+100));
  if(forge==2)put(&g[at+8],uint32_t(bank64c::prefix-1));
  if(forge==3)put(&g[at+12],uint32_t(ck->pos)); // head equal to the checkpoint itself
  refix(g,*ck);
  auto o=probe(g,state[j],nullptr);assert(o.wrong==0);
  // checkpoint-in-the-middle forgery must still open: only a hint, never the truth
  assert(o.refused==0);++casesRun;
 }
 // Every single-bit flip of every byte of one image: never a wrong answer. Counts refusals.
 {
  const unsigned J=std::min<unsigned>(img.size()-1,14);
  const auto& im=img[J];const auto fr=frames(im);
  for(size_t pos=0;pos<im.size();++pos) for(int bit:{0,7}){
   auto g=im;g[pos]^=uint8_t(1u<<bit);
   unsigned kindOf=0;bool inHeader=false;
   for(auto& f:fr)if(pos>=f.pos&&pos<f.pos+f.total){kindOf=f.bank==bank64c::ckptBank?2:f.rec?0:1;inHeader=pos<f.pos+8;}
   const bool lastFrame=!fr.empty()&&pos>=fr.back().pos;
   auto o=probe(g,state[J],&sc[J-1],J>=1?&state[J]:nullptr);
   // damaged edit frames may only cost their own keys; damaged index and checkpoint frames cost nothing
   // header-field damage (first 8 bytes) of a redundant frame cannot be proven harmless: that bank is refused
   if(pos>=bank64c::prefix&&kindOf!=0&&!inHeader&&o.refused&&!lastFrame)std::fprintf(stderr,"flip pos %zu bit %d kind %u refused %u in image %u size %zu\n",pos,bit,kindOf,o.refused,J,im.size());
   if(pos>=bank64c::prefix&&kindOf!=0&&!inHeader)assert(o.refused==0||lastFrame);
   if(inHeader&&kindOf!=0&&o.refused)++headerRefusals;
   if(o.wrong)std::fprintf(stderr,"WRONG flip pos %zu bit %d kind %u inHeader %d wrong %u ok %u alt %u ref %u size %zu\n",pos,bit,kindOf,int(inHeader),o.wrong,o.ok,o.alt,o.refused,im.size());
   assert(o.wrong==0);
   ++fuzzFlips;fuzzRefusedBanks+=o.refused>0;fuzzSurvivedAll+=o.refused==0&&o.alt==0&&o.ok==256;
   ++casesRun;
  }
 }
 // Replay bound after an uninterrupted run: a cold open validates at most 2P frames.
 {
  unsigned worst=0;
  for(unsigned j=1;j<img.size();++j){
   writeBytes(pathC1,img[j]);bank64c::Scratch s;TStore cold(&s,I,P);Raw got;
   clearIO();assert(cold.recover_for_test(pathC1)>=0);
   worst=std::max<unsigned>(worst,unsigned(io.scanned));
  }
  assert(worst<=2*P);++casesRun;
 }
 clean();
}
// Random cold reopens, compaction in the middle, compared with an independent model.
static void randomRun(unsigned I,unsigned P,unsigned seed) {
 clean();fault={};std::mt19937 g(seed);Model ref;
 bank64c::Scratch scratch;auto st=std::make_unique<TStore>(&scratch,I,P);
 for(unsigned i=0;i<700;++i){
  const unsigned k=g()%256;Raw r=makeRaw(k,g()%9);if(g()%7==0)r=airRaw;
  assert(st->append(pathC1,k,r));ref.present[k]=true;ref.raw[k]=r;
  if(g()%5==0)st->cold();
  if(g()%97==0)assert(st->compact(pathC1));
  if(g()%61==0){bank64c::Scratch s2;TStore c(&s2,I,P);verifyAll(c,ref,-1,nullptr,false,"random");}
 }
 bank64c::Scratch s3;TStore c(&s3,I,P);verifyAll(c,ref,-1,nullptr,false,"random final");++casesRun;
 clean();
}
static void compactFaultSweep(unsigned I,unsigned P) {
 const auto sc=script(48,5);
 auto build=[&](bank64c::Scratch& scratch,Model& ref){
  clean();fault={};TStore st(&scratch,I,P);ref=Model{};
  for(const auto& e:sc){assert(st.append(pathC1,e.key,e.raw));apply(ref,e);}
 };
 for(int kind=0;kind<4;++kind) for(int m=1;;++m){
  bank64c::Scratch scratch;Model ref;build(scratch,ref);
  TStore st(&scratch,I,P);fault={};
  if(kind==0)fault.write=m;
  if(kind==1)fault.finish=m;
  if(kind==2)fault.rename=m;
  if(kind==3)fault.remove=m;
  const bool ok=st.compact(pathC1);
  const unsigned ops[4]={fault.nw,fault.nf,fault.nr,fault.nd};
  fault={};
  const bool fired=int(ops[kind])>=m;
  { // a failed or interrupted compaction must never change the acknowledged contents
   bank64c::Scratch s2;TStore cold(&s2,I,P);verifyAll(cold,ref,-1,nullptr,false,"compaction interrupted");
   const Edit extra{255,makeRaw(255,77)};
   assert(cold.append(pathC1,extra.key,extra.raw));apply(ref,extra);
   bank64c::Scratch s3;TStore again(&s3,I,P);verifyAll(again,ref,-1,nullptr,false,"append after interrupted compaction");
  }
  ++casesRun;
  if(!fired){assert(ok);break;}
 }
}
static void suite(const std::filesystem::path& root) {
 beginCase(root,"faults");
 const unsigned cfg[][2]={{1,1},{3,3},{4,2},{8,16},{16,16},{64,32}};
 for(const auto& c:cfg){faultSweep(c[0],c[1],40,7);randomRun(c[0],c[1],c[0]*31+c[1]);}
 for(const auto& c:std::vector<std::array<unsigned,2>>{{3,3},{4,2},{16,16}})prefixSweep(c[0],c[1],24,11);
 for(const auto& c:std::vector<std::array<unsigned,2>>{{3,3},{16,16}})compactFaultSweep(c[0],c[1]);
 // Allocation refusal leaves the file untouched and a later retry succeeds.
 {
  clean();bank64c::Scratch scratch;TStore st(&scratch,8,8);const Edit e{255,makeRaw(255,3)};
  assert(st.append(pathC1,e.key,e.raw));
  const auto before=contents(pathC1);Raw got;
  TStore noMemory(nullptr,8,8);
  assert(noMemory.read(pathC1,255,got)<0&&!noMemory.append(pathC1,255,airRaw)&&!noMemory.compact(pathC1));
  assert(before==contents(pathC1));
  assert(st.append(pathC1,255,airRaw));
  bank64c::Scratch s2;TStore cold(&s2,8,8);assert(cold.read(pathC1,255,got)==1&&got==airRaw);
  // Same key in a second physical bank file stays independent.
  const char* other="/t0/r_-1_0_b1.r6t";TStore sep(&scratch,8,8);
  assert(sep.append(other,255,e.raw)&&cold.read(pathC1,255,got)==1&&got==airRaw&&sep.read(other,255,got)==1&&got==e.raw);
  assert(platformRemove(other));++casesRun;
 }
 clean();
 {clean();bank64c::Scratch sc0;TStore none(&sc0,8,4);assert(none.compact(pathC1)&&!platformExists(pathC1));++casesRun;} // missing file: true, creates nothing
 std::fprintf(stderr,"PASS R6C1 suite: %llu cases. Bit-flip fuzz of one image: %llu flips (2 bits per byte), 0 wrong answers, %llu opened every key exactly, header-field damage of redundant frames refused a bank %llu times. Also: fault at every write/sync/rename of 40-edit scripts for 6 configs, every byte prefix of 24-edit scripts, garbage tails, over-long tails fail closed, bad last frame, torn page, forged checkpoints, 700-edit random runs with cold reopen and compaction, 4x2 compaction fault sweeps, replay bound <= 2P frames, allocation refusal\n",casesRun,fuzzFlips,fuzzSurvivedAll,headerRefusals);
}
int main(int argc,char** argv) {
#ifdef _WIN32
 _set_fmode(_O_BINARY);
#endif
 if(argc!=2){std::fprintf(stderr,"usage: sol_r64_tail NEW_EMPTY_OUTPUT_DIRECTORY\n");return 2;}
 auto root=std::filesystem::absolute(argv[1]);
 if(std::filesystem::exists(root)){std::fprintf(stderr,"Output directory must not exist\n");return 2;}
 std::filesystem::create_directories(root);initTerrain();
 suite(root);
 if(std::getenv("R6C1_SUITE_ONLY"))return 0;
 Out out;
 out.phases=std::fopen((root/"phases.csv").string().c_str(),"w");
 out.cats=std::fopen((root/"bytes_by_component.csv").string().c_str(),"w");
 FILE* sweep=std::fopen((root/"sweep.csv").string().c_str(),"w");
 assert(out.phases&&out.cats&&sweep);
 std::fputs("layout,phase,samples,p50_us,p95_us,p99_us,worst_us,opens,seeks,reads,writes,syncs,read_bytes,write_bytes,frames_scanned,modeled_peak_bytes,region_file_bytes\n",out.phases);
 std::fputs("layout,edits,record_B,frame_header_B,delta_or_full_index_entries_B,index_frame_entries_B,idxPos_trailer_B,locator_B,total_written_B_per_edit\n",out.cats);
 std::fputs("layout,p50_us,p95_us,p99_us,worst_us,bytes_per_edit,syncs_per_edit,writes_per_edit,reads_per_edit,cold1_reads,cold1_bytes,cold4_reads,cold4_bytes,long1_reads,long1_bytes,long4_reads,long4_bytes,scan_max_reads,scan_max_bytes,scan_max_frames,scan_p50_reads,scan_max_us,compact_us,compact_write_bytes,compact_file_bytes,modeled_peak_bytes\n",sweep);
 auto emit=[&](const Summary& s){
  std::fprintf(sweep,"%s,%.1f,%.1f,%.1f,%.1f,%.1f,%.3f,%.2f,%.2f,%.2f,%.0f,%.2f,%.0f,%.2f,%.0f,%.2f,%.0f,%u,%u,%u,%.1f,%.1f,%.0f,%.0f,%.0f,%zu\n",
   s.label.c_str(),s.p50,s.p95,s.p99,s.worst,s.bytesPerEdit,s.syncsPerEdit,s.writesPerEdit,s.readsPerEdit,
   s.coldOneReads,s.coldOneBytes,s.coldFourReads,s.coldFourBytes,s.longOneReads,s.longOneBytes,s.longFourReads,s.longFourBytes,
   s.scanMaxReads,s.scanMaxBytes,s.scanMaxFrames,s.scanP50Reads,s.scanMaxUs,s.compactUs,s.compactWrite,s.compactFile,s.peak);
 };
 emit(run(root,K_R55,0,0,out,true,"r55"));
 std::fflush(out.phases);
 regionstore::invalidateCache();std::free(regionstore::cache);regionstore::cache=nullptr;regionstore::cacheCapacity=0;
 emit(run(root,K_R6B1,0,0,out,true,"r6b1"));
 // Pinned candidate gets the full phase listing; the grid gets summaries only.
 emit(run(root,K_R6T1,8,4,out,true,"r6t1_frozen_comparator"));
 emit(run(root,K_R6C1,8,4,out,true,"r6c1_pin"));
 for(unsigned i:{4u,8u,16u,32u})for(unsigned p:{1u,2u,4u,8u,16u}){
  if(i==8&&p==4)continue;
  char tag[32];std::snprintf(tag,sizeof tag,"r6c1_%u_%u",i,p);
  emit(run(root,K_R6C1,i,p,out,false,tag));
 }
 std::fclose(out.phases);std::fclose(out.cats);std::fclose(sweep);
 return 0;
}

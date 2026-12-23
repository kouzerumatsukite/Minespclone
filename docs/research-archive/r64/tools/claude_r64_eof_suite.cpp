// Hardening suite for Sol's R6E1 (#168). Host file API only. Adds what the first suite lacked:
// bit flips, read and seek errors, lossy sync, unreported faults, bounded open after compaction.
// g++ -std=c++17 -O2 tools/claude_r64_eof_suite.cpp -o r6e1-suite && ./r6e1-suite NEW_EMPTY_DIRECTORY
#define main luna_benchmark_main
#include "luna_r64_bench.cpp"
#undef main
using namespace lab;
// Read and seek errors are injected into the store under test only (the macros end below).
static int injAt=0,injN=0;static bool injPersist=false;
static bool inject(){if(!injAt)return false;++injN;return injPersist?injN>=injAt:injN==injAt;}
static int realRead(PlatformFile&f,uint8_t*p,size_t n){return measuredRead(f,p,n);}
static bool realSeek(PlatformFile&f,uint32_t o,int m){return measuredSeek(f,o,m);}
#define measuredRead(f,p,n) (inject()?-1:realRead(f,p,n))
#define measuredSeek(f,o,m) (inject()?false:realSeek(f,o,m))
#include "sol_r64_eof.h"
#undef measuredRead
#undef measuredSeek
using EofStore=sol_eof::Store;
static constexpr const char* region="/t0/r_-1_0_b0.r6e";
static unsigned long long cases=0,flipsLast=0,flipsAll=0,flipsRefused=0,ioCases=0,ioFailed=0;
static std::vector<uint8_t> bytes(const char* p){
 auto f=measuredOpen(p,"r");assert(f);std::vector<uint8_t> d(measuredSize(f));
 assert(realRead(f,d.data(),d.size())==int(d.size()));measuredClose(f);return d;}
static void clean(){
 fault={};injAt=0;
 for(const char* e:{"",".bak",".tmp"}){std::string p=std::string(region)+e;if(platformExists(p.c_str()))assert(platformRemove(p.c_str()));}}
static void restore(const std::vector<uint8_t>& d){
 clean();auto f=measuredOpen(region,"w");assert(f);
 assert(measuredWrite(f,d.data(),d.size())==d.size()&&measuredFinish(f));}
struct Model{std::array<Raw,256> raw;std::array<bool,256> present={};};
struct Edit{unsigned key;Raw raw;};
static const Raw air={};
static std::vector<Edit> script(unsigned count,unsigned seed){
 std::vector<Edit> v;std::mt19937 g(seed);
 const unsigned fixed[]={63,64,127,128,191,192,255,0,17,34,255,64,0,128,63,192};
 unsigned ver[256]={};
 for(unsigned i=0;i<count;++i){
  unsigned k=i<16?fixed[i]:(g()%5==0?fixed[g()%16]:g()%256);
  Raw r=makeRaw(k,++ver[k]);if(g()%6==0)r=air;v.push_back({k,r});}
 return v;}
static void apply(Model& m,const Edit& e){m.present[e.key]=true;m.raw[e.key]=e.raw;}
// Reads every key cold. exact: the model. stale: the previous model. refused: -1. wrong: anything else.
struct Out{unsigned exact=0,refused=0,stale=0,wrong=0;};
static Out readAll(EofStore& s,const Model& m,const Model* older,const Edit* tolerated=nullptr){
 Out o;Raw got;
 for(unsigned k=0;k<256;++k){
  const int r=s.read(region,k,got);
  if(r<0){++o.refused;s.cold();continue;}
  if(r==int(m.present[k])&&(!r||got==m.raw[k]))++o.exact;
  else if(tolerated&&k==tolerated->key&&r==1&&got==tolerated->raw)++o.exact;
  else if(older&&r==int(older->present[k])&&(!r||got==older->raw[k]))++o.stale;
  else ++o.wrong;}
 return o;}
static Out probe(const std::vector<uint8_t>& im,const Model& m,const Model* older){
 restore(im);sol_eof::Scratch w;EofStore s(&w);return readAll(s,m,older);}
static void mustMatch(EofStore& s,const Model& m,const char* where){
 const auto o=readAll(s,m,nullptr);
 if(o.exact!=256){std::fprintf(stderr,"%s: %u exact, %u refused, %u wrong\n",where,o.exact,o.refused,o.wrong);std::_Exit(1);}}
struct Images{std::vector<std::vector<uint8_t>> img{{}};std::vector<Model> state{Model{}};std::vector<Edit> sc;};
static Images build(unsigned n,unsigned seed){
 clean();Images r;r.sc=script(n,seed);sol_eof::Scratch w;EofStore st(&w);Model ref;
 for(const auto& e:r.sc){assert(st.append(region,e.key,e.raw));apply(ref,e);r.img.push_back(bytes(region));r.state.push_back(ref);}
 return r;}
static void bound(const char* where,unsigned limit){
 sol_eof::Scratch w;EofStore s(&w);Raw got;clearIO();s.read(region,0,got);
 if(s.replay>limit){std::fprintf(stderr,"%s: open replayed %u transactions, limit %u\n",where,s.replay,limit);std::_Exit(1);}}
// 1. Flip bytes of the last transaction (all bytes, 4 patterns) and of the whole image: never a wrong or old answer.
static void flipSweeps(){
 for(unsigned N:{3u,31u,32u,33u,40u}){
  auto im=build(N,5);const auto& cur=im.img.back();const size_t from=im.img[N-1].size();
  for(size_t pos=from;pos<cur.size();++pos)for(uint8_t x:{uint8_t(1),uint8_t(0x80),uint8_t(0xFF),uint8_t(0x10)}){
   auto bad=cur;bad[pos]^=x;const auto o=probe(bad,im.state.back(),&im.state[N-1]);
   assert(o.wrong==0&&o.stale==0);++flipsLast;++cases;}
  if(N==40)continue; // the whole-image sweep is the slow one
  for(size_t pos=0;pos<cur.size();++pos)for(uint8_t x:{uint8_t(1),uint8_t(0x80)}){
   auto bad=cur;bad[pos]^=x;const auto o=probe(bad,im.state.back(),&im.state[N-1]);
   assert(o.wrong==0&&o.stale==0);++flipsAll;flipsRefused+=o.refused>0;++cases;}
 }
}
// 2. A read or seek error at every ordinal, transient and persistent, during append, read and compaction.
static void ioSweeps(){
 for(unsigned N:{3u,31u,33u}){
  auto im=build(N,9);const auto image=im.img.back();const Model ref=im.state.back();
  const Raw nr=makeRaw(17,99);Model refNext=ref;refNext.present[17]=true;refNext.raw[17]=nr;
  for(int per=0;per<2;++per)for(int m=1;m<400;++m){
   restore(image);sol_eof::Scratch s1;EofStore t(&s1);injAt=m;injN=0;injPersist=per;
   const bool ok=t.append(region,17,nr);const bool fired=injN>=m;injAt=0;
   if(!ok){assert(bytes(region)==image);++ioFailed;}
   {sol_eof::Scratch s2;EofStore c(&s2);mustMatch(c,ok?refNext:ref,ok?"io error, edit kept":"io error, nothing lost");}
   for(unsigned k:{0u,63u,64u,127u,128u,191u,192u,255u,17u}){
    restore(image);sol_eof::Scratch s3;EofStore r(&s3);Raw got;injAt=m;injN=0;injPersist=per;
    const int v=r.read(region,k,got);injAt=0;
    assert(v<0||(v==int(ref.present[k])&&(!v||got==ref.raw[k])));assert(bytes(region)==image);++ioCases;}
   restore(image);sol_eof::Scratch s4;EofStore q(&s4);injAt=m;injN=0;injPersist=per;
   const bool cok=q.compact(region);injAt=0;
   if(!cok)assert(bytes(region)==image);
   {sol_eof::Scratch s5;EofStore c(&s5);mustMatch(c,ref,"compaction under io error");}
   ioCases+=2;cases+=2;
   if(!fired&&m>10)break;}
 }
}
// 3. A failed write, sync or rename at every call of a script that crosses two checkpoints. A failed sync
// drops the bytes written since the last good sync. A fault that fires must be reported.
static void faultSweep(unsigned edits,unsigned seed){
 const auto sc=script(edits,seed);
 for(int kind=0;kind<3;++kind)for(int m=1;;++m){
  clean();
  if(kind==0)fault.write=m;if(kind==1)fault.finish=m;if(kind==2)fault.rename=m;
  const int fireAt=m;sol_eof::Scratch w;EofStore st(&w);Model ref;unsigned done=0;bool failed=false,lost=false;
  for(;done<sc.size();++done){
   const bool had=platformExists(region);const auto snap=had?bytes(region):std::vector<uint8_t>{};
   const bool ok=st.append(region,sc[done].key,sc[done].raw);
   const int ops=kind==0?fault.nw:kind==1?fault.nf:fault.nr;
   if(kind==1&&!lost&&ops>=fireAt){lost=true; // power loss: unsynced bytes vanish
    clean();if(had){auto f=measuredOpen(region,"w");assert(f);measuredWrite(f,snap.data(),snap.size());measuredFinish(f);}
    else if(false){} fault={};}
   if(!ok){failed=true;break;}
   apply(ref,sc[done]);
   assert(!(lost||ops>=fireAt)&&"fault fired but the edit was acknowledged");
  }
  fault={};
  if(!failed)break;
  ++cases;
  const Edit& e=sc[done];
  {sol_eof::Scratch s2;EofStore cold(&s2);
   const auto o=readAll(cold,ref,nullptr,&e);assert(o.exact==256);
   // the store that saw the failure must not keep stale state in memory: retry and continue through it
   assert(st.append(region,e.key,e.raw));apply(ref,e);mustMatch(st,ref,"after retry, same store");
   for(unsigned i=done+1;i<sc.size();++i){assert(st.append(region,sc[i].key,sc[i].raw));apply(ref,sc[i]);}
   sol_eof::Scratch s3;EofStore again(&s3);mustMatch(again,ref,"after script");
   assert(again.compact(region));bound("after compaction",1);
   sol_eof::Scratch s4;EofStore post(&s4);mustMatch(post,ref,"after compaction");}
 }
}
// 4. Every byte prefix of the edits around checkpoints, then a different shorter edit and the identical retry.
static void prefixSweep(){
 auto im=build(70,11);const auto& sc=im.sc;
 for(unsigned j:{1u,2u,9u,30u,31u,32u,33u,34u,63u,64u,65u}){
  const auto& prev=im.img[j-1],&cur=im.img[j];
  for(size_t L=std::max<size_t>(prev.size(),sol_eof::prefix);L<=cur.size();++L){
   std::vector<uint8_t> cut(cur.begin(),cur.begin()+L);
   restore(cut);sol_eof::Scratch s;EofStore c(&s);
   const Edit& e=sc[j-1];assert(readAll(c,im.state[j-1],nullptr,&e).exact==256);
   {sol_eof::Scratch sz;EofStore o(&sz);const Edit z{(e.key+64U)&255U,air};Model m=im.state[j-1];apply(m,z);
    assert(o.append(region,z.key,z.raw));sol_eof::Scratch sy;EofStore chk(&sy);
    assert(readAll(chk,m,nullptr,&e).exact==256);bound("torn suffix removed",sol_eof::period);}
   restore(cut);sol_eof::Scratch s2;EofStore r(&s2);
   assert(r.append(region,e.key,e.raw));sol_eof::Scratch s3;EofStore again(&s3);mustMatch(again,im.state[j],"after cut and retry");
   ++cases;}
 }
}
// 5. Compaction faults: nothing acknowledged changes, a fired fault is reported, a good compaction opens in one transaction.
static void compactSweep(unsigned n){
 auto im=build(n,13);const auto image=im.img.back();const Model ref=im.state.back();
 for(int kind=0;kind<4;++kind)for(int m=1;;++m){
  restore(image);fault={};sol_eof::Scratch w;EofStore st(&w);
  if(kind==0)fault.write=m;if(kind==1)fault.finish=m;if(kind==2)fault.rename=m;if(kind==3)fault.remove=m;
  const bool ok=st.compact(region);const int ops[4]={fault.nw,fault.nf,fault.nr,fault.nd};fault={};
  const bool fired=ops[kind]>=m;
  if(fired&&ok)std::fprintf(stderr,"kind %d m %d ops %d,%d,%d,%d\n",kind,m,ops[0],ops[1],ops[2],ops[3]);
  if(fired)assert(!ok&&"compaction acknowledged although an operation failed");
  {sol_eof::Scratch s2;EofStore c(&s2);mustMatch(c,ref,"compaction interrupted");
   if(!fired){assert(ok);bound("open after compaction",1);}
   const Edit x{255,makeRaw(255,77)};assert(c.append(region,x.key,x.raw));Model m2=ref;apply(m2,x);
   sol_eof::Scratch s3;EofStore again(&s3);mustMatch(again,m2,"append after interrupted compaction");}
  ++cases;if(!fired)break;}
}
// 6. Random run with cold reopens and compaction; missing file; no scratch.
static void randomRun(){
 clean();std::mt19937 g(21);Model ref;sol_eof::Scratch w;auto st=std::make_unique<EofStore>(&w);
 for(unsigned i=0;i<500;++i){
  const unsigned k=g()%256;Raw r=makeRaw(k,g()%9);if(g()%7==0)r=air;
  assert(st->append(region,k,r));ref.present[k]=true;ref.raw[k]=r;
  if(g()%5==0)st->cold();
  if(g()%97==0){assert(st->compact(region));bound("random compaction",1);}
  if(g()%61==0){sol_eof::Scratch s2;EofStore c(&s2);mustMatch(c,ref,"random");}}
 sol_eof::Scratch s3;EofStore c(&s3);mustMatch(c,ref,"random final");++cases;
 clean();sol_eof::Scratch w2;EofStore none(&w2);
 assert(none.compact(region)&&!platformExists(region)); // never created: true, nothing created
 assert(none.read(region,3,*new Raw)==0);
 clean();++cases;
}

// 7. Tearing a full 256-key checkpoint transaction (about 1.6 KB), then a shorter edit and the retry.
static void bigCheckpointCuts(){
 clean();sol_eof::Scratch w;EofStore st(&w);Model ref,before;std::vector<uint8_t> prev,cur;
 for(unsigned i=0;i<256;++i){
  if(i==255){before=ref;prev=bytes(region);}
  const Raw r=makeRaw(i,1);assert(st.append(region,i,r));ref.present[i]=true;ref.raw[i]=r;}
 cur=bytes(region);assert(cur.size()-prev.size()>1300);
 const Edit e{255,makeRaw(255,1)};
 for(size_t L=prev.size();L<=cur.size();++L){
  std::vector<uint8_t> cut(cur.begin(),cur.begin()+L);
  restore(cut);sol_eof::Scratch s;EofStore c(&s);assert(readAll(c,before,nullptr,&e).exact==256);
  {sol_eof::Scratch sz;EofStore o(&sz);const Edit z{3,air};Model m=before;apply(m,z);
   assert(o.append(region,z.key,z.raw));sol_eof::Scratch sy;EofStore chk(&sy);assert(readAll(chk,m,nullptr,&e).exact==256);
   bound("after big torn checkpoint",sol_eof::period);}
  restore(cut);sol_eof::Scratch s2;EofStore r(&s2);assert(r.append(region,e.key,e.raw));
  sol_eof::Scratch s3;EofStore again(&s3);mustMatch(again,ref,"after big checkpoint cut and retry");++cases;}
}
// 8. Forged transactions with valid checksums: unsorted or out-of-range checkpoint entries must be refused.
static void forgedCheckpoints(){
 auto im=build(32,5);const auto good=im.img.back();const size_t start=im.img[31].size();
 const unsigned rec=good[start+4]|(good[start+5]<<8),n=good[start+6]|(good[start+7]<<8);
 assert(n>=2);
 auto fix=[&](std::vector<uint8_t>& g){ // recompute the transaction checksum
  const unsigned payload=rec+5*n;put(&g[start],sol_eof::digest(&g[start+sol_eof::header],payload,sol_eof::digest(&g[start+4],8)));};
 const size_t list=start+sol_eof::header+rec;
 for(int forge=0;forge<4;++forge){
  auto g=good;
  if(forge==0)for(unsigned b=0;b<5;++b)std::swap(g[list+b],g[list+5+b]);             // entries out of order
  if(forge==1)put(&g[list+1],uint32_t(g.size()+50));                                 // offset past the checkpoint
  if(forge==2)put(&g[list+1],uint32_t(sol_eof::prefix-1));                           // offset inside the file prefix
  if(forge==3)g[list]=g[list+5];                                                     // duplicate key
  fix(g);auto o=probe(g,im.state.back(),&im.state[31]);
  assert(o.wrong==0&&o.stale==0&&o.refused>0);++cases;}
}
// 9. A store opened earlier must not extend or rewrite a file that shrank behind it.
static void shrunkBehind(){
 auto im=build(5,3);restore(im.img[5]);sol_eof::Scratch w;EofStore st(&w);Raw got;assert(st.read(region,0,got)>=0);
 const auto shorter=im.img[4];restore(shorter);
 assert(!st.append(region,9,makeRaw(9,2)));assert(bytes(region)==shorter);++cases;
}

// 10. Footer integrity: a damaged footer magic or checksum of any transaction in the replay window
// must refuse the region. Reading back correct values is not enough, the footer is the commit mark.
static void footerFlips(){
 for(unsigned N:{3u,31u}){
  auto im=build(N,5);const auto& cur=im.img.back();size_t pos=sol_eof::prefix;unsigned seen=0;
  while(pos<cur.size()){
   const unsigned rec=cur[pos+4]|(cur[pos+5]<<8),n=cur[pos+6]|(cur[pos+7]<<8);
   const size_t total=sol_eof::header+rec+5*size_t(n)+sol_eof::footer,foot=pos+total-sol_eof::footer;
   for(unsigned b:{0u,1u,3u,16u,17u,19u}){ // magic bytes and checksum bytes
    auto bad=cur;bad[foot+b]^=1;const auto o=probe(bad,im.state.back(),&im.state[N-1]);
    assert(o.wrong==0&&o.stale==0&&o.refused>0);++cases;}
   pos+=total;++seen;}
  assert(seen==N);
 }
}
int main(int argc,char** argv){
 setvbuf(stderr,nullptr,_IONBF,0);
 if(argc!=2){std::fprintf(stderr,"usage: r6e1-suite NEW_EMPTY_OUTPUT_DIRECTORY\n");return 2;}
 auto root=std::filesystem::absolute(argv[1]);
 if(std::filesystem::exists(root)){std::fprintf(stderr,"Output directory must not exist\n");return 2;}
 std::filesystem::create_directories(root);initTerrain();beginCase(root,"hardening");
 flipSweeps();ioSweeps();faultSweep(70,7);prefixSweep();compactSweep(40);compactSweep(3);randomRun();bigCheckpointCuts();forgedCheckpoints();shrunkBehind();footerFlips();
 std::fprintf(stderr,"PASS R6E1 hardening suite: %llu cases. Last-transaction flips %llu and whole-image flips %llu (%llu refused the region): 0 wrong, 0 old-value answers. Read/seek errors, transient and persistent, at every ordinal: %llu cases, %llu failed appends left the file bytes unchanged. Also: fault at every write/sync/rename of a 70-edit script with lossy sync and unreported-fault check, byte prefixes around checkpoints, compaction fault sweeps with bounded open, random run, missing-file compact.\n",cases,flipsLast,flipsAll,flipsRefused,ioCases,ioFailed);
 return 0;
}

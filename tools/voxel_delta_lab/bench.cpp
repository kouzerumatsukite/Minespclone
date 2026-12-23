#include "format.h"
#include "../../platforms/nosdk8266/littlefs/lfs.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using namespace delta_lab;
namespace {
unsigned edits=512;
constexpr unsigned Block=4096, Page=256, Blocks=504, Keys=64, Limit=16;
struct Counts {uint64_t reads=0,programs=0,bytes=0,erases=0,syncs=0;};
struct Flash {
 std::vector<uint8_t> data=std::vector<uint8_t>(Block*Blocks,255);
 Counts c;
 int cut=-1,events=0,part=0;
 bool dead=false;
 bool hit(){if(dead)return true;if(cut>=0&&events++==cut){dead=true;return true;}return false;}
 static Flash& self(const lfs_config* c){return *static_cast<Flash*>(c->context);}
 static int read(const lfs_config* cfg,lfs_block_t b,lfs_off_t o,void* p,lfs_size_t n){
  auto& f=self(cfg);if(f.dead)return LFS_ERR_IO;assert(b<Blocks&&o+n<=Block);
  ++f.c.reads;memcpy(p,f.data.data()+b*Block+o,n);return 0;
 }
 static int prog(const lfs_config* cfg,lfs_block_t b,lfs_off_t o,const void* p,lfs_size_t n){
  auto& f=self(cfg);if(f.dead)return LFS_ERR_IO;assert(b<Blocks&&o+n<=Block&&o%Page==0&&n%Page==0);
  bool cut=f.hit();unsigned m=cut?unsigned(n* f.part/2):n;
  auto q=f.data.data()+b*Block+o;auto s=static_cast<const uint8_t*>(p);
  for(unsigned i=0;i<m;++i){assert((q[i]&s[i])==s[i]);q[i]&=s[i];}
  ++f.c.programs;f.c.bytes+=m;return cut?LFS_ERR_IO:0;
 }
 static int erase(const lfs_config* cfg,lfs_block_t b){
  auto& f=self(cfg);if(f.dead)return LFS_ERR_IO;assert(b<Blocks);bool cut=f.hit();
  memset(f.data.data()+b*Block,255,cut?Block*f.part/2:Block);
  ++f.c.erases;return cut?LFS_ERR_IO:0;
 }
 static int sync(const lfs_config* cfg){auto& f=self(cfg);++f.c.syncs;return f.hit()?LFS_ERR_IO:0;}
 void reset(){c={};cut=-1;events=0;dead=false;}
};
struct FS {
 Flash& flash;
 lfs_t l{};lfs_config cfg{};
 alignas(4) uint8_t rb[Page]{},pb[Page]{},lb[16]{};
 bool mounted=false;
 explicit FS(Flash& f):flash(f){
  cfg.context=&f;cfg.read=Flash::read;cfg.prog=Flash::prog;cfg.erase=Flash::erase;cfg.sync=Flash::sync;
  cfg.read_size=Page;cfg.prog_size=Page;cfg.block_size=Block;cfg.block_count=Blocks;
  cfg.block_cycles=500;cfg.cache_size=Page;cfg.lookahead_size=16;
  cfg.read_buffer=rb;cfg.prog_buffer=pb;cfg.lookahead_buffer=lb;
 }
 void format(){assert(lfs_format(&l,&cfg)==0);mount();}
 void mount(){assert(lfs_mount(&l,&cfg)==0);mounted=true;}
 void remount(){assert(mounted);assert(lfs_unmount(&l)==0);mounted=false;mount();}
 ~FS(){if(mounted)lfs_unmount(&l);}
};
struct File {
 lfs_t* fs; lfs_file_t f{};lfs_file_config cfg{};alignas(4) uint8_t buf[Page]{};
 bool open=false;
 explicit File(FS& s):fs(&s.l){cfg.buffer=buf;}
 int start(const char* path,int flags){int r=lfs_file_opencfg(fs,&f,path,flags,&cfg);open=r==0;return r;}
 int close(){if(!open)return 0;open=false;return lfs_file_close(fs,&f);}
 ~File(){if(open)close();}
 int write(const Frame& r){
  int a=lfs_file_write(fs,&f,r.header,10);if(a!=10)return -1;
  if(r.size&&lfs_file_write(fs,&f,r.payload,r.size)!=(int)r.size)return -1;
  return 0;
 }
};
std::string path(unsigned region){return "/r"+std::to_string(region);}
struct State {std::array<Raw,Keys> raw{};std::array<bool,Keys> present{};std::array<unsigned,Keys> since{};};
Raw terrain(unsigned k,unsigned region){
 Raw r{};for(unsigned i=0;i<512;++i){unsigned y=i/64,x=i%8,z=(i/8)%8;
 unsigned h=2+((x*3+z*5+k+region)%5);unsigned v=y>h?0:y==h?2:1;
 voxelcodec::put(r.data(),i,v);}return r;
}
// Replay the entire log, validating every frame even for unrelated keys.
bool replay(FS& fs,unsigned region,State& s){
 s={};File f(fs);if(f.start(path(region).c_str(),LFS_O_RDONLY)<0)return false;
 uint8_t h[270];
 for(;;){
  int n=lfs_file_read(&fs.l,&f.f,h,10);if(n==0)break;if(n<0)return false;
  if(n<10)return false;
  unsigned size=h[4]|unsigned(h[5])<<8;if(size>260)return false;
  int m=lfs_file_read(&fs.l,&f.f,h+10,size);if(m<0)return false;
  if((unsigned)m<size)return false;
  unsigned parsed=0;if(parse(h,10+size,parsed)!=1)return false;
  unsigned k=h[2];if(!apply(h,size,s.raw[k],s.present[k]))return false;
  if(h[1]=='R')s.since[k]=0;else ++s.since[k];
 }
 return f.close()==0;
}
// Scan and validate the log, then replay only from the latest full record.
bool lookup(FS& fs,unsigned region,unsigned key,Raw& raw,unsigned& records,unsigned& deltas){
 File f(fs);if(f.start(path(region).c_str(),LFS_O_RDONLY)<0)return false;
 uint8_t h[270];bool present=false;records=deltas=0;int32_t base=-1;
 for(;;){
  lfs_soff_t pos=lfs_file_tell(&fs.l,&f.f);
  int n=lfs_file_read(&fs.l,&f.f,h,10);if(n==0)break;if(n!=10)return false;
  unsigned size=h[4]|unsigned(h[5])<<8;if(size>260)return false;
  if(lfs_file_read(&fs.l,&f.f,h+10,size)!=(int)size)return false;
  unsigned parsed=0;if(parse(h,10+size,parsed)!=1)return false;
  ++records;
  if(h[2]==key){
   if(h[1]=='R'){base=pos;present=true;deltas=0;}
   else {if(!present)return false;++deltas;}
  }
 }
 if(base<0||lfs_file_seek(&fs.l,&f.f,base,LFS_SEEK_SET)<0)return false;
 present=false;
 for(;;){
  int n=lfs_file_read(&fs.l,&f.f,h,10);if(n==0)break;if(n!=10)return false;
  unsigned size=h[4]|unsigned(h[5])<<8;if(size>260)return false;
  if(lfs_file_read(&fs.l,&f.f,h+10,size)!=(int)size)return false;
  unsigned parsed=0;if(parse(h,10+size,parsed)!=1)return false;
  if(h[2]==key&&!apply(h,size,raw,present))return false;
 }
 return f.close()==0&&present;
}
bool appendFrame(FS& fs,unsigned region,const Frame& r){
 File f(fs);if(f.start(path(region).c_str(),LFS_O_WRONLY|LFS_O_CREAT|LFS_O_APPEND)<0)return false;
 bool ok=f.write(r)==0;
 if(ok)ok=lfs_file_sync(&fs.l,&f.f)==0;
 int closed=f.close();return ok&&closed==0;
}
bool compact(FS& fs,unsigned region,const State& s){
 std::string tmp=path(region)+".tmp",dst=path(region);
 File f(fs);if(f.start(tmp.c_str(),LFS_O_WRONLY|LFS_O_CREAT|LFS_O_TRUNC)<0)return false;
 for(unsigned k=0;k<Keys;++k)if(s.present[k]){Frame r;full(r,k,s.raw[k]);if(f.write(r)<0)return false;}
 bool ok=lfs_file_sync(&fs.l,&f.f)==0;int c=f.close();
 return ok&&c==0&&lfs_rename(&fs.l,tmp.c_str(),dst.c_str())==0;
}
bool edit(FS& fs,unsigned region,State& s,unsigned key,const Raw& next,bool useDelta){
 Frame r;unsigned index=0,mat=0;
 bool small=useDelta&&s.present[key]&&s.since[key]<Limit&&singleChange(s.raw[key],next,index,mat);
 if(small)delta(r,key,index,mat);else full(r,key,next);
 if(!appendFrame(fs,region,r))return false;
 s.raw[key]=next;s.present[key]=true;s.since[key]=small?s.since[key]+1:0;return true;
}
using Clock=std::chrono::steady_clock;
uint64_t micros(Clock::time_point t){return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-t).count();}
void seed(FS& fs,std::vector<State>& states){
 for(unsigned r=0;r<states.size();++r)for(unsigned k=0;k<Keys;++k){
  Raw raw=terrain(k,r);assert(edit(fs,r,states[r],k,raw,false));
 }
}
bool same(const State& a,const State& b){
 if(a.present!=b.present)return false;
 for(unsigned k=0;k<Keys;++k)if(a.present[k]&&a.raw[k]!=b.raw[k])return false;
 return true;
}
void bench(const char* workload,bool deltaMode){
 unsigned regions=strcmp(workload,"scattered")==0?8:1;
 Flash flash;FS fs(flash);fs.format();std::vector<State> states(regions);seed(fs,states);
 flash.reset();uint64_t logical=0;std::vector<uint64_t> latency;
 unsigned fulls=0,deltas=0;
 for(unsigned i=0;i<edits;++i){
  unsigned r=regions==1?0:(i*5)%regions;
  unsigned k=strcmp(workload,"repeat")==0?7:(i*13+i/regions)%Keys;
  Raw next=states[r].raw[k];
  unsigned changes=strcmp(workload,"noisy")==0?64:1;
  for(unsigned j=0;j<changes;++j){unsigned v=strcmp(workload,"repeat")==0?511:(i*73+j*29+19)%512;
   unsigned value=strcmp(workload,"repeat")==0?(i%2?0:15):(voxelcodec::get(next.data(),v)+1+(i%3))%16;
   setVoxel(next,v,value);}
  unsigned index=0,mat=0;
  bool small=deltaMode&&states[r].since[k]<Limit&&singleChange(states[r].raw[k],next,index,mat);
  Frame frame;if(small){delta(frame,k,index,mat);++deltas;}else{full(frame,k,next);++fulls;}
  logical+=10+frame.size;
  auto t=Clock::now();assert(edit(fs,r,states[r],k,next,deltaMode));latency.push_back(micros(t));
 }
 Counts traffic=flash.c;
 fs.remount();
 std::vector<uint64_t> coldTimes;unsigned maxRecords=0,maxDeltas=0;
 for(unsigned i=0;i<16;++i){
  unsigned r=i%regions,k=strcmp(workload,"repeat")==0?7:(i*13)%Keys;
  Raw raw{};unsigned records=0,deltasSeen=0;auto t=Clock::now();
  assert(lookup(fs,r,k,raw,records,deltasSeen));coldTimes.push_back(micros(t));
  assert(raw==states[r].raw[k]);maxRecords=std::max(maxRecords,records);maxDeltas=std::max(maxDeltas,deltasSeen);
 }
 std::sort(coldTimes.begin(),coldTimes.end());
 std::sort(latency.begin(),latency.end());
 auto t=Clock::now();
 for(unsigned r=0;r<regions;++r){State got;assert(replay(fs,r,got)&&same(got,states[r]));}
 uint64_t replayUs=micros(t);Counts afterReplay=flash.c;
 t=Clock::now();for(unsigned r=0;r<regions;++r)assert(compact(fs,r,states[r]));
 uint64_t compactUs=micros(t);Counts afterCompact=flash.c;
 for(unsigned r=0;r<regions;++r){State got;assert(replay(fs,r,got)&&same(got,states[r]));}
 printf("%s,%s,%u,%u,%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu\n",
 workload,deltaMode?"delta16":"R55",edits,fulls,deltas,(unsigned long long)logical,
 (unsigned long long)traffic.programs,(unsigned long long)traffic.bytes,(unsigned long long)traffic.erases,
 (unsigned long long)traffic.syncs,(unsigned long long)latency[(edits-1)/2],(unsigned long long)latency[(95*edits+99)/100-1],
 (unsigned long long)latency.back(),(unsigned long long)replayUs,
 (unsigned long long)(afterReplay.reads-traffic.reads),(unsigned long long)compactUs,
 (unsigned long long)(afterCompact.programs-afterReplay.programs),
 (unsigned long long)(afterCompact.bytes-afterReplay.bytes),
 (unsigned long long)(afterCompact.erases-afterReplay.erases),
 (unsigned long long)(afterCompact.syncs-afterReplay.syncs), (unsigned long long)sizeof(State),
 (unsigned long long)coldTimes[7],(unsigned long long)coldTimes[15],
 (unsigned long long)maxRecords,(unsigned long long)maxDeltas);
}
// Cut every flash program/erase/sync event of one append or compaction,
// with zero, half and full prefixes. Reboot without flushing open files.
void cuts(unsigned scenario){
 bool compaction=scenario==2;
 Flash initial;State before;{
  FS fs(initial);fs.format();std::vector<State> s(1);seed(fs,s);before=s[0];
  for(unsigned i=0;i<(scenario==1?Limit:1);++i){
   Raw n=before.raw[7];setVoxel(n,511,i%2?0:15);assert(edit(fs,0,before,7,n,true));
  }
 }
 Flash probe=initial;probe.reset();int events=0;
 Raw next=before.raw[7];setVoxel(next,3,0);
 {FS fs(probe);fs.mount();State s;assert(replay(fs,0,s));probe.reset();
  assert(compaction?compact(fs,0,s):edit(fs,0,s,7,next,true));events=probe.c.programs+probe.c.erases+probe.c.syncs;}
 unsigned trials=0,old=0,newer=0;
 for(int at=0;at<events;++at)for(int part=0;part<=2;++part){
  Flash f=initial;f.reset();{
   FS fs(f);fs.mount();State s;assert(replay(fs,0,s));
   f.reset();f.cut=at;f.part=part;
   if(compaction)compact(fs,0,s);else edit(fs,0,s,7,next,true);
  }
  assert(f.dead);f.reset();
  {FS fs(f);fs.mount();State got;assert(replay(fs,0,got));
   State expected=before;
   if(same(got,expected))++old;
   else {assert(!compaction);expected.raw[7]=next;assert(same(got,expected));++newer;}
  }++trials;
 }
 fprintf(stderr,"cuts,%s,trials=%u,old=%u,new=%u\n",compaction?"compact":scenario==1?"promotion":"delta",trials,old,newer);
}
void formatTests(){
 Raw base{};Frame f;delta(f,3,511,15);uint8_t bytes[270]{};
 memcpy(bytes,f.header,10);memcpy(bytes+10,f.payload,f.size);
 unsigned size=0;assert(parse(bytes,12,size)==0);assert(parse(bytes,13,size)==1);
 bool present=false;assert(!apply(bytes,size,base,present));present=true;
 assert(apply(bytes,size,base,present)&&voxelcodec::get(base.data(),511)==15);
 delta(f,3,511,0);memcpy(bytes,f.header,10);memcpy(bytes+10,f.payload,f.size);
 assert(parse(bytes,13,size)==1&&apply(bytes,size,base,present)&&voxelcodec::get(base.data(),511)==0);
 bytes[12]^=1;assert(parse(bytes,13,size)==-1);
 delta(f,3,512,0);memcpy(bytes,f.header,10);memcpy(bytes+10,f.payload,f.size);
 assert(parse(bytes,13,size)==-1);
}
}
int main(int argc,char** argv){
 if(argc>1){edits=unsigned(std::strtoul(argv[1],nullptr,10));assert(edits>=16&&edits<=4096);}
 formatTests();
 puts("workload,format,edits,full,delta,logical_bytes,program_callbacks,program_bytes,erases,syncs,host_p50_us,host_p95_us,host_worst_us,host_replay_us,replay_reads,host_compact_us,compact_programs,compact_bytes,compact_erases,compact_syncs,state_bytes_per_region,host_cold_p50_us,host_cold_worst_us,max_cold_frames,max_key_deltas");
 for(auto w:{"repeat","scattered","noisy"})for(bool d:{false,true})bench(w,d);
 cuts(0);cuts(1);cuts(2);
}

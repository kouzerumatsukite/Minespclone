// Host-only experiment for #135. Uses real generator, R55 reader, paired pool,
// and renderers; reconstructible approximations MUST NOT enter production saves.
// The replay rebuilds snapshots, not the production streaming scheduler.
#define MINESPCLONE_TEST_HOOKS 1
#include "desktop/native_platform.h"
#include "firmware/minespclone/engine.h"
#include <array>
#include <map>
#include <set>
#include <vector>
#include <tuple>
#include <algorithm>
#include <cassert>
#include <chrono>
#include <filesystem>

namespace visproto {
using Raw = std::array<uint8_t,256>;
struct Key {
  int x,y,z;
  bool operator<(const Key &b)const{return std::tie(x,y,z)<std::tie(b.x,b.y,b.z);}
  bool operator==(const Key &b)const{return x==b.x&&y==b.y&&z==b.z;}
};
struct Window { int x,z,n,px,pz; bool fog,closed; };
static int floor8(int x){return x>=0?x/8:-1-(-(x+1))/8;}
static bool inside(const Window&w,Key k){return k.y>=0&&k.y<4&&k.x>=w.x&&k.x<w.x+w.n&&k.z>=w.z&&k.z<w.z+w.n;}
static bool near(const Window&w,Key k){return std::max(abs(k.x-w.px),abs(k.z-w.pz))<=1;}
static uint8_t voxel(const Raw&r,int x,int y,int z){return rawVoxelAt(r.data(),(y*8+z)*8+x);}
static void set(Raw&r,int x,int y,int z,uint8_t id){unsigned i=(y*8+z)*8+x; r[i>>1]=(uint8_t)((r[i>>1]&~(15U<<((i&1)*4)))|(id<<((i&1)*4)));}
static bool opaque(uint8_t b){return b!=BLOCK_AIR&&b!=BLOCK_GLASS&&b!=BLOCK_WATER;}
static bool protectedId(uint8_t b){return !opaque(b)||b==BLOCK_BEDROCK;}
static const int dirs[6][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
static Key neighbor(Key k,int d){return {k.x+dirs[d][0],k.y+dirs[d][1],k.z+dirs[d][2]};}
struct Source {
  std::map<Key,Raw> cache;
  std::set<Key> blocked;
  // Cold reconstruction reads the true R55 record first. A read/decode error
  // is never treated as "absent"; do not silently regenerate a saved edit.
  bool read(Key k,Raw&out) {
    if(blocked.count(k))return false;
    char path[64];regionstore::path(path,sizeof(path),cfg.world_slot,k.x,k.z);
    const int status=regionstore::scanDetailed(path,regionstore::key(k.x,k.y,k.z),out.data(),nullptr);
    if(status<0)return false;
    if(status==1)return true;
    RawSubChunk staged={};
    if(!generateSubchunk(k.x*8,k.z*8,k.y,32,
      [&](int x,int y,int z,uint8_t b){subchunkSetVoxelRaw(&staged,x,y&7,z,b);return true;},
      [&](int x,int y,int z){return subchunkGetVoxel(&staged,x,y&7,z);}))return false;
    std::copy_n(staged.voxels,256,out.begin());return true;
  }
  void invalidate(Key k){cache.erase(k);}
  const Raw* get(Key k) {
    auto it=cache.find(k);if(it!=cache.end())return &it->second;
    Raw raw;if(!read(k,raw))return nullptr;
    return &cache.emplace(k,raw).first->second;
  }
};
static int units(const Raw& r,bool allowInline=true) {
  if(std::none_of(r.begin(),r.end(),[](uint8_t v){return v!=0;}))return 0;
  uint8_t ref,pal[4]={};
  if(allowInline&&inlineSlabFind(r.data(),ref))return 0;
  int n=rawKinds(r.data(),pal);return n<=2?1:n<=4?2:3;
}
// Resolve the six adjacent voxels. Null means unknown, not empty.
// Horizontal closure is conditional on an in-window camera and a renderer
// that terminates at window exit; vertical edges remain conservatively open.
template<class Lookup> static bool exposed(Key k,int x,int y,int z,const Raw&raw,const Window&w,Lookup lookup){
  uint8_t v=voxel(raw,x,y,z);if(protectedId(v))return true;
  for(int d=0;d<6;++d){
    int a=x+dirs[d][0],b=y+dirs[d][1],c=z+dirs[d][2];
    if(unsigned(a)<8&&unsigned(b)<8&&unsigned(c)<8){if(!opaque(voxel(raw,a,b,c)))return true;continue;}
    Key n=neighbor(k,d);
    if(n.y<0||n.y>=4)return true;
    if(!inside(w,n)){
      if(!w.closed||!inside(w,{w.px,k.y,w.pz}))return true;
      continue;
    }
    const Raw* nr=lookup(n);
    if(!nr){if(!w.fog)return true;continue;}
    if(!opaque(voxel(*nr,a&7,b&7,c&7)))return true;
  }
  return false;
}
template<class Lookup> static bool certifies(Key k,const Raw&truth,const Raw&candidate,const Window&w,Lookup lookup,bool dirty=false){
  if((dirty||near(w,k))&&truth!=candidate)return false;
  for(int y=0;y<8;++y)for(int z=0;z<8;++z)for(int x=0;x<8;++x){
    const uint8_t a=voxel(truth,x,y,z),b=voxel(candidate,x,y,z);
    if(a==b)continue;
    // Never change transparency, occupancy, or protected gameplay IDs.
    if(!opaque(a)||!opaque(b)||protectedId(a)||protectedId(b)||exposed(k,x,y,z,truth,w,lookup))return false;
  }
  return true;
}
struct Plan { Raw raw;int cost;bool approx;bool inlineAllowed; };
template<class Lookup> static Plan plan(Key k,const Raw&truth,const Window&w,Lookup lookup,int mode,bool dirty=false){
  Plan best{truth,units(truth),false,true};
  if(!mode||!best.cost||dirty||near(w,k))return best;
  std::array<bool,512> hidden{};unsigned ids=0;
  for(int y=0;y<8;++y)for(int z=0;z<8;++z)for(int x=0;x<8;++x){
    const unsigned i=(y*8+z)*8+x; const uint8_t b=voxel(truth,x,y,z);
    hidden[i]=!exposed(k,x,y,z,truth,w,lookup);
    if(!hidden[i])ids|=1U<<b;
  }
  // If visible and protected IDs already require >2 kinds, no binary or
  // one-material cutoff can improve the representation. Air counts too.
  if(__builtin_popcount(ids)>2)return best;
  for(uint8_t filler=1;filler<BLOCK_COUNT;++filler){
    if(protectedId(filler))continue;
    if(!(ids&(1U<<filler))&&__builtin_popcount(ids)>=2)continue;
    Raw trial=truth;
    for(int y=0;y<8;++y)for(int z=0;z<8;++z)for(int x=0;x<8;++x)
      if(hidden[(y*8+z)*8+x])set(trial,x,y,z,filler);
    const bool allowInline=mode>=2;
    const int cost=units(trial,allowInline);
    if(cost<best.cost&&cost<=1){
      assert(certifies(k,truth,trial,w,lookup));
      best={trial,cost,trial!=truth,allowInline};
    }
  }
  return best;
}
// The live engine allocation path is used to pack records, NOT a sum of
// ideal units. The prototype's approximation bit stays separate from the
// existing two-bit storage tag. Host maps are oracle/inspection scaffolding.
struct ApproxMarks {
  Window w{};
  std::vector<uint8_t> bits;
  void reset(const Window &win){w=win;bits.assign((w.n*w.n*4+7)/8,0);}
  unsigned index(Key k)const{assert(inside(w,k));return ((k.z-w.z)*w.n+k.x-w.x)*4+k.y;}
  bool count(Key k)const{if(!inside(w,k))return false;unsigned i=index(k);return bits[i>>3]&(1U<<(i&7));}
  void insert(Key k){unsigned i=index(k);bits[i>>3]|=1U<<(i&7);}
  void erase(Key k){unsigned i=index(k);bits[i>>3]&=~(1U<<(i&7));}
  std::vector<Key> keys()const{
    std::vector<Key> out;
    for(int z=w.z;z<w.z+w.n;++z)for(int x=w.x;x<w.x+w.n;++x)for(int y=0;y<4;++y){Key k{x,y,z};if(count(k))out.push_back(k);}
    return out;
  }
};
static ApproxMarks approx;
static ChunkColumn& col(const Window&w,Key k){return getRingColumn(k.x-w.x,k.z-w.z);}
static void freshWindow(const Window&w,int pairs){
  releaseWorldMemoryAfterSave();cfg.cols_xz=w.n;cfg.max_pool_slots=pairs;world_requested_pool_slots=-1;
  world_binary_pool_enabled=true;world_inline_pool_enabled=true;
  assert(resetPoolAndGrid());
  stream_offset_x=w.x*8;stream_offset_z=w.z*8;ring_origin_cx=ring_origin_cz=0;
  approx.reset(w);unknown_fog=w.fog;rebuildRenderYBounds();
}
static bool put(const Window&w,Key k,const Plan&p){
  ChunkColumn& c=col(w,k);
  if(std::none_of(p.raw.begin(),p.raw.end(),[](uint8_t v){return v!=0;})){
    chunkSetSubChunkResidency(c,k.y,SUBCHUNK_RESIDENT_EMPTY);return true;
  }
  world_inline_pool_enabled=p.inlineAllowed;
  bool ok=chunkTakeRecord(c,k.y,p.raw.data(),RESERVED_EDIT_SLOTS);
  world_inline_pool_enabled=true;
  if(!ok)return false;
  c.nonempty_mask|=1U<<k.y;chunkSetSubChunkResidency(c,k.y,SUBCHUNK_RESIDENT_DATA);
  if(p.approx)approx.insert(k);
  return true;
}
static Raw live(const Window&w,Key k){
  Raw r={};auto &c=col(w,k);if(c.nonempty_mask&(1U<<k.y))chunkUnpack(c,k.y,r.data());return r;
}
// A restore uses the real allocator staging path. Do not clear the approximate
// bit until the exact authoritative bytes have been read and installed.
static bool installExact(const Window&w,Key k,const Raw&raw,int reserve){
  if(!approx.count(k))return true;
  auto&c=col(w,k);assert(!(c.dirty&(1U<<k.y)));
  if(!chunkReplaceRecord(c,k.y,raw.data(),reserve))return false;
  approx.erase(k);assert(live(w,k)==raw);return true;
}
static bool restore(Source&s,const Window&w,Key k,int reserve=RESERVED_EDIT_SLOTS){
  if(!approx.count(k))return true;
  Raw raw;if(!s.read(k,raw))return false;
  return installExact(w,k,raw,reserve);
}
static bool beforeEdit(Source&s,const Window&w,Key k){
  // Conservative six face neighbours: earlier successful exact promotions
  // may remain if a later one fails, but the edit is not applied.
  if(!restore(s,w,k,0))return false;
  for(int d=0;d<6;++d){Key n=neighbor(k,d);if(inside(w,n)&&!restore(s,w,n,0))return false;}
  return true;
}
template<class Lookup> static bool beforeExposure(Source&s,const Window&oldW,const Window&nextW,Lookup lookup,const std::set<Key>&changed={},const std::set<Key>&departing={}){
  // Revalidate only records that remain in the next window and would become
  // exposed; a pure turn doesn't invalidate a six-face invariant.
  const auto keys=approx.keys();
  for(Key k:keys){
    if(!inside(nextW,k)||departing.count(k))continue; // departing clean approximation can be discarded
    if(near(nextW,k)){if(!restore(s,oldW,k))return false;continue;}
    bool affected=oldW.fog!=nextW.fog||oldW.closed!=nextW.closed||changed.count(k);
    for(int d=0;d<6;++d){Key n=neighbor(k,d); affected|=changed.count(n)||inside(oldW,n)!=inside(nextW,n);}
    if(!affected)continue;
    Raw truth;if(!s.read(k,truth))return false;
    if(!certifies(k,truth,live(oldW,k),nextW,lookup)&&!installExact(oldW,k,truth,RESERVED_EDIT_SLOTS))return false;
  }
  return true;
}
template<class Lookup> static bool guardedShift(Source&s,Window&w,const Window&next,Lookup lookup){
  int dx=next.x-w.x,dz=next.z-w.z;
  // Single-axis commits avoid the engine's independent X/Z save failure
  // boundaries. Apply a diagonal as two separately guarded transactions.
  assert(abs(dx)+abs(dz)==1);
  if(!beforeExposure(s,w,next,lookup))return false;
  const auto surviving=approx.keys();
  if(!shiftWorldRing(dx,dz))return false;
  w=next;approx.reset(w);
  for(Key k:surviving)if(inside(w,k))approx.insert(k);
  return true;
}
template<class Lookup> static bool guardedLoad(Source&s,const Window&w,Key k,Lookup lookup,int mode){
  assert(inside(w,k)&&!chunkSubChunkIsResident(col(w,k),k.y));
  Raw truth;if(!s.read(k,truth))return false;
  auto proposed=[&](Key n)->const Raw*{return n==k?&truth:lookup(n);};
  // Restore affected records before making the incoming cell resident.
  if(!beforeExposure(s,w,w,proposed,{k}))return false;
  return put(w,k,plan(k,truth,w,proposed,mode));
}
template<class Lookup> static bool guardedUnload(Source&s,const Window&w,Key k,Lookup lookup){
  auto proposed=[&](Key n)->const Raw*{return n==k?nullptr:lookup(n);};
  if(!beforeExposure(s,w,w,proposed,{k},{k}))return false;
  if(!unloadSubChunk(k.x-w.x,k.y,k.z-w.z))return false;
  approx.erase(k);return true;
}
static void writeSaved(Key k,const Raw&r){
  platformMkdir("/w0");char path[64];regionstore::path(path,sizeof(path),0,k.x,k.z);
  assert(regionstore::append(path,regionstore::key(k.x,k.y,k.z),r.data()));
}
static void checks(){
  std::filesystem::remove_all("saves");std::filesystem::create_directories("saves");
  setDefaultConfig();cfg.world_slot=0;worldSeed=42;applyWorldPreset(4);fs_ready=true;
  Window w{0,0,5,0,0,true,true};Key far{3,1,3};
  Raw slab={};for(int y=0;y<8;++y)for(int z=0;z<8;++z)for(int x=0;x<8;++x)set(slab,x,y,z,y==7?BLOCK_GRASS:y<5?BLOCK_STONE:BLOCK_DIRT);
  Raw air={};Raw stone={};stone.fill(0x22);
  std::map<Key,Raw> neighbors;neighbors[neighbor(far,3)]=air;
  auto lookup=[&](Key k)->const Raw*{auto i=neighbors.find(k);return i==neighbors.end()?nullptr:&i->second;};
  // Fog hides unresolved boundaries but never overwrites the visible grass.
  auto p=plan(far,slab,w,lookup,2);uint8_t ref=0;assert(p.approx&&p.cost==0&&inlineSlabFind(p.raw.data(),ref)&&ref>>3==BLOCK_GRASS);
  auto b=plan(far,slab,w,lookup,1);assert(b.approx&&b.cost==1);
  assert(certifies(far,slab,p.raw,w,lookup));assert(!certifies(far,slab,p.raw,w,lookup,true));
  Window nearW=w;nearW.px=3;nearW.pz=3;assert(!certifies(far,slab,p.raw,nearW,lookup));
  Window airW=w;airW.fog=false;assert(!certifies(far,slab,p.raw,airW,lookup));
  // A newly loaded saved tunnel across the boundary exposes a dirt side.
  Raw tunnel=stone;set(tunnel,0,5,1,BLOCK_AIR);Key east=neighbor(far,1);
  neighbors[east]=tunnel;assert(!certifies(far,slab,p.raw,w,lookup));
  neighbors.erase(east);
  // A hole, a glass face or a water voxel cannot be silently replaced.
  Raw glass=slab;set(glass,4,6,4,BLOCK_GLASS);auto g=plan(far,glass,w,lookup,2);assert(voxel(g.raw,4,6,4)==BLOCK_GLASS);
  Raw hole=slab;set(hole,4,4,4,0);auto h=plan(far,hole,w,lookup,2);assert(voxel(h.raw,4,4,4)==0&&h.cost!=0);
  // Actual R55 overlay, real-pool restore and failure injection.
  writeSaved(far,slab);writeSaved(east,tunnel);Source src;Raw check;assert(src.read(east,check)&&check==tunnel);
  freshWindow(w,16);assert(put(w,far,p));assert(approx.count(far)&&poolFreeCount()==16);
  src.blocked.insert(far);assert(!beforeEdit(src,w,far)&&approx.count(far)&&live(w,far)==p.raw);src.blocked.clear();
  // Do not serialize a substitute: save gate is exact restoration first.
  assert(restore(src,w,far)&&!approx.count(far)&&live(w,far)==slab);
  assert(worldSetVoxel(far.x*8,far.y*8+7,far.z*8,BLOCK_AIR));
  Raw edited=live(w,far);assert(voxel(edited,0,7,0)==BLOCK_AIR);
  g_test_save_fail_hook=+[](int,int){return true;};
  assert(!saveColumnIfDirty(far.x,far.z));assert(col(w,far).dirty&(1U<<far.y));assert(live(w,far)==edited);
  g_test_save_fail_hook=nullptr;assert(saveColumnIfDirty(far.x,far.z));src.invalidate(far);
  assert(src.read(far,check)&&check==edited);writeSaved(far,slab);src.invalidate(far);
  // Fill to the four-pair streaming reserve. A restore needing a whole pair
  // must fail without changing the prior approximation, then succeed after
  // a verified release. Use a 3-material exact source (packed).
  freshWindow(w,16);assert(put(w,far,p));Raw packed={};for(int i=0;i<256;++i)packed[i]=(uint8_t)((i%3)+1|(((i+1)%3)+1)<<4);
  int placed=0;Key victim{};
  for(int z=0;z<5&&placed<12;++z)for(int x=0;x<5&&placed<12;++x)for(int y=0;y<4&&placed<12;++y){
    Key k{x,y,z};if(k==far||k==east)continue;
    assert(put(w,k,{packed,2,false,true}));victim=k;++placed;
  }
  assert(poolFreeCount()==4);assert(!restore(src,w,far));assert(approx.count(far)&&live(w,far)==p.raw);
  assert(unloadSubChunk(victim.x,victim.y,victim.z));assert(restore(src,w,far));assert(live(w,far)==slab&&poolFreeCount()==4);
  freshWindow(w,16);assert(put(w,far,p));neighbors[east]=tunnel;
  src.blocked.insert(far);assert(beforeExposure(src,w,w,lookup)); // pure turn/no changed face does not even read
  assert(!guardedLoad(src,w,east,lookup,2));assert(!chunkSubChunkIsResident(col(w,east),east.y));
  assert(approx.count(far)&&live(w,far)==p.raw);src.blocked.clear();
  assert(guardedLoad(src,w,east,lookup,2)&&!approx.count(far)&&live(w,far)==slab);
  assert(live(w,east)==tunnel);
  // Air policy: eviction of an opaque neighbor must restore a formerly
  // hidden side before the neighbor becomes unknown.
  freshWindow(airW,16);neighbors.clear();
  for(int d=0;d<6;++d)neighbors[neighbor(far,d)]=(d==3?air:stone);
  auto ap=plan(far,slab,airW,lookup,2);assert(ap.approx);
  for(const auto&[nk,nr]:neighbors)assert(put(airW,nk,{nr,units(nr),false,true}));
  assert(put(airW,far,ap));
  src.blocked.insert(far);assert(!guardedUnload(src,airW,east,lookup));assert(chunkSubChunkIsResident(col(airW,east),east.y));
  src.blocked.clear();assert(guardedUnload(src,airW,east,lookup));assert(!chunkSubChunkIsResident(col(airW,east),east.y));assert(live(airW,far)==slab);
  freshWindow(w,16);neighbors.erase(east);assert(put(w,far,p));
  assert(beforeExposure(src,w,nearW,lookup)&&!approx.count(far)&&live(w,far)==slab);
  freshWindow(w,16);assert(put(w,far,p));
  assert(beforeExposure(src,w,airW,lookup)&&!approx.count(far)&&live(w,far)==slab);
  // A distant material read (crosshair/copy) must restore before returning
  // an ID, even if a rendering certificate is still valid.
  freshWindow(w,16);assert(put(w,far,p));src.blocked.insert(far);
  assert(!restore(src,w,far));src.blocked.clear();assert(restore(src,w,far));
  assert(worldGetVoxel(far.x*8,far.y*8,far.z*8)==BLOCK_STONE);
  // Exhaust *all* pairs too: edit-reserve use is allowed, but a failure
  // still cannot modify the approximate target or a neighbour.
  freshWindow(w,16);assert(put(w,far,p));placed=0;
  for(int z=0;z<5&&placed<16;++z)for(int x=0;x<5&&placed<16;++x)for(int y=0;y<4&&placed<16;++y){
    Key k{x,y,z};if(k==far||k==east)continue;
    auto&c=col(w,k);assert(chunkTakeRecord(c,k.y,packed.data(),0));c.nonempty_mask|=1U<<k.y;chunkSetSubChunkResidency(c,k.y,SUBCHUNK_RESIDENT_DATA);victim=k;++placed;
  }
  assert(poolFreeCount()==0);assert(!beforeEdit(src,w,far));assert(approx.count(far)&&live(w,far)==p.raw);
  assert(unloadSubChunk(victim.x,victim.y,victim.z));assert(beforeEdit(src,w,far));assert(live(w,far)==slab);
  // A shift converts an outward closed edge to an incoming known-air face;
  // the old approximation must be restored before publishing that transition.
  Window edge{0,0,5,0,0,false,true};Key edgeK{4,1,3};
  neighbors.clear();
  for(int d=0;d<6;++d)if(d!=1&&d!=3)neighbors[neighbor(edgeK,d)]=stone;
  neighbors[neighbor(edgeK,3)]=air;
  auto ep=plan(edgeK,slab,edge,lookup,2);assert(ep.approx);
  Window shifted=edge;shifted.x=1;shifted.px=1;
  neighbors[neighbor(edgeK,1)]=air;assert(!certifies(edgeK,slab,ep.raw,shifted,lookup));
  writeSaved(edgeK,slab);freshWindow(edge,16);for(const auto&[nk,nr]:neighbors)if(inside(edge,nk))assert(put(edge,nk,{nr,units(nr),false,true}));assert(put(edge,edgeK,ep));assert(guardedShift(src,edge,shifted,lookup));assert(live(edge,edgeK)==slab&&stream_offset_x==8);
  releaseWorldMemoryAfterSave();
  fprintf(stderr,"[VISIBILITY] exact slab + binary, protected IDs, near ring, saved tunnel, read/alloc failures, edit and edge shift checks passed\n");
}
} // namespace visproto

namespace visproto {
using Records=std::map<Key,Plan>;
struct FrameStats {int data=0,approxBinary=0,approxInline=0,pairs=0,used=0,nearMissing=0,restores=0,shiftRestores=0,visible=0,blocked=0; double ms=0;};
static void camera(const Window&w,float wx,float wz,float y,float yaw){
  player.x=wx-w.x*8;player.z=wz-w.z*8;player.y=y;player.yaw=yaw;player.pitch=-.25f;
  cfg.fov_pct=72;cfg.max_ray_steps=128;cfg.interlaced_lcd=false;cfg.fog_enabled=false;
  renderer_mode=3;vertical_sweep=false;plane_width=16;assert(preparePlaneLanes(16));
}
static std::vector<Key> ranked(const Window&w,float yaw){
  std::vector<Key> k;
  for(int z=w.z;z<w.z+w.n;++z)for(int x=w.x;x<w.x+w.n;++x)for(int y=0;y<4;++y)k.push_back({x,y,z});
  const float c=cosf(yaw),s=sinf(yaw);
  auto score=[&](Key a){
    int dx=a.x-w.px,dz=a.z-w.pz;double d=dx*dx+dz*dz+(a.y-1)*(a.y-1);
    return std::make_tuple(!near(w,a),d-(dx*c+dz*s)*1.5,a.x,a.y,a.z);
  };
  std::sort(k.begin(),k.end(),[&](Key a,Key b){return score(a)<score(b);});return k;
}
// Independent sampled visibility oracle. First terrain hit in completely
// populated authoritative geometry, with missing resident cells treated as
// Fog blockers. Do not count an unknown followed only by sky as hidden terrain.
static void measureVisibility(const Window&w,Source&s,const Records&r,float wx,float wy,float wz,float yaw,FrameStats&st){
  for(int py=0;py<12;++py)for(int px=0;px<16;++px){
    float u=(px+0.5f-8)/8*.75f,v=(6-py-0.5f)/6*.65f-.25f;
    float dx=cosf(yaw)-sinf(yaw)*u,dz=sinf(yaw)+cosf(yaw)*u,dy=v;
    float len=sqrtf(dx*dx+dy*dy+dz*dz);dx/=len;dy/=len;dz/=len;
    bool unknown=false;int cell[3]={(int)floorf(wx),(int)floorf(wy),(int)floorf(wz)};
    const float from[3]={wx,wy,wz},dir[3]={dx,dy,dz};
    int step[3];float next[3],delta[3];
    for(int a=0;a<3;++a){
      step[a]=dir[a]<0?-1:1;delta[a]=dir[a]==0?INFINITY:fabsf(1/dir[a]);
      next[a]=dir[a]==0?INFINITY:(cell[a]+(step[a]>0?1:0)-from[a])/dir[a];
    }
    for(float t=0;t<64;){
      const int x=cell[0],y=cell[1],z=cell[2];Key k{floor8(x),floor8(y),floor8(z)};
      if(!inside(w,k))break;
      if(!r.count(k))unknown=true;
      const Raw* raw=s.get(k);assert(raw);
      uint8_t b=voxel(*raw,x&7,y&7,z&7);
      if(b&&b!=BLOCK_GLASS){if(unknown)++st.blocked;else ++st.visible;break;}
      int axis=next[0]<=next[1]&&next[0]<=next[2]?0:next[1]<=next[2]?1:2;
      t=next[axis];next[axis]+=delta[axis];cell[axis]+=step[axis];
    }
  }
}
using Pixels=std::array<uint16_t,128*112>;
static Pixels render(int mode){
  renderer_mode=mode;vertical_sweep=mode==1;plane_width=16;
  engineRenderViewport();Pixels p={};std::copy_n(native_framebuffer,p.size(),p.begin());return p;
}
static FrameStats snapshot(const Window&w,Source&s,int pairs,int mode,float wx,float wz,float wy,float yaw,const Records&previous,const Window&prevW,Records&next,bool verify){
  FrameStats st;const auto start=std::chrono::steady_clock::now();
  freshWindow(w,pairs);camera(w,wx,wz,wy,yaw);next.clear();
  // Use the authoritative complete in-window neighbours for the proof. This
  // is stricter than Fog with resident neighbours only: a missing neighbour
  // may hide a face but may never expose one that is not in this certificate.
  auto oracle=[&](Key k)->const Raw*{return inside(w,k)?s.get(k):nullptr;};
  for(Key k:ranked(w,yaw)){
    const Raw* truth=s.get(k);assert(truth);
    Plan p=plan(k,*truth,w,oracle,mode);
    if(!put(w,k,p)){if(near(w,k))++st.nearMissing;continue;}
    next.emplace(k,p);
    if(std::any_of(p.raw.begin(),p.raw.end(),[](uint8_t b){return b;})){
      ++st.data;if(p.approx){if(p.cost==0)++st.approxInline;else ++st.approxBinary;}
    }
  }
  assert(!st.nearMissing);assert(poolFreeCount()>=RESERVED_EDIT_SLOTS);
  st.pairs=poolFreeCount();st.used=2*active_pool_slots-poolFreeHalves();
  auto resident=[&](Key k)->const Raw*{return next.count(k)?s.get(k):nullptr;};
  for(const auto&[k,p]:next){const Raw* truth=s.get(k);assert(truth);assert(certifies(k,*truth,p.raw,w,resident));assert(live(w,k)==p.raw);}
  for(const auto&[k,p]:previous)if(p.approx&&next.count(k)){
    const Raw* truth=s.get(k);assert(truth);
    if(!certifies(k,*truth,p.raw,w,resident)){++st.restores;if(w.x!=prevW.x||w.z!=prevW.z)++st.shiftRestores;}
  }
  Pixels ao=render(3);
  st.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  measureVisibility(w,s,next,wx,wy+1.62f,wz,yaw,st);
  if(verify&&mode){
    std::array<Pixels,4> frames;frames[3]=ao;for(int i=0;i<3;++i)frames[i]=render(i);
    // Compare identical known/unknown masks using exact authoritative bytes
    // and ample pool; this is a proof of renderer parity, not equal-RAM gain.
    const int ample=std::min(MAX_POOL_SLOTS,w.n*w.n*4*2+8);
    freshWindow(w,ample);camera(w,wx,wz,wy,yaw);
    for(const auto&[k,p]:next){const Raw* truth=s.get(k);assert(truth&&put(w,k,{*truth,units(*truth),false,true}));}
    for(int i=0;i<4;++i){auto exact=render(i);if(exact!=frames[i]){
      size_t diff=0;for(size_t j=0;j<exact.size();++j)diff+=exact[j]!=frames[i][j];
      fprintf(stderr,"[PARITY FAILURE] mode=%d renderer=%d differing=%zu window=%d origin=%d,%d\n",mode,i,diff,w.n,w.x,w.z);abort();
    }}
  }
  return st;
}
static void benchmark(){
  std::filesystem::remove_all("saves");std::filesystem::create_directories("saves");
  constexpr int N=20;
  for(int width:{9,12})for(int preset:{0,2,4,7,8})for(int seed:{1,42}){
    setDefaultConfig();cfg.world_slot=0;worldSeed=seed;applyWorldPreset(preset);fs_ready=true;
    Source source;
    // Prewarm the immutable host oracle equally for all modes. The reported
    // time is snapshot admission + classification + render, not flash reads
    // or live stream latency. Reconstruction tests use cold Source::read.
    for(int frame=0;frame<N;++frame){
      float wx=34.5f+(frame<10?frame:20-frame)*1.9f;
      int cx=floor8((int)wx),cz=floor8(34);
      for(int z=cz-width/2;z<cz-width/2+width;++z)for(int x=cx-width/2;x<cx-width/2+width;++x)
        for(int y=0;y<4;++y)assert(source.get({x,y,z}));
    }
    for(int mode=0;mode<=3;++mode){
      // Charge one approximation bit per subchunk plus two 256-byte raw
      // buffers, 64 B classification bitmap, and 64 B stack allowance.
      const int basePairs=width==9?75:210;
      const unsigned extra=mode?((width*width*4+7)/8+512+64+64):0;
      const int pairs=basePairs-(extra+239)/240;
      Records prev,next;Window last{};FrameStats sum{};std::vector<double> times;int shifts=0,maxShift=0;
      for(int frame=0;frame<N;++frame){
        float wx=34.5f+(frame<10?frame:20-frame)*1.9f,wz=34.5f;
        int cx=floor8((int)wx),cz=floor8((int)wz);float wy=terrainHeight((int)wx,(int)wz)+2;
        float yaw=frame>=7&&frame<14?3.14f:0.0f;
        Window w{cx-width/2,cz-width/2,width,cx,cz,true,mode==3};
        auto st=snapshot(w,source,pairs,mode,wx,wz,wy,yaw,prev,last,next,true);
        if(frame&&(last.x!=w.x||last.z!=w.z)){++shifts;maxShift=std::max(maxShift,st.shiftRestores);}
        sum.data+=st.data;sum.approxBinary+=st.approxBinary;sum.approxInline+=st.approxInline;sum.pairs+=st.pairs;sum.used+=st.used;
        sum.restores+=st.restores;sum.shiftRestores+=st.shiftRestores;sum.visible+=st.visible;sum.blocked+=st.blocked;times.push_back(st.ms);
        prev.swap(next);last=w;
      }
      std::sort(times.begin(),times.end());
      fprintf(stderr,"[VISBENCH] width=%d preset=%d seed=%d mode=%d slots=%d charged=%u budget=%zu data=%.2f binaryApprox=%.2f inlineApprox=%.2f usedUnits=%.2f freePairs=%.2f visible=%.2f blocked=%.2f restores=%d shifts=%d shiftRestores=%d maxShift=%d p95=%.3f worst=%.3f\n",
        width,preset,seed,mode,pairs,extra,worldWindowBytes(width)+240U*basePairs,
        sum.data/double(N),sum.approxBinary/double(N),sum.approxInline/double(N),sum.used/double(N),sum.pairs/double(N),sum.visible/double(N),sum.blocked/double(N),sum.restores,shifts,sum.shiftRestores,maxShift,times[(N*95+99)/100-1],times.back());
    }
  }
  releaseWorldMemoryAfterSave();
}
} // namespace
int main(int argc,char**argv){
  initTexturesAndPalette();
  visproto::checks();
  if(argc<2||std::string(argv[1])!="check")visproto::benchmark();
  return 0;
}

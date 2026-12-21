#pragma once
// Host streaming model. Uses generated terrain and the R0 camera route.
// A successful allocation is required for subsequent ray visibility.
#include <unordered_set>
namespace surface120 {
struct Source { Voxels vox; Shape shape; int low = 8, high = -1, revision = 0; };
static std::unordered_map<uint64_t, Source> sources;
static void refresh(Source &s) {
  s.shape.opts = choices(s.vox); s.shape.empty = s.shape.opts.kinds == 1 && !s.vox[0];
  s.shape.full = s.shape.opts.kinds > 4;
  if (s.shape.opts.kinds == 1 && s.vox[0]) s.shape.opts.uniform = true;
  s.low = 8; s.high = -1;
  for (int i = 0; i < 512; ++i) if (s.vox[i]) {
    s.low = std::min(s.low, i >> 6); s.high = std::max(s.high, i >> 6);
  }
}
static Source &source(int x, int y, int z) {
  const uint64_t key = chunkKey(x,y,z);
  auto it = sources.find(key); if (it != sources.end()) return it->second;
  // Populate the generator cache using the same generator as the engine.
  generatedVoxel(x*8, y*8, z*8);
  const RawSubChunk &raw = g_genCache.at(key);
  Source s;
  for (int i = 0; i < 512; ++i) s.vox[i] = rawVoxelAt(raw.voxels, i);
  for (const auto &e : g_policyEdits) if (floorDiv8(e.x)==x && floorDiv8(e.y)==y && floorDiv8(e.z)==z)
    s.vox[((e.y & 7)<<6)|((e.z & 7)<<3)|(e.x & 7)] = e.after;
  refresh(s); return sources.emplace(key, s).first->second;
}
struct Candidate {
  uint64_t key = 0; Source *src = nullptr; int x = 0, y = 0, z = 0;
  int cls = 0, distance = 0;
};
struct Resident { int units = 0, base = -1, extra = -1, revision = 0; };
struct LiveStats {
  uint64_t frames = 0, data = 0, exact = 0, nearMiss = 0, loads = 0, evictions = 0, failures = 0;
  uint64_t raysBefore = 0, raysAfter = 0, distBefore = 0, distAfter = 0;
  int peak = 0;
};
struct Live {
  Mode mode; inline8::Pool pool;
  std::unordered_map<uint64_t, Resident> resident;
  std::unordered_set<uint64_t> demand;
  LiveStats stats; bool warm = false;
  Live(Mode m, int slots) : mode(m), pool(slots-1) {}
  void frame(const std::vector<Candidate> &grid, int cols, int syCount, int ox, int oz, int frameNo) {
    std::unordered_map<uint64_t, int> index;
    std::vector<int> order;
    for (size_t i=0; i<grid.size(); ++i) {
      index[grid[i].key] = (int)i;
      if (!grid[i].src->shape.empty) order.push_back((int)i);
    }
    for (auto it=resident.begin(); it!=resident.end();) {
      if (!index.count(it->first)) {
        auto e=it->second; pool.drop(e.units,e.base,e.extra); it=resident.erase(it);
      } else ++it;
    }
    auto rank = [&](const Candidate &c) {
      return std::pair<int,int>(c.cls > RES_CLASS_BUBBLE && demand.count(c.key) ? RES_CLASS_DEMAND : c.cls, c.distance);
    };
    std::sort(order.begin(),order.end(),[&](int a,int b) {
      auto ra=rank(grid[a]), rb=rank(grid[b]); return ra == rb ? a < b : ra < rb;
    });
    int budget = warm ? 4 : (int)grid.size();
    for (int i : order) {
      if (!budget) break;
      const Candidate &c=grid[i]; auto it=resident.find(c.key);
      const int want=units(tier(c.src->shape,mode));
      if (it!=resident.end() && it->second.revision == c.src->revision) continue;
      --budget;
      if (it!=resident.end() && it->second.units == want) { it->second.revision=c.src->revision; continue; }
      int b,x;
      bool ok=pool.take(want,4,b,x);
      // Only lower-ranked, unprotected residents can be evicted for a load.
      while (!ok && rank(c).first < RES_CLASS_REST) {
        auto victim=resident.end(); std::pair<int,int> worst=rank(c);
        for (auto j=resident.begin(); j!=resident.end(); ++j) {
          if (j->first==c.key) continue;
          const Candidate &v=grid[index.at(j->first)]; auto rv=rank(v);
          if (rv.first != RES_CLASS_BUBBLE && rv > worst) { worst=rv; victim=j; }
        }
        if (victim==resident.end()) break;
        auto e=victim->second; pool.drop(e.units,e.base,e.extra); resident.erase(victim);
        ++stats.evictions; ok=pool.take(want,4,b,x);
      }
      if (!ok) { ++stats.failures; continue; }
      it=resident.find(c.key);
      if (it!=resident.end()) { auto old=it->second; pool.drop(old.units,old.base,old.extra); }
      resident[c.key]={want,b,x,c.src->revision}; ++stats.loads;
    }
    warm=true; ++stats.frames; stats.peak=std::max(stats.peak,pool.peak);
    for (const auto &e : resident) {
      ++stats.exact; if (e.second.units) ++stats.data;
    }
    for (const auto &c : grid) if (!c.src->shape.empty && c.cls==RES_CLASS_BUBBLE) {
      auto it=resident.find(c.key);
      if (it==resident.end() || it->second.revision!=c.src->revision) ++stats.nearMiss;
    }
    // Sparse rays approximate the renderer. Stop at the first solid or unknown.
    std::unordered_set<uint64_t> next;
    const float cy=cosf(player.yaw), sn=sinf(player.yaw), cp=cosf(player.pitch), sp=sinf(player.pitch);
    const float px=stream_offset_x+player.x, py=player.y+1.55f, pz=stream_offset_z+player.z;
    for (int row=-2; row<=2; ++row) for (int col=-4; col<=4; ++col) {
      float h=col*0.17f, v=-row*0.17f;
      float dx=cy*cp-sn*h-cy*sp*v, dy=sp+cp*v, dz=sn*cp+cy*h-sn*sp*v;
      int distance=64;
      for (int step=1; step<=128; ++step) {
        float d=step*0.5f;
        int wx=(int)floorf(px+dx*d), wy=(int)floorf(py+dy*d), wz=(int)floorf(pz+dz*d);
        if (wy<0) { distance=step; break; }
        if (wy>=syCount*8) continue;
        int gx=floorDiv8(wx)-ox, gz=floorDiv8(wz)-oz, gy=wy>>3;
        if (gx<0 || gz<0 || gx>=cols || gz>=cols) { distance=step; break; }
        const Candidate &c=grid[((gz*cols+gx)*syCount)+gy];
        if (c.src->shape.empty) continue;
        auto it=resident.find(c.key);
        if (it==resident.end() || it->second.revision!=c.src->revision) {
          next.insert(c.key); distance=step; break;
        }
        if (c.src->vox[((wy&7)<<6)|((wz&7)<<3)|(wx&7)]) { distance=step; break; }
      }
      if (frameNo>=120 && frameNo<140) { ++stats.raysBefore; stats.distBefore+=distance; }
      if (frameNo>=144 && frameNo<164) { ++stats.raysAfter; stats.distAfter+=distance; }
    }
    demand.swap(next);
  }
};
static std::vector<Live> liveModels;
static int liveFrame=0;
static size_t appliedEdits=0;
static void liveSample() {
  while (appliedEdits<g_policyEdits.size()) {
    const auto &e=g_policyEdits[appliedEdits++];
    auto it=sources.find(chunkKey(floorDiv8(e.x),floorDiv8(e.y),floorDiv8(e.z)));
    if (it!=sources.end()) {
      Source &s=it->second; s.vox[((e.y&7)<<6)|((e.z&7)<<3)|(e.x&7)]=e.after;
      ++s.revision; refresh(s);
    }
  }
  const int cols=active_cols_xz, syCount=active_sub_y;
  const int ox=floorDiv8(stream_offset_x), oz=floorDiv8(stream_offset_z);
  const int pcx=(int)floorf(player.x/8), pcz=(int)floorf(player.z/8), psy=(int)floorf(player.y/8);
  StreamOrder o; streamOrderPrepare(o,pcx,pcz);
  std::vector<Candidate> grid; grid.reserve(cols*cols*syCount);
  const float fx=cosf(player.yaw), fz=sinf(player.yaw);
  for (int z=0;z<cols;++z) for (int x=0;x<cols;++x) {
    int top=-1;
    for (int y=0;y<syCount;++y) if (!source(ox+x,y,oz+z).shape.empty) top=y;
    for (int y=0;y<syCount;++y) {
      Source &s=source(ox+x,y,oz+z);
      int k=RES_CLASS_REST;
      if (worldSubChunkProtectsPlayer(x,y,z,o.bmin_x,o.bmax_x,o.bmin_y,o.bmax_y,o.bmin_z,o.bmax_z)) k=RES_CLASS_BUBBLE;
      else {
        float dx=x*8+4-player.x, dz=z*8+4-player.z, dot=dx*fx+dz*fz;
        bool cone=dot>0 && dot*dot >= (dx*dx+dz*dz)*0.35f;
        bool near=abs(x-pcx)<=o.near_r && abs(z-pcz)<=o.near_r;
        if (near && y==top) k=RES_CLASS_NEAR;
        else if (cone) k=y==top ? RES_CLASS_CONE_SURFACE : RES_CLASS_CONE;
      }
      grid.push_back({chunkKey(ox+x,y,oz+z),&s,x,y,z,k,subchunkDistSq3D(x,y,z,pcx,psy,pcz)});
    }
  }
  for (auto &m:liveModels) m.frame(grid,cols,syCount,ox,oz,liveFrame);
  ++liveFrame;
}
static void liveSurvey(int slots,int cols) {
  LiveStats totals[NM];
  for (unsigned preset=0;preset<PRESET_COUNT;++preset) for (uint32_t seed:{1u,42u}) {
    sources.clear(); g_genCache.clear(); g_policyEdits.clear(); appliedEdits=0; liveFrame=0;
    liveModels.clear(); liveModels.reserve(NM);
    for (int m=0;m<NM;++m) liveModels.emplace_back((Mode)m,slots);
    g_policySample=liveSample; Scene dummy; SURFACE_CHECK(runPath(preset,seed,slots,cols,dummy));
    for (int m=0;m<NM;++m) {
      auto &a=totals[m]; const auto &b=liveModels[m].stats;
      a.frames+=b.frames; a.data+=b.data; a.exact+=b.exact; a.nearMiss+=b.nearMiss; a.loads+=b.loads;
      a.evictions+=b.evictions; a.failures+=b.failures; a.peak=std::max(a.peak,b.peak);
      a.raysBefore+=b.raysBefore; a.raysAfter+=b.raysAfter;
      a.distBefore+=b.distBefore; a.distAfter+=b.distAfter;
    }
  }
  g_policySample=nullptr;
  for (int m=0;m<NM;++m) {
    const auto &s=totals[m];
    std::fprintf(stderr,"[LIVE] %dx%d %s frames=%llu exact/frame=%.3f pool-data/frame=%.3f near-misses=%llu loads=%llu evictions=%llu failures=%llu peak=%d B view-before/after=%.2f/%.2f blocks\n",
      cols,cols,modeName[m],(unsigned long long)s.frames,s.frames?(double)s.exact/s.frames:0,
      s.frames?(double)s.data/s.frames:0,
      (unsigned long long)s.nearMiss,(unsigned long long)s.loads,(unsigned long long)s.evictions,
      (unsigned long long)s.failures,60*s.peak,s.raysBefore?s.distBefore/(2.0*s.raysBefore):0,
      s.raysAfter?s.distAfter/(2.0*s.raysAfter):0);
  }
}
} // namespace surface120

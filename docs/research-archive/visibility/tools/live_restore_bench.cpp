// Native live-stream benchmark for #137. The #136 oracle is used only AFTER
// the measured tick; runtime visibility_restore.h does not depend on it.
#define MINESPCLONE_VISIBILITY_LIVE 1
#define main snapshot_proto_main
#include "visibility_slab_proto.cpp"
#undef main
#include <numeric>

int main(){
  initTexturesAndPalette();
  constexpr int N=240,warm=60;
  const size_t totalBudget=52650;
  for(int width:{12,17})for(int preset:{0,2,4})for(int seed:{1,42})for(int limit:{0,1,2,4}){
    releaseWorldMemoryAfterSave();std::filesystem::remove_all("saves");std::filesystem::create_directories("saves");regionstore::invalidateCache();pending_verify=PendingVerify{};
    setDefaultConfig();cfg.world_slot=0;cfg.cols_xz=width;applyWorldPreset(preset);worldSeed=seed;fs_ready=true;
    vis_requested=limit!=0;vis_enabled=false;vis_budget_control=true;vis_restore_limit=(uint8_t)limit;vis_stats={};
    // Charge actual metadata (a byte/layer in the window allocation), queue,
    // cursors, counters, 2 raw buffers + 64 bitmap + 64 allowance. Static
    // prototype structs exist in this executable even in exact control.
    const size_t overhead=limit?(sizeof(vis_queue)+sizeof(vis_events)+sizeof(vis_stats)+512+64+64+64):0;
    int pairs=(int)((totalBudget-worldWindowBytes(width)-overhead)/240);
    cfg.max_pool_slots=pairs;world_requested_pool_slots=-1;
    world_binary_pool_enabled=world_inline_pool_enabled=true;
    unknown_fog=1;stream_order_view=1;res_features=RES_F_ALL;stream_steps_per_tick=4;stream_budget_index=3;
    cfg.max_ray_steps=128;cfg.interlaced_lcd=false;renderer_mode=3;vertical_sweep=false;plane_width=16;
    vis_budget_control=false;assert(initNewWorld());assert(preparePlaneLanes(16));vis_enabled=limit!=0;vis_budget_control=true;vis_stats={};
    player.freefly=true;player.noclip=true;player.yaw=0;player.pitch=-.25f;
    visproto::Source oracle;
    double dataSum=0,approxSum=0,inlineSum=0,freeSum=0,visSum=0,blockSum=0,move=0;int samples=0,shifts=0;
    std::vector<double> ms;double priorX=player.x+stream_offset_x,priorZ=player.z+stream_offset_z;
    int oldOx=stream_offset_x,oldOz=stream_offset_z;
    // Trace: stationary warmup, walk +X, diagonal, reverse, walk back.
    for(int f=0;f<N;++f){
      float forward=f<warm?0:1,strafe=0;
      player.yaw=f>=160?3.14159265f:0.0f;
      if(f>=120&&f<160)strafe=.65f;
      if(f>=200)forward=0;
      float wx=player.x+stream_offset_x,wz=player.z+stream_offset_z;
      player.y=terrainHeight((int)floorf(wx),(int)floorf(wz))+2.0f;
      const auto tick=std::chrono::steady_clock::now();
      engineStepPhysics(.16f,(uint32_t)(f*160),forward,strafe,false,false,false,false);
      engineRenderViewport();
      const double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-tick).count();
      if(oldOx!=stream_offset_x||oldOz!=stream_offset_z){++shifts;oldOx=stream_offset_x;oldOz=stream_offset_z;}
      float actualX=player.x+stream_offset_x,actualZ=player.z+stream_offset_z;
      if(f>=warm){move+=hypot(actualX-priorX,actualZ-priorZ);ms.push_back(elapsed);}
      priorX=actualX;priorZ=actualZ;
      // Real current residency set. Validate every approximation against
      // authoritative exact material only outside the measured game tick.
      using namespace visproto;
      Window w{stream_offset_x>>3,stream_offset_z>>3,width,
        (stream_offset_x>>3)+((int)floorf(player.x)>>3),(stream_offset_z>>3)+((int)floorf(player.z)>>3),false,true};
      Records residents;int data=0,ap=0,in=0;
      for(int z=0;z<width;++z)for(int x=0;x<width;++x)for(int y=0;y<4;++y){
        auto&c=getRingColumn(x,z);if(!chunkSubChunkIsResident(c,y))continue;
        Key k{x+w.x,y,z+w.z};Raw r={};if(c.nonempty_mask&(1U<<y)){++data;chunkUnpack(c,y,r.data());}
        bool approx=visApprox(x,y,z);if(approx){++ap;if(chunkInline(c,y))++in;assert(!(c.dirty&(1U<<y)));}
        residents.emplace(k,Plan{r,0,approx,true});
      }
      auto lookup=[&](Key k)->const Raw*{auto i=residents.find(k);return i==residents.end()?nullptr:&i->second.raw;};
      for(const auto&[k,p]:residents)if(p.approx){
        const auto*truth=oracle.get(k);assert(truth);
        if(!certifies(k,*truth,p.raw,w,lookup)){
          fprintf(stderr,"[LIVE PARITY FAILURE] width=%d preset=%d seed=%d limit=%d frame=%d target=%d,%d,%d near=%d origin=%d,%d\n",width,preset,seed,limit,f,k.x,k.y,k.z,near(w,k),w.x,w.z);abort();
        }
      }
      assert((unsigned)ap==vis_approx_count);assert(poolFreeCount()>=4);assert(vis_stats.peakWork<=4);if(limit){assert(vis_stats.peakReads<=(unsigned)limit&&vis_stats.peakChecks<=VIS_CHECK_CAP);}
      if(f<warm)continue;
      dataSum+=data;approxSum+=ap;inlineSum+=in;freeSum+=poolFreeCount();
      if(f%10==0){FrameStats st;measureVisibility(w,oracle,residents,actualX,player.y+1.62f,actualZ,player.yaw,st);visSum+=st.visible;blockSum+=st.blocked;++samples;}
    }
    std::sort(ms.begin(),ms.end());double n=ms.size();
    fprintf(stderr,"[LIVE137] width=%d preset=%d seed=%d limit=%d slots=%d metadata=%zu overhead=%zu data=%.2f approx=%.2f inline=%.2f freePairs=%.2f visible=%.2f blockedRays=%.2f movement=%.2f shifts=%d p95=%.3f worst=%.3f checks=%u reads=%u restores=%u readFail=%u allocFail=%u blocked=%u canceled=%u peakQ=%u maxWait=%u peakChecks=%u peakReads=%u peakWork=%u overruns=%u classifies=%u approxLoads=%u pressureEvicts=%u\n",
      width,preset,seed,limit,active_pool_slots,worldWindowBytes(width),overhead,dataSum/n,approxSum/n,inlineSum/n,freeSum/n,visSum/samples,blockSum/samples,move,shifts,ms[(ms.size()*95+99)/100-1],ms.back(),vis_stats.checks,vis_stats.reads,vis_stats.restores,vis_stats.failRead,vis_stats.failAlloc,vis_stats.blocked,vis_stats.canceled,vis_stats.peakQueue,vis_stats.maxWait,vis_stats.peakChecks,vis_stats.peakReads,vis_stats.peakWork,vis_stats.overruns,vis_stats.classified,vis_stats.approxLoads,vis_stats.pressureEvicts);
  }
  releaseWorldMemoryAfterSave();return 0;
}

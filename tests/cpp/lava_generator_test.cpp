// V10: deterministic, enclosed, underground lava pools. Verify geometry,
// cross-subchunk determinism, unchanged terrain outside chambers, and real
// packed/binary/inline streaming records with all render modes.
#define MINESPCLONE_TEST_HOOKS 1
#define main legacy_native_test_main
#include "native_test.cpp"
#undef main
static RawSubChunk sampleLava(int bx,int bz,int sy,int height){
 RawSubChunk r={};
 assert(generateSubchunk(bx,bz,sy,height,[&](int x,int y,int z,uint8_t v){
   subchunkSetVoxelRaw(&r,x,y&7,z,v);return true;
 },[&](int x,int y,int z){return subchunkGetVoxel(&r,x,y&7,z);}));
 return r;
}
static uint8_t at(const RawSubChunk (&r)[2][2][2],int x,int y,int z){
 return subchunkGetVoxel(&r[z/8][x/8][y/8],x&7,y&7,z&7);
}
int main(){
 setDefaultConfig();
 unsigned cells=0,lavacells=0,cross=0,voxels=0;
 for(int height:{32,64,128})for(int p=0;p<9;++p){
  cfg.world_h=height;applyWorldPreset(p);generatorVersion=newWorldGeneratorVersion();assert(generatorVersion==10);
  unsigned pools=0;
  for(uint32_t seed:{1U,0x3456abcdU}){
   worldSeed=seed;
   for(int bz=-112;bz<=112;bz+=16)for(int bx=-112;bx<=112;bx+=16){
    ++cells;
    LavaChamber pool={};
    for(int dz:{0,8})for(int dx:{0,8}){
     auto c=terrainLavaChamber(bx+dx,bz+dz,0,7);if(c.r)pool=c;
    }
    if(!pool.r)continue;
    assert(p!=3);++pools;++lavacells;
    if(noiseCell(pool.x-pool.r,8)!=noiseCell(pool.x+pool.r,8)||noiseCell(pool.z-pool.r,8)!=noiseCell(pool.z+pool.r,8))++cross;
    RawSubChunk chunks[2][2][2];
    for(int dz=1;dz>=0;--dz)for(int dx=1;dx>=0;--dx)for(int sy=1;sy>=0;--sy)chunks[dz][dx][sy]=sampleLava(bx+dx*8,bz+dz*8,sy,height);
    for(int dz=0;dz<2;++dz)for(int dx=0;dx<2;++dx){
     auto summary=resComputeColumnSummary(bx+dx*8,bz+dz*8);
     for(int sy=0;sy<2;++sy){
      auto repeated=sampleLava(bx+dx*8,bz+dz*8,sy,height);assert(!memcmp(repeated.voxels,chunks[dz][dx][sy].voxels,256));
      generatorVersion=9;auto legacy=sampleLava(bx+dx*8,bz+dz*8,sy,height);generatorVersion=10;
      for(int z=0;z<8;++z)for(int x=0;x<8;++x)for(int y=0;y<8;++y){
       int yy=sy*8+y,wx=bx+dx*8+x,wz=bz+dz*8+z;
       auto v=subchunkGetVoxel(&repeated,x,y,z),old=subchunkGetVoxel(&legacy,x,y,z);
       int chamber=terrainLavaMaterial(pool,wx,yy,wz);
       if(chamber<0)assert(v==old);else assert(v==chamber);
       if(v)assert(yy<=summary.top);
       if(old==BLOCK_BEDROCK||old==BLOCK_WATER||old==BLOCK_ICE)assert(v==old);
       if(v==BLOCK_LAVA){++voxels;assert(at(chunks,dx*8+x,yy-1,dz*8+z)==BLOCK_STONE);}
      }
     }
    }
    // Independent geometry invariants: lava cannot leak sideways or downward;
    // two blocks of open chamber overhead, another stone roof, and two
    // guaranteed natural-cover layers before the surface.
    for(int z=1;z<15;++z)for(int x=1;x<15;++x)if(at(chunks,x,pool.y,z)==BLOCK_LAVA){
     for(int k:{-1,1}){
      auto a=at(chunks,x+k,pool.y,z),b=at(chunks,x,pool.y,z+k);
      assert((a==BLOCK_LAVA||a==BLOCK_STONE)&&(b==BLOCK_LAVA||b==BLOCK_STONE));
     }
     assert(at(chunks,x,pool.y+1,z)==BLOCK_AIR);
     assert(at(chunks,x,pool.y+2,z)==BLOCK_AIR);
     assert(at(chunks,x,pool.y+3,z)==BLOCK_STONE);
     assert(terrainHeight(bx+x,bz+z)>=pool.y+5);
    }
   }
  }
  assert(p!=3||pools==0);
  printf("[LAVA] %d height, preset %d: %u pools\n",height,p,pools);
 }
 assert(lavacells&&cross&&voxels);
 printf("[LAVA] %u surveyed cells, %u pools, %u cross-subchunk pools, %u lava voxels\n",cells,lavacells,cross,voxels);
 // A real new world with known lava beneath its Mountains surface.
 for(int height:{32,64,128}){
  setDefaultConfig();cfg.world_h=height;cfg.world_slot=height==32?0:3;cfg.cols_xz=7;cfg.max_pool_slots=164;
  applyWorldPreset(2);generatorVersion=10;LavaChamber pool={};
  for(uint32_t seed=1;seed<256&&!pool.r;++seed){
   worldSeed=seed;pool=terrainLavaChamber(16,16,0,7);
   if(!pool.r)pool=terrainLavaChamber(24,24,0,7);
   if(!pool.r)pool=terrainLavaChamber(16,24,0,7);
   if(!pool.r)pool=terrainLavaChamber(24,16,0,7);
  }
  assert(pool.r);fs_ready=true;testHeap=1000000;failAt=-1;files.clear();regionstore::invalidateCache();
  assert(initNewWorld());assert(player.y>=terrainHeight((int)player.x,(int)player.z)+1);
  for(int x=(pool.x-pool.r-1)/8;x<=(pool.x+pool.r+1)/8;++x)
   for(int z=(pool.z-pool.r-1)/8;z<=(pool.z+pool.r+1)/8;++z)
    for(int sy=0;sy<2;++sy)assert(loadSingleSubChunk(x,sy,z));
  assert(worldGetVoxel(pool.x,pool.y,pool.z)==BLOCK_LAVA);
  assert(worldGetVoxel(pool.x,pool.y+1,pool.z)==BLOCK_AIR);
  player.x=pool.x+0.5f;player.z=pool.z+0.5f;player.y=pool.y+0.1f;player.yaw=0;player.pitch=-0.6f;player.freefly=true;
  cfg.fog_enabled=false;cfg.interlaced_lcd=false;cfg.show_crosshair=false;unknown_fog=false;
  uint32_t hash[5]={};uint16_t center[5]={};
  for(int mode=0;mode<5;++mode){
   renderer_mode=mode;vertical_sweep=mode==1; if(mode>=2)assert(preparePlaneLanes(16));
   memset(framebuffer,0,sizeof framebuffer);engineRenderViewport();hash[mode]=checksum();center[mode]=framebuffer[56*128+64];
  }
  assert(hash[0]==hash[2]&&hash[2]==hash[3]&&hash[3]==hash[4]);
  for(int mode=1;mode<5;++mode)assert(center[0]==center[mode]);
  assert(saveFullWorldStateToFlash());releaseWorldMemoryAfterSave();generatorVersion=9;
  assert(continueSavedWorld()&&generatorVersion==10);
  assert(loadSingleSubChunk(pool.x/8,pool.y/8,pool.z/8));
  assert(worldGetVoxel(pool.x,pool.y,pool.z)==BLOCK_LAVA);
  releaseWorldMemoryAfterSave();
 }
 printf("lava generator passed\n");
}

// V9's larger terrain range is opt-in via world height; saved legacy versions
// remain independent of world height, and empty prediction must be conservative.
#define MINESPCLONE_TEST_HOOKS 1
#define main legacy_native_test_main
#include "native_test.cpp"
#undef main

static RawSubChunk sample(int bx,int bz,int sy,int h){
 RawSubChunk r={};assert(generateSubchunk(bx,bz,sy,h,[&](int x,int y,int z,uint8_t v){
   assert(y>=sy*8&&y<sy*8+8&&y<h);
   subchunkSetVoxelRaw(&r,x,y&7,z,v);return true;
 },[&](int x,int y,int z){return subchunkGetVoxel(&r,x,y&7,z);}));
 return r;
}
int main(){
 setDefaultConfig();
 for(int p=0;p<9;++p)for(unsigned v=0;v<=8;++v){
  if(!validPresetVersion(p,v))continue;
  cfg.world_h=32;applyWorldPreset(p);generatorVersion=v;worldSeed=0x321fed01;
  for(int z:{-80,0,56})for(int x:{-168,0,24}){
   cfg.world_h=32;
   for(int sy=0;sy<4;++sy){
    auto old=sample(x,z,sy,32);
    for(int h:{64,128}){cfg.world_h=h;auto tall=sample(x,z,sy,h);assert(!memcmp(old.voxels,tall.voxels,256));}
    cfg.world_h=32;
    if(v==8){generatorVersion=9;auto fresh=sample(x,z,sy,32);assert(!memcmp(old.voxels,fresh.voxels,256));generatorVersion=8;}
   }
   cfg.world_h=128;auto upper=sample(x,z,4,128);for(auto c:upper.voxels)assert(!c);
  }
 }
 unsigned upperBlocks=0,upperWater=0,upperWood=0,upperCactus=0,upperCaves=0;
 for(int H:{64,128})for(int p=0;p<9;++p){
  cfg.world_h=H;applyWorldPreset(p);generatorVersion=newWorldGeneratorVersion();assert(generatorVersion==9);
  int low=H,high=0,oldLow=32,oldHigh=0;
  for(uint32_t sd:{1U,0x321fed01U}) {
   worldSeed=sd;
   for(int z=-232;z<=224;z+=8)for(int x=-232;x<=224;x+=8){
    int ht=terrainHeight(x,z);assert(ht>=1&&ht<=H-3);
    if(ht<low)low=ht;if(ht>high)high=ht;
    generatorVersion=8;ht=terrainHeight(x,z);if(ht<oldLow)oldLow=ht;if(ht>oldHigh)oldHigh=ht;generatorVersion=9;
   }
   for(int z:{-80,0,56,240})for(int x:{-168,0,24,392}){
    auto sum=resComputeColumnSummary(x,z);
    assert(sum.low<=sum.top&&sum.top<H);
    for(int sy=0;sy<H/8;++sy){
     auto r=sample(x,z,sy,H);
     for(int j=0;j<8;++j)for(int k=0;k<8;++k)for(int i=0;i<8;++i){
      int y=sy*8+j;uint8_t b=subchunkGetVoxel(&r,i,j,k);
      if(!y)assert(b==BLOCK_BEDROCK);
      if(b)assert(y<=sum.top);
      int ht=terrainHeight(x+i,z+k);
      if(y>ht&&y<=generatorWaterLevel()&&p!=3)assert(b==BLOCK_WATER||b==BLOCK_ICE);
      if(y>=32){
       upperBlocks+=b!=BLOCK_AIR;upperWater+=b==BLOCK_WATER||b==BLOCK_ICE;
       upperWood+=b==BLOCK_WOOD||b==BLOCK_LEAVES;upperCactus+=b==BLOCK_CACTUS;
       upperCaves+=(y<=ht&&b==BLOCK_AIR);
      }
     }
    }
   }
  }
  printf("[V9] world=%d preset=%d old=%d..%d tall=%d..%d sea=%d\n",H,p,oldLow,oldHigh,low,high,generatorWaterLevel());
  if(p!=3)assert(high-low>oldHigh-oldLow);
  else assert(high==oldHigh*H/32&&low==high);
 }
 assert(upperBlocks&&upperWater&&upperWood&&upperCactus&&upperCaves);
 printf("[V9] upper solid/water/decor/cave witnesses: %u/%u/%u/%u/%u\n",upperBlocks,upperWater,upperWood,upperCactus,upperCaves);
 // Actual pool/streaming save + resume uses the new generator id, not a global
 // default, and the surface/prediction agree across the upper banks.
 for(int H:{64,128}){
  setDefaultConfig();cfg.world_h=H;cfg.world_slot=3;cfg.cols_xz=5;cfg.max_pool_slots=120;applyWorldPreset(2);
  generatorVersion=newWorldGeneratorVersion();worldSeed=0x321fed01;fs_ready=true;testHeap=1000000;failAt=-1;
  files.clear();regionstore::invalidateCache();
  assert(initNewWorld());
  assert(active_world_h==H&&player.y>=32&&player.y<H);
  SavedWorldMeta m={};assert(readSavedWorldMeta(m)&&m.generator==9&&m.world_h==H);
  const float y=player.y;releaseWorldMemoryAfterSave();generatorVersion=8;
  assert(continueSavedWorld()&&generatorVersion==9&&player.y==y);
  releaseWorldMemoryAfterSave();
 }
 printf("tall generator passed\n");
}

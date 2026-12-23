#pragma once
// Shared real-engine fixture, compiled only in isolated tests.
// A mixture of saved, explicitly empty and absent (generator) subchunks.
static bool r55LiveFixture(unsigned h){
  setDefaultConfig();
  cfg.world_h=h;cfg.world_slot=h==32?0:3;cfg.cols_xz=5;cfg.max_pool_slots=60;
  worldSeed=0x554433;generatorVersion=CURRENT_GENERATOR;
  char dir[16];regionstore::worldDir(dir,sizeof(dir),cfg.world_slot);platformMkdir(dir);
  const unsigned bank=h==32?0:1;
  char path[64];regionstore::path(path,sizeof(path),cfg.world_slot,-2,-2,bank*4);
  uint8_t raw[256];
  for(unsigned k=0;k<64;++k){
    if(k%7==0)continue;
    for(unsigned i=0;i<256;++i)
      raw[i]=uint8_t((i%17==0||i/32>(k&3)+2)?0:0x22);
    if(!regionstore::append(path,k,k%5==0?nullptr:raw))return false;
  }
  if(!regionstore::compact(path))return false;
  for(unsigned i=0;i<32;i++){
    memset(raw,(i%3)?0x33:0,sizeof raw);
    if(!regionstore::append(path,(i*29)%64,i%3?raw:nullptr))return false;
  }
  return true;
}
static bool r55LiveStart(unsigned h,bool enabled){
  releaseWorldMemoryAfterSave();
  regionstore::invalidateCache();
  if(!regionstore::resizeCache(2))return false;
  setDefaultConfig();cfg.world_h=h;cfg.world_slot=h==32?0:3;cfg.cols_xz=5;cfg.max_pool_slots=60;
  worldSeed=0x554433;generatorVersion=CURRENT_GENERATOR;
  stream_offset_x=-32;stream_offset_z=-32;ring_origin_cx=ring_origin_cz=0;
  world_requested_pool_slots=-1;
  world_chunks_frozen=false;world_ignore_stored_regions=false;
  stream_order_view=0;stream_retry_per_tick=0;
  world_binary_pool_enabled=true;world_inline_pool_enabled=true;world_surface_cap=-1;
  if(!resetPoolAndGrid())return false;
  player.x=20.5f;player.z=20.5f;player.y=h==32?10:42;
  player.freefly=true;
  r55_live_batch_enabled=enabled;r55_live_stats={};
  return true;
}
static uint32_t r55LiveHash(){
  uint32_t hash=2166136261U;
  for(int z=0;z<active_cols_xz;++z)for(int x=0;x<active_cols_xz;++x){
    auto& c=getRingColumn(x,z);
    for(int y=0;y<active_sub_y;++y){
      const auto res=chunkSubChunkResidency(c,y);
      hash=(hash^res)*16777619U;
      if(res==SUBCHUNK_RESIDENT_DATA)
        for(unsigned i=0;i<512;i++)hash=(hash^chunkVoxel(c,y,i&7,i>>6,(i>>3)&7))*16777619U;
    }
  }
  return hash;
}

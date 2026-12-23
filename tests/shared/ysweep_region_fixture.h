#pragma once
static bool ysweepRegionFixture(unsigned h,int offset=-32,bool sparse=false){
  releaseWorldMemoryAfterSave();setDefaultConfig();
  cfg.world_h=h;cfg.world_slot=h==32?0:3;
  cfg.cols_xz=12;cfg.max_pool_slots=80;world_requested_pool_slots=-1;
  stream_offset_x=offset;stream_offset_z=offset-32;ring_origin_cx=ring_origin_cz=0;
  world_binary_pool_enabled=true;world_inline_pool_enabled=true;world_surface_cap=-1;
  if(!resetPoolAndGrid())return false;
  for(int z=0;z<active_cols_xz;++z)for(int x=0;x<active_cols_xz;++x)
    for(int y=0;y<active_sub_y;++y)chunkSetSubChunkResidency(getRingColumn(x,z),y,SUBCHUNK_RESIDENT_EMPTY);
  int bank=h==32?0:1;
  // A distant wall behind an otherwise empty 32x32 bank.
  for(int cz=3;cz<9;++cz)for(int sy=bank*4+1;sy<bank*4+3;++sy){
    RawSubChunk raw={};for(int z=0;z<8;++z)for(int y=0;y<8;++y)subchunkSetVoxelRaw(&raw,4,y,z,BLOCK_PLANKS);
    auto& c=getRingColumn(9,cz);if(!chunkTakeRecord(c,sy,raw.voxels,0))return false;
    chunkSetNonempty(c,sy,true);chunkSetSubChunkResidency(c,sy,SUBCHUNK_RESIDENT_DATA);
  }
  if(h>32){
    // Lower-bank terrain must not prevent upper-bank proof; touch metadata
    // for traversed columns nevertheless.
    for(int cz=1;cz<11;cz+=2)for(int cx=1;cx<11;cx+=2){
      RawSubChunk raw={};subchunkSetVoxelRaw(&raw,3,4,3,BLOCK_STONE);
      auto& c=getRingColumn(cx,cz);if(!chunkTakeRecord(c,0,raw.voxels,0))return false;
      chunkSetNonempty(c,0,true);chunkSetSubChunkResidency(c,0,SUBCHUNK_RESIDENT_DATA);
    }
  }
  if(sparse){
    // Not a proof: a single unknown layer in every complete bank.
    for(int z=0;z<active_cols_xz;z+=2)for(int x=0;x<active_cols_xz;x+=2)
      for(int sy=0;sy<active_sub_y;sy+=4)
        if(!chunkNonempty(getRingColumn(x,z),sy))chunkSetSubChunkResidency(getRingColumn(x,z),sy,SUBCHUNK_UNLOADED);
  }
  player.x=12.5f;player.z=48.5f;player.y=float(bank*32+16)-1.62f;
  player.yaw=0;player.pitch=0;player.freefly=true;
  renderer_mode=1;vertical_sweep=true;cfg.max_ray_steps=96;cfg.fov_pct=55;
  cfg.fog_enabled=false;cfg.show_crosshair=false;cfg.interlaced_lcd=false;sky_cloud_mode=CLOUD_OFF;
  return true;
}

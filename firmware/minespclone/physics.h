#pragma once
// Player movement, collision, interaction and streaming updates.
static void engineStepPhysics(float dt, uint32_t now, float move_fwd, float move_strafe, bool sprint_req, bool jump_req, bool mine_req, bool place_req) {
#if MINESPCLONE_VISIBILITY_LIVE
  const PlayerState visOldPlayer=player;
  const uint32_t visUs=(uint32_t)STREAM_BUDGET_MS[stream_budget_index<STREAM_BUDGET_COUNT?stream_budget_index:STREAM_BUDGET_DEFAULT]*1000UL;
  if(visBudgeted())visBeginFrame(stream_steps_per_tick,visUs);
#endif
  cloudDriftStep(dt);   // V63hr: clouds move with game time
  if (player.pitch > 1.25f)  player.pitch = 1.25f;
  if (player.pitch < -1.25f) player.pitch = -1.25f;

  float wish_len = hypotf(move_fwd, move_strafe);
  if (wish_len > 1.0f) {
    move_fwd /= wish_len;
    move_strafe /= wish_len;
  }

  float cos_y = cosf(player.yaw);
  float sin_y = sinf(player.yaw);
  float speed = sprint_req && !player.freefly ? 7.8f : 5.5f;
  float dx = (cos_y * move_fwd - sin_y * move_strafe) * speed * dt;
  float dz = (sin_y * move_fwd + cos_y * move_strafe) * speed * dt;

  // worldGetVoxel() returns AIR for UNLOADED/LOADING subchunks, so unknown
  // terrain is intentionally pass-through until its contents become resident.
  // Spawn preloading and the player-centered streamer reduce the exposed gap.
  auto collides = [](float px, float py, float pz) -> bool {
    const float r = 0.26f;
    for (int y = (int)floorf(py + 0.01f); y <= (int)floorf(py + 1.65f); y++) {
      uint8_t b0 = worldGetVoxel((int)floorf(px - r), y, (int)floorf(pz - r));
      uint8_t b1 = worldGetVoxel((int)floorf(px + r), y, (int)floorf(pz - r));
      uint8_t b2 = worldGetVoxel((int)floorf(px - r), y, (int)floorf(pz + r));
      uint8_t b3 = worldGetVoxel((int)floorf(px + r), y, (int)floorf(pz + r));
      if ((b0 != BLOCK_AIR && b0 != BLOCK_WATER) ||
          (b1 != BLOCK_AIR && b1 != BLOCK_WATER) ||
          (b2 != BLOCK_AIR && b2 != BLOCK_WATER) ||
          (b3 != BLOCK_AIR && b3 != BLOCK_WATER)) {
        return true;
      }
    }
    return false;
  };

  if (player.freefly) {
    // Flight translation stays level: camera pitch affects looking only.
    // Vertical movement is reserved for the explicit ascend/descend inputs.
    float fly_dx=(cos_y*move_fwd-sin_y*move_strafe)*speed*dt;
    float fly_dz=(sin_y*move_fwd+cos_y*move_strafe)*speed*dt;
    float fly_dy=((jump_req?1.0f:0.0f)-(sprint_req?1.0f:0.0f))*speed*dt;
    const float len=sqrtf(fly_dx*fly_dx+fly_dy*fly_dy+fly_dz*fly_dz);
    if(len>speed*dt && len>0.0001f) { const float k=(speed*dt)/len; fly_dx*=k; fly_dy*=k; fly_dz*=k; }
    if (player.noclip || !collides(player.x+fly_dx,player.y,player.z)) player.x+=fly_dx;
    if (player.noclip || !collides(player.x,player.y,player.z+fly_dz)) player.z+=fly_dz;
    if (player.noclip || !collides(player.x,player.y+fly_dy,player.z)) player.y+=fly_dy;
    if (player.y < 1.0f) player.y=1.0f;
    // Free-fly may leave the generated world vertically. Keep a generous
    // fixed-point-safe ceiling so camera coordinates remain representable.
    if (player.y > 30000.0f) player.y=30000.0f;
    player.vy=0.0f; player.on_ground=false;
  } else {
    if (player.noclip || !collides(player.x + dx, player.y, player.z)) {
      player.x += dx;
    } else if (player.on_ground && !collides(player.x + dx, floorf(player.y + 0.01f) + 1.0f, player.z)) {
      player.x += dx;
      player.y = floorf(player.y + 0.01f) + 1.0f;
    }

    if (player.noclip || !collides(player.x, player.y, player.z + dz)) {
      player.z += dz;
    } else if (player.on_ground && !collides(player.x, floorf(player.y + 0.01f) + 1.0f, player.z + dz)) {
      player.z += dz;
      player.y = floorf(player.y + 0.01f) + 1.0f;
    }

    uint8_t feet_block = worldGetVoxel((int)floorf(player.x), (int)floorf(player.y + 0.3f), (int)floorf(player.z));
    if (feet_block == BLOCK_WATER) {
      player.vy = (jump_req || player.auto_demo) ? 3.5f : -1.2f;
      player.on_ground = false;
    } else {
      player.vy -= 20.0f * dt;
      if ((jump_req || (player.auto_demo && sinf(now * 0.003f) > 0.96f)) && player.on_ground) {
        player.vy = 7.2f;
        player.on_ground = false;
      }
    }

    float next_y = player.y + player.vy * dt;
    if (next_y < 1.0f) {
      player.y = 1.0f;
      player.vy = 0.0f;
      player.on_ground = true;
    } else if (player.noclip || !collides(player.x, next_y, player.z)) {
      player.y = next_y;
      player.on_ground = false;
    } else {
      if (player.vy < 0.0f) {
        player.y = floorf(next_y + 0.01f) + 1.0f;
        player.on_ground = true;
      }
      player.vy = 0.0f;
    }
  }

#if MINESPCLONE_VISIBILITY_LIVE
  if(visLive()){
    int cx=(int)floorf(player.x)>>3,cz=(int)floorf(player.z)>>3;
    if(cx!=((int)floorf(visOldPlayer.x)>>3)||cz!=((int)floorf(visOldPlayer.z)>>3)){
      if(!visApproach(cx,cz,(int)floorf(visOldPlayer.x)>>3,(int)floorf(visOldPlayer.z)>>3))player=visOldPlayer;
    }else visCancel(VIS_APPROACH);
  }
#endif
  // V63be: a shift is refused when the outgoing edge holds unsaved edits that cannot be written (flash full,
  // save back-off). The player then stays inside the loaded window instead of walking off its edge.
  // V64as: the shift lines keep the player near the window's centre at every window size (worldShiftLineLo/Hi).
  static const float EDGE_MIN = 2.0f;
  const float shift_lo = worldShiftLineLo(), shift_hi = worldShiftLineHi();
#if MINESPCLONE_VISIBILITY_LIVE
  bool visXPending=false;
#endif
  if (player.x < shift_lo) {
    if(shiftWorldRing(-1, 0)) player.x += CHUNK_W;
    else {
#if MINESPCLONE_VISIBILITY_LIVE
      visXPending=visLive();
#endif
      if (player.x < EDGE_MIN) { player.x = EDGE_MIN; player.vx = 0.0f; }
    }
  } else if (player.x >= shift_hi) {
    if(shiftWorldRing(+1, 0)) player.x -= CHUNK_W;
    else {
#if MINESPCLONE_VISIBILITY_LIVE
      visXPending=visLive();
#endif
      if (player.x > active_world_w - EDGE_MIN) { player.x = active_world_w - EDGE_MIN; player.vx = 0.0f; }
    }
  }
#if MINESPCLONE_VISIBILITY_LIVE
  if(!visXPending)
#endif
  if (player.z < shift_lo) {
    if(shiftWorldRing(0, -1)) player.z += CHUNK_W;
    else if (player.z < EDGE_MIN) { player.z = EDGE_MIN; player.vz = 0.0f; }
  } else if (player.z >= shift_hi) {
    if(shiftWorldRing(0, +1)) player.z -= CHUNK_W;
    else if (player.z > active_world_d - EDGE_MIN) { player.z = active_world_d - EDGE_MIN; player.vz = 0.0f; }
  }

  // Incrementally load all sub-chunks within full render distance (distSq <= 49), closest first
#if MINESPCLONE_VISIBILITY_LIVE
  if(!visLive())
#endif
  update3DChunkStreamingTick(stream_steps_per_tick, "physics",   // V63fn: may hand generation to the worker
                         (uint32_t)STREAM_BUDGET_MS[stream_budget_index < STREAM_BUDGET_COUNT ? stream_budget_index : STREAM_BUDGET_DEFAULT] * 1000UL);

  int32_t eyeX = (int32_t)(player.x * FP_ONE);
  int32_t eyeY = (int32_t)((player.y + 1.62f) * FP_ONE);
  int32_t eyeZ = (int32_t)(player.z * FP_ONE);
  int32_t fwdX = (int32_t)(cosf(player.pitch) * cosf(player.yaw) * 65536.0f);
  int32_t fwdY = (int32_t)(sinf(player.pitch) * 65536.0f);
  int32_t fwdZ = (int32_t)(cosf(player.pitch) * sinf(player.yaw) * 65536.0f);
  if (vertical_sweep) {
    fwdX = (int32_t)(cosf(player.yaw) * 65536.0f);
    fwdY = (int32_t)(tanf(player.pitch) * 65536.0f);
    fwdZ = (int32_t)(sinf(player.yaw) * 65536.0f);
  }
  traceCrosshairRay(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ, &player.target);
#if MINESPCLONE_VISIBILITY_LIVE
  if(visLive()&&player.target.hit){
    auto&t=player.target;
    if(!visMaterial(t.vx>>3,t.vy>>3,t.vz>>3,mine_req||place_req))t={};
    else t.block_id=worldGetVoxel(t.vx,t.vy,t.vz);
  }
#endif

  if (mine_req && player.target.hit && player.target.block_id != BLOCK_BEDROCK) {
    worldSetVoxel(player.target.vx, player.target.vy, player.target.vz, BLOCK_AIR, false);
  }
  if (place_req && player.target.hit) {
    int px = player.target.vx + player.target.nx;
    int py = player.target.vy + player.target.ny;
    int pz = player.target.vz + player.target.nz;
    if (worldGetVoxel(px, py, pz) == BLOCK_AIR) {
      worldSetVoxel(px, py, pz, player.selected_block, false);
    }
  }
#if MINESPCLONE_VISIBILITY_LIVE
  // Interaction requests use the remaining shared work budget before ordinary
  // loads. A withheld click must be retried; no edit was applied.
  if(visLive()){
    update3DChunkStreamingTick(stream_steps_per_tick,"physics",visUs);
  }
  if(visBudgeted())visEndFrame();
#endif
}

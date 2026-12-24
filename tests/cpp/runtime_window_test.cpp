// Device-style save/quit, edit Engine Settings, and Continue without changing the world.
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <cstdio>
#include <filesystem>

int main() {
  std::filesystem::create_directories("saves");
  setDefaultConfig(); initTexturesAndPalette(); fs_ready=true;
  cfg.cols_xz=9; cfg.max_pool_slots=80;
  assert(initNewWorld());
  // Shift into negative world coordinates before saving an edit. The
  // player's saved local coordinates deliberately aren't at the new center.
  for (int i=0; i<6; ++i) assert(shiftWorldRing(-1,0));
  // Walking west while the ring follows leaves the local camera centered.
  player.x += CHUNK_W;
  assert(shiftWorldRing(0,1));
  player.z -= CHUNK_W;
  assert(worldPreloadSpawnArea("resize-test"));
  const float wx=stream_offset_x+player.x, wz=stream_offset_z+player.z;
  assert(wx<0);
  const float py=player.y;
  const int y=(int)py-1;
  player.yaw=.7f; player.pitch=-.2f;
  const uint8_t old=worldGetVoxel((int)player.x,y,(int)player.z);
  const uint8_t marker=old==BLOCK_WOOD?BLOCK_STONE:BLOCK_WOOD;
  assert(worldSetVoxel((int)player.x,y,(int)player.z,marker));
  const uint32_t seed=worldSeed;
  const uint8_t gen=generatorVersion,preset=cfg.world_preset;
  assert(saveFullWorldStateToFlash(true));
  assert(!subchunk_pool);
  // Insufficient memory cannot erase the durable checkpoint.
  cfg.cols_xz=5;
  g_test_heap_hook=+[]()->uint32_t{return 0;};
  assert(!continueSavedWorld());
  g_test_heap_hook=nullptr;
  for(int n:{5,17,9}) {
    cfg.cols_xz=n;
    assert(continueSavedWorld());
    assert(active_cols_xz==n && cfg.cols_xz==n);
    assert(stream_offset_x+player.x==wx && stream_offset_z+player.z==wz);
    assert(player.y==py && player.yaw==.7f && player.pitch==-.2f);
    assert((int)player.x/8==n/2 && (int)player.z/8==n/2);
    assert(worldSeed==seed && generatorVersion==gen && cfg.world_preset==preset);
    assert(worldGetVoxel((int)player.x,y,(int)player.z)==marker);
    assert(saveFullWorldStateToFlash(true));
  }
  std::puts("[WINDOW] resize 9 -> 5 -> 17 -> 9, saved edit, pose and allocation failure OK");
}

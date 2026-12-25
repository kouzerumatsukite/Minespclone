// ID 11 is still a four-bit voxel: old placed cloud blocks become lava.
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main(){
  static_assert(BLOCK_LAVA==11&&BLOCK_COUNT==16,"no new encoding or pool overhead");
  setDefaultConfig();applyWorldPreset(3);initTexturesAndPalette();
  fs_ready=true;worldSeed=11;generatorVersion=8;cfg.fog_enabled=false;
  cfg.show_crosshair=false;cfg.interlaced_lcd=false;sky_cloud_mode=CLOUD_OFF;
  g_output.render_style=RS_TEXTURE;
  assert(initNewWorld());
  assert(loadSingleSubChunk(2,0,2));assert(loadSingleSubChunk(2,1,2));
  for(int y=6;y<=9;y++)for(int z=18;z<=21;z++)assert(worldSetVoxel(22,y,z,BLOCK_LAVA));
  player.x=19.5f;player.y=6.0f;player.z=19.5f;player.yaw=0;player.pitch=0;
  int center=VIEW_H/2*SCREEN_W+SCREEN_W/2;unsigned count=0;
  for(int night=0;night<=1;night++){setSkyNight(night);for(int m=0;m<5;m++){
    renderer_mode=m;vertical_sweep=m==1;if(m>=2){plane_width=16;preparePlaneLanes(plane_width);}
    engineRenderViewport();
    auto px=native_framebuffer[center];
    assert(px==palette_lut[1][30]||px==palette_lut[1][31]);
    if(!m&&!night)for(unsigned i=0;i<SCREEN_W*VIEW_H;i++)if(native_framebuffer[i]==palette_lut[1][30]||native_framebuffer[i]==palette_lut[1][31])++count;
  }
  }setSkyNight(false);
  assert(count>100);
  assert(!strcmp(getBlockName(11),"LAVA"));
  assert(saveFullWorldStateToFlash(true));assert(continueSavedWorld());assert(loadSingleSubChunk(2,0,2));
  assert(worldGetVoxel(22,7,19)==BLOCK_LAVA);
  puts("PASS: lava ID 11 and two-color atlas, all five renderers, R55 save/Continue");
}

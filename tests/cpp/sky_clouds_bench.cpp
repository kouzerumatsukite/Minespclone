// Host A/B/C benchmark & visual verification for sky clouds: Off vs Fast vs Fancy.
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <chrono>
#include <cstdio>
#include <cstring>

static void writePpm(const char *path, int scale) {
  FILE *f = fopen(path, "wb");
  if (!f) return;
  fprintf(f, "P6\n%d %d\n255\n", SCREEN_W * scale, VIEW_H * scale);
  for (int y = 0; y < VIEW_H; ++y) {
    for (int sy = 0; sy < scale; ++sy) {
      for (int x = 0; x < SCREEN_W; ++x) {
        uint16_t c = native_framebuffer[y * SCREEN_W + x];
        uint8_t rgb[3] = {
          (uint8_t)(((c >> 11) & 31) * 255 / 31),
          (uint8_t)(((c >> 5) & 63) * 255 / 63),
          (uint8_t)((c & 31) * 255 / 31),
        };
        for (int sx = 0; sx < scale; ++sx) fwrite(rgb, 1, 3, f);
      }
    }
  }
  fclose(f);
}

static void renderFrame(int mode) {
  renderer_mode = (uint8_t)mode;
  vertical_sweep = (mode == 1);
  if (mode >= 2) preparePlaneLanes(plane_width);
  engineRenderViewport();
}

int main(int argc, char **argv) {
  std::filesystem::create_directories("saves");
  setDefaultConfig();
  initTexturesAndPalette();
  fs_ready = true;
  cfg.interlaced_lcd = false;
  cfg.fog_enabled = true;
  cfg.show_crosshair = true;
  g_output.render_style = RS_TEXTURE;

  if (!initNewWorld()) {
    std::fprintf(stderr, "initNewWorld() failed\n");
    return 1;
  }

  player.yaw = 0.65f;
  const char *names[4] = { "HDDA", "V-Sweep", "Plane SoA", "Plane AoS" };
  const int N_WARM = 20;
  const int N_RUN  = 500;

  auto runScene = [&](const char *label, float pitch,
                      const char *ppmOff, const char *ppmFast, const char *ppmFancy) {
    player.pitch = pitch;
    std::printf("\n=== %s (pitch=%.2f rad, %d frames) ===\n", label, pitch, N_RUN);
    for (int mode = 0; mode < 4; ++mode) {
      double us[3] = {0, 0, 0};
      const char *ppms[3] = { ppmOff, ppmFast, ppmFancy };
      for (uint8_t cm = 0; cm < CLOUD_MODE_COUNT; ++cm) {
        sky_cloud_mode = cm;
        for (int i = 0; i < N_WARM; ++i) renderFrame(mode);
        auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < N_RUN; ++i) renderFrame(mode);
        auto t1 = std::chrono::steady_clock::now();
        us[cm] = std::chrono::duration<double, std::micro>(t1 - t0).count() / N_RUN;
        if (mode == 0 && ppms[cm]) writePpm(ppms[cm], 4);
      }
      double dFast  = us[CLOUD_FAST]  - us[CLOUD_OFF];
      double dFancy = us[CLOUD_FANCY] - us[CLOUD_OFF];
      double pFast  = us[CLOUD_OFF] > 0 ? (100.0 * dFast  / us[CLOUD_OFF]) : 0.0;
      double pFancy = us[CLOUD_OFF] > 0 ? (100.0 * dFancy / us[CLOUD_OFF]) : 0.0;
      std::printf("  %-10s off=%7.1f   fast=%7.1f (%+6.1f, %+5.1f%%)   fancy=%7.1f (%+6.1f, %+5.1f%%) us/f\n",
                  names[mode], us[CLOUD_OFF], us[CLOUD_FAST], dFast, pFast,
                  us[CLOUD_FANCY], dFancy, pFancy);
    }
  };

  const char *outDir = argc > 1 ? argv[1] : "/tmp";
  char p1[256], p2[256], p3[256], p4[256], p5[256], p6[256];
  std::snprintf(p1, sizeof p1, "%s/clouds_off_horizon.ppm", outDir);
  std::snprintf(p2, sizeof p2, "%s/clouds_fast_horizon.ppm", outDir);
  std::snprintf(p3, sizeof p3, "%s/clouds_fancy_horizon.ppm", outDir);
  std::snprintf(p4, sizeof p4, "%s/clouds_off_sky.ppm", outDir);
  std::snprintf(p5, sizeof p5, "%s/clouds_fast_sky.ppm", outDir);
  std::snprintf(p6, sizeof p6, "%s/clouds_fancy_sky.ppm", outDir);

  runScene("Horizon + Sky", 0.30f, p1, p2, p3);
  runScene("Looking Up (Mostly Sky)", 0.72f, p4, p5, p6);

  releasePlaneLanes();
  if (subchunk_pool) { std::free(subchunk_pool); subchunk_pool = nullptr; }
  return 0;
}

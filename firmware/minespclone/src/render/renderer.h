#pragma once
#include "../core/iram_tiers.h"
// Texture atlas, traversal algorithms and viewport dispatch; requires world.h.
// Device builds profile V-Sweep with the CPU cycle counter (a few cycles per call, ~1 ms per frame in total; reported
// with OLED gameplay): shade = texture/fog colour of hit pixels, sky = sky fill, yield = platformYield() in the renderer.
// Compiled into every device build, counted only while the game is on the OLED (g_display.output_on_oled).
#if MINESPCLONE_SSD1306_MENU_ONLY || defined(ESP8266) || defined(ESP32)
struct RenderProf { uint32_t shade_cyc, sky_cyc, yield_cyc, dither_cyc, hits; };
static RenderProf render_prof = {};
#define RPROF_T0(v) const uint32_t v = g_display.output_on_oled ? ESP.getCycleCount() : 0u
#define RPROF_ADD(v, field) do { if (g_display.output_on_oled) render_prof.field += ESP.getCycleCount() - (v); } while (0)
#else
#define RPROF_T0(v) ((void)0)
#define RPROF_ADD(v, field) ((void)0)
#endif
#include "atlas.h"
#include "render_output.h"
#include "sky.h"
#include "palette.h"
#include "hdda.h"
#include "camera_fixed.h"
#include "vertical_sweep.h"
#include "plane_sweep.h"

#include "renderer_hsweep.h"

static void engineRenderViewport() {
  resFrameBegin();   // R0
  cloudFrameSetup();   // Clouds anchored to world coordinates
  rebuildRenderYBounds();
  const RenderCamera cam = renderCameraFromPlayer();
  const int32_t eyeX = cam.eye_x, eyeY = cam.eye_y, eyeZ = cam.eye_z;
  const int32_t fwdX = cam.fwd_x, fwdY = cam.fwd_y, fwdZ = cam.fwd_z;
  const int32_t rightStepX = cam.right_x, rightStepZ = cam.right_z;
  const int32_t upStepX = cam.up_x, upStepY = cam.up_y, upStepZ = cam.up_z;

  if (renderer_mode >= 2)
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_PLANE_SWEEP);
  else if (vertical_sweep)
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_VERTICAL_SWEEP);
  else
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_HDDA);

  if (renderer_mode == 4) {
    renderHorizontalSweep(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
  } else if (renderer_mode >= 2) {
    if (renderer_mode==2) {
      if (plane_width<=32) renderPlaneSweepSoA<true,1>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
      else if (plane_width<=64) renderPlaneSweepSoA<true,2>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
      else renderPlaneSweepSoA<true,4>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
    }
    else {
      if (plane_width<=32) renderPlaneSweepAoS<true,1>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
      else if (plane_width<=64) renderPlaneSweepAoS<true,2>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
      else renderPlaneSweepAoS<true,4>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
    }
  } else if (vertical_sweep) {
    renderVerticalSweep(cam);
  } else if (cfg.fog_enabled) {
    renderStripsSpecialized<true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
        rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
        cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
  } else {
    renderStripsSpecialized<false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
        rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
        cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
  }
  lcd_interlace_phase ^= 1;
  resFrameEnd(worldNowMs());   // R0
}

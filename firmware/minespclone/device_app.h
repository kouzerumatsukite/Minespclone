#pragma once
#include "platform_flash.h"
// Arduino application lifecycle and frame loop.
// ============================================================================
// 10. ARDUINO SETUP & MAIN LOOP
// ============================================================================
static uint32_t splash_start_ms = 0;

#if MINESPCLONE_GEN_JOBS && defined(ESP32) && !defined(MINESPCLONE_HOST_MOCK)
// V63fn: the terrain generation worker on core 0 (the loop, renderer and window run on core 1). Low priority, so
// Wi-Fi and the grey-mode SPI task come first; it sleeps until genJobSubmit() wakes it (or 20 ms passes).
static TaskHandle_t world_gen_task = nullptr;
static void worldGenTask(void*) {
  for (;;) { ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20)); while (genJobRunOne()) {} }
}
static void worldGenWake() { if (world_gen_task) xTaskNotifyGive(world_gen_task); }
static void worldGenWorkerStart() {
  if (world_gen_task) return;
  if (xTaskCreatePinnedToCore(worldGenTask, "worldgen", 6144, nullptr, 1, &world_gen_task, 0) == pdPASS) {
    world_gen_wake = worldGenWake; world_gen_async = true;
    platformLog("[WORLD] generation worker on core 0 (loop on core %d), %d jobs\n", (int)xPortGetCoreID(), GEN_JOB_COUNT);
  } else platformLog("[WORLD] generation worker not started; generating inline\n");
}
#endif
static void appSetup() {
  Serial.begin(115200);
  delay(100);
  MinespcloneDiag::beginBoot();
  platformHeapTrace("boot: serial ready");
  platformLog("\n[ESP8266] Minespclone " MINESPCLONE_VERSION " | Initializing Voxel Engine + WebGL Render Server...\n");

  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_FILESYSTEM);
  platformHeapTrace("before LittleFS");
#if defined(ESP32) && !defined(MINESPCLONE_NOSDK32) && !defined(MINESPCLONE_HOST_MOCK)
  fs_ready = LittleFS.begin(true);
#else
  fs_ready = LittleFS.begin();
#endif
  platformHeapTrace("after LittleFS");
  menuLogLoadRecordSetting();
  loadConfig();
  refreshSavedWorldFlag();
  platformHeapTrace("after saved-world scan");

  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_DISPLAY_INIT);
#if MINESPCLONE_SSD1306_MENU
  displayDetect();                                   // V63bs: OLED on the SPI header, OLED beside a TFT, or TFT only
#endif
  output_on_oled = displayOledOnly();
  outputModeSelectForDisplay();                      // the saved output mode of this display kind
#if MINESPCLONE_SSD1306_MENU
  if (displayHasOled()) {
  platformLog("[OLED] Initializing OLED...\n");
  platformHeapTrace("before OLED init");
  if (!oledMenuAttachPanel()) platformLog("[OLED] SSD1306 unavailable; continuing with remaining display\n");
  platformHeapTrace("after OLED init");
  }
#endif
  if (displayHasTft()) {
  platformHeapTrace("before TFT init");
  lcd.init();
#if MINESPCLONE_SSD1306_MENU
  displayReclaimOledPins();                          // V63hx: SPI.begin() took GPIO12 (dual wiring's OLED SCL)
#endif
  platformHeapTrace("after TFT init");
  lcd.setRotation(2);
  lcd.setSwapBytes(true);
  lcd.fillScreen(rgb565(8, 12, 21));
  platformHeapTrace("after TFT clear");
  }

  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_TEXTURE_INIT);
  platformHeapTrace("before textures");
  initTexturesAndPalette();
  platformHeapTrace("after textures");

  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_INIT);
  platformHeapTrace("before WiFi/server");
  initWifiAndWebSocket();
  platformHeapTrace("after WiFi/server");

#if MINESPCLONE_GEN_JOBS && defined(ESP32) && !defined(MINESPCLONE_HOST_MOCK)
  worldGenWorkerStart();                                // V63fn
#endif
  app_state = STATE_SPLASH;
  splash_start_ms = millis();
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_SPLASH_DRAW);
  drawSplashScreen();
  platformHeapTrace("after splash draw");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_SPLASH_IDLE);

  if (usb_host_enabled && !usbhost::begin()) usb_host_enabled = false;   // V63gm: saved on

  platformLog("[ESP8266] " MINESPCLONE_VERSION " Ready! STA: %s | AP IP: %s | Free Heap: %u B\n",
              ws_ctrl.sta_ip_str, ws_ctrl.ap_ip_str, ESP.getFreeHeap());
}

#if defined(ESP8266)
// Expand at the measured call site so repainting begins from the caller's
// actual continuation SP, not from an extra diagnostic helper frame.
#define MINESPCLONE_STACK_PROBE_BEGIN(prior, baseline) do { \
  MinespcloneDiag::setContStackProbeActive(true); \
  (prior) = ESP.getFreeContStack(); \
  ESP.resetFreeContStack(); \
  (baseline) = ESP.getFreeContStack(); \
} while (0)
#define MINESPCLONE_STACK_PROBE_END(stage, prior, baseline) do { \
  const uint32_t probeAfterFree = ESP.getFreeContStack(); \
  MinespcloneDiag::recordContStackProbe((stage), (prior), (baseline), probeAfterFree); \
  MinespcloneDiag::setContStackProbeActive(false); \
} while (0)
#endif

static uint32_t cameraFloatBits(float f) { uint32_t u; memcpy(&u,&f,4); return u; }
static float cameraBitsFloat(uint32_t u) { float f; memcpy(&f,&u,4); return f; }
static void clearCameraInput() {
  ws_ctrl.key_mask=0; ws_ctrl.pending_dyaw=0; ws_ctrl.pending_dpitch=0;
  ws_ctrl.mine_req=false; ws_ctrl.place_req=false;
  player.vx=player.vy=player.vz=0; player.auto_demo=false; player.last_input_ms=millis();
}
static void handleCameraCommand() {
  const uint8_t cmd=camera_command;
  if(!cmd) return;
  camera_command=0;
  if(cmd==3) {camera_hold=false; clearCameraInput(); ws_server.textAll(platformWsFlash("U|ok|Movement resumed")); return;}
  if(bench_hold || bench_active || app_state!=STATE_PLAYING || cfg.play_mode==1) {
    ws_server.textAll(platformWsFlash("U|error|Stop benchmark and enter LCD play mode first")); return;
  }
  if(cmd==1) {
    camera_hold=true; clearCameraInput();
    char buf[192];
    platformSnprintf(buf,sizeof(buf),"U|saved|%08lx,%08lx,%08lx,%08lx,%08lx,%ld,%ld,%u,%u,%u,%u,%u,%u,%08lx,%u",
      (unsigned long)cameraFloatBits(player.x),(unsigned long)cameraFloatBits(player.y),
      (unsigned long)cameraFloatBits(player.z),(unsigned long)cameraFloatBits(player.yaw),
      (unsigned long)cameraFloatBits(player.pitch),(long)stream_offset_x,(long)stream_offset_z,
      (unsigned)cfg.world_slot,(unsigned)cfg.world_h,(unsigned)cfg.cols_xz,(unsigned)cfg.base_ground,
      (unsigned)cfg.water_level,(unsigned)cfg.world_preset,(unsigned long)worldSeed,(unsigned)generatorVersion);
    ws_server.textAll(buf); return;
  }
  const BenchCamera c=camera_request;
  const float x=cameraBitsFloat(c.x), y=cameraBitsFloat(c.y), z=cameraBitsFloat(c.z),
              yaw=cameraBitsFloat(c.yaw), pitch=cameraBitsFloat(c.pitch);
  if(c.slot!=cfg.world_slot || c.h!=cfg.world_h || c.cols!=cfg.cols_xz || c.ground!=cfg.base_ground ||
     c.water!=cfg.water_level || c.preset!=cfg.world_preset || c.seed!=worldSeed || c.generator!=generatorVersion) {
    ws_server.textAll(platformWsFlash("U|error|World slot or generation settings differ")); return;
  }
  if(!isfinite(x)||!isfinite(y)||!isfinite(z)||!isfinite(yaw)||!isfinite(pitch)||
     x<0||x>=active_world_w||z<0||z>=active_world_d||y<0||y>active_world_h+64||fabsf(pitch)>1.25f||
     c.ox%CHUNK_W||c.oz%CHUNK_W) {
    ws_server.textAll(platformWsFlash("U|error|Camera coordinates out of range")); return;
  }
#if MINESPCLONE_VISIBILITY_LIVE
  if(visLive()){ws_server.textAll(platformWsFlash("U|error|Camera restore unavailable in visibility prototype"));return;}
#endif
  const bool relocate=c.ox!=stream_offset_x || c.oz!=stream_offset_z;
  if(relocate) {
    // Never discard unsaved edits when relocating the streaming window.
    for(int cz=0;cz<active_cols_xz;++cz) for(int cx=0;cx<active_cols_xz;++cx)
      if(getRingColumn(cx,cz).dirty) {
        ws_server.textAll(platformWsFlash("U|error|Save world via menu before restoring another window")); return;
      }
    releasePlaneLanes();
    if(!resetPoolAndGrid()) {
      ws_server.textAll(platformWsFlash("U|error|Camera restore failed: sub-chunk pool unavailable"));
      return;
    }
    stream_offset_x=c.ox; stream_offset_z=c.oz; ring_origin_cx=ring_origin_cz=0;
  }
  player.x=x; player.y=y; player.z=z; player.yaw=yaw; player.pitch=pitch;
  camera_hold=true; clearCameraInput(); player.target={};
  if(relocate) update3DChunkStreaming(active_cols_xz*active_cols_xz*active_sub_y, "camera-restore");
  lcd_interlace_phase=0;
  ws_server.textAll(relocate ? platformWsFlash("U|ok|Camera restored and window reloaded; frozen") : platformWsFlash("U|ok|Camera restored and frozen"));
}

static void appLoop() {
  memDiagTrack();                                       // V63ga: peak / lowest free heap for Memory diag
  static uint32_t last_ms = millis();
  static uint32_t last_frame_us = 0;
#if defined(ESP8266)
  // Static storage keeps the diagnostic probe itself out of the measured stack.
  static uint32_t stackProbePrior = 0;
  static uint32_t stackProbeBaseline = 0;
#endif
  static float smooth_frame_us = 0.0f;
  static bool frame_clock_valid = false;
  static uint32_t fps_window_start_us = 0;
  static uint32_t fps_window_total_us = 0;
  static uint32_t fps_window_min_us = 0xFFFFFFFFUL;
  static uint32_t fps_window_max_us = 0;
  static uint32_t fps_window_frames = 0;

  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_WS_CLEANUP);
  ws_server.cleanupClients();
  uiTrace();
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_WIFI_POLL);
  pollWifiStatusAsync();
  netPortalService();                                 // V63cg: portal DNS answers, mDNS upkeep
  wifiManagerPollScan();
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_STACK_PROBE_ADMIN_SERVICE);
#if defined(ESP8266)
  MINESPCLONE_STACK_PROBE_BEGIN(stackProbePrior, stackProbeBaseline);
#endif
  serviceAdmin();
  filesServiceOps();                                  // V63bm: queued /files operation (never while playing)
  logconv::service();                                 // V63gf: log compress / recompress / uncompress, a slice per loop
  usbhost::service();                                 // V63gm: USB keyboard / mouse (one transaction per tick)
  px1bench::service();                                // V63dk: Experimental > Benchmark PX1-K, a step per loop
  oled2::service();                                   // V63dz: 2-bit demo refresh / plane-rate log
  if (files_log_flush_req) { files_log_flush_req = false; menuLogRecordFlush(); }   // V63bm: live log view
#if defined(ESP8266)
  MINESPCLONE_STACK_PROBE_END(MinespcloneDiag::STAGE_STACK_PROBE_ADMIN_SERVICE,
                              stackProbePrior, stackProbeBaseline);
#endif
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_ADMIN_RETURNED);
  MinespcloneDiag::recordAdminHeapSnapshot(
      MinespcloneDiag::STAGE_LOOP_ADMIN_RETURNED, false);
  // Remote selection is session-only: avoid flash writes during benchmarking.
  const int8_t wanted = requested_renderer;
  if (deviceRendererAllowed(wanted)) {
    requested_renderer = -1;
    if (wanted != renderer_mode) {
      deviceSelectRenderer(wanted);
     
      lcd_interlace_phase = 0;
      frame_clock_valid = false;
      smooth_frame_us = 0.0f;
      fps_window_start_us = fps_window_total_us = 0;
      fps_window_min_us = 0xFFFFFFFFUL; fps_window_max_us = 0; fps_window_frames = 0;
      worldPoolDiagResetWindow();
      menu_dirty = true;
      menu_sync_req = true;
    }
  }
  const unsigned wanted_width = requested_sweep_width;
  if (wanted_width) {
    requested_sweep_width = 0;
    if (!bench_hold && wanted_width != plane_width && deviceSetSweepWidth(wanted_width)) {
      lcd_interlace_phase = 0;
      frame_clock_valid = false;
      smooth_frame_us = 0;
      fps_window_start_us = fps_window_total_us = 0;
      fps_window_min_us = 0xFFFFFFFFUL; fps_window_max_us = 0; fps_window_frames = 0;
      worldPoolDiagResetWindow();
      menu_dirty = true; menu_sync_req = true;
    }
  }
  if (requested_stats_toggle) {
    requested_stats_toggle = false;
    sweep_diagnostics = !sweep_diagnostics;
  }

  if(bench_cancel) {bench_cancel=false;bench_active=false;bench_hold=false;bench_requested=false;}
  if(bench_hold && !bench_active && millis()-bench_hold_since>20000) bench_hold=false;
  if(!ws_ctrl.client_count || app_state!=STATE_PLAYING) camera_hold=false;
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_CAMERA_COMMAND);
  handleCameraCommand();
  MinespcloneDiag::trackAppState((uint8_t)app_state);
  if(bench_requested) {
    const BenchRequest r=bench_request; bench_requested=false; bench_active=false;
    bool ok=app_state==STATE_PLAYING && cfg.play_mode!=1;
    if(!ok) {
      char b[96]; platformSnprintf(b,sizeof(b),"J|%u|SKIPPED (not LCD play mode)",r.id); ws_server.textAll(b);
    } else {
      deviceSelectRenderer(r.mode);
      deviceSetSweepWidth(r.width);
      sweep_diagnostics=false; ws_ctrl.key_mask=0; ws_ctrl.pending_dyaw=0; ws_ctrl.pending_dpitch=0;
      ws_ctrl.mine_req=false; ws_ctrl.place_req=false;
      lcd_interlace_phase=0; frame_clock_valid=false; smooth_frame_us=0;
      #if TRAVERSAL_PROFILE
      prof={};
      #endif
      bench_id=r.id; bench_duration=r.ms; bench_frames=0; bench_render_us=0; bench_warmup=true; bench_active=true; bench_hold=true;
    }
  }
  uint32_t now = millis();
  float dt = (now - last_ms) * 0.001f;
  last_ms = now;
  if (dt < 0.001f) dt = 0.001f;
  if (dt > 0.1f)   dt = 0.1f;

  if (app_state == STATE_SPLASH) {
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_SPLASH_WAIT);
    if ((now - splash_start_ms) >= 2200 || Serial.available() > 0 || ws_ctrl.key_mask != 0) {
      while (Serial.available() > 0) Serial.read();
      app_state = STATE_MENU_MAIN;
      menu_cursor = 0;
      menu_dirty = true;
      menu_sync_req = true;
      MinespcloneDiag::trackAppState((uint8_t)app_state);
    }
    MinespcloneDiag::recordSplashHeapSnapshot(MinespcloneDiag::STAGE_LOOP_SPLASH_YIELD);
    // Keep this as the final diagnostic operation before entering the scheduler.
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_SPLASH_YIELD);
    platformYield();
    // Reaching this marker proves the platform scheduler call returned.
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_SPLASH_RESUMED);
    MinespcloneDiag::recordSplashHeapSnapshot(MinespcloneDiag::STAGE_LOOP_SPLASH_RESUMED);
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_SPLASH_SNAPSHOT_DONE);
    return;
  }

  if (app_state != STATE_PLAYING) {
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_STACK_PROBE_PLANE_RELEASE);
#if defined(ESP8266)
    MINESPCLONE_STACK_PROBE_BEGIN(stackProbePrior, stackProbeBaseline);
#endif
    releasePlaneLanes();
#if defined(ESP8266)
    MINESPCLONE_STACK_PROBE_END(MinespcloneDiag::STAGE_STACK_PROBE_PLANE_RELEASE,
                                stackProbePrior, stackProbeBaseline);
#endif
    frame_clock_valid = false;
    smooth_frame_us = 0.0f;
    fps_window_start_us = fps_window_total_us = 0;
    fps_window_min_us = 0xFFFFFFFFUL; fps_window_max_us = 0; fps_window_frames = 0;
    worldPoolDiagResetWindow();
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_STACK_PROBE_MENU_STATUS);
#if defined(ESP8266)
    MINESPCLONE_STACK_PROBE_BEGIN(stackProbePrior, stackProbeBaseline);
#endif
    menuStatusSync();
#if defined(ESP8266)
    MINESPCLONE_STACK_PROBE_END(MinespcloneDiag::STAGE_STACK_PROBE_MENU_STATUS,
                                stackProbePrior, stackProbeBaseline);
#endif
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_STACK_PROBE_MENU_INPUT);
#if defined(ESP8266)
    MINESPCLONE_STACK_PROBE_BEGIN(stackProbePrior, stackProbeBaseline);
#endif
    updateMenuInput();
#if defined(ESP8266)
    MINESPCLONE_STACK_PROBE_END(MinespcloneDiag::STAGE_STACK_PROBE_MENU_INPUT,
                                stackProbePrior, stackProbeBaseline);
#endif
    MinespcloneDiag::trackAppState((uint8_t)app_state);

    const bool menuRenderPending = menu_dirty || menu_status_dirty || menu_console_dirty;
    if (menuRenderPending) {
      // V63ce: logged only for real redraws. A console/status-only render stays quiet, so a trace line cannot
      // cause the render that logs the next trace line.
      if (menu_dirty) MinespcloneDiag::setStage(MinespcloneDiag::STAGE_MENU_RENDER);
      else MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER);
      MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_STACK_PROBE_MENU_RENDER);
#if defined(ESP8266)
      MINESPCLONE_STACK_PROBE_BEGIN(stackProbePrior, stackProbeBaseline);
#endif
    }
    renderMenuScreen();
    // Keep pending world edits durable while paused in menus as well as during
    // gameplay. The service remains rate-limited to one verified record.
    if (!bench_active && !bench_hold) serviceDirtySaveQueue(millis());
    if (menuRenderPending) {
      MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_DONE);
#if defined(ESP8266)
      MINESPCLONE_STACK_PROBE_END(MinespcloneDiag::STAGE_STACK_PROBE_MENU_RENDER,
                                  stackProbePrior, stackProbeBaseline);
#endif
      MinespcloneDiag::setStageQuiet(MinespcloneDiag::stageForAppState((uint8_t)app_state));
    }
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_MENU_YIELD);
    platformYield();
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_MENU_RESUMED);
    return;
  }

  // Measure real frame-to-frame wall time independently of clamped physics dt.
  const uint32_t frame_us = micros();
  if (frame_clock_valid) {
    const uint32_t elapsed_us = frame_us - last_frame_us;
    if (elapsed_us) {
      smooth_frame_us = smooth_frame_us > 0.0f
          ? smooth_frame_us * 0.75f + elapsed_us * 0.25f
          : (float)elapsed_us;
      if (!bench_active && !bench_hold) {
        if (fps_window_frames == 0) fps_window_start_us = last_frame_us;
        fps_window_total_us += elapsed_us;
        if (elapsed_us < fps_window_min_us) fps_window_min_us = elapsed_us;
        if (elapsed_us > fps_window_max_us) fps_window_max_us = elapsed_us;
        if (fps_window_frames != 0xFFFFFFFFUL) ++fps_window_frames;
      } else {
        // Keep benchmark timing isolated from the normal one-second report.
        fps_window_start_us = frame_us;
        fps_window_total_us = 0;
        fps_window_min_us = 0xFFFFFFFFUL;
        fps_window_max_us = 0;
        fps_window_frames = 0;
        worldPoolDiagResetWindow();
      }
    }
  } else {
    fps_window_start_us = frame_us;
    worldPoolDiagResetWindow();
  }
  last_frame_us = frame_us;
  frame_clock_valid = true;

  // Report once per second at the frame boundary, before starting the next
  // render. FPS is interval-count / actual wall time, not an average of only
  // the intervals that happened to be sampled after a long scheduling gap.
  const uint32_t fps_wall_us = frame_us - fps_window_start_us;
  if (!bench_active && !bench_hold && fps_window_frames &&
      fps_wall_us >= 1000000UL) {
    const float fps = (float)fps_window_frames * 1000000.0f / (float)fps_wall_us;
    const float avg_ms = (float)fps_window_total_us / (1000.0f * fps_window_frames);
    const float min_ms = fps_window_min_us == 0xFFFFFFFFUL ? 0.0f : fps_window_min_us / 1000.0f;
    const float max_ms = fps_window_max_us / 1000.0f;
    platformSerialPrintf("[FPS] %.1f fps | frame %.2f ms avg | min %.2f | max %.2f\n",
                  fps, avg_ms, min_ms, max_ms);
    worldPoolDiagReport();
    if (displayOledOnly()) oledGameTimingReport();
    // Start both clocks after diagnostics so their serial cost is excluded.
    fps_window_start_us = micros();
    last_frame_us = fps_window_start_us;
    fps_window_total_us = 0;
    fps_window_min_us = 0xFFFFFFFFUL;
    fps_window_max_us = 0;
    fps_window_frames = 0;
  }
  const float smooth_fps = smooth_frame_us > 0.0f ? 1000000.0f / smooth_frame_us : 0.0f;

  // Resize outside timed rendering. Release before streaming in other modes.
  if(renderer_mode<2 || cfg.play_mode==1) releasePlaneLanes();
  if(!bench_hold && !camera_hold) updatePlayer(dt);
  if(app_state!=STATE_PLAYING) {
    releasePlaneLanes();
    return;
  }
  if(renderer_mode>=2 && cfg.play_mode!=1) preparePlaneLanes(plane_width);
  else releasePlaneLanes();
  bench_render_failed=false;
  const uint32_t render_begin=micros();
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER);
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_STACK_PROBE_GAME_RENDER);
#if defined(ESP8266)
  MINESPCLONE_STACK_PROBE_BEGIN(stackProbePrior, stackProbeBaseline);
#endif
  renderFrame(smooth_fps);
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_DONE);
#if defined(ESP8266)
  MINESPCLONE_STACK_PROBE_END(MinespcloneDiag::STAGE_STACK_PROBE_GAME_RENDER,
                              stackProbePrior, stackProbeBaseline);
#endif
  const uint32_t render_elapsed=micros()-render_begin;
  broadcastTelemetry(smooth_fps);
  // Background persistence is deliberately rate-limited and excluded from
  // benchmark runs. Explicit save and eviction retain their forced flush path.
  if (!bench_active && !bench_hold) serviceDirtySaveQueue(millis());
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_GAME_YIELD);
  platformYield();
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_LOOP_GAME_RESUMED);
  if(bench_active && bench_render_failed) {
    char b[96]; platformSnprintf(b,sizeof(b),"J|%u|SKIPPED (lane allocation failed)",bench_id);
    bench_active=false; bench_hold_since=millis(); ws_server.textAll(b);
  } else if(bench_active) {
    if(bench_warmup) {bench_warmup=false; bench_begin=micros();}
    else {
      ++bench_frames; bench_render_us+=render_elapsed;
      const uint32_t elapsed=micros()-bench_begin;
      if(elapsed>=bench_duration*1000UL) {
#if TRAVERSAL_PROFILE
        char b[640];
#else
        char b[128];
#endif
        platformSnprintf(b,sizeof(b),"J|%u|%.3f|%.2f|%lu|%lu|%u",bench_id,
          bench_frames*1000000.0/elapsed,bench_render_us/(1000.0*bench_frames),
          (unsigned long)bench_frames,(unsigned long)(elapsed/1000),ESP.getFreeHeap());
#if TRAVERSAL_PROFILE
        if(renderer_mode==0) {
          const size_t n=strlen(b);
          platformSnprintf(b+n,sizeof(b)-n,"|PROFILE totals: rows=%u rejected=%u rays=%u visits=%u size0/1/2/4/8=%u/%u/%u/%u/%u cubeBoundaryEvents=%u hits=%u",prof.rows,prof.rejectedRows,prof.rays,prof.visits,prof.size[0],prof.size[1],prof.size[2],prof.size[4],prof.size[8],prof.iterativeEvents,prof.hits);
        } else if(renderer_mode>=2) {
          const size_t n=strlen(b);
          platformSnprintf(b+n,sizeof(b)-n,"|PROFILE totals: rows=%u rejected=%u rays=%u visits=%u cacheHit=%u cacheMiss=%u emptyReuse=%u size0/1/2/4/8=%u/%u/%u/%u/%u fast8=%u fallback8=%u iterativeEvents=%u batchedEvents=%u planeIterations=%u planesSkipped=%u hits=%u init_us=%u traversal_us=%u lcd_us=%u",
            prof.rows,prof.rejectedRows,prof.rays,prof.visits,prof.cacheHits,prof.cacheMisses,prof.emptyReuse,
            prof.size[0],prof.size[1],prof.size[2],prof.size[4],prof.size[8],prof.fast8,prof.fallback8,
            prof.iterativeEvents,prof.batchedEvents,prof.planeIterations,prof.planesSkipped,prof.hits,prof.initUs,prof.traverseUs,prof.lcdUs);
        }
#endif
        bench_active=false; bench_hold_since=millis(); ws_ctrl.key_mask=0; ws_ctrl.pending_dyaw=0; ws_ctrl.pending_dpitch=0;
        ws_ctrl.mine_req=false; ws_ctrl.place_req=false;
        ws_server.textAll(b);
      }
    }
  }

}

#if defined(ESP8266)
#undef MINESPCLONE_STACK_PROBE_BEGIN
#undef MINESPCLONE_STACK_PROBE_END
#endif

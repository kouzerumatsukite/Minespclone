#pragma once
// V63cs: gameplay input (buttons, WebSocket controls, demo camera) -> engineStepPhysics, moved out of device_ui.h.
// Included at the end of device_ui.h.
// ============================================================================
// 9. PLAYER PHYSICS, SERVER TELEMETRY/CHUNKS & MULTI RENDER MODES
// ============================================================================
static void updatePlayer(float dt) {
  uint32_t now = millis();
  float move_fwd = 0.0f, move_strafe = 0.0f;
  bool sprint_req = false, jump_req = false;
  bool mine_req = ws_ctrl.mine_req;
  bool place_req = ws_ctrl.place_req;
  ws_ctrl.mine_req = false;
  ws_ctrl.place_req = false;

  const uint16_t km = ws_ctrl.key_mask | usbhost::keys() | activeSerialKeyMask(now); // WS + USB + Serial remote
  {  // V63gm: USB keyboard presses and mouse, mapped like the web controller (E/Q or buttons, M/Esc, 1-5, look)
    const uint8_t up = usbhost::takePresses();
    int32_t mdx, mdy; usbhost::takeMouse(mdx, mdy);
    if (!camera_hold) {
      if (up & usbls::PRESS_MINE) mine_req = true;
      if (up & usbls::PRESS_PLACE) place_req = true;
      if (up & usbls::PRESS_MENU) { AdminCommand c = {}; c.action = 6; queueAdmin(c); }
      if (up & usbls::PRESS_BLOCK1) player.selected_block = BLOCK_COBBLESTONE;
      if (up & usbls::PRESS_BLOCK2) player.selected_block = BLOCK_PLANKS;
      if (up & usbls::PRESS_BLOCK3) player.selected_block = BLOCK_GRASS;
      if (up & usbls::PRESS_BLOCK4) player.selected_block = BLOCK_GLASS;    // V63hk
      if (up & usbls::PRESS_BLOCK5) player.selected_block = BLOCK_CACTUS;
      if (mdx || mdy) { player.yaw += (float)mdx * 0.0032f; player.pitch -= (float)mdy * 0.0028f; }   // as L:dx,dy
    }
    if (up || mdx || mdy || usbhost::keys()) { player.auto_demo = false; player.last_input_ms = now; }
  }
  if (ws_ctrl.command_pending) {
    static char queued_command[96];
    memcpy(queued_command, (const void*)ws_ctrl.command_line, sizeof(queued_command));
    queued_command[sizeof(queued_command)-1]='\0';
    ws_ctrl.command_pending=false;
    ws_console_capture=true;
    worldHandleConsoleCommand(queued_command);
    ws_console_capture=false;
  }
  static bool space_was_down=false;
  static uint32_t last_space_press_ms=0;
  static bool have_space_press=false;
  bool space_toggled=false;
  const bool space_down=(km & (1U << 4))!=0;
  if (space_down && !space_was_down) {
    if (have_space_press && (uint32_t)(now-last_space_press_ms)<=350U) {
      player.freefly=!player.freefly;
      player.vy=0.0f; player.on_ground=false;
      space_toggled=true;
      platformLog("[FLY] freefly=%s (double-space)\n",player.freefly?"true":"false");
      have_space_press=false;
    } else { last_space_press_ms=now; have_space_press=true; }
  }
  space_was_down=space_down;
  if (km & (1U << 0)) move_fwd += 1.0f;
  if (km & (1U << 1)) move_fwd -= 1.0f;
  if (km & (1U << 2)) move_strafe -= 1.0f;
  if (km & (1U << 3)) move_strafe += 1.0f;
  if ((km & (1U << 4)) && !space_toggled) jump_req = true;
  if (km & (1U << 5)) sprint_req = true;

  const float arrow_turn_speed  = 1.85f;
  const float arrow_pitch_speed = 1.40f;
  if (km & (1U << 6)) player.yaw -= arrow_turn_speed * dt;
  if (km & (1U << 7)) player.yaw += arrow_turn_speed * dt;
  if (km & (1U << 8)) player.pitch += arrow_pitch_speed * dt;
  if (km & (1U << 9)) player.pitch -= arrow_pitch_speed * dt;

  if (ws_ctrl.pending_dyaw != 0.0f || ws_ctrl.pending_dpitch != 0.0f) {
    player.yaw += ws_ctrl.pending_dyaw;
    player.pitch += ws_ctrl.pending_dpitch;
    ws_ctrl.pending_dyaw = 0.0f;
    ws_ctrl.pending_dpitch = 0.0f;
  }

  // Serial gameplay retains single-key WASD controls while also accepting
  // line commands beginning with "set ". The four-character prefix is held
  // briefly so a fragmented UART packet cannot turn the command into movement.
  static char command_line[96];
  static uint8_t command_len=0;
  static bool command_active=false, command_overflow=false;
  static char set_prefix[4];
  static uint8_t set_prefix_len=0;
  static uint32_t set_prefix_since=0;
  static uint8_t esc_state=0;
  static bool pkt_active=false;
  static char pkt_buf[48];
  static uint8_t pkt_len=0;
  bool stop_requested=false;

  auto applySerialMove = [&](char c) {
    player.auto_demo = false;
    player.last_input_ms = now;
    switch (c) {
      case 'w': case 'W': move_fwd += 1.0f; break;
      case 's': case 'S': move_fwd -= 1.0f; break;
      case 'd': case 'D': move_strafe += 1.0f; break;
      case 'a': case 'A': move_strafe -= 1.0f; break;
      case 'j': case 'J': player.yaw -= 0.14f; break;
      case 'l': case 'L': player.yaw += 0.14f; break;
      case 'i': case 'I': player.pitch += 0.10f; break;
      case 'k': case 'K': player.pitch -= 0.10f; break;
      case ' ': jump_req = true; break;
      case 'e': case 'E': mine_req = true; break;
      case 'q': case 'Q': place_req = true; break;
      case 'm': case 'M':
        if(!stopWorldFromMenu())platformLog("Save/stop did not complete; see [World] diagnostics\n");
        stop_requested=true;
        break;
      case '1': player.selected_block = BLOCK_COBBLESTONE; break;
      case '2': player.selected_block = BLOCK_PLANKS; break;
      case '3': player.selected_block = BLOCK_GRASS; break;
      case '4': player.selected_block = BLOCK_GLASS; break;    // V63hk
      case '5': player.selected_block = BLOCK_CACTUS; break;
      default: break;
    }
  };

  while (Serial.available() > 0) {
    char c=(char)Serial.read();
    if (pkt_active) {
      if (c=='\r' || c=='\n') {
        pkt_buf[pkt_len]='\0';
        bool dhome=false;
        dispatchSerialRemotePacket(pkt_buf, now, true, mine_req, place_req, stop_requested, dhome);
        pkt_active=false; pkt_len=0;
      } else if ((unsigned char)c>=32 && pkt_len < sizeof(pkt_buf)-1) {
        pkt_buf[pkt_len++]=c;
      }
      continue;
    }
    if (command_active) {
      if (c=='\r' || c=='\n') {
        if (command_overflow) platformLog("[CMD] ERR command too long (max 95 characters)\n");
        else { command_line[command_len]='\0'; worldHandleConsoleCommand(command_line); }
        command_active=false; command_overflow=false; command_len=0;
      } else if (c==8 || c==127) {
        if (command_len) --command_len;
      } else if ((unsigned char)c>=32) {
        if (command_len < sizeof(command_line)-1) command_line[command_len++]=c;
        else command_overflow=true;
      }
      continue;
    }

    if (esc_state == 1) {
      if (c == '[' || c == 'O') { esc_state = 2; continue; }
      esc_state = 0;
    } else if (esc_state == 2) {
      esc_state = 0;
      player.auto_demo = false;
      player.last_input_ms = now;
      if (!camera_hold) {
        if (c == 'A') player.pitch += 0.10f;
        else if (c == 'B') player.pitch -= 0.10f;
        else if (c == 'D') player.yaw -= 0.14f;
        else if (c == 'C') player.yaw += 0.14f;
      }
      continue;
    }
    if (c == '$') {
      if (set_prefix_len) { for (uint8_t i=0;i<set_prefix_len;++i) applySerialMove(set_prefix[i]); set_prefix_len=0; }
      pkt_active=true; pkt_len=0;
      continue;
    }
    if (c == 0x1B) {
      if (set_prefix_len) { for (uint8_t i=0;i<set_prefix_len;++i) applySerialMove(set_prefix[i]); set_prefix_len=0; }
      esc_state=1;
      continue;
    }
    if (c=='/') {
      command_active=true; command_overflow=false; command_len=0;
      continue;
    }

    if (set_prefix_len) {
      static const char expected[]="set ";
      char lower=c;
      if (lower>='A' && lower<='Z') lower=(char)(lower-'A'+'a');
      if (lower==expected[set_prefix_len]) {
        set_prefix[set_prefix_len++]=c;
        if (set_prefix_len==4) {
          command_active=true; command_overflow=false; command_len=4;
          memcpy(command_line,set_prefix,4);
          set_prefix_len=0;
        }
        continue;
      }
      for (uint8_t i=0;i<set_prefix_len;++i) applySerialMove(set_prefix[i]);
      set_prefix_len=0;
    }

    if (c=='s' || c=='S') {
      set_prefix[0]=c; set_prefix_len=1; set_prefix_since=millis();
      continue;
    }
    applySerialMove(c);
  }

  // A lone S remains a responsive backward movement key when no command follows.
  if (set_prefix_len && (uint32_t)(millis()-set_prefix_since)>=80U) {
    for (uint8_t i=0;i<set_prefix_len;++i) applySerialMove(set_prefix[i]);
    set_prefix_len=0;
  }
  if (stop_requested) return;
  if (ws_ctrl.pending_dyaw != 0.0f || ws_ctrl.pending_dpitch != 0.0f) {
    player.yaw += ws_ctrl.pending_dyaw;
    player.pitch += ws_ctrl.pending_dpitch;
    ws_ctrl.pending_dyaw = 0.0f;
    ws_ctrl.pending_dpitch = 0.0f;
  }

  // V63gr: Others > Experimental > Demo mode. Auto: on after 12 s without input and no web client, off at the next
  // input (as before). Always: input moves you for a frame, then the demo carries on. Off: never.
  if (demo_mode == DEMO_ALWAYS) player.auto_demo = true;
  else if (demo_mode == DEMO_OFF) player.auto_demo = false;
  // VNEXT: signed difference. /tp and other console commands set last_input_ms = millis() after this frame's `now`
  // was read, so the unsigned difference wrapped to ~4e9 and the demo started at once (seen in espemu benchmarks).
  else if (!player.auto_demo && ws_ctrl.client_count == 0 && ((int32_t)(now - player.last_input_ms) > 12000)) {
    player.auto_demo = true;
  }

  if (player.auto_demo) {
    move_fwd = 0.65f;
    player.yaw += 0.35f * dt;
    player.pitch = -0.08f + sinf(now * 0.0012f) * 0.14f;
  }

  engineStepPhysics(dt,now,move_fwd,move_strafe,sprint_req,jump_req,mine_req,place_req);
}

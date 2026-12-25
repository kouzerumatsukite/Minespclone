#pragma once
#include "../core/text_copy.h"   // Literal copies without unaligned loads
#include "../core/platform_flash.h"
#include "route_table.h"
#include "net_names.h"   // AP name/password, mDNS host name
#if defined(ESP32)
#include <WiFi.h>
#include <AsyncTCP.h>
#else
#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#endif
#include <ESPAsyncWebServer.h>
#include <DNSServer.h>
#if defined(ESP32)
#include <ESPmDNS.h>
#else
#include <ESP8266mDNS.h>
#endif
// ESP networking and remote-control UI; include after engine and app state.
static const char* DEFAULT_STA_SSID = "";
static const char* DEFAULT_STA_PASS = "";
static const char* AP_SSID          = MINESPCLONE_AP_SSID;
static const char* AP_PASS          = MINESPCLONE_AP_PASS;

static AsyncWebServer http_server(80);

// ---- Captive portal + DNS on the ESP's own network, mDNS name on both ------------------------------------
// With "Portal + DNS" on (Wi-Fi Settings, EEPROM byte +18, default on):
//  * while the AP is up, a DNS server answers every name with the AP address, so a phone that joins the AP sees a
//    "sign in to network" page (the landing page below) and http://<MINESPCLONE_HOSTNAME>.local works there too;
//  * mDNS announces <MINESPCLONE_HOSTNAME>.local, for computers on the home Wi-Fi (STA side). Names: net_names.h.
// HTTP requests for any other host name get the landing page (links to /, /files, /admin) from the existing router,
// so no route is added (the route table is nearly full).
static const char* NET_HOSTNAME = MINESPCLONE_HOSTNAME;
// Portal, DNS and console-capture state of the web server (written from loop() and the menus; the AsyncTCP
// callbacks only read them).
struct NetState {
  bool portal_enabled = true;
  DNSServer dns;
  bool dns_running = false, mdns_running = false;
  bool ws_console_capture = false;
};
static NetState g_net;
static void netPortalApply() {
  const bool apUp = ((int)WiFi.getMode() & (int)WIFI_AP) != 0;
  if (g_net.portal_enabled && apUp && !g_net.dns_running) {
    g_net.dns.setErrorReplyCode(DNSReplyCode::NoError);
    g_net.dns_running = g_net.dns.start(53, "*", WiFi.softAPIP());
  } else if ((!g_net.portal_enabled || !apUp) && g_net.dns_running) {
    g_net.dns.stop();
    g_net.dns_running = false;
  }
  if (g_net.portal_enabled && !g_net.mdns_running) {
    g_net.mdns_running = MDNS.begin(NET_HOSTNAME);
    if (g_net.mdns_running) MDNS.addService("http", "tcp", 80);
  } else if (!g_net.portal_enabled && g_net.mdns_running) {
    MDNS.end();
    g_net.mdns_running = false;
  }
  platformLog("[WIFI] Portal + DNS %s | AP DNS %s | mDNS %s.local %s\n", g_net.portal_enabled ? "on" : "off",
              g_net.dns_running ? "running" : "off", NET_HOSTNAME, g_net.mdns_running ? "running" : "off");
  platformHeapTrace("portal: after apply");
}
static void netPortalService() {
  if (g_net.dns_running) g_net.dns.processNextRequest();
#if !defined(ESP32)
  if (g_net.mdns_running) MDNS.update();
#endif
}

static AsyncWebSocket ws_server("/ws");
struct WsControlState {
  volatile uint16_t key_mask;
  volatile uint8_t  client_count;
  volatile float    pending_dyaw;
  volatile float    pending_dpitch;
  volatile bool     mine_req;
  volatile bool     place_req;
  volatile bool     command_pending;
  char     command_line[96];
  char     ap_ip_str[20];
  char     sta_ip_str[20];
  bool     sta_connected;
  bool     sta_connecting;
  uint32_t sta_start_ms;
  bool     sta_failed;   // first attempt timed out; keep polling because the SDK retries on its own
};

static WsControlState ws_ctrl = {
  0, 0, 0.0f, 0.0f, false, false, false, {0}, "192.168.4.1", "Disconnected", false, false, 0
};

// Captive portal HTTP side (DNS/mDNS in netPortalApply above).
// True for a request addressed to a name that is not this device (an OS connectivity check, any site typed while
// joined to the AP). Only while the portal DNS is answering.
static bool netPortalForeignHost(AsyncWebServerRequest* r) {
  if (!g_net.dns_running) return false;
  char host[48];
  const String h = r->host();
  platformSnprintf(host, sizeof(host), "%s", h.c_str());
  char* colon = strchr(host, ':'); if (colon) *colon = 0;
  if (!host[0]) return false;
  if (!strcmp(host, ws_ctrl.ap_ip_str) || !strcmp(host, ws_ctrl.sta_ip_str)) return false;
  if (!strcasecmp(host, MINESPCLONE_LOCAL_NAME) || !strcasecmp(host, MINESPCLONE_HOSTNAME)) return false;
  return true;
}
static void netPortalLanding(AsyncWebServerRequest* r) {
  char b[640];
  snprintf_P(b, sizeof(b), PSTR("<!doctype html><meta charset=utf-8><meta name=viewport content=\"width=device-width\">"
    "<title>Minespclone</title><body style=\"font:16px system-ui;background:#101827;color:#e2e8f0;padding:16px\">"
    "<h2>Minespclone %s</h2><p><a style=color:#93c5fd href=\"http://%s/\">Open the controller</a> (user " MINESPCLONE_HTTP_USER ")</p>"
    "<p><a style=color:#93c5fd href=\"http://%s/files\">Files</a> &middot; <a style=color:#93c5fd href=\"http://%s/admin\">Admin</a></p>"
    "<p>On your Wi-Fi: http://%s/ or http://%s.local/</p>"),
    MINESPCLONE_VERSION, ws_ctrl.ap_ip_str, ws_ctrl.ap_ip_str, ws_ctrl.ap_ip_str, ws_ctrl.sta_ip_str, NET_HOSTNAME);
  auto* resp = r->beginResponse(200, "text/html", String(b));
  resp->addHeader("Cache-Control", "no-store");
  r->send(resp);
}

static const char CONTROLLER_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no"/>
<title>ESP8266 Voxel Remote Control</title>
<style>
  *{box-sizing:border-box;user-select:none;-webkit-user-select:none;font-family:ui-monospace,SFMono-Regular,Menlo,monospace}
  body{margin:0;background:#070b14;color:#e2e8f0;display:flex;flex-direction:column;min-height:100vh;overflow:auto}
  header{padding:10px 14px;background:#0f172a;border-bottom:1px solid #1e293b;display:flex;justify-content:space-between;align-items:center;gap:8px}
  .badge{padding:4px 9px;border-radius:6px;font-size:11px;font-weight:700}
  .ok{background:#064e3b;color:#34d399;border:1px solid #10b981}
  .wait{background:#451a03;color:#fbbf24;border:1px solid #f59e0b}
  .bar{display:flex;gap:8px;padding:8px 14px;background:#0b1120;border-bottom:1px solid #1e293b;font-size:11px;flex-wrap:wrap;align-items:center}
  .pill{background:#0f172a;border:1px solid #1e293b;border-radius:6px;padding:4px 8px}
  .pill span{color:#38bdf8;font-weight:700}
  .rc-workspace{flex:1;display:flex;min-height:0;align-items:stretch}
  main{flex:1;min-width:0;display:flex;flex-direction:column;justify-content:space-between;align-items:center;padding:16px;gap:14px}
  .look-pad{width:min(440px,100%);flex:1;min-height:130px;max-height:240px;background:#0f172a;border:2px dashed #38bdf8;border-radius:12px;display:flex;align-items:center;justify-content:center;text-align:center;padding:12px;color:#7dd3fc;font-size:13px;touch-action:none;cursor:crosshair}
  .look-pad.locked{border-style:solid;border-color:#10b981;background:#06281e;color:#6ee7b7}
  button{background:#1e293b;color:#f8fafc;border:1px solid #334155;border-radius:10px;height:48px;font-weight:700;font-size:13px;cursor:pointer}
  button:active,button.active,button.pressed{background:#10b981;color:#020617;border-color:#34d399}
  #touchControls{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);grid-template-rows:176px;gap:8px;width:min(520px,100%);touch-action:none}
  #joystick{grid-column:1;grid-row:1;width:100%;height:176px;position:relative;touch-action:none;background:#0f172a;border:1px solid #334155;border-radius:12px;overflow:hidden}
  #joyBase{position:absolute;left:50%;top:50%;width:86px;height:86px;transform:translate(-50%,-50%);border:1px solid #475569;border-radius:50%;pointer-events:none}
  #stick{position:absolute;left:50%;top:50%;width:44px;height:44px;border-radius:50%;background:#38bdf8;transform:translate(-50%,-50%);pointer-events:none}
  .touchSides{grid-column:2;grid-row:1;display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);grid-template-rows:repeat(3,minmax(0,1fr));gap:6px}
  .touchSides button{width:100%;height:100%;min-height:0;padding:0 6px;font-size:clamp(12px,3.2vw,14px);touch-action:none}
  #touchMenu{grid-column:1;grid-row:1;border-color:#22d3ee;color:#67e8f9}#touchMine{grid-column:2;grid-row:1;border-color:#f43f5e;color:#fda4af}
  #touchPlace{grid-column:1;grid-row:2;border-color:#38bdf8;color:#7dd3fc}#touchJump{grid-column:2;grid-row:2}#touchSprint{grid-column:1/-1;grid-row:3}
  .look-arrows{width:min(520px,100%);display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px;touch-action:none}
  .look-arrows button{height:38px;font-size:13px;touch-action:none}
  .hotbar{width:min(520px,100%);display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:6px}
  .hotbar button{height:40px;font-size:12px}
  #remoteConsole{--remote-console-width:360px;position:relative;flex:0 0 auto;width:min(var(--remote-console-width),48vw);margin:10px 0 10px 10px;background:#101b25;border:1px solid #405565;border-radius:10px;padding:10px;display:flex;flex-direction:column;box-shadow:0 8px 24px #0006;min-width:0;max-height:calc(100vh - 115px)}
  #remoteConsole[hidden]{display:none}#remoteLog{flex:1;min-height:60px;overflow:auto;white-space:pre-wrap;background:#080f16;border:1px solid #334155;border-radius:7px;padding:8px;font-size:11px;line-height:1.45}
  .remote-tools{display:flex;gap:9px;margin:8px 0 0;align-items:center;padding:7px 8px;border:1px solid #263744;border-radius:13px;background:#0b1219;box-shadow:inset 0 1px 2px #0008}
  .remote-command-field{height:48px;min-width:0;flex:1;display:flex;align-items:center;gap:8px;padding:0 9px;border:1px solid #526775;border-radius:10px;background:linear-gradient(180deg,#17232e,#111b25);box-shadow:inset 0 1px 2px #0008}
  .remote-command-field:focus-within{border-color:#65bdb2;box-shadow:0 0 0 1px #65bdb244,inset 0 1px 2px #0008}
  .remote-command-prefix{color:#72cfc3;font-size:20px;line-height:1}
  .remote-tools input{flex:1;min-width:0;height:100%;padding:0;border:0!important;outline:0!important;background:transparent!important;color:#dce6eb;font-size:14px;box-shadow:none!important}
  .remote-enter-mark{color:#a9b8c2;font-size:16px;padding:0 2px}
  .remote-tools button{width:74px;min-width:74px;height:56px;padding:5px 4px;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;background:linear-gradient(180deg,#1c2a36,#17232e);border:1px solid #526775;border-radius:10px;color:#b9c8d0;box-shadow:inset 0 1px 0 #ffffff0c,0 1px 2px #0005}
  .remote-tools button svg{width:17px;height:17px;display:block;stroke:currentColor;fill:none;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
  .remote-tools button small{font-size:10px;line-height:1.1;font-weight:500;white-space:nowrap}
  .remote-tools button[aria-pressed="true"]{border-color:#65bdb2;color:#82d9c9;background:linear-gradient(180deg,#1d303b,#172a35);box-shadow:inset 0 1px 0 #ffffff18,0 0 0 1px #65bdb222}
  #remoteConsoleToggle{height:34px;padding:4px 12px;border-color:#65bdb2;color:#a7f3e8;background:linear-gradient(180deg,#1d303b,#142630);white-space:nowrap}
  .rc-flt{display:inline-flex;gap:3px;background:#080f16;border:1px solid #334155;border-radius:7px;padding:2px}
  .rc-flt button{height:24px;padding:0 8px;font-size:11px;border-radius:5px;border:0;background:transparent;color:#94a3b8}
  .rc-flt button[aria-pressed="true"]{background:#10b981;color:#020617}
  #remoteConsoleSplitter{position:absolute;right:-7px;top:14px;bottom:14px;width:14px;display:flex;align-items:center;justify-content:center;cursor:ew-resize;touch-action:none;z-index:2;outline:none}
  #remoteConsoleSplitter::before{content:"";width:4px;height:54px;border-radius:4px;background:#52727b;box-shadow:0 0 0 1px #0b1219}
  #remoteConsoleSplitter:hover::before,#remoteConsoleSplitter:focus-visible::before,#remoteConsoleSplitter.dragging::before{background:#65bdb2}
  @media(max-width:820px){.rc-workspace{flex-direction:column}#remoteConsole{order:2;width:auto;max-height:none;height:280px;margin:0 10px 10px}#remoteConsoleSplitter{display:none}}
</style>
</head>
<body>
<header>
  <div><strong>ESP8266 REMOTE</strong> <span style="color:#fbbf24;font-size:11px">ST7735 CONTROLLER</span></div>
  <nav><a href="/admin" style="color:#93c5fd">Admin</a> · <a href="/bench" style="color:#93c5fd">Benchmark</a></nav>
  <div style="display:flex;align-items:center;gap:8px"><button id="serialBtn" type="button" style="height:34px;padding:4px 10px" title="Connect USB Serial (115200 baud)">USB Serial</button><button id="remoteConsoleToggle" type="button" aria-expanded="false" title="Show or hide the ESP command console">▤ Console</button><div id="wsBadge" class="badge wait">CONNECTING...</div></div>
</header>

<div class="bar">
  <div class="pill">Renderer: <span id="stRenderer">--</span></div>
  <div class="pill">Traversal: <span id="stAdaptive">--</span></div>
  <div class="pill">LCD FPS: <span id="stFps">--</span></div>
  <div class="pill">POOL: <span id="stPool">--/--</span></div>
  <div class="pill">HEAP: <span id="stHeap">--</span></div>
  <div class="pill">POS: <span id="stPos">0,0,0</span></div>
  <div class="pill">AIM: <span id="stHit" style="color:#fbbf24">--</span></div>
  
  
  <button onclick="sendCmd('R:0')">HDDA</button>
  <button onclick="sendCmd('R:1')">Y-Sweep</button>
  <button onclick="sendCmd('R:2')">Plane SoA</button>
  <button onclick="sendCmd('R:3')">Plane AoS</button>
  <button onclick="sendCmd('R:4')">H-Sweep</button>
  <label id="sweepWidthRow" hidden>Y-Sweep packet <select id="sweepWidth" onchange="sendCmd('W:'+this.value)"><option>4</option><option>8</option><option>16</option><option selected>32</option><option>64</option><option>128</option></select></label>
  <button style="height:28px" onclick="sendCmd('T')">T Stats</button>
</div>


<div class="rc-workspace">
<section id="remoteConsole" hidden aria-label="ESP device console">
  <div style="display:flex;justify-content:space-between;align-items:center;gap:6px;margin-bottom:8px;flex-wrap:wrap"><div><strong>ESP Console</strong> <small id="remoteConsoleStatus" style="color:#94a3b8;margin-left:4px">WebSocket</small></div><div class="rc-flt" role="group" aria-label="Console source filter"><button type="button" data-rc-flt="all" aria-pressed="true">All</button><button type="button" data-rc-flt="ws" aria-pressed="false">WS</button><button type="button" data-rc-flt="serial" aria-pressed="false">Serial</button></div></div>
  <pre id="remoteLog" aria-live="polite"></pre><div id="remoteSuggestions" class="remote-tools"></div>
  <form id="remoteCommandForm" class="remote-tools"><label class="remote-command-field" for="remoteCommand"><span class="remote-command-prefix">/</span><input id="remoteCommand" maxlength="95" autocomplete="off" spellcheck="false" placeholder="Enter command…"><span class="remote-enter-mark">↵</span></label><button id="remoteTimestamp" type="button" aria-pressed="true" title="Timestamps"><svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="8.5"/><path d="M12 7v5l3 1.8"/></svg><small>Timestamp</small></button><button id="remoteAutoscroll" type="button" aria-pressed="true" title="Autoscroll"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3v12m-4-4 4 4 4-4M5 19h14"/></svg><small>Autoscroll</small></button><button id="remoteClear" type="button" title="Clear"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 7h16M9 7V4h6v3m3 0-1 13H7L6 7m4 3v6m4-6v6"/></svg><small>Clear</small></button></form>
  <div id="remoteConsoleSplitter" role="separator" aria-orientation="vertical" aria-label="Resize console width" aria-valuemin="280" aria-valuemax="720" aria-valuenow="360" tabindex="0" title="Drag to resize console"></div>
</section>
<main>
  <div id="rcLookPad" class="look-pad">Click for Pointer Lock Look (or Touch Drag)</div>

  <div id="touchControls">
    <div id="joystick" aria-label="Move joystick"><div id="joyBase"><div id="stick"></div></div></div>
    <div class="touchSides">
      <button id="touchMenu" type="button">Menu</button>
      <button id="touchMine" type="button">Mine</button>
      <button id="touchPlace" type="button">Place</button>
      <button id="touchJump" type="button">Jump</button>
      <button id="touchSprint" type="button">Sprint</button>
    </div>
  </div>
  <div class="look-arrows" aria-label="Camera yaw/pitch">
    <button type="button" data-rc-bit="64">← Yaw</button>
    <button type="button" data-rc-bit="256">↑ Pitch</button>
    <button type="button" data-rc-bit="512">↓ Pitch</button>
    <button type="button" data-rc-bit="128">→ Yaw</button>
  </div>
  <div class="hotbar">
    <button id="b1" class="active" onclick="selBlk(1)">1:Cobble</button>
    <button id="b2" onclick="selBlk(2)">2:Plank</button>
    <button id="b3" onclick="selBlk(3)">3:Grass</button>
    <button id="b4" onclick="selBlk(4)">4:Glass</button>
    <button id="b5" onclick="selBlk(5)">5:Cactus</button>
  </div>
</main>
</div>

<script>
const badge = document.getElementById('wsBadge');
const rcLookPad = document.getElementById('rcLookPad');
let ws, kbKeys = 0, joyKeys = 0, touchBtnKeys = 0, remoteKeyMask = 0, pingT = 0, rtt = 0, reconnectTimer = null;
let serialPort = null, serialWriter = null, serialReader = null, serialOn = false, serialQ = Promise.resolve();
const serialEnc = new TextEncoder();
let lookId = null, lookX = 0, lookY = 0;

function sendSerialRaw(s) { if (!serialWriter) return; const b = serialEnc.encode(s); serialQ = serialQ.then(() => serialWriter ? serialWriter.write(b) : void 0).catch(() => {}); }
function sendCmd(s) { if (ws && ws.readyState === 1) ws.send(s); else if (serialWriter) sendSerialRaw('$' + s + '\n'); }
function updateConsoleStatus() {
  const wsUp = ws && ws.readyState === 1, serUp = !!serialWriter;
  const st = document.getElementById('remoteConsoleStatus');
  if (st) st.textContent = wsUp && serUp ? 'WS + Serial' : serUp ? 'Web Serial' : 'WebSocket';
  if (serUp && !wsUp) { badge.className = 'badge ok'; badge.textContent = 'SERIAL 115200'; }
}
async function disconnectSerial() {
  serialOn = false;
  if (serialWriter) { try { await serialWriter.write(serialEnc.encode('$K:0\n')); } catch (_) {} try { serialWriter.releaseLock(); } catch (_) {} serialWriter = null; }
  if (serialReader) { try { await serialReader.cancel(); } catch (_) {} try { serialReader.releaseLock(); } catch (_) {} serialReader = null; }
  if (serialPort) { try { await serialPort.close(); } catch (_) {} serialPort = null; }
  const sb = document.getElementById('serialBtn'); if (sb) { sb.textContent = 'USB Serial'; sb.classList.remove('active'); }
  updateConsoleStatus();
}
async function connectSerial() {
  if (!('serial' in navigator)) { setRemoteConsoleOpen(true); remoteLog('Web Serial requires Chrome/Edge over HTTPS or localhost', 'ERROR'); return; }
  try {
    serialPort = await navigator.serial.requestPort();
    await serialPort.open({ baudRate: 115200 });
    serialWriter = serialPort.writable.getWriter();
    const sb = document.getElementById('serialBtn'); if (sb) { sb.textContent = 'Serial ON'; sb.classList.add('active'); }
    updateConsoleStatus();
    remoteLog('Serial connected (115200 baud)', 'SYSTEM');
    serialOn = true;
    const dec = new TextDecoder(); let buf = '';
    serialReader = serialPort.readable.getReader();
    while (serialOn) {
      const { value, done } = await serialReader.read();
      if (done) break;
      if (!value) continue;
      buf += dec.decode(value, { stream: true });
      let i; while ((i = buf.indexOf('\n')) >= 0) {
        const ln = buf.slice(0, i).replace(/\r$/, ''); buf = buf.slice(i + 1);
        if (ln) remoteLog(ln, /error|fail|crash/i.test(ln) ? 'ERROR' : /warn/i.test(ln) ? 'WARN' : 'SERIAL', 'serial');
      }
    }
  } catch (err) { remoteLog('Serial: ' + err.message, 'ERROR'); } finally { if (serialOn) await disconnectSerial(); }
}
document.getElementById('serialBtn').onclick = () => serialPort ? disconnectSerial() : connectSerial();
const remoteLogs=[];let remoteShowTime=true,remoteAutoScroll=true,remoteFilter='all';const remoteHistory=[];let remoteHistoryIndex=0;
function remoteLog(line,level='INFO',src='sys'){remoteLogs.push({t:new Date().toLocaleTimeString(),line:String(line),level,src});if(remoteLogs.length>400)remoteLogs.shift();remoteRenderLog();}
function remoteRenderLog(){const o=document.getElementById('remoteLog'),bottom=o.scrollHeight-o.scrollTop-o.clientHeight<24;o.textContent=remoteLogs.filter(x=>remoteFilter==='all'||x.src==='sys'||x.src===remoteFilter).map(x=>(remoteShowTime?'['+x.t+'] ':'')+'['+x.level+'] '+x.line).join('\n');if(remoteAutoScroll&&bottom)o.scrollTop=o.scrollHeight;}
document.querySelectorAll('[data-rc-flt]').forEach(b=>b.onclick=()=>{remoteFilter=b.dataset.rcFlt;document.querySelectorAll('[data-rc-flt]').forEach(x=>x.setAttribute('aria-pressed',String(x===b)));remoteRenderLog();});
const remoteConsole=document.getElementById('remoteConsole');
const remoteConsoleToggle=document.getElementById('remoteConsoleToggle');
const remoteConsoleSplitter=document.getElementById('remoteConsoleSplitter');
let remoteConsoleWidth=360,remoteConsoleResize=false;
function remoteConsoleMaxWidth(){return Math.max(280,Math.min(720,window.innerWidth-20));}
function setRemoteConsoleWidth(width){remoteConsoleWidth=Math.max(280,Math.min(remoteConsoleMaxWidth(),Math.round(width)));remoteConsole.style.setProperty('--remote-console-width',remoteConsoleWidth+'px');remoteConsoleSplitter.setAttribute('aria-valuenow',String(remoteConsoleWidth));}
function setRemoteConsoleOpen(open){remoteConsole.hidden=!open;remoteConsoleToggle.textContent=open?'▤ Hide console':'▤ Console';remoteConsoleToggle.setAttribute('aria-expanded',String(open));}
remoteConsoleToggle.onclick=()=>setRemoteConsoleOpen(remoteConsole.hidden);
remoteConsoleSplitter.addEventListener('pointerdown',e=>{remoteConsoleResize=true;remoteConsoleSplitter.classList.add('dragging');remoteConsoleSplitter.setPointerCapture(e.pointerId);e.preventDefault();});
remoteConsoleSplitter.addEventListener('pointermove',e=>{if(remoteConsoleResize)setRemoteConsoleWidth(e.clientX-remoteConsole.getBoundingClientRect().left);});
function endRemoteConsoleResize(){remoteConsoleResize=false;remoteConsoleSplitter.classList.remove('dragging');}
remoteConsoleSplitter.addEventListener('pointerup',endRemoteConsoleResize);
remoteConsoleSplitter.addEventListener('pointercancel',endRemoteConsoleResize);
remoteConsoleSplitter.addEventListener('keydown',e=>{if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();setRemoteConsoleWidth(remoteConsoleWidth+(e.key==='ArrowRight'?16:-16));}});
window.addEventListener('resize',()=>setRemoteConsoleWidth(remoteConsoleWidth));
document.getElementById('remoteCommand').addEventListener('input',e=>{if(ws&&ws.readyState===1)sendCmd('H:'+e.target.value.trim().replace(/^\/+/,''));});
document.getElementById('remoteCommand').addEventListener('keydown',e=>{if(e.key==='Tab'){const b=document.getElementById('remoteSuggestions').querySelector('button');if(b){e.preventDefault();b.click();}}else if(e.key==='ArrowUp'){e.preventDefault();remoteHistoryIndex=Math.max(0,remoteHistoryIndex-1);e.currentTarget.value=remoteHistory[remoteHistoryIndex]||'';}else if(e.key==='ArrowDown'){e.preventDefault();remoteHistoryIndex=Math.min(remoteHistory.length,remoteHistoryIndex+1);e.currentTarget.value=remoteHistory[remoteHistoryIndex]||'';}});
document.getElementById('remoteCommandForm').onsubmit=e=>{e.preventDefault();const i=document.getElementById('remoteCommand'),v=i.value.trim();if(!v)return;remoteHistory.push(v);if(remoteHistory.length>80)remoteHistory.shift();remoteHistoryIndex=remoteHistory.length;const wsUp=ws&&ws.readyState===1;if(wsUp){if(!v.startsWith('/')||v.length>95){remoteLog('WS commands must start with / and be at most 95 characters','ERROR');return;}ws.send('C:'+v);}else if(serialWriter){sendSerialRaw(v+'\n');}else{remoteLog('ESP is disconnected (connect WS or USB Serial)','ERROR');return;}remoteLog('> '+v,'CMD');i.value='';};
document.getElementById('remoteTimestamp').onclick=()=>{remoteShowTime=!remoteShowTime;document.getElementById('remoteTimestamp').setAttribute('aria-pressed',String(remoteShowTime));remoteRenderLog();};
document.getElementById('remoteAutoscroll').onclick=()=>{remoteAutoScroll=!remoteAutoScroll;document.getElementById('remoteAutoscroll').setAttribute('aria-pressed',String(remoteAutoScroll));remoteRenderLog();};
document.getElementById('remoteClear').onclick=()=>{remoteLogs.length=0;remoteRenderLog();};
function pushKeys() { const m = kbKeys | joyKeys | touchBtnKeys; if (m !== remoteKeyMask) { remoteKeyMask = m; sendCmd('K:' + remoteKeyMask); } }
function sendRemoteKeyMask() { remoteKeyMask = kbKeys | joyKeys | touchBtnKeys; sendCmd('K:' + remoteKeyMask); }

function selBlk(n) {
  [1, 2, 3, 4, 5].forEach(i => document.getElementById('b' + i).classList.toggle('active', i === n));
  sendCmd('B:' + n);
}

function connectWS() {
  if (reconnectTimer) { clearTimeout(reconnectTimer); reconnectTimer = null; }
  const host = location.hostname || '192.168.4.1';
  if (ws && (ws.readyState === WebSocket.OPEN || ws.readyState === WebSocket.CONNECTING)) {
    try { ws.close(); } catch (_) {}
  }
  ws = new WebSocket('ws://' + host + '/ws');
  ws.onopen = () => {
    badge.className = 'badge ok';
    badge.textContent = serialWriter ? ('WS + SERIAL (' + host + ')') : ('CONNECTED (' + host + ')');
    updateConsoleStatus();
  };
  ws.onclose = () => {
    if (serialWriter) { badge.className = 'badge ok'; badge.textContent = 'SERIAL 115200'; }
    else { badge.className = 'badge wait'; badge.textContent = 'RECONNECTING...'; }
    updateConsoleStatus();
    reconnectTimer = setTimeout(connectWS, 1500);
  };
  ws.onerror = () => {
    badge.className = 'badge wait';
    badge.textContent = 'WS ERROR';
  };
  ws.onmessage = (e) => {
    const msg = e.data;
    if (msg.startsWith('H|')) { const box=document.getElementById('remoteSuggestions');if(box){box.textContent='';for(const item of msg.slice(2).split('|').filter(Boolean)){const b=document.createElement('button');b.type='button';b.textContent='/'+item;b.onclick=()=>{const i=document.getElementById('remoteCommand');i.value='/'+item+' ';i.focus();};box.append(b);}}return; }
    if (msg.startsWith('O|')) { const line=msg.slice(2);remoteLog(line,/error|fail|blocked/i.test(line)?'ERROR':/warn/i.test(line)?'WARN':'WS','ws');return; }
    if (msg.startsWith('P')) { rtt = Math.round(performance.now() - pingT); return; }
    if (msg.startsWith('C|')) {
      if (msg.startsWith('C|error|')) remoteLog(msg.slice(8),'ERROR');
      else { badge.title = 'Command queued for engine loop'; remoteLog(msg.slice(2),'SYSTEM'); }
      return;
    }
    if (!msg.startsWith('S|')) return;
    const p = msg.split('|');
    document.getElementById('stFps').textContent = p[1] + ' (' + rtt + 'ms)';
    document.getElementById('stPool').textContent = p[2] + '/' + p[3];
    document.getElementById('stHeap').textContent = p[4] + 'KB';
    document.getElementById('stPos').textContent = p[5] + ',' + p[6] + ',' + p[7];
    document.getElementById('stHit').textContent = (p[10] || 'SKY') + ' @ ' + (p[11] || '--');
    document.getElementById('stRenderer').textContent = ['HDDA','Y-Sweep','Plane SoA','Plane AoS','H-Sweep'][Number(p[12])] || '--';
    document.getElementById('sweepWidthRow').hidden = p[12] !== '1';
    if (p[12] === '1' && p[22] && document.activeElement !== document.getElementById('sweepWidth')) document.getElementById('sweepWidth').value = p[22];
    document.getElementById('stAdaptive').textContent = p[13] || '--';
  };
}
connectWS();

setInterval(() => {
  if (ws && ws.readyState === 1) { pingT = performance.now(); ws.send('P'); }
}, 2000);
setInterval(() => {
  if ((!ws || ws.readyState !== 1) && serialWriter && remoteKeyMask !== 0) sendSerialRaw('$K:' + remoteKeyMask + '\n');
}, 450);

const KEY_BITS = {
  KeyW:1, KeyS:2, KeyA:4, KeyD:8, Space:16, Enter:16, ShiftLeft:32, ShiftRight:32,
  ArrowLeft:64, ArrowRight:128, ArrowUp:256, ArrowDown:512
};

window.addEventListener('keydown', (e) => {
  if (e.repeat || /INPUT|TEXTAREA|SELECT/.test(e.target.tagName)) return;
  if (e.ctrlKey || e.altKey || e.metaKey) return;
  if (e.code === 'Slash') {
    e.preventDefault();
    kbKeys = 0; touchBtnKeys = 0; resetJoy(); pushKeys();
    setRemoteConsoleOpen(true);document.exitPointerLock?.();document.getElementById('remoteCommand').focus();
    return;
  }
  if (e.code === 'KeyB') { e.preventDefault(); sendCmd('R:2'); return; }
  if (e.code === 'KeyT') { e.preventDefault(); sendCmd('T'); return; }
  if (e.code === 'KeyM') { sendCmd('A:MENU'); return; }
  if (e.code === 'KeyE') { sendCmd('A:M'); return; }
  if (e.code === 'KeyQ') { sendCmd('A:P'); return; }
  if (e.code === 'Digit1') { selBlk(1); return; }
  if (e.code === 'Digit2') { selBlk(2); return; }
  if (e.code === 'Digit3') { selBlk(3); return; }
  if (e.code === 'Digit4') { selBlk(4); return; }
  if (e.code === 'Digit5') { selBlk(5); return; }
  const bit = KEY_BITS[e.code];
  if (bit) { e.preventDefault(); kbKeys |= bit; pushKeys(); }
});

window.addEventListener('keyup', (e) => { const bit = KEY_BITS[e.code]; if (bit) { kbKeys &= ~bit; pushKeys(); } });

const joyEl=document.getElementById('joystick'),joyBase=document.getElementById('joyBase'),stickEl=document.getElementById('stick');
let joyId=null,joyX=0,joyY=0;
function resetJoy(){joyId=null;joyKeys=0;pushKeys();joyBase.style.left=joyBase.style.top='50%';stickEl.style.transform='translate(-50%,-50%)';}
function joystickMove(e){const r=36;let x=(e.clientX-joyX)/r,y=(e.clientY-joyY)/r;const l=Math.max(1,Math.hypot(x,y));x/=l;y/=l;stickEl.style.transform=`translate(calc(-50% + ${x*r}px),calc(-50% + ${y*r}px))`;let m=0;if(-y>.28)m|=1;if(y>.28)m|=2;if(-x>.28)m|=4;if(x>.28)m|=8;if(m!==joyKeys){joyKeys=m;pushKeys();}}
joyEl.onpointerdown=e=>{if(joyId!==null)return;e.preventDefault();joyId=e.pointerId;joyX=e.clientX;joyY=e.clientY;const r=joyEl.getBoundingClientRect();joyBase.style.left=(joyX-r.left)+'px';joyBase.style.top=(joyY-r.top)+'px';joyEl.setPointerCapture(joyId);joystickMove(e);};
joyEl.onpointermove=e=>{if(e.pointerId===joyId)joystickMove(e);};
joyEl.onpointerup=joyEl.onpointercancel=joyEl.onlostpointercapture=e=>{if(e.pointerId===joyId)resetJoy();};
function bindHold(el,bit){let pid=null;const end=e=>{if(e.pointerId!==pid)return;pid=null;touchBtnKeys&=~bit;el.classList.remove('pressed','active');pushKeys();};el.onpointerdown=e=>{e.preventDefault();pid=e.pointerId;el.setPointerCapture(pid);touchBtnKeys|=bit;el.classList.add('pressed','active');pushKeys();};el.onpointerup=el.onpointercancel=el.onlostpointercapture=end;}
bindHold(document.getElementById('touchJump'),16);bindHold(document.getElementById('touchSprint'),32);
document.querySelectorAll('button[data-rc-bit]').forEach(btn=>bindHold(btn,Number(btn.dataset.rcBit)));
function bindTap(id,fn){const el=document.getElementById(id);el.onpointerdown=e=>{e.preventDefault();el.classList.add('pressed');fn();};el.onpointerup=el.onpointercancel=el.onpointerleave=()=>el.classList.remove('pressed');}
bindTap('touchMenu',()=>sendCmd('A:MENU'));bindTap('touchMine',()=>sendCmd('A:M'));bindTap('touchPlace',()=>sendCmd('A:P'));
window.addEventListener('blur',()=>{kbKeys=0;touchBtnKeys=0;resetJoy();lookId=null;pushKeys();});

rcLookPad.addEventListener('pointerdown',(e)=>{
  if(e.pointerType==='touch'){if(lookId===null){e.preventDefault();lookId=e.pointerId;lookX=e.clientX;lookY=e.clientY;rcLookPad.setPointerCapture(lookId);}return;}
  if(document.pointerLockElement===rcLookPad){sendCmd(e.button===2?'A:P':'A:M');return;}
  if(rcLookPad.requestPointerLock){try{rcLookPad.requestPointerLock();}catch(_){}}
  if(e.button===0){lookId=e.pointerId;lookX=e.clientX;lookY=e.clientY;rcLookPad.setPointerCapture(lookId);}
  else if(e.button===2)sendCmd('A:P');
});
rcLookPad.addEventListener('contextmenu',(e)=>e.preventDefault());
document.addEventListener('pointerlockchange',()=>{
  const locked=document.pointerLockElement===rcLookPad;
  rcLookPad.classList.toggle('locked',locked);
  rcLookPad.textContent=locked?'Pointer Locked! L-Click:Mine R-Click:Place ESC:Unlock':'Click for Pointer Lock Look (or Touch Drag)';
});
rcLookPad.addEventListener('pointermove',(e)=>{
  if(document.pointerLockElement===rcLookPad){const dx=Math.round(e.movementX*3.2),dy=Math.round(-e.movementY*2.8);if(dx||dy)sendCmd(`L:${dx},${dy}`);}
  else if(e.pointerId===lookId){const dx=Math.round((e.clientX-lookX)*3.6),dy=Math.round(-(e.clientY-lookY)*3.2);lookX=e.clientX;lookY=e.clientY;if(dx||dy)sendCmd(`L:${dx},${dy}`);}
});
for(const ev of ['pointerup','pointercancel','lostpointercapture'])rcLookPad.addEventListener(ev,(e)=>{if(e.pointerId===lookId)lookId=null;});
</script>
</body>
</html>
)rawliteral";

static const char BENCH_HTML[] PROGMEM = R"BENCH(<!doctype html><html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Minespclone benchmark</title><style>body{background:#0f172a;color:#e2e8f0;font:15px system-ui;max-width:960px;margin:auto;padding:16px}a{color:#93c5fd}button,input,textarea{font:inherit;margin:4px;padding:6px}textarea{box-sizing:border-box}pre{white-space:pre-wrap}</style><h1>Benchmark / profiling</h1><nav><a href="/">Remote</a> · <a href="/admin">Admin</a></nav><p id="wsBadge">Connecting…</p><pre id="storageStats"></pre><section style="padding:12px;border-bottom:1px solid #334155">
  <strong>V59i benchmark</strong> — camera frozen during each preset<br>
  <small>TRAVERSAL_PROFILE=1 adds instrumented totals to Plane results; use 0 for clean FPS. FAST_SWEEP_RECIPROCAL: 2=division-free Newton, 1=V47 exact 32-bit, 0=original 64-bit. PLANE_FAST_AXIS: 1=horizontal-first, 0=original.</small><br>
  <div style="margin:8px 0">
    <button onclick="cameraCmd('get')">Save camera</button>
    <button onclick="restoreCamera()">Restore camera</button>
    <button onclick="cameraCmd('resume')">Resume movement</button><br>
    <textarea id="cameraToken" rows="2" style="width:98%" placeholder="Saved camera token (copy/export or paste/import)"></textarea><br>
    <span id="cameraStatus">Save or restore freezes movement until Resume.</span>
  </div>
  <label>Seconds per preset <input id="benchSec" type="number" min="1" max="60" value="3" style="width:65px"></label>
  <button onclick="benchSelect(true)">All</button> <button onclick="benchSelect(false)">None</button>
  <div id="benchPresets" style="display:flex;flex-wrap:wrap;gap:8px;margin:8px 0"></div>
  <button onclick="runBench()">Run selected</button> <button onclick="stopBench()">Stop</button>
  <button onclick="copyBench()">Copy results</button>
  <span id="benchStatus"></span><br>
  <textarea id="benchLog" readonly rows="8" style="width:98%;background:#0f172a;color:#f8fafc"></textarea>
</section><script>let ws,remoteKeyMask=0;const badge=document.getElementById('wsBadge');function sendCmd(s){if(ws&&ws.readyState===1)ws.send(s)}
const presets=[];
function addPreset(name,mode,width=16,checked=true) {
  const i=presets.length; presets.push({name, args:[mode,width]});
  const label=document.createElement('label'), box=document.createElement('input');
  box.type='checkbox'; box.checked=checked; box.id='bp'+i;
  label.append(box,document.createTextNode(name)); document.getElementById('benchPresets').append(label);
}
addPreset('HDDA', 0);
for (const w of [4,8,16,32,64,128]) addPreset('Y-Sweep '+w, 1, w);
addPreset('Plane SoA', 2);
addPreset('Plane AoS', 3);
addPreset('H-Sweep', 4);
let benchQueue=[], benchCurrent=null, benchSeq=0, benchTimer=null, benchRunning=false, benchMs=3000;
const log=document.getElementById('benchLog'), benchStatus=document.getElementById('benchStatus');
const cameraToken=document.getElementById('cameraToken'), cameraStatus=document.getElementById('cameraStatus');
try { cameraToken.value=localStorage.getItem('minespclone.camera.v1')||''; } catch(e) {}
function cameraCmd(cmd){
  if(benchRunning || !ws || ws.readyState!==1) return;
  remoteKeyMask=0; sendCmd('K:0'); if(document.pointerLockElement)document.exitPointerLock();
  sendCmd('U:'+cmd);
}
function restoreCamera(){
  const token=cameraToken.value.trim();
  if(!/^[0-9a-fA-F,\-]+$/.test(token)||token.length>160){cameraStatus.textContent='Invalid camera token';return;}
  cameraCmd('set:'+token);
}
function cameraResult(msg){
  const p=msg.split('|');
  if(p[1]==='saved') {
    cameraToken.value=p[2];
    try {localStorage.setItem('minespclone.camera.v1',p[2]);} catch(e) {cameraStatus.textContent='Saved; copy token manually (browser storage unavailable).';return;}
    cameraStatus.textContent='Camera saved and frozen. Run benchmark or Resume.';
  } else cameraStatus.textContent=p.slice(2).join('|');
}
function benchSelect(v){presets.forEach((_,i)=>document.getElementById('bp'+i).checked=v);}
function nextBench(){
  clearTimeout(benchTimer);
  if(!benchRunning)return;
  if(!benchQueue.length){benchRunning=false;sendCmd('J:stop');benchStatus.textContent='Done';return;}
  benchCurrent=benchQueue.shift(); const id=++benchSeq;
  benchStatus.textContent='Running '+benchCurrent.name;
  sendCmd('J:'+ [id,...benchCurrent.args,benchMs].join(','));
  benchTimer=setTimeout(()=>{log.value+=benchCurrent.name+' | timeout\n';stopBench();},benchMs+15000);
}
function runBench(){
  if(benchRunning || !ws || ws.readyState!==1)return;
  benchQueue=presets.filter((_,i)=>document.getElementById('bp'+i).checked);
  if(!benchQueue.length)return;
  benchMs=Math.round(Math.max(1,Math.min(60,Number(document.getElementById('benchSec').value)||3))*1000);
  remoteKeyMask=0;sendCmd('K:0'); if(document.pointerLockElement)document.exitPointerLock();
  log.value='Preset | FPS (passes/s) | Render ms/pass | Frames | Elapsed ms | Heap B\n';
  benchRunning=true;nextBench();
}
function stopBench(){clearTimeout(benchTimer);benchRunning=false;benchQueue=[];sendCmd('J:stop');benchStatus.textContent='Stopped';}
async function copyBench(){log.focus();log.select();try{await navigator.clipboard.writeText(log.value);}catch(e){document.execCommand('copy');}}
function benchResult(msg){
  const p=msg.split('|'); if(!benchRunning||Number(p[1])!==benchSeq)return;
  log.value+=benchCurrent.name+' | '+p.slice(2).join(' | ')+'\n'; nextBench();
}
function connectWS(){ws=new WebSocket('ws://'+location.host+'/ws');ws.onopen=()=>badge.textContent='Connected';ws.onclose=()=>{if(benchRunning)stopBench();badge.textContent='Disconnected; reconnecting';setTimeout(connectWS,1500)};ws.onmessage=e=>{const msg=e.data;if(msg.startsWith('U|'))cameraResult(msg);else if(msg.startsWith('J|'))benchResult(msg);else if(msg.startsWith('S|')){const p=msg.split('|');document.getElementById('storageStats').textContent=`FPS: ${p[1]} | Pool: ${p[2]}/${p[3]} | Heap: ${p[4]} KB\n`+(p.length>=30?`Index hits/misses: ${p[23]}/${p[24]} | Absent hits: ${p[25]} | Records: ${p[26]}\nLookup avg/max: ${p[27]}/${p[28]} us | Cache: ${p[29]} B`:'');}}}connectWS();window.addEventListener('pagehide',()=>{if(benchRunning)sendCmd('J:stop')});</script></html>)BENCH";

static void applyWifiConfig() {
  platformHeapTrace("wifi: before disconnect");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_DISCONNECT);
  WiFi.disconnect(false);
  platformHeapTrace("wifi: after disconnect");
#if defined(ESP32)
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_SLEEP_MODE);
  WiFi.setSleep(false);
#else
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_SLEEP_MODE);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#endif
  platformHeapTrace("wifi: after sleep config");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_PERSISTENCE);
  WiFi.persistent(false);
  platformHeapTrace("wifi: after persistence");

  bool want_sta = (cfg.wifi_mode == 0 || cfg.wifi_mode == 2) && (cfg.sta_ssid[0] != '\0');
  bool want_ap  = (cfg.wifi_mode == 0 || cfg.wifi_mode == 1);

  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_MODE);
  if (want_sta && want_ap) WiFi.mode(WIFI_AP_STA);
  else if (want_sta) WiFi.mode(WIFI_STA);
  else { WiFi.mode(WIFI_AP); want_ap = true; }
  platformHeapTrace("wifi: after mode");

  if (want_ap) {
    MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_SOFTAP);
    WiFi.softAP(AP_SSID, AP_PASS);
    platformHeapTrace("wifi: after softAP");
    MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_AP_IP);
    IPAddress ap_ip = WiFi.softAPIP();
    platformSnprintf(ws_ctrl.ap_ip_str, sizeof(ws_ctrl.ap_ip_str), "%u.%u.%u.%u",
             ap_ip[0], ap_ip[1], ap_ip[2], ap_ip[3]);
  } else {
    textCopy(ws_ctrl.ap_ip_str, sizeof(ws_ctrl.ap_ip_str), "Disabled");
  }

  ws_ctrl.sta_connected  = false;
  ws_ctrl.sta_connecting = want_sta;
  ws_ctrl.sta_failed     = false;
  ws_ctrl.sta_start_ms   = millis();
  platformSnprintf(ws_ctrl.sta_ip_str, sizeof(ws_ctrl.sta_ip_str), "%s",
           want_sta ? "Connecting..." : (cfg.sta_ssid[0] ? "Disabled" : "Not Set"));

  if (want_sta) {
    platformLog("[WIFI] Connecting...\n");
    MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_STA_BEGIN);
    WiFi.begin(cfg.sta_ssid, cfg.sta_pass);
    platformHeapTrace("wifi: after STA begin");
  } else if (want_ap) {
    platformLog("[WIFI] STA disabled | AP ready\n");
  } else {
    platformLog("[WIFI] STA not configured\n");
  }
  netPortalApply();   // DNS follows the AP; mDNS once
  menu_dirty = true;
  menu_sync_req = true;
  platformHeapTrace("wifi: config complete");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_CONFIG_DONE);
}

static void pollWifiStatusAsync() {
  if (!ws_ctrl.sta_connecting && !ws_ctrl.sta_connected && !ws_ctrl.sta_failed) return;

  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) {
    if (!ws_ctrl.sta_connected) {
      ws_ctrl.sta_connected  = true;
      ws_ctrl.sta_connecting = false;
      ws_ctrl.sta_failed     = false;
      IPAddress sta_ip = WiFi.localIP();
      platformSnprintf(ws_ctrl.sta_ip_str, sizeof(ws_ctrl.sta_ip_str), "%u.%u.%u.%u",
               sta_ip[0], sta_ip[1], sta_ip[2], sta_ip[3]);
      platformLog("[WIFI] Connected | STA: %s\n", ws_ctrl.sta_ip_str);
      if (g_wifi_session.candidate_pending) {
        platformSnprintf(cfg.sta_ssid, sizeof(cfg.sta_ssid), "%s", g_wifi_session.candidate_ssid);
        platformSnprintf(cfg.sta_pass, sizeof(cfg.sta_pass), "%s", g_wifi_session.password_input);
        if (cfg.wifi_mode == 1) cfg.wifi_mode = 0; // STA requires AP+STA, retain local AP access.
        saveConfig();
        g_wifi_session.password_input[0] = '\0';
        g_wifi_session.candidate_pending = false;
        g_wifi_session.manager_connect_state = 2;
        g_wifi_session.ui_page = 3;
        platformLog("[WIFI] Credentials saved after successful connection\n");
      }
      menu_dirty = true;
      menu_sync_req = true;
    }
  } else if(ws_ctrl.sta_connected){
    ws_ctrl.sta_connected=false;ws_ctrl.sta_connecting=true;ws_ctrl.sta_start_ms=millis();
    platformSnprintf(ws_ctrl.sta_ip_str, sizeof(ws_ctrl.sta_ip_str), "Reconnecting...");
    platformLog("[WIFI] Disconnected | retrying\n");
    menu_dirty = true;
    menu_sync_req = true;
  } else if (ws_ctrl.sta_connecting && (millis() - ws_ctrl.sta_start_ms) > 8000) {
    ws_ctrl.sta_connecting = false;
    ws_ctrl.sta_connected  = false;
    ws_ctrl.sta_failed     = true;
    platformSnprintf(ws_ctrl.sta_ip_str, sizeof(ws_ctrl.sta_ip_str), "Failed/Timeout");
    platformLog("[WIFI] Connection failed | timeout\n");
    if (cfg.wifi_mode == 2) {
      WiFi.mode(WIFI_AP_STA);
      WiFi.softAP(AP_SSID, AP_PASS);
      IPAddress ap_ip = WiFi.softAPIP();
      platformSnprintf(ws_ctrl.ap_ip_str, sizeof(ws_ctrl.ap_ip_str), "%u.%u.%u.%u",
               ap_ip[0], ap_ip[1], ap_ip[2], ap_ip[3]);
      platformLog("[WIFI] AP fallback | %s\n", ws_ctrl.ap_ip_str);
      netPortalApply();   // The AP is up again, so is its DNS
    }
    if (g_wifi_session.candidate_pending) {
      g_wifi_session.password_input[0] = '\0';
      g_wifi_session.candidate_pending = false;
      g_wifi_session.manager_connect_state = 3;
      g_wifi_session.ui_page = 3;
      platformLog("[WIFI] New credentials rejected; keeping previous saved settings\n");
      applyWifiConfig();
    }
    menu_dirty = true;
    menu_sync_req = true;
  }
}

// Admin HTTP callbacks only enqueue commands; flash and engine work run in loop().
// Web login: MINESPCLONE_HTTP_USER / MINESPCLONE_HTTP_PASS in net_names.h.
#if defined(ESP32)
static portMUX_TYPE adminMux=portMUX_INITIALIZER_UNLOCKED;
#define ADMIN_LOCK() portENTER_CRITICAL(&adminMux)
#define ADMIN_UNLOCK() portEXIT_CRITICAL(&adminMux)
#else
// ESP8266 AsyncTCP callbacks and loop run cooperatively; no yield in mailbox operations.
#define ADMIN_LOCK() do{}while(0)
#define ADMIN_UNLOCK() do{}while(0)
#endif
struct AdminCommand {uint8_t action,slot,mode,cache,pool,wifi,preset;uint32_t seed;char ssid[32],pass[32];};
// Mailbox between the HTTP callbacks (queueAdmin) and loop() (serviceAdmin); ADMIN_LOCK guards pending, busy, status.
struct AdminState {
  AdminCommand pending = {};
  bool busy = false;
  char status[256] = "Booting";
  const char* result = "Ready";
};
static AdminState g_admin;
static bool queueAdmin(const AdminCommand& c){ADMIN_LOCK();bool ok=!g_admin.busy&&!g_admin.pending.action;if(ok)g_admin.pending=c;ADMIN_UNLOCK();return ok;}
static void serviceAdmin(){
 MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_MAILBOX_TAKE);
 MinespcloneDiag::recordAdminHeapSnapshot(
     MinespcloneDiag::STAGE_ADMIN_MAILBOX_TAKE, true);
 AdminCommand c={};ADMIN_LOCK();if(g_admin.pending.action){c=g_admin.pending;g_admin.pending={};g_admin.busy=true;}ADMIN_UNLOCK();
 MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_MAILBOX_READY);
 if(c.action){
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_COMMAND_BEGIN);
  bool ok=false;bool idle=app_state!=STATE_PLAYING&&app_state!=STATE_SPLASH;
  if(c.action==1&&idle){
   MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_CMD_START_WORLD);
   cfg.world_slot=c.slot;cfg.play_mode=c.mode;applyWorldPreset(c.preset);worldSeed=c.seed;generatorVersion=newWorldGeneratorVersion();saveConfig();ok=startWorldFromMenu();
  }
  else if(c.action==2&&app_state==STATE_PLAYING&&!g_bench.active){
   MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_CMD_SAVE_WORLD);
   ok=saveFullWorldStateToFlash();
  }
  else if(c.action==3&&!g_bench.active){
   MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_CMD_STOP_WORLD);
   ok=stopWorldFromMenu();
  }
  else if(c.action==4&&idle){
   MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_CMD_ENGINE_CONFIG);
   if(viewRemotePoolAllowed(c.pool) && regionstore::resizeCache(c.cache)){viewSetRemotePool(c.pool);saveConfig();ok=true;}
  }
  else if(c.action==5&&idle){
   MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_CMD_WIFI_CONFIG);
   cfg.wifi_mode=c.wifi;memcpy(cfg.sta_ssid,c.ssid,sizeof(c.ssid));memcpy(cfg.sta_pass,c.pass,sizeof(c.pass));saveConfig();applyWifiConfig();ok=true;
  }
  else if(c.action==6&&!g_bench.active){
   MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_CMD_TOGGLE_WORLD);
   ok=app_state==STATE_PLAYING?stopWorldFromMenu():startWorldFromMenu();
  }
  g_admin.result=ok?"Completed":"Failed or unavailable in current state";menu_dirty=true;menu_sync_req=true;
  ADMIN_LOCK();g_admin.busy=false;ADMIN_UNLOCK();
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_COMMAND_DONE);
 }
 MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_STATUS_THROTTLE);
 static uint32_t lastStatus=0;if(!c.action&&millis()-lastStatus<250)return;lastStatus=millis();
 MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_STATUS_FORMAT);
 char buf[sizeof(g_admin.status)];platformSnprintf(buf,sizeof(buf),"%s\nState: %s | Slot: %u | Mode: %u\nSeed: %lu | Generator: %u\nPool preference: %u | Cache: %u (%u bytes)\nHeap: %u B | AP: %s | STA: %s",g_admin.result,app_state==STATE_PLAYING?"Running":app_state==STATE_SPLASH?"Booting":"Idle",cfg.world_slot,cfg.play_mode,(unsigned long)worldSeed,(unsigned)generatorVersion,viewRequestedPool(),regionstore::configuredCache(),regionstore::cacheBytes(),ESP.getFreeHeap(),ws_ctrl.ap_ip_str,ws_ctrl.sta_ip_str);
 MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_STATUS_PUBLISH);
 ADMIN_LOCK();memcpy(g_admin.status,buf,strlen(buf)+1);ADMIN_UNLOCK();
 MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_ADMIN_STATUS_DONE);
}
static const char ADMIN_HTML[] PROGMEM=R"ADMIN(<!doctype html><html><meta name="viewport" content="width=device-width,initial-scale=1"><title>Minespclone V59i Administration</title><style>body{background:#101827;color:#e2e8f0;font:16px system-ui;max-width:680px;margin:auto;padding:16px}section{border:1px solid #475569;border-radius:8px;padding:12px;margin:12px 0}label{display:block;margin:10px 0}input,select,button{font:inherit;padding:7px;margin:4px;max-width:95%}pre{white-space:pre-wrap}a{color:#93c5fd}</style><h1>Minespclone V59i</h1><a href="/">Remote controls</a> · <a href="/bench">Benchmark</a> · <a href="/files">Files</a><pre id="status">Loading...</pre><p id="result" role="status"></p><section><h2>World</h2><label>Slot <select id="slot"><option value="0">1</option><option value="1">2</option><option value="2">3</option></select></label><label>Mode <select id="mode"><option value="0">LCD local</option><option value="1">Server (stats only for now)</option><option value="2">Server + LCD (sync pending)</option></select></label><label>Terrain for new slots <select id="preset"><option value="0">Plains</option><option value="1">Hills</option><option value="2">Mountains</option><option value="3">Superflat</option><option value="4">Riverlands</option><option value="5">Desert</option><option value="6">Snowlands</option><option value="7">Ocean</option><option value="8">Mixed</option></select></label><label>New world seed <input id="seed" type="number" min="0" max="4294967295" value="0"></label><button onclick="el('seed').value=Math.floor(Math.random()*4294967296)">Random seed</button><button onclick="cmd('start',['slot','mode','preset','seed'])">Start / continue</button><button onclick="cmd('save',[])">Save</button><button onclick="cmd('stop',[])">Save &amp; stop</button></section><section><h2>Engine (world stopped)</h2><label>Pool slots (0 = Auto) <input id="pool" type="number" min="0" max="252" value="0"></label><label>Region cache (0 = no reuse, 1 scratch index) <input id="cache" type="number" min="0" max="16" value="2"></label><button onclick="cmd('engine',['pool','cache'])">Apply</button></section><section><h2>Wi-Fi (world stopped)</h2><label>Mode <select id="wifi"><option value="0">AP + STA</option><option value="1">AP</option><option value="2">STA (AP fallback)</option></select></label><label>Station SSID <input id="ssid" maxlength="31" autocomplete="off"></label><label>Station password <input id="pass" type="password" maxlength="31" autocomplete="new-password"></label><p>Existing credentials are never returned. Enter both values to replace them. Blank password means an open network. Changing Wi-Fi may disconnect this page.</p><button onclick="cmd('wifi',['wifi','ssid','pass'])">Apply network</button></section><script>const el=id=>document.getElementById(id);async function poll(){try{let r=await fetch('/admin/status',{cache:'no-store'});if(r.ok){const t=await r.text();el('status').textContent=t.includes('State:')&&!t.includes('<html')?t:'Invalid status response';}}catch(e){el('status').textContent='Disconnected; reconnect to ESP or its fallback AP.'}}async function cmd(action,fields){let b=new URLSearchParams({action});for(let f of fields)b.set(f,el(f).value);try{let r=await fetch('/admin/command',{method:'POST',headers:{'X-Minespclone-Admin':'1'},body:b});el('result').textContent=await r.text();if(action==='wifi'&&r.ok)el('pass').value='';}catch(e){el('result').textContent='Connection lost; check network and status.'}poll()}poll();setInterval(poll,1500);</script></html>)ADMIN";
static bool adminAuth(AsyncWebServerRequest* r){if(r->authenticate(MINESPCLONE_HTTP_USER,MINESPCLONE_HTTP_PASS))return true;r->requestAuthentication();return false;}
#include "device_files.h"  // /files read-only LittleFS browser (needs adminAuth)
static bool adminNumber(AsyncWebServerRequest* r,const char* key,unsigned max,uint8_t& out){if(!r->hasParam(key,true))return false;String v=r->getParam(key,true)->value();if(!v.length()||v.length()>3)return false;unsigned n=0;for(unsigned i=0;i<v.length();++i){if(v[i]<'0'||v[i]>'9')return false;n=n*10+v[i]-'0';}if(n>max)return false;out=n;return true;}
static bool adminSeed(AsyncWebServerRequest* r,uint32_t& out){
 if(!r->hasParam("seed",true))return false;String v=r->getParam("seed",true)->value();if(!v.length()||v.length()>10)return false;
 uint32_t n=0;for(unsigned i=0;i<v.length();++i){if(v[i]<'0'||v[i]>'9')return false;unsigned d=v[i]-'0';if(n>(0xffffffffu-d)/10u)return false;n=n*10+d;}out=n;return true;
}
static void adminRoutes(){
 MSC_ROUTE("/admin/status", HTTP_GET,[](AsyncWebServerRequest*r){if(!adminAuth(r))return;char b[sizeof(g_admin.status)];ADMIN_LOCK();memcpy(b,g_admin.status,sizeof(b));ADMIN_UNLOCK();auto* response=r->beginResponse(200,"text/plain",String(b));response->addHeader("Cache-Control","no-store");r->send(response);});
 MSC_ROUTE("/admin/command", HTTP_POST,[](AsyncWebServerRequest*r){
  if(!adminAuth(r))return;if(!r->hasHeader("X-Minespclone-Admin")||!r->hasParam("action",true)){r->send_P(400, "text/plain", platformFlashP("Invalid command"));return;}
  String a=r->getParam("action",true)->value();AdminCommand c={};bool ok=true;
  if(a=="start"){c.action=1;ok=adminNumber(r,"slot",2,c.slot)&&adminNumber(r,"mode",2,c.mode)&&adminNumber(r,"preset",8,c.preset)&&adminSeed(r,c.seed);}
  else if(a=="save")c.action=2;else if(a=="stop")c.action=3;
  else if(a=="engine"){c.action=4;ok=adminNumber(r,"cache",16,c.cache)&&adminNumber(r,"pool",MAX_MANUAL_POOL,c.pool)&&(c.pool==0||c.pool>=24);}
  else if(a=="wifi"){c.action=5;ok=adminNumber(r,"wifi",2,c.wifi)&&r->hasParam("ssid",true)&&r->hasParam("pass",true);if(ok){String ss=r->getParam("ssid",true)->value(),pw=r->getParam("pass",true)->value();ok=ss.length()<sizeof(c.ssid)&&pw.length()<sizeof(c.pass)&&(c.wifi==1||ss.length()>0);if(ok){memcpy(c.ssid,ss.c_str(),ss.length());memcpy(c.pass,pw.c_str(),pw.length());}}}
  else ok=false;
  if(!ok){r->send_P(400, "text/plain", platformFlashP("Invalid settings"));return;}if(!queueAdmin(c)){r->send_P(409, "text/plain", platformFlashP("Busy; retry later"));return;}r->send_P(202, "text/plain", platformFlashP("Queued; check status for completion"));
 });
 // Exact-path matching (route_table.h): registration order no longer matters.
 MSC_ROUTE("/admin", HTTP_GET,[](AsyncWebServerRequest*r){if(adminAuth(r))r->send_P(200,"text/html",ADMIN_HTML);});
}
// One handler for every plain route. canHandle() is const in the ESPAsyncWebServer 3.x series.
class MscRouter : public AsyncWebHandler {
public:
  bool canHandle(AsyncWebServerRequest* r) const override {
    return netPortalForeignHost(r) || msc_routes.find(r->url().c_str(), (uint16_t)r->method()) != nullptr;
  }
  void handleRequest(AsyncWebServerRequest* r) override {
    if (netPortalForeignHost(r)) { netPortalLanding(r); return; }   // Captive portal page
    MscRouteFn fn = msc_routes.find(r->url().c_str(), (uint16_t)r->method());
    if (fn) fn(r); else r->send(404);
  }
  bool isRequestHandlerTrivial() const override { return false; }   // like AsyncCallbackWebHandler with an onRequest
  // /files/api/upload streams its PX1 body through here, chunk by chunk, before handleRequest replies.
  void handleBody(AsyncWebServerRequest* r, uint8_t* data, size_t len, size_t index, size_t total) override {
    if (strcmp(r->url().c_str(), "/files/api/upload") == 0) filesUploadBody(r, data, len, index, total);
  }
};
static MscRouter msc_router;

static void onAsyncWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                           AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_DISCONNECT:
      ws_ctrl.client_count = (uint8_t)server->count();
      if (ws_ctrl.client_count == 0) { ws_ctrl.key_mask = 0; g_bench.cancel=true; }
      menu_dirty = true;
      break;

    case WS_EVT_CONNECT:
      ws_ctrl.client_count = (uint8_t)server->count();
      player.auto_demo = false;
      player.last_input_ms = millis();
      menu_dirty = true;
      break;

    case WS_EVT_DATA: {
      AwsFrameInfo *info = (AwsFrameInfo *)arg;
      if (!info->final || info->index != 0 || info->len != len || info->opcode != WS_TEXT || len == 0) return;
      player.auto_demo = false;
      player.last_input_ms = millis();

      char msg[192];
      size_t copy_len = (len < sizeof(msg) - 1) ? len : (sizeof(msg) - 1);
      memcpy(msg, data, copy_len);
      msg[copy_len] = '\0';

      if (g_bench.hold && msg[0]!='J' && !(msg[0]=='P' && !msg[1])) return;
      if (camera_hold && (msg[0]=='K'||msg[0]=='L'||(msg[0]=='A' && strcmp(msg,"A:MENU")!=0))) return;
      if (msg[0]=='U' && msg[1]==':') {
        if(len>=sizeof(msg)) return;
        if(strcmp(msg+2,"get")==0) camera_command=1;
        else if(strcmp(msg+2,"resume")==0) camera_command=3;
        else if(strncmp(msg+2,"set:",4)==0) {
          BenchCamera c={}; unsigned long x,y,z,yaw,pitch,seed; long ox,oz; char extra;
          if(sscanf(msg+6,"%lx,%lx,%lx,%lx,%lx,%ld,%ld,%u,%u,%u,%u,%u,%u,%lx,%u%c",
              &x,&y,&z,&yaw,&pitch,&ox,&oz,&c.slot,&c.h,&c.cols,&c.ground,&c.water,&c.preset,&seed,&c.generator,&extra)==15 && seed<=UINT32_MAX &&
              x<=UINT32_MAX && y<=UINT32_MAX && z<=UINT32_MAX && yaw<=UINT32_MAX && pitch<=UINT32_MAX &&
              ox>=-100000000L && ox<=100000000L && oz>=-100000000L && oz<=100000000L) {
            c.seed=seed;c.x=x;c.y=y;c.z=z;c.yaw=yaw;c.pitch=pitch;c.ox=ox;c.oz=oz;
            camera_request=c; camera_command=2;
          } else client->text(platformWsFlash("U|error|Invalid camera token"));
        }
        return;
      }
      if (msg[0] == 'P' && msg[1] == '\0') {
        client->text(platformWsFlash("P"));
      } else if (msg[0] == 'R' && msg[1] == ':' && deviceRendererAllowed(msg[2] - '0') && msg[3] == '\0') {
        requested_renderer = msg[2] - '0'; // apply only between frames
      } else if (msg[0]=='W' && msg[1]==':') {
        unsigned w=0; char extra;
        if (sscanf(msg+2,"%u%c",&w,&extra)==1 && validPlaneWidth(w)) requested_sweep_width=w;
      } else if (strcmp(msg,"J:stop")==0) {
        g_bench.cancel=true;
      } else if (msg[0]=='J' && msg[1]==':') {
        BenchRequest r={};
        if(sscanf(msg+2,"%u,%u,%u,%u",&r.id,&r.mode,&r.width,&r.ms)==4 && deviceRendererAllowed(r.mode) && deviceBenchWidthAllowed(r.mode,r.width) && r.ms>=1000 && r.ms<=60000) {
          g_bench.request=r; g_bench.requested=true;
        }
      } else if (msg[0] == 'T' && msg[1] == '\0') {
        requested_stats_toggle = !requested_stats_toggle;
      } else if (msg[0] == 'C' && msg[1] == ':' && msg[2] == '/') {
        if (len >= sizeof(msg)) return;
        const size_t command_len = strlen(msg + 2);
        if (command_len >= sizeof(ws_ctrl.command_line)) { client->text(platformWsFlash("C|error|Command too long")); }
        else if (ws_ctrl.command_pending) { client->text(platformWsFlash("C|error|Command queue busy")); }
        else { memcpy(ws_ctrl.command_line, msg + 2, command_len + 1); ws_ctrl.command_pending = true; client->text(platformWsFlash("C|queued")); }
      } else if (msg[0] == 'H' && msg[1] == ':') {
        const char *prefix=msg+2; char response[192]="H|"; size_t used=2; unsigned matches=0;
        while(*prefix=='/')++prefix;
        const bool helpMode=strncmp(prefix,"help ",5)==0;
        if(helpMode)prefix+=5;
        for(unsigned i=0;i<worldCommandPathCount;++i){
          const char *path=worldCommandPaths[i]; if(strcmp(path,"help")==0 && (*prefix||helpMode))continue;
          size_t j=0; while(prefix[j]&&path[j]&&prefix[j]==path[j])++j;
          if(prefix[j])continue;
          if(matches++ && used+1<sizeof(response))response[used++]='|';
          if(helpMode){const char *h="help ";while(*h&&used+1<sizeof(response))response[used++]=*h++;}
          while(*path&&used+1<sizeof(response))response[used++]=*path++;
        }
        response[used]=0; client->text(response);
      } else if (msg[0] == 'K' && msg[1] == ':') {
        ws_ctrl.key_mask = (uint16_t)atoi(msg + 2);
      } else if (msg[0] == 'L' && msg[1] == ':') {
        const char *comma = strchr(msg + 2, ',');
        if (comma) {
          ws_ctrl.pending_dyaw += atoi(msg + 2) * 0.001f;
          ws_ctrl.pending_dpitch += atoi(comma + 1) * 0.001f;
        }
      } else if (msg[0] == 'A' && msg[1] == ':') {
        if (strcmp(msg + 2, "MENU") == 0) {
          AdminCommand c={};c.action=6;queueAdmin(c);
        } else if (msg[2] == 'M') {
          ws_ctrl.mine_req = true;
        } else if (msg[2] == 'P') {
          ws_ctrl.place_req = true;
        }
      } else if (msg[0] == 'B' && msg[1] == ':') {
        int b = atoi(msg + 2);
        if (b == 1) player.selected_block = BLOCK_COBBLESTONE;
        else if (b == 2) player.selected_block = BLOCK_PLANKS;
        else if (b == 3) player.selected_block = BLOCK_GRASS;
        else if (b == 4) player.selected_block = BLOCK_GLASS;
        else if (b == 5) player.selected_block = BLOCK_CACTUS;
      }
      break;
    }

    default:
      break;
  }
}

static void initWifiAndWebSocket() {
  applyWifiConfig();
  platformHeapTrace("server: before WS auth");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_WS_AUTH);
  ws_server.setAuthentication(MINESPCLONE_HTTP_USER,MINESPCLONE_HTTP_PASS);
  platformHeapTrace("server: after WS auth");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_WS_EVENT);
  ws_server.onEvent(onAsyncWsEvent);
  platformHeapTrace("server: after WS event");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_HTTP_HANDLER);
  http_server.addHandler(&ws_server);
  http_server.addHandler(&msc_router);   // all plain routes below are entries in msc_routes, not heap objects
  platformHeapTrace("server: after addHandler");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_ROOT_ROUTE);
  MSC_ROUTE("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    if(adminAuth(request))request->send_P(200, "text/html", CONTROLLER_HTML);
  });
  platformHeapTrace("server: after root route");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_BENCH_ROUTE);
  MSC_ROUTE("/bench", HTTP_GET,[](AsyncWebServerRequest*r){if(adminAuth(r))r->send_P(200,"text/html",BENCH_HTML);});
  platformHeapTrace("server: after bench route");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_ADMIN_ROUTES);
  adminRoutes();
  fileRoutes();
  platformHeapTrace("server: after admin routes");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_HTTP_BEGIN);
  http_server.begin();
  platformHeapTrace("server: after begin");
  MinespcloneDiag::setStage(MinespcloneDiag::STAGE_WIFI_SERVER_READY);
}

static void broadcastTelemetry(float fps) {
  static uint32_t last_tx_ms = 0;
  if (ws_ctrl.client_count == 0 || !ws_server.availableForWriteAll() || ESP.getFreeHeap() < 12000) return;
  uint32_t now = millis();
  if (now - last_tx_ms < 220) return;
  last_tx_ms = now;

  int used_slots = active_pool_slots - poolFreeCount();
  int yaw_deg = (int)roundf(player.yaw * 57.29578f) % 360;
  int pitch_deg = (int)roundf(player.pitch * 57.29578f);

  char buf[448];
  if (player.target.hit) {
    platformSnprintf(buf, sizeof(buf), "S|%.1f|%d|%d|%u|%.1f|%.1f|%.1f|%d|%d|%s|%d,%d,%d",
             fps, used_slots, active_pool_slots, ESP.getFreeHeap() / 1024,
             player.x + stream_offset_x, player.y, player.z + stream_offset_z,
             yaw_deg, pitch_deg,
             getBlockName(player.target.block_id),
             player.target.vx + stream_offset_x, player.target.vy, player.target.vz + stream_offset_z);
  } else {
    platformSnprintf(buf, sizeof(buf), "S|%.1f|%d|%d|%u|%.1f|%.1f|%.1f|%d|%d|SKY|--",
             fps, used_slots, active_pool_slots, ESP.getFreeHeap() / 1024,
             player.x + stream_offset_x, player.y, player.z + stream_offset_z,
             yaw_deg, pitch_deg);
  }
  const size_t used = strlen(buf);
  platformSnprintf(buf+used, sizeof(buf)-used, "|%u|%s|%u|%lu|%lu|%lu|%lu|%lu|%lu|%lu|%u",
           (unsigned)renderer_mode, renderer_mode == 1 ? "8/4/2" : "Hierarchy",
           (unsigned)sweep_diagnostics,
           (unsigned long)sweep_stats.chunk_tests, (unsigned long)sweep_stats.chunk_rejects,
           (unsigned long)sweep_stats.skipped_cells, (unsigned long)sweep_stats.fine_cells,
           (unsigned long)sweep_stats.packet_tests, (unsigned long)sweep_stats.packet_rejects,
           (unsigned long)sweep_stats.pixel_tests, (unsigned)plane_width);
  const size_t storageUsed=strlen(buf);
  const auto& st=regionstore::cacheStats;
  platformSnprintf(buf+storageUsed,sizeof(buf)-storageUsed,"|%lu|%lu|%lu|%lu|%lu|%lu|%u",(unsigned long)st.hits,(unsigned long)st.misses,(unsigned long)st.negativeHits,(unsigned long)st.records,(unsigned long)(st.lookups?st.lookupUs/st.lookups:0),(unsigned long)st.maxLookupUs,regionstore::cacheBytes());
  ws_server.textAll(buf);
}

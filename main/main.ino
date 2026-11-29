/**
 * ============================================================================
 * ESP8266 VOXEL SANDBOX ENGINE (ST7735 128x128 + LovyanGFX + WebGL Server)
 * ============================================================================
 */

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <EEPROM.h>
#include <FS.h>
#include <LittleFS.h>
#include <math.h>
#include <string.h>
#include <new>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

// Forward declarations for Arduino-generated function prototypes.
struct SubChunk;
struct ChunkColumn;
struct RayHit;

// ============================================================================
// 0. ENGINE CONFIGURATION (EEPROM-PERSISTED) & MENU STATE
// ============================================================================
static const char* DEFAULT_STA_SSID = "";
static const char* DEFAULT_STA_PASS = "";
static const char* AP_SSID          = "ESP8266-MineCraft";
static const char* AP_PASS          = "12345678";

static AsyncWebServer http_server(80);
static AsyncWebSocket ws_server("/ws");

enum AppState : uint8_t {
  STATE_SPLASH = 0,
  STATE_MENU_MAIN,
  STATE_MENU_PLAY,
  STATE_MENU_NEW_WORLD,
  STATE_MENU_ENGINE,
  STATE_MENU_RENDER,
  STATE_MENU_WIFI,
  STATE_PLAYING
};

// play_mode: 0 = LCD Only (Remote Control on client), 1 = Server (Client physics/GL), 2 = LCD + Server
struct EngineConfig {
  uint32_t magic;
  uint8_t  max_pool_slots;
  uint8_t  play_mode;
  uint8_t  world_slot;
  uint8_t  world_h;
  uint8_t  cols_xz;
  uint8_t  base_ground;
  uint8_t  water_level;
  uint8_t  world_preset;
  uint8_t  fov_pct;
  uint8_t  max_ray_steps;
  bool     fog_enabled;
  bool     show_crosshair;
  bool     interlaced_lcd;
  uint8_t  wifi_mode;
  char     sta_ssid[32];
  char     sta_pass[32];
};

static EngineConfig cfg;
// Stored separately in existing EEPROM spare bytes, preserving old config layout.
static uint8_t renderer_mode = 0; // 0 DDA, 1 Sweep, 2 Horizontal, 3 Plane, 4 Incremental Plane
static bool sweep_hierarchy = true; // Shared hierarchy toggle: DDA->classic/HDDA, Sweep->basic/multilevel
static volatile bool requested_hierarchy_toggle = false;
static volatile bool requested_mask_toggle = false;
static volatile int8_t requested_renderer = -1;
static volatile bool requested_stats_toggle = false;
static bool sweep_diagnostics = false;
static uint8_t horizontal_width = 8;
static bool horizontal_collective = true, horizontal_async = false;
static uint8_t horizontal_levels = 3; // 0 individual, 1 chunk, 3 multilevel (collective toggle independent)
static volatile bool requested_levels = false;
struct BenchRequest { unsigned id, mode, hierarchy, storage, width, levels, fifo, ms; };
static BenchRequest bench_request;
static volatile bool bench_requested=false, bench_cancel=false;
static bool bench_active=false, bench_hold=false, bench_render_failed=false;
static uint32_t bench_hold_since=0;
static uint32_t bench_begin=0, bench_frames=0, bench_render_us=0;
static unsigned bench_id=0, bench_duration=3000;
static bool bench_warmup=false;

static volatile bool requested_packet_width = false, requested_collective = false, requested_async = false;



struct SweepStats {
  uint32_t chunk_tests, chunk_rejects, skipped_cells, fine_cells;
  uint32_t packet_tests, packet_rejects, pixel_tests;
};
static SweepStats sweep_stats = {};
static const char *rendererName() {
  switch (renderer_mode) {
    case 1: return "Sweep";
    case 2: return "H-Sweep";
    case 3: return "Plane";
    case 4: return "Plane Inc";
    case 5: return "Plane Foot";
    default: return "DDA";
  }
}
static bool vertical_sweep = false;
static AppState app_state = STATE_SPLASH;
static int8_t   menu_cursor = 0;
static bool     menu_dirty = true;
static bool     fs_ready = false;
static bool     saved_world_exists = false;
static volatile bool menu_sync_req = false;
static uint8_t  lcd_interlace_phase = 0;

static constexpr uint32_t CFG_MAGIC = 0x4D433840UL;
static void applyWorldHeightPreset(uint8_t new_h);
static void applyWifiConfig();
static void saveConfig();
static void initNewWorld();
static bool continueSavedWorld();
static void saveFullWorldStateToFlash();
static void refreshSavedWorldFlag();

struct WsControlState {
  volatile uint16_t key_mask;
  volatile uint8_t  client_count;
  volatile float    pending_dyaw;
  volatile float    pending_dpitch;
  volatile bool     mine_req;
  volatile bool     place_req;
  char     ap_ip_str[20];
  char     sta_ip_str[20];
  bool     sta_connected;
  bool     sta_connecting;
  uint32_t sta_start_ms;
};

static WsControlState ws_ctrl = {
  0, 0, 0.0f, 0.0f, false, false, "192.168.4.1", "Disconnected", false, false, 0
};

static const char CONTROLLER_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no"/>
<title>ESP8266 Voxel Remote Control</title>
<style>
  *{box-sizing:border-box;user-select:none;-webkit-user-select:none;font-family:ui-monospace,SFMono-Regular,Menlo,monospace}
  body{margin:0;background:#070b14;color:#e2e8f0;display:flex;flex-direction:column;height:100vh;overflow:hidden}
  header{padding:10px 14px;background:#0f172a;border-bottom:1px solid #1e293b;display:flex;justify-content:space-between;align-items:center;gap:8px}
  .badge{padding:4px 9px;border-radius:6px;font-size:11px;font-weight:700}
  .ok{background:#064e3b;color:#34d399;border:1px solid #10b981}
  .wait{background:#451a03;color:#fbbf24;border:1px solid #f59e0b}
  .bar{display:flex;gap:8px;padding:8px 14px;background:#0b1120;border-bottom:1px solid #1e293b;font-size:11px;flex-wrap:wrap;align-items:center}
  .pill{background:#0f172a;border:1px solid #1e293b;border-radius:6px;padding:4px 8px}
  .pill span{color:#38bdf8;font-weight:700}
  main{flex:1;display:flex;flex-direction:column;justify-content:space-between;align-items:center;padding:16px;gap:14px}
  .look-pad{width:min(380px,90vw);flex:1;min-height:130px;max-height:240px;background:#0f172a;border:2px dashed #38bdf8;border-radius:12px;display:flex;align-items:center;justify-content:center;text-align:center;padding:12px;color:#7dd3fc;font-size:13px;touch-action:none;cursor:crosshair}
  .look-pad.locked{border-style:solid;border-color:#10b981;background:#06281e;color:#6ee7b7}
  .pad-row{width:min(420px,94vw);display:flex;justify-content:space-between;align-items:center;gap:12px}
  .dpad{display:grid;grid-template-columns:repeat(3,52px);gap:6px}
  button{background:#1e293b;color:#f8fafc;border:1px solid #334155;border-radius:10px;height:48px;font-weight:700;font-size:13px;cursor:pointer}
  button:active,button.active{background:#10b981;color:#020617;border-color:#34d399}
  .actions{display:grid;grid-template-columns:repeat(2,1fr);gap:6px;flex:1}
  .hotbar{width:min(420px,94vw);display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
  .hotbar button{height:40px;font-size:12px}
</style>
</head>
<body>
<header>
  <div><strong>ESP8266 REMOTE</strong> <span style="color:#fbbf24;font-size:11px">ST7735 CONTROLLER</span></div>
  <div id="wsBadge" class="badge wait">CONNECTING...</div>
</header>

<div class="bar">
  <div class="pill">Renderer: <span id="stRenderer">--</span></div>
  <div class="pill">Traversal: <span id="stAdaptive">--</span></div>
  <div class="pill">LCD FPS: <span id="stFps">--</span></div>
  <div class="pill">POOL: <span id="stPool">--/--</span></div>
  <div class="pill">HEAP: <span id="stHeap">--</span></div>
  <div class="pill">POS: <span id="stPos">0,0,0</span></div>
  <div class="pill">AIM: <span id="stHit" style="color:#fbbf24">--</span></div>
  <div class="pill">Stats: <span id="stStats">OFF</span></div>
  <button style="height:28px" onclick="sendCmd('R:0')">4 DDA</button>
  <button style="height:28px" onclick="sendCmd('R:1')">5 Sweep</button>
  <button style="height:28px" onclick="sendCmd('H')">6 Hierarchy</button>
  <button style="height:28px" onclick="sendCmd('X')">8 XZ storage</button>
  <div class="pill">XZ storage: <span id="stStorage">--</span></div>
  <button style="height:28px" onclick="sendCmd('R:2')">7 H-Sweep</button>
  <button onclick="sendCmd('R:3')">B Plane Sweep</button>
  <button onclick="sendCmd('R:4')">N Incremental Plane</button>
  <button onclick="sendCmd('R:5')">G Plane Footprint</button>
  <button onclick="sendCmd('W')">9 Packet width</button>
  <button onclick="sendCmd('C')">C Collective</button>
  <button onclick="sendCmd('F')">F FIFO</button>
  <button onclick="sendCmd('V')">V Levels</button>
  <div class="pill">H-Sweep: <span id="stPacket">--</span></div>
  <button style="height:28px" onclick="sendCmd('T')">T Stats</button>
</div>

<section style="padding:12px;border-bottom:1px solid #334155">
  <strong>V24 benchmark</strong> — camera frozen during each preset<br>
  <label>Seconds per preset <input id="benchSec" type="number" min="1" max="60" value="3" style="width:65px"></label>
  <button onclick="benchSelect(true)">All</button> <button onclick="benchSelect(false)">None</button>
  <div id="benchPresets" style="display:flex;flex-wrap:wrap;gap:8px;margin:8px 0"></div>
  <button onclick="runBench()">Run selected</button> <button onclick="stopBench()">Stop</button>
  <button onclick="copyBench()">Copy results</button>
  <span id="benchStatus"></span><br>
  <textarea id="benchLog" readonly rows="8" style="width:98%;background:#0f172a;color:#f8fafc"></textarea>
</section>
<main>
  <div id="rcLookPad" class="look-pad">Click for Pointer Lock Look (or Touch Drag)</div>

  <div class="pad-row">
    <div class="dpad">
      <div></div><button data-rc-bit="1">W</button><div></div>
      <button data-rc-bit="4">A</button><button data-rc-bit="2">S</button><button data-rc-bit="8">D</button>
    </div>
    <div class="actions">
      <button data-rc-bit="16">JUMP</button>
      <button data-rc-bit="32">SPRINT</button>
      <button onclick="sendCmd('A:M')" style="border-color:#f43f5e;color:#fda4af">MINE [E]</button>
      <button onclick="sendCmd('A:P')" style="border-color:#38bdf8;color:#7dd3fc">PLACE [Q]</button>
    </div>
  </div>

  <div class="hotbar">
    <button id="b1" class="active" onclick="selBlk(1)">1:Cobble</button>
    <button id="b2" onclick="selBlk(2)">2:Plank</button>
    <button id="b3" onclick="selBlk(3)">3:Grass</button>
    <button onclick="sendCmd('A:MENU')" style="border-color:#22d3ee;color:#67e8f9">MENU [M]</button>
  </div>
</main>

<script>
const badge = document.getElementById('wsBadge');
const rcLookPad = document.getElementById('rcLookPad');
let ws, remoteKeyMask = 0, pingT = 0, rtt = 0, reconnectTimer = null;
let rcDrag = false, rcLx = 0, rcLy = 0;

function sendCmd(s) { if (ws && ws.readyState === 1) ws.send(s); }
const presets=[];
function addPreset(name,mode,h,storage,width,levels,fifo,checked=true) {
  const i=presets.length; presets.push({name, args:[mode,h,storage,width,levels,fifo]});
  const label=document.createElement('label'), box=document.createElement('input');
  box.type='checkbox'; box.checked=checked; box.id='bp'+i;
  label.append(box,document.createTextNode(name)); document.getElementById('benchPresets').append(label);
}
addPreset('DDA classic',0,0,0,4,0,0);
addPreset('HDDA',0,1,0,4,0,0);
addPreset('V-Sweep hierarchy',1,1,0,4,0,0);
addPreset('H individual cells',2,0,0,8,0,0);
for(const w of [4,8,16,32]) for(const level of [1,3])
  addPreset(`H ${level===1?'chunk':'multi'} ${w} cells`,2,0,0,w,level,0);
addPreset('H multi 16 compact masks',2,1,0,16,3,0,false);
addPreset('H multi 16 precomputed masks',2,1,1,16,3,0,false);
addPreset('H multi 32 FIFO',2,0,0,32,3,1,false);
for(const w of [4,8,16,32]) {
  addPreset(`Plane ${w} cells`,3,0,0,w,0,0,false);
  addPreset(`Plane ${w} hierarchy`,3,1,0,w,0,0,false);
  addPreset(`Plane inc ${w} cells`,4,0,0,w,0,0,false);
  addPreset(`Plane inc ${w} hierarchy`,4,1,0,w,0,0,false);
  addPreset(`Plane foot ${w} cells`,5,0,0,w,0,0,false);
  addPreset(`Plane foot ${w} hierarchy`,5,1,0,w,0,0,false);
}
let benchQueue=[], benchCurrent=null, benchSeq=0, benchTimer=null, benchRunning=false, benchMs=3000;
const log=document.getElementById('benchLog'), benchStatus=document.getElementById('benchStatus');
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
function sendRemoteKeyMask() { sendCmd('K:' + remoteKeyMask); }

function selBlk(n) {
  [1, 2, 3].forEach(i => document.getElementById('b' + i).classList.toggle('active', i === n));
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
    badge.textContent = 'CONNECTED (' + host + ')';
  };
  ws.onclose = () => {
    if(benchRunning)stopBench();
    badge.className = 'badge wait';
    badge.textContent = 'RECONNECTING...';
    reconnectTimer = setTimeout(connectWS, 1500);
  };
  ws.onerror = () => {
    badge.className = 'badge wait';
    badge.textContent = 'WS ERROR';
  };
  ws.onmessage = (e) => {
    const msg = e.data;
    if(msg.startsWith('J|')) {benchResult(msg);return;}
    if (msg.startsWith('P')) { rtt = Math.round(performance.now() - pingT); return; }
    if (!msg.startsWith('S|')) return;
    const p = msg.split('|');
    document.getElementById('stFps').textContent = p[1] + ' (' + rtt + 'ms)';
    document.getElementById('stPool').textContent = p[2] + '/' + p[3];
    document.getElementById('stHeap').textContent = p[4] + 'KB';
    document.getElementById('stPos').textContent = p[5] + ',' + p[6] + ',' + p[7];
    document.getElementById('stHit').textContent = (p[10] || 'SKY') + ' @ ' + (p[11] || '--');
    document.getElementById('stRenderer').textContent = ['DDA','Sweep','H-Sweep','Plane','Plane Inc','Plane Foot'][Number(p[12])] || '--';
    document.getElementById('stAdaptive').textContent = p[13] || '--';
    document.getElementById('stStorage').textContent = p[22] || '--';
    document.getElementById('stPacket').textContent = p.slice(23,27).join(' / ');
    document.getElementById('stStats').textContent = p[14] === '1'
      ? `chunks ${p[16]}/${p[15]} rejected; cells ${p[17]} skipped / ${p[18]} fine; packets ${p[20]}/${p[19]} rejected; pixels ${p[21]}` : 'OFF';
  };
}
connectWS();

setInterval(() => {
  if (ws && ws.readyState === 1) { pingT = performance.now(); ws.send('P'); }
}, 2000);

const KEY_BITS = {
  KeyW:1, KeyS:2, KeyA:4, KeyD:8, Space:16, Enter:16, ShiftLeft:32, ShiftRight:32,
  ArrowLeft:64, ArrowRight:128, ArrowUp:256, ArrowDown:512
};

window.addEventListener('keydown', (e) => {
  if (e.repeat || benchRunning || /INPUT|TEXTAREA|SELECT/.test(e.target.tagName)) return;
  if (e.ctrlKey || e.altKey || e.metaKey) return;
  if (e.code === 'KeyG') { e.preventDefault(); sendCmd('R:5'); return; }
  if (e.code === 'KeyN') { e.preventDefault(); sendCmd('R:4'); return; }
  if (e.code === 'KeyB') { e.preventDefault(); sendCmd('R:3'); return; }
  if (e.code === 'Digit9') { e.preventDefault(); sendCmd('W'); return; }
  if (e.code === 'KeyV') { e.preventDefault(); sendCmd('V'); return; }
  if (e.code === 'KeyC') { e.preventDefault(); sendCmd('C'); return; }
  if (e.code === 'KeyF') { e.preventDefault(); sendCmd('F'); return; }
  if (e.code === 'Digit8') { e.preventDefault(); sendCmd('X'); return; }
  if (e.code === 'Digit7') { e.preventDefault(); sendCmd('R:2'); return; }
  if (e.code === 'Digit6') { e.preventDefault(); sendCmd('H'); return; }
  if (['Digit4','Digit5'].includes(e.code)) {
    e.preventDefault(); sendCmd('R:' + (Number(e.code.slice(-1))-4)); return;
  }
  if (e.code === 'KeyT') { e.preventDefault(); sendCmd('T'); return; }
  if (e.code === 'KeyM') { sendCmd('A:MENU'); return; }
  if (e.code === 'KeyE') { sendCmd('A:M'); return; }
  if (e.code === 'KeyQ') { sendCmd('A:P'); return; }
  if (e.code === 'Digit1') { selBlk(1); return; }
  if (e.code === 'Digit2') { selBlk(2); return; }
  if (e.code === 'Digit3') { selBlk(3); return; }
  const bit = KEY_BITS[e.code];
  if (bit) {
    e.preventDefault();
    remoteKeyMask |= bit;
    sendRemoteKeyMask();
  }
});

window.addEventListener('keyup', (e) => {
  const bit = KEY_BITS[e.code];
  if (bit) {
    remoteKeyMask &= ~bit;
    sendRemoteKeyMask();
  }
});

window.addEventListener('blur', () => {
  remoteKeyMask = 0;
  sendRemoteKeyMask();
});

document.querySelectorAll('button[data-rc-bit]').forEach(btn => {
  const bit = Number(btn.dataset.rcBit);
  const press = (ev) => { ev.preventDefault(); remoteKeyMask |= bit; btn.classList.add('active'); sendRemoteKeyMask(); };
  const release = (ev) => { ev.preventDefault(); remoteKeyMask &= ~bit; btn.classList.remove('active'); sendRemoteKeyMask(); };
  btn.addEventListener('pointerdown', press);
  btn.addEventListener('pointerup', release);
  btn.addEventListener('pointerleave', release);
});

rcLookPad.addEventListener('pointerdown', (e) => {
  if (e.pointerType === 'mouse' && rcLookPad.requestPointerLock && document.pointerLockElement !== rcLookPad) {
    try { rcLookPad.requestPointerLock(); } catch (_) {}
  }
  rcDrag = true; rcLx = e.clientX; rcLy = e.clientY;
});
rcLookPad.addEventListener('mousedown', (e) => {
  if (document.pointerLockElement === rcLookPad) {
    sendCmd(e.button === 2 ? 'A:P' : 'A:M');
  }
});
rcLookPad.addEventListener('contextmenu', (e) => e.preventDefault());

document.addEventListener('pointerlockchange', () => {
  const locked = document.pointerLockElement === rcLookPad;
  rcLookPad.classList.toggle('locked', locked);
  rcLookPad.textContent = locked
    ? 'Pointer Locked! L-Click:Mine R-Click:Place ESC:Unlock'
    : 'Click for Pointer Lock Look (or Touch Drag)';
});

window.addEventListener('pointermove', (e) => {
  if (document.pointerLockElement === rcLookPad) {
    const dx = Math.round(e.movementX * 3.2);
    const dy = Math.round(-e.movementY * 2.8);
    if (dx !== 0 || dy !== 0) sendCmd(`L:${dx},${dy}`);
    return;
  }
  if (!rcDrag) return;
  const dx = Math.round((e.clientX - rcLx) * 4);
  const dy = Math.round(-(e.clientY - rcLy) * 4);
  rcLx = e.clientX; rcLy = e.clientY;
  if (dx !== 0 || dy !== 0) sendCmd(`L:${dx},${dy}`);
});
window.addEventListener('pointerup', () => { rcDrag = false; });
</script>
</body>
</html>
)rawliteral";

// ============================================================================
// 1. LOVYANGFX ST7735 CONFIGURATION FOR ESP8266 (128x128, DC = D6/GPIO12)
// ============================================================================
class LGFX_ESP8266_ST7735 : public lgfx::LGFX_Device {
  lgfx::Panel_ST7735S _panel_instance;
  lgfx::Bus_SPI       _bus_instance;

public:
  LGFX_ESP8266_ST7735(void) {
    {
      auto bcfg = _bus_instance.config();
      bcfg.spi_mode   = 0;
      bcfg.freq_write = 40000000;
      bcfg.freq_read  = 16000000;
      bcfg.pin_sclk   = 14;
      bcfg.pin_mosi   = 13;
      bcfg.pin_miso   = -1;
      bcfg.pin_dc     =  5;
      _bus_instance.config(bcfg);
      _panel_instance.setBus(&_bus_instance);
    }

    {
      auto pcfg = _panel_instance.config();
      pcfg.pin_cs           = 4;
      pcfg.pin_rst          = 16;
      pcfg.pin_busy         = -1;
      pcfg.panel_width      = 128;
      pcfg.panel_height     = 128;
      pcfg.offset_x         = 2;
      pcfg.offset_y         = 31;
      pcfg.offset_rotation  = 0;
      pcfg.readable         = false;
      pcfg.invert           = false;
      pcfg.rgb_order        = false;
      pcfg.dlen_16bit       = false;
      pcfg.bus_shared       = false;
      _panel_instance.config(pcfg);
    }

    setPanel(&_panel_instance);
  }
};

static LGFX_ESP8266_ST7735 lcd;

// ============================================================================
// 2. WORLD, BLOCK & SPARSE SUB-CHUNK ARCHITECTURE CONSTANTS
// ============================================================================
static constexpr int SCREEN_W     = 128;
static constexpr int SCREEN_H     = 128;
static constexpr int HUD_H        = 16;
static constexpr int VIEW_H       = SCREEN_H - HUD_H;
static constexpr int STRIP_LINES  = 1;
static constexpr int MAX_COLS_XZ  = 6;
static constexpr int CHUNK_W      = 8;
static constexpr int MAX_SUB_Y    = 4;
static constexpr int MAX_POOL_SLOTS = 48;
static constexpr int RESERVED_EDIT_SLOTS = 4;

// Greedy 3D Sub-Chunk Streaming & Emergency-Only Eviction Thresholds
// Always loads sub-chunks across the entire active world window until the slab pool or
// free DRAM approaches capacity; only evicts farthest sub-chunks during an emergency.
static constexpr uint32_t EMERGENCY_FREE_HEAP_BYTES = 10240; // 10 KB Wi-Fi/TCP stack safety floor
static constexpr int      EMERGENCY_MIN_FREE_SLOTS  = RESERVED_EDIT_SLOTS;

static int active_pool_slots = 32;
static int active_cols_xz = 5;
static int active_sub_y   = 4;
static int active_world_w = 40;
static int active_world_d = 40;
static int active_world_h = 32;

enum BlockID : uint8_t {
  BLOCK_AIR         = 0,
  BLOCK_BEDROCK     = 1,
  BLOCK_STONE       = 2,
  BLOCK_DIRT        = 3,
  BLOCK_GRASS       = 4,
  BLOCK_SAND        = 5,
  BLOCK_WATER       = 6,
  BLOCK_WOOD        = 7,
  BLOCK_LEAVES      = 8,
  BLOCK_COBBLESTONE = 9,
  BLOCK_PLANKS      = 10,
  BLOCK_CLOUD       = 11,
  BLOCK_COUNT       = 12
};

struct __attribute__((aligned(4))) SubChunk {
  uint8_t voxels[256];
  uint8_t vertical_mask[64]; // [z * 8 + x], bit y = occupied
  uint8_t y4[4]; // 4x4 XZ summaries
  uint8_t y2[16]; // 2x2 XZ summaries
  uint8_t l3;
  uint8_t y_summary; // OR of every vertical mask
  uint8_t _pad[2];
};

struct ChunkColumn {
  uint8_t nonempty_mask;
  uint8_t dirty;
  uint8_t slot_idx[MAX_SUB_Y];
};

static SubChunk   *subchunk_pool = nullptr;
static int         allocated_pool_capacity = 0;
// Optional sidecar: 64 X masks + 64 Z masks per physical pool slot.
static uint8_t *directional_pool = nullptr;

static uint64_t    pool_free_mask = 0;
static ChunkColumn world_cols[MAX_COLS_XZ][MAX_COLS_XZ];

static int32_t stream_offset_x = 0;
static int32_t stream_offset_z = 0;
static int     ring_origin_cx  = 0;
static int     ring_origin_cz  = 0;

// tex_atlas[block][v * 16 + u] (v = 0 top, v = 15 bottom)
// top_atlas[block][v * 16 + u] for top cap (hit_axis == 1 && stepY < 0)
static uint8_t  tex_atlas[BLOCK_COUNT][256];
static uint8_t  top_atlas[BLOCK_COUNT][256];
static uint16_t palette_lut[4][32];
static uint16_t strip_buf[SCREEN_W * STRIP_LINES];

// ============================================================================
// 3. Q12.20 FIXED-POINT MATH & PLAYER STATE
// ============================================================================
static constexpr int32_t FP_SHIFT = 20;
static constexpr int32_t FP_ONE   = (1L << FP_SHIFT);

struct RayHit {
  bool    hit;
  uint8_t block_id;
  int16_t vx, vy, vz;
  int8_t  nx, ny, nz;
};

struct PlayerState {
  float x, y, z;
  float vx, vy, vz;
  float yaw;
  float pitch;
  bool  on_ground;
  bool  auto_demo;
  uint32_t last_input_ms;
  uint8_t selected_block;
  RayHit target;
};

static PlayerState player = {
  20.5f, 13.0f, 20.5f,
  0.0f, 0.0f, 0.0f,
  -0.65f, -0.12f,
  true,
  true,
  0,
  BLOCK_COBBLESTONE,
  { false, BLOCK_AIR, 0, 0, 0, 0, 1, 0 }
};

// ============================================================================
// 4. PROCEDURAL 16x16 TEXTURE ATLASES & SHADED RGB565 PALETTE GENERATOR
// ============================================================================
static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

static inline uint32_t hash2d(uint32_t x, uint32_t y, uint32_t seed) {
  uint32_t h = x * 374761393U + y * 668265263U + seed * 1442695041U;
  h = (h ^ (h >> 13)) * 1274126177U;
  return h ^ (h >> 16);
}

static void initTexturesAndPalette() {
  const uint8_t base_rgb[32][3] = {
    {  15,  23,  42 }, {  71,  85, 105 }, { 100, 116, 139 }, { 148, 163, 184 },
    { 101,  53,  15 }, { 138,  76,  24 }, {  22, 163,  74 }, {  34, 197,  94 },
    {  74, 222, 128 }, { 234, 179,   8 }, { 253, 224,  71 }, {  14, 165, 233 },
    {  56, 189, 248 }, { 120,  53,  15 }, { 161,  82,  26 }, {  21, 128,  61 },
    {  34, 197,  94 }, { 134, 239, 172 }, { 148, 163, 184 }, { 203, 213, 225 },
    { 180,  83,   9 }, { 245, 158,  11 }, { 226, 232, 240 }, { 248, 250, 252 },
    { 135, 206, 250 }, { 186, 230, 253 }, { 255, 255, 255 }, { 250, 204,  21 },
    {  30,  41,  59 }, {  51,  65,  85 }, {  16, 185, 129 }, { 244,  63,  94 },
  };

  const uint8_t shade_mul[4] = { 255, 210, 174, 134 };
  for (int s = 0; s < 4; s++) {
    for (int c = 0; c < 32; c++) {
      uint8_t r = (uint16_t(base_rgb[c][0]) * shade_mul[s]) >> 8;
      uint8_t g = (uint16_t(base_rgb[c][1]) * shade_mul[s]) >> 8;
      uint8_t b = (uint16_t(base_rgb[c][2]) * shade_mul[s]) >> 8;
      palette_lut[s][c] = rgb565(r, g, b);
    }
  }

  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 16; x++) {
      int idx = y * 16 + x;
      uint32_t n = hash2d(x, y, 42);
      uint8_t grass_g = (n & 3) == 0 ? 8 : ((n & 1) ? 7 : 6);
      uint8_t dirt_b  = (n & 3) == 0 ? 4 : 5;

      tex_atlas[BLOCK_AIR][idx]         = 24;
      tex_atlas[BLOCK_BEDROCK][idx]     = (n & 3) == 0 ? 0 : ((n & 1) ? 1 : 2);
      tex_atlas[BLOCK_STONE][idx]       = ((x + (n & 3)) & 3) == 0 ? 2 : 3;
      tex_atlas[BLOCK_DIRT][idx]        = dirt_b;

      // Side face of grass block: whole green cap near top (y < 4 or ragged edge y == 4), dirt below
      if (y < 4 || (y == 4 && ((hash2d(x, 4, 77) & 3) != 0))) {
        tex_atlas[BLOCK_GRASS][idx]     = grass_g;
      } else {
        tex_atlas[BLOCK_GRASS][idx]     = dirt_b;
      }

      // Top face of grass block: 100% solid green grass across the entire surface
      top_atlas[BLOCK_GRASS][idx]       = grass_g;
      // Top face of dirt/sand/stone/planks/etc.: matches block texture cleanly
      top_atlas[BLOCK_DIRT][idx]        = dirt_b;
      top_atlas[BLOCK_STONE][idx]       = tex_atlas[BLOCK_STONE][idx];
      top_atlas[BLOCK_BEDROCK][idx]     = tex_atlas[BLOCK_BEDROCK][idx];

      tex_atlas[BLOCK_SAND][idx]        = (n & 3) == 0 ? 9 : 10;
      top_atlas[BLOCK_SAND][idx]        = tex_atlas[BLOCK_SAND][idx];

      tex_atlas[BLOCK_WATER][idx]       = ((x + y * 2 + (n & 1)) & 3) == 0 ? 12 : 11;
      top_atlas[BLOCK_WATER][idx]       = tex_atlas[BLOCK_WATER][idx];

      // Wood bark on sides; concentric/banded wood grain on top/bottom cut faces
      tex_atlas[BLOCK_WOOD][idx]        = ((x + (n & 1)) & 3) == 0 ? 13 : 14;
      int dx = x - 7, dy = y - 7;
      int ring = (int)sqrtf((float)(dx * dx + dy * dy));
      top_atlas[BLOCK_WOOD][idx]        = (ring % 3 == 0) ? 13 : ((ring & 1) ? 20 : 21);

      tex_atlas[BLOCK_LEAVES][idx]      = (n & 3) == 0 ? 15 : ((n & 1) ? 16 : 17);
      top_atlas[BLOCK_LEAVES][idx]      = tex_atlas[BLOCK_LEAVES][idx];

      bool mortar = (y % 4 == 0) || ((x + (y / 4) * 3) % 5 == 0);
      tex_atlas[BLOCK_COBBLESTONE][idx] = mortar ? 2 : ((n & 1) ? 18 : 19);
      top_atlas[BLOCK_COBBLESTONE][idx] = tex_atlas[BLOCK_COBBLESTONE][idx];

      bool plank_seam = (y % 4 == 0) || (x == ((y / 4) * 7) % 16);
      tex_atlas[BLOCK_PLANKS][idx]      = plank_seam ? 13 : ((n & 1) ? 20 : 21);
      top_atlas[BLOCK_PLANKS][idx]      = tex_atlas[BLOCK_PLANKS][idx];

      tex_atlas[BLOCK_CLOUD][idx]       = (y > 11) ? 22 : 23;
      top_atlas[BLOCK_CLOUD][idx]       = 23;
    }
  }
}

// ============================================================================
// 5. SPARSE SUB-CHUNK SLAB POOL, TOROIDAL RING & LITTLEFS PERSISTENCE
// ============================================================================
static inline uint8_t subchunkGetVoxel(const SubChunk *sc, int lx, int ly, int lz) {
  int idx = (ly << 6) | (lz << 3) | lx;
  uint8_t packed = sc->voxels[idx >> 1];
  return (idx & 1) ? (packed >> 4) : (packed & 0x0F);
}

static void rebuildDirectional(SubChunk *sc) {
  if (!directional_pool) return;
  uint8_t *m = directional_pool + (sc - subchunk_pool) * 128;
  memset(m, 0, 128);
  for (int z=0; z<8; ++z) for (int x=0; x<8; ++x) {
    unsigned bits = sc->vertical_mask[z*8+x];
    while (bits) {
      int y = __builtin_ctz(bits); bits &= bits-1;
      m[y*8+z] |= 1U<<x;
      m[64+y*8+x] |= 1U<<z;
    }
  }
}

static bool toggleDirectionalStorage() {
  if (directional_pool) {
    free(directional_pool); directional_pool = nullptr;
    Serial.println(F("[XZ] Compact")); return true;
  }
  if (!subchunk_pool || !allocated_pool_capacity) return false;
  size_t bytes = (size_t)allocated_pool_capacity * 128;
  if (ESP.getFreeHeap() < bytes + EMERGENCY_FREE_HEAP_BYTES + 2048U) {
    Serial.println(F("[XZ] Insufficient heap; staying compact")); return false;
  }
  directional_pool = (uint8_t*)malloc(bytes);
  if (!directional_pool) { Serial.println(F("[XZ] Allocation failed")); return false; }
  for (int i=0; i<allocated_pool_capacity; ++i)
    if (!(pool_free_mask & (1ULL<<i))) rebuildDirectional(&subchunk_pool[i]);
  Serial.printf("[XZ] Precomputed: %u bytes\n", (unsigned)bytes);
  return true;
}

static void subchunkRebuildPyramid(SubChunk *sc) {
  memset(sc->vertical_mask, 0, sizeof(sc->vertical_mask));
  memset(sc->y4, 0, sizeof(sc->y4));
  memset(sc->y2, 0, sizeof(sc->y2));
  sc->l3 = 0;
  sc->y_summary = 0;

  for (int ly = 0; ly < 8; ly++) {
    for (int lz = 0; lz < 8; lz++) {
      for (int lx = 0; lx < 8; lx++) {
        if (subchunkGetVoxel(sc, lx, ly, lz) != BLOCK_AIR) {
          sc->vertical_mask[(lz << 3) | lx] |= (uint8_t)(1U << ly);
          sc->y4[((lz >> 2) << 1) | (lx >> 2)] |= (uint8_t)(1U << ly);
          sc->y2[((lz >> 1) << 2) | (lx >> 1)] |= (uint8_t)(1U << ly);
          sc->l3 = 1;
          sc->y_summary |= (uint8_t)(1U << ly);
        }
      }
    }
  }
  rebuildDirectional(sc);
}

static inline void subchunkSetVoxelRaw(SubChunk *sc, int lx, int ly, int lz, uint8_t id) {
  int idx = (ly << 6) | (lz << 3) | lx;
  uint8_t &packed = sc->voxels[idx >> 1];
  if (idx & 1) packed = (packed & 0x0F) | ((id & 0x0F) << 4);
  else         packed = (packed & 0xF0) | (id & 0x0F);
}

static inline ChunkColumn &getRingColumn(int cx, int cz) {
  int rx = (cx + ring_origin_cx) % active_cols_xz;
  int rz = (cz + ring_origin_cz) % active_cols_xz;
  if (rx < 0) rx += active_cols_xz;
  if (rz < 0) rz += active_cols_xz;
  return world_cols[rz][rx];
}

static uint8_t worldGetVoxel(int x, int y, int z) {
  if ((unsigned)x >= (unsigned)active_world_w ||
      (unsigned)y >= (unsigned)active_world_h ||
      (unsigned)z >= (unsigned)active_world_d) {
    return BLOCK_AIR;
  }
  int cx = x >> 3;
  int sy = y >> 3;
  int cz = z >> 3;
  const ChunkColumn &col = getRingColumn(cx, cz);
  if (((col.nonempty_mask >> sy) & 1U) == 0) return BLOCK_AIR;
  return subchunkGetVoxel(&subchunk_pool[col.slot_idx[sy]], x & 7, y & 7, z & 7);
}

static bool worldSetVoxel(int x, int y, int z, uint8_t id, bool reserve_guard = false) {
  if ((unsigned)x >= (unsigned)active_world_w ||
      (unsigned)y >= (unsigned)active_world_h ||
      (unsigned)z >= (unsigned)active_world_d) {
    return false;
  }
  int cx = x >> 3;
  int sy = y >> 3;
  int cz = z >> 3;
  ChunkColumn &col = getRingColumn(cx, cz);
  bool allocated = ((col.nonempty_mask >> sy) & 1U) != 0;

  if (!allocated) {
    if (id == BLOCK_AIR) return true;
    int free_count = __builtin_popcountll(pool_free_mask);
    if (reserve_guard && free_count <= RESERVED_EDIT_SLOTS) return false;
    if (pool_free_mask == 0ULL) return false;
    uint8_t slot = (uint8_t)__builtin_ctzll(pool_free_mask);
    pool_free_mask &= ~(1ULL << slot);
    memset(&subchunk_pool[slot], 0, sizeof(SubChunk));
    col.slot_idx[sy] = slot;
    col.nonempty_mask |= (1U << sy);
  }

  SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
  subchunkSetVoxelRaw(sc, x & 7, y & 7, z & 7, id);
  subchunkRebuildPyramid(sc);

  if (!reserve_guard) {
    col.dirty = 1;
  }

  if (sc->l3 == 0) {
    uint8_t slot = col.slot_idx[sy];
    pool_free_mask |= (1ULL << slot);
    col.slot_idx[sy] = 0xFF;
    col.nonempty_mask &= ~(1U << sy);
  }
  return true;
}

struct SavedWorldMeta {
  uint32_t magic;
  uint8_t  world_h;
  uint8_t  cols_xz;
  uint8_t  base_ground;
  uint8_t  water_level;
  int32_t  stream_offset_x;
  int32_t  stream_offset_z;
  float    px, py, pz;
  float    yaw, pitch;
};

static void getChunkFilePath(char *out, size_t out_sz, uint8_t slot, int32_t gcx, int32_t gcz) {
  snprintf(out, out_sz, "/w%u/c_%ld_%ld.chk", slot, (long)gcx, (long)gcz);
}

static void getMetaFilePath(char *out, size_t out_sz, uint8_t slot) {
  snprintf(out, out_sz, "/w%u/meta.bin", slot);
}

static void refreshSavedWorldFlag() {
  if (!fs_ready) { saved_world_exists = false; return; }
  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  saved_world_exists = LittleFS.exists(path);
}

static void saveColumnIfDirty(int cx, int cz) {
  if (!fs_ready) return;
  ChunkColumn &col = getRingColumn(cx, cz);
  if (!col.dirty) return;

  char dir_path[16];
  snprintf(dir_path, sizeof(dir_path), "/w%u", cfg.world_slot);
  if (!LittleFS.exists(dir_path)) LittleFS.mkdir(dir_path);

  int32_t gcx = (stream_offset_x >> 3) + cx;
  int32_t gcz = (stream_offset_z >> 3) + cz;
  char path[40];
  getChunkFilePath(path, sizeof(path), cfg.world_slot, gcx, gcz);

  File f = LittleFS.open(path, "w");
  if (!f) return;
  uint8_t hdr[2] = { col.nonempty_mask, (uint8_t)active_sub_y };
  f.write(hdr, 2);
  for (int sy = 0; sy < active_sub_y; sy++) {
    if ((col.nonempty_mask >> sy) & 1U) {
      f.write(subchunk_pool[col.slot_idx[sy]].voxels, 256);
    }
  }
  f.close();
  col.dirty = 0;
}

// Track which sub-chunks in a column have already been evaluated/loaded so empty sky sub-chunks
// are not repeatedly re-generated every frame.
static uint8_t col_loaded_mask[MAX_COLS_XZ][MAX_COLS_XZ];

static inline uint8_t &getRingLoadedMask(int cx, int cz) {
  int rx = (cx + ring_origin_cx) % active_cols_xz;
  int rz = (cz + ring_origin_cz) % active_cols_xz;
  if (rx < 0) rx += active_cols_xz;
  if (rz < 0) rz += active_cols_xz;
  return col_loaded_mask[rz][rx];
}

// Compute 3D squared distance in sub-chunk units from player's 3D sub-chunk coordinate
static inline int subchunkDistSq3D(int cx, int sy, int cz, int pcx, int psy, int pcz) {
  int dx = cx - pcx;
  int dy = sy - psy;
  int dz = cz - pcz;
  return dx * dx + dy * dy + dz * dz;
}

// Unload a single 8x8x8 sub-chunk (flushing column to LittleFS first if dirty)
static void unloadSubChunk(int cx, int sy, int cz) {
  ChunkColumn &col = getRingColumn(cx, cz);
  if ((col.nonempty_mask >> sy) & 1U) {
    if (col.dirty) {
      saveColumnIfDirty(cx, cz);
    }
    uint8_t slot = col.slot_idx[sy];
    if (slot < active_pool_slots) {
      pool_free_mask |= (1ULL << slot);
    }
    col.slot_idx[sy] = 0xFF;
    col.nonempty_mask &= ~(1U << sy);
  }
  getRingLoadedMask(cx, cz) &= ~(1U << sy);
}

// Generate or load from LittleFS ONLY the single 8x8x8 sub-chunk (cx, sy, cz)
static bool loadSingleSubChunk(int cx, int sy, int cz) {
  uint8_t &lmask = getRingLoadedMask(cx, cz);
  if ((lmask >> sy) & 1U) return true;

  ChunkColumn &col = getRingColumn(cx, cz);

  // 1. Check if this column has saved edits on LittleFS and extract only sub-chunk `sy`
  if (fs_ready) {
    int32_t gcx = (stream_offset_x >> 3) + cx;
    int32_t gcz = (stream_offset_z >> 3) + cz;
    char path[40];
    getChunkFilePath(path, sizeof(path), cfg.world_slot, gcx, gcz);

    if (LittleFS.exists(path)) {
      File f = LittleFS.open(path, "r");
      if (f && f.size() >= 2) {
        uint8_t hdr[2];
        f.read(hdr, 2);
        uint8_t mask = hdr[0];
        uint8_t saved_sub_y = hdr[1];

        if (sy < saved_sub_y && ((mask >> sy) & 1U)) {
          // Seek past earlier occupied sub-chunks in the file
          int skip_blocks = 0;
          for (int k = 0; k < sy; k++) {
            if ((mask >> k) & 1U) skip_blocks++;
          }
          if (skip_blocks > 0) f.seek(skip_blocks * 256, SeekCur);

          int free_count = __builtin_popcountll(pool_free_mask);
          if (free_count > RESERVED_EDIT_SLOTS && pool_free_mask != 0ULL) {
            uint8_t slot = (uint8_t)__builtin_ctzll(pool_free_mask);
            pool_free_mask &= ~(1ULL << slot);
            SubChunk *sc = &subchunk_pool[slot];
            memset(sc, 0, sizeof(SubChunk));
            f.read(sc->voxels, 256);
            subchunkRebuildPyramid(sc);

            if (sc->l3 != 0) {
              col.slot_idx[sy] = slot;
              col.nonempty_mask |= (1U << sy);
            } else {
              pool_free_mask |= (1ULL << slot);
              col.slot_idx[sy] = 0xFF;
            }
            lmask |= (1U << sy);
            f.close();
            return true;
          }
        } else if (sy < saved_sub_y) {
          // Saved file explicitly recorded this sub-chunk as empty sky
          lmask |= (1U << sy);
          f.close();
          return true;
        }
      }
      if (f) f.close();
    }
  }

  // 2. Otherwise procedurally generate ONLY y in [sy*8 .. sy*8 + 7] for this sub-chunk
  int base_wx = cx * CHUNK_W + stream_offset_x;
  int base_wz = cz * CHUNK_W + stream_offset_z;
  int y_min = sy * CHUNK_W;
  int y_max = y_min + CHUNK_W - 1;
  if (y_max >= active_world_h) y_max = active_world_h - 1;

  const float relief_scale = (cfg.world_h <= 16) ? 0.42f : ((cfg.world_h <= 24) ? 0.72f : 1.0f);
  const int max_terrain_y  = cfg.world_h - 5;
  const int min_terrain_y  = (cfg.base_ground > 2) ? (cfg.base_ground - 2) : 2;
  const int water_level    = cfg.water_level;

  for (int lz = 0; lz < CHUNK_W; lz++) {
    for (int lx = 0; lx < CHUNK_W; lx++) {
      int wx = base_wx + lx;
      int wz = base_wz + lz;
      float wave = sinf(wx * 0.19f) * 2.4f
                 + cosf(wz * 0.17f) * 2.2f
                 + sinf((wx + wz) * 0.11f) * 1.6f;

      int height = (int)roundf((float)cfg.base_ground + wave * relief_scale);
      if (height < min_terrain_y) height = min_terrain_y;
      if (height > max_terrain_y) height = max_terrain_y;

      int top_y = (height > water_level) ? height : water_level;
      if (top_y >= active_world_h) top_y = active_world_h - 1;

      int start_y = (y_min > 0) ? y_min : 0;
      int end_y   = (top_y < y_max) ? top_y : y_max;
      for (int y = start_y; y <= end_y; y++) {
        uint8_t b = BLOCK_STONE;
        if (y == 0) b = BLOCK_BEDROCK;
        else if (y < height - 2) b = BLOCK_STONE;
        else if (y < height) b = (height <= water_level + 1) ? BLOCK_SAND : BLOCK_DIRT;
        else if (y == height) b = (height <= water_level + 1) ? BLOCK_SAND : BLOCK_GRASS;
        else b = BLOCK_WATER;
        if (!worldSetVoxel(cx * CHUNK_W + lx, y, cz * CHUNK_W + lz, b, true)) {
          return false; // Pool hit reserve limit
        }
      }

      // Deterministic tree generation clipped to this sub-chunk's vertical slice
      int trunk_h = (cfg.world_h <= 16) ? 3 : 4;
      if (height >= cfg.base_ground + 1 && (height + trunk_h + 2) < active_world_h &&
          lx >= 2 && lx <= 5 && lz >= 2 && lz <= 5) {
        if ((hash2d((uint32_t)(wx >> 3), (uint32_t)(wz >> 3), 99) & 7U) == 0 && lx == 3 && lz == 3) {
          for (int ty = 1; ty <= trunk_h; ty++) {
            int wy = height + ty;
            if (wy >= y_min && wy <= y_max) {
              worldSetVoxel(cx * CHUNK_W + lx, wy, cz * CHUNK_W + lz, BLOCK_WOOD, true);
            }
          }
          for (int ly = height + trunk_h - 1; ly <= height + trunk_h + 2; ly++) {
            if (ly < y_min || ly > y_max) continue;
            int r = (ly == height + trunk_h + 2) ? 1 : 2;
            for (int dz = -r; dz <= r; dz++) {
              for (int dx = -r; dx <= r; dx++) {
                if (abs(dx) == r && abs(dz) == r && ly == height + trunk_h + 1) continue;
                int tx = cx * CHUNK_W + lx + dx;
                int tz = cz * CHUNK_W + lz + dz;
                if (worldGetVoxel(tx, ly, tz) == BLOCK_AIR) {
                  worldSetVoxel(tx, ly, tz, BLOCK_LEAVES, true);
                }
              }
            }
          }
        }
      }
    }
  }

  lmask |= (1U << sy);
  return true;
}

// Find and evict the single farthest occupied sub-chunk from (pcx, psy, pcz)
// Returns true if a sub-chunk strictly farther than `min_keep_dist_sq` was evicted.
static bool evictFarthestSubChunk(int pcx, int psy, int pcz, int min_keep_dist_sq) {
  int best_dist = min_keep_dist_sq;
  int best_cx = -1, best_sy = -1, best_cz = -1;

  for (int cz = 0; cz < active_cols_xz; cz++) {
    for (int cx = 0; cx < active_cols_xz; cx++) {
      const ChunkColumn &col = getRingColumn(cx, cz);
      if (col.nonempty_mask == 0) continue;
      for (int sy = 0; sy < active_sub_y; sy++) {
        if ((col.nonempty_mask >> sy) & 1U) {
          int d2 = subchunkDistSq3D(cx, sy, cz, pcx, psy, pcz);
          if (d2 > best_dist) {
            best_dist = d2;
            best_cx = cx;
            best_sy = sy;
            best_cz = cz;
          }
        }
      }
    }
  }

  if (best_cx >= 0) {
    unloadSubChunk(best_cx, best_sy, best_cz);
    return true;
  }
  return false;
}

// Greedy 3D Player-Centered Sub-Chunk Streamer with Emergency-Only Eviction:
// 1. Never unloads chunks proactively—keeps every loaded sub-chunk in RAM for maximum view distance.
// 2. Loads closest unloaded sub-chunks across the entire active world until pool or DRAM is nearly full.
// 3. Triggers farthest-first eviction ONLY in an emergency (pool <= RESERVED_EDIT_SLOTS or low DRAM).
static void update3DChunkStreaming(int max_loads_per_tick = 4) {
  int pcx = ((int)floorf(player.x)) >> 3;
  int psy = ((int)floorf(player.y + 1.0f)) >> 3;
  int pcz = ((int)floorf(player.z)) >> 3;

  // Emergency DRAM pressure check: if free heap drops below safety floor, evict farthest occupied sub-chunk
  if (ESP.getFreeHeap() < EMERGENCY_FREE_HEAP_BYTES) {
    evictFarthestSubChunk(pcx, psy, pcz, -1);
    return;
  }

  for (int step = 0; step < max_loads_per_tick; step++) {
    if (ESP.getFreeHeap() < EMERGENCY_FREE_HEAP_BYTES) break;

    int best_d2 = 0x7FFFFFFF;
    int best_cx = -1, best_sy = -1, best_cz = -1;

    for (int cz = 0; cz < active_cols_xz; cz++) {
      for (int cx = 0; cx < active_cols_xz; cx++) {
        uint8_t lmask = getRingLoadedMask(cx, cz);
        for (int sy = 0; sy < active_sub_y; sy++) {
          if (((lmask >> sy) & 1U) == 0) {
            int d2 = subchunkDistSq3D(cx, sy, cz, pcx, psy, pcz);
            if (d2 < best_d2) {
              best_d2 = d2;
              best_cx = cx;
              best_sy = sy;
              best_cz = cz;
            }
          }
        }
      }
    }

    if (best_cx < 0) break; // Every sub-chunk in the active world window is already loaded!

    // Emergency pool check: only evict the farthest sub-chunk if free slots hit the reserve floor
    int free_count = __builtin_popcountll(pool_free_mask);
    if (free_count <= EMERGENCY_MIN_FREE_SLOTS) {
      if (!evictFarthestSubChunk(pcx, psy, pcz, best_d2)) {
        break; // Pool is full and no loaded sub-chunk is farther than this candidate
      }
    }

    if (!loadSingleSubChunk(best_cx, best_sy, best_cz)) {
      // Emergency fallback if pool ran out mid-generation
      if (evictFarthestSubChunk(pcx, psy, pcz, best_d2)) {
        loadSingleSubChunk(best_cx, best_sy, best_cz);
      } else {
        break;
      }
    }
  }
}

static void saveFullWorldStateToFlash() {
  if (!fs_ready) return;
  for (int cz = 0; cz < active_cols_xz; cz++) {
    for (int cx = 0; cx < active_cols_xz; cx++) {
      saveColumnIfDirty(cx, cz);
    }
  }

  char dir_path[16];
  snprintf(dir_path, sizeof(dir_path), "/w%u", cfg.world_slot);
  if (!LittleFS.exists(dir_path)) LittleFS.mkdir(dir_path);

  SavedWorldMeta meta;
  meta.magic           = CFG_MAGIC;
  meta.world_h         = cfg.world_h;
  meta.cols_xz         = cfg.cols_xz;
  meta.base_ground     = cfg.base_ground;
  meta.water_level     = cfg.water_level;
  meta.stream_offset_x = stream_offset_x;
  meta.stream_offset_z = stream_offset_z;
  meta.px              = player.x;
  meta.py              = player.y;
  meta.pz              = player.z;
  meta.yaw             = player.yaw;
  meta.pitch           = player.pitch;

  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  File f = LittleFS.open(path, "w");
  if (f) {
    f.write((const uint8_t *)&meta, sizeof(meta));
    f.close();
    saved_world_exists = true;
  }
}

static void deleteSavedWorldSlot(uint8_t slot) {
  if (!fs_ready) return;
  char dir_path[16];
  snprintf(dir_path, sizeof(dir_path), "/w%u", slot);
  if (!LittleFS.exists(dir_path)) return;

  Dir dir = LittleFS.openDir(dir_path);
  while (dir.next()) {
    String fname = String(dir_path) + "/" + dir.fileName();
    LittleFS.remove(fname);
  }
  LittleFS.rmdir(dir_path);
  saved_world_exists = false;
}

static void resetPoolAndGrid() {
  if (cfg.max_pool_slots < 24) cfg.max_pool_slots = 24;
  if (cfg.max_pool_slots > MAX_POOL_SLOTS) cfg.max_pool_slots = MAX_POOL_SLOTS;

  // Dynamic DRAM pool sizing: free & reallocate exact cfg.max_pool_slots when changed
  if (subchunk_pool == nullptr || allocated_pool_capacity != cfg.max_pool_slots) {
    if (directional_pool) { free(directional_pool); directional_pool = nullptr; }
    if (subchunk_pool != nullptr) {
      free(subchunk_pool);
      subchunk_pool = nullptr;
      allocated_pool_capacity = 0;
    }
    uint8_t target = cfg.max_pool_slots;
    while (target >= 16) {
      const size_t bytes = (size_t)target * sizeof(SubChunk);
      if (ESP.getFreeHeap() < bytes + EMERGENCY_FREE_HEAP_BYTES + 2048U) {
        target -= 4;
        continue;
      }
      subchunk_pool = (SubChunk *)malloc(bytes);
      if (subchunk_pool != nullptr) {
        allocated_pool_capacity = target;
        cfg.max_pool_slots = target;
        break;
      }
      target -= 4;
    }
  }

  active_pool_slots = allocated_pool_capacity;
  Serial.printf("[Pool] %d slots, %u bytes/slot, heap %u B\n",
                active_pool_slots, (unsigned)sizeof(SubChunk), ESP.getFreeHeap());
  if (!active_pool_slots) Serial.println(F("[Pool] Allocation failed: insufficient heap"));
  active_cols_xz    = cfg.cols_xz;
  active_sub_y      = cfg.world_h >> 3;
  active_world_w    = active_cols_xz * CHUNK_W;
  active_world_d    = active_cols_xz * CHUNK_W;
  active_world_h    = cfg.world_h;

  pool_free_mask = (active_pool_slots >= 64) ? ~0ULL : ((1ULL << active_pool_slots) - 1ULL);
  for (int cz = 0; cz < MAX_COLS_XZ; cz++) {
    for (int cx = 0; cx < MAX_COLS_XZ; cx++) {
      world_cols[cz][cx].nonempty_mask = 0;
      world_cols[cz][cx].dirty = 0;
      col_loaded_mask[cz][cx] = 0;
      for (int sy = 0; sy < MAX_SUB_Y; sy++) {
        world_cols[cz][cx].slot_idx[sy] = 0xFF;
      }
    }
  }
}

static void initNewWorld() {
  deleteSavedWorldSlot(cfg.world_slot);
  stream_offset_x = 0;
  stream_offset_z = 0;
  ring_origin_cx  = 0;
  ring_origin_cz  = 0;

  resetPoolAndGrid();

  // Set initial player horizontal spawn at center and stream nearby 3D sub-chunks first
  player.x = active_world_w * 0.5f + 0.5f;
  player.z = active_world_d * 0.5f + 0.5f;
  player.y = (float)(cfg.base_ground + 1);
  player.vy = 0.0f;
  player.on_ground = true;

  // Synchronously populate initial 3D bubble around spawn (closest first)
  update3DChunkStreaming(active_cols_xz * active_cols_xz * active_sub_y);

  int sx = (int)floorf(player.x);
  int sz = (int)floorf(player.z);
  for (int y = active_world_h - 1; y >= 0; y--) {
    uint8_t b = worldGetVoxel(sx, y, sz);
    if (b != BLOCK_AIR && b != BLOCK_WATER) {
      player.y = (float)(y + 1);
      break;
    }
  }
  saveFullWorldStateToFlash();
}

static bool continueSavedWorld() {
  if (!fs_ready) return false;
  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  if (!LittleFS.exists(path)) return false;

  File f = LittleFS.open(path, "r");
  if (!f || f.size() < sizeof(SavedWorldMeta)) { if (f) f.close(); return false; }
  SavedWorldMeta meta;
  f.read((uint8_t *)&meta, sizeof(meta));
  f.close();
  if (meta.magic != CFG_MAGIC) return false;

  cfg.world_h     = meta.world_h;
  cfg.cols_xz     = meta.cols_xz;
  cfg.base_ground = meta.base_ground;
  cfg.water_level = meta.water_level;
  saveConfig();

  stream_offset_x = meta.stream_offset_x;
  stream_offset_z = meta.stream_offset_z;
  ring_origin_cx  = 0;
  ring_origin_cz  = 0;

  resetPoolAndGrid();

  player.x     = meta.px;
  player.y     = meta.py;
  player.z     = meta.pz;
  player.yaw   = meta.yaw;
  player.pitch = meta.pitch;
  player.vy    = 0.0f;
  player.on_ground = true;

  // Synchronously stream initial 3D sub-chunk bubble around saved player position
  update3DChunkStreaming(active_cols_xz * active_cols_xz * active_sub_y);
  return true;
}

static void shiftWorldRing(int dcx, int dcz) {
  if (dcx != 0) {
    int outgoing_cx = (dcx > 0) ? 0 : (active_cols_xz - 1);
    for (int cz = 0; cz < active_cols_xz; cz++) {
      for (int sy = 0; sy < active_sub_y; sy++) unloadSubChunk(outgoing_cx, sy, cz);
    }
    stream_offset_x += dcx * CHUNK_W;
    ring_origin_cx = (ring_origin_cx + dcx + active_cols_xz) % active_cols_xz;
    int new_cx = (dcx > 0) ? (active_cols_xz - 1) : 0;
    for (int cz = 0; cz < active_cols_xz; cz++) {
      getRingLoadedMask(new_cx, cz) = 0;
    }
  }
  if (dcz != 0) {
    int outgoing_cz = (dcz > 0) ? 0 : (active_cols_xz - 1);
    for (int cx = 0; cx < active_cols_xz; cx++) {
      for (int sy = 0; sy < active_sub_y; sy++) unloadSubChunk(cx, sy, outgoing_cz);
    }
    stream_offset_z += dcz * CHUNK_W;
    ring_origin_cz = (ring_origin_cz + dcz + active_cols_xz) % active_cols_xz;
    int new_cz = (dcz > 0) ? (active_cols_xz - 1) : 0;
    for (int cx = 0; cx < active_cols_xz; cx++) {
      getRingLoadedMask(cx, new_cz) = 0;
    }
  }
}

// ============================================================================
// 6. SPECIALIZED HIERARCHICAL 3D DDA RAYCASTERS IN IRAM (H=16, H=24, H=32)
// ============================================================================
// Step 2 optimization (2D XZ Slab Inner Loop):
// Because rdy, stepY, deltaDistY, and initSideDistY are constant per scanline, the
// ray traverses horizontal Y-slabs (vy = const) from sideDistY - deltaDistY up to
// sideDistY. Inside each Y-slab, the inner loop performs a pure 2D XZ DDA (eliminating
// the 3-way X/Y/Z comparison on every step) while sampling the active sub-chunk directly.
// Return the largest proven-empty aligned XYZ cube containing this voxel.
// The existing vertical summaries encode exact occupancy at each Y level.
static inline int hddaEmptySize(const SubChunk &sc, int x, int y, int z) {
  if (!sc.y_summary) return 8;
  if (!(sc.y4[((z >> 2) << 1) | (x >> 2)] & (0x0FU << (y & 4)))) return 4;
  if (!(sc.y2[((z >> 1) << 2) | (x >> 1)] & (0x03U << (y & 6)))) return 2;
  if (!(sc.vertical_mask[(z << 3) | x] & (1U << y))) return 1;
  return 0;
}

// Advance a proven-empty cube. No voxel/slot lookup inside this loop.
// Tie priority Y, Z, X matches the original slab renderer. Count every
// boundary event so HDDA retains the classic ray-step limit.
static void hddaSkipCube(int size, int32_t &vx, int32_t &vy, int32_t &vz,
    int32_t &tx, int32_t &ty, int32_t &tz,
    int32_t dx, int32_t dy, int32_t dz, int32_t sx, int32_t sy, int32_t sz,
    int &steps, int max_steps, int &axis, int32_t &dist) {
  const int mask = ~(size - 1);
  const int x0 = vx & mask, y0 = vy & mask, z0 = vz & mask;
  do {
    if (ty <= tx && ty <= tz) {
      dist = ty; ty = (ty > INT32_MAX - dy) ? INT32_MAX : ty + dy; vy += sy; axis = 1;
    } else if (tx < tz) {
      dist = tx; tx = (tx > INT32_MAX - dx) ? INT32_MAX : tx + dx; vx += sx; axis = 0;
    } else {
      dist = tz; tz = (tz > INT32_MAX - dz) ? INT32_MAX : tz + dz; vz += sz; axis = 2;
    }
    ++steps;
  } while (steps < max_steps && (vx & mask) == x0 &&
           (vy & mask) == y0 && (vz & mask) == z0);
}

template <int WORLD_H_CONST, bool FOG_ENABLED>
static uint16_t IRAM_ATTR traceRaySpecialized(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    int32_t stepY, int32_t deltaDistY, int32_t initSideDistY,
    int max_steps,
    RayHit *out_hit = nullptr)
{
  const int32_t stepX = (rdx >= 0) ? 1 : -1;
  const int32_t stepZ = (rdz >= 0) ? 1 : -1;

  const uint32_t absX = (uint32_t)(rdx >= 0 ? rdx : -rdx);
  const uint32_t absZ = (uint32_t)(rdz >= 0 ? rdz : -rdz);
  const bool use_hdda = (renderer_mode == 0 && sweep_hierarchy);

  const int32_t deltaDistX = (absX < 16 || (use_hdda && absX < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absX);
  const int32_t deltaDistZ = (absZ < 16 || (use_hdda && absZ < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absZ);

  int32_t vx = eyeX >> FP_SHIFT;
  int32_t vy = eyeY >> FP_SHIFT;
  int32_t vz = eyeZ >> FP_SHIFT;

  const int32_t fracX = eyeX & (FP_ONE - 1);
  const int32_t fracZ = eyeZ & (FP_ONE - 1);

  int32_t sideDistX = (int32_t)(((int64_t)(stepX > 0 ? (FP_ONE - fracX) : fracX) * deltaDistX) >> FP_SHIFT);
  int32_t sideDistY = initSideDistY;
  int32_t sideDistZ = (int32_t)(((int64_t)(stepZ > 0 ? (FP_ONE - fracZ) : fracZ) * deltaDistZ) >> FP_SHIFT);

  const uint32_t boundW = (uint32_t)active_world_w;
  const uint32_t boundD = (uint32_t)active_world_d;

  int hit_axis = 0;
  int32_t dist_fp = 0;
  int steps_used = 0;

  // Outer loop: advance one horizontal Y-layer (vy = const) at a time
  while (steps_used < max_steps &&
         (uint32_t)vy < (uint32_t)WORLD_H_CONST &&
         (uint32_t)vx < boundW &&
         (uint32_t)vz < boundD)
  {
    const int sy = vy >> 3;
    const int ly = vy & 7;
    const int32_t t_slab_end = sideDistY;

    // Inner loop: pure 2D XZ DDA inside fixed Y-slab (no Y comparisons!)
    while (steps_used < max_steps) {
      const int cx = vx >> 3;
      const int cz = vz >> 3;
      const ChunkColumn &col = getRingColumn(cx, cz);

      if (use_hdda) {
        const int size = ((col.nonempty_mask >> sy) & 1U)
            ? hddaEmptySize(subchunk_pool[col.slot_idx[sy]], vx & 7, ly, vz & 7) : 8;
        if (sweep_diagnostics && !out_hit) ++sweep_stats.chunk_tests;
        if (size) {
          const int before = steps_used;
          hddaSkipCube(size, vx, vy, vz, sideDistX, sideDistY, sideDistZ,
                       deltaDistX, deltaDistY, deltaDistZ, stepX, stepY, stepZ,
                       steps_used, max_steps, hit_axis, dist_fp);
          if (sweep_diagnostics && !out_hit) {
            if (size > 1) ++sweep_stats.chunk_rejects;
            sweep_stats.skipped_cells += steps_used - before;
          }
          goto next_hdda_region;
        }
        if (sweep_diagnostics && !out_hit) ++sweep_stats.fine_cells;
      }

      if (((col.nonempty_mask >> sy) & 1U) == 0) {
        // Fast 8x8 2D macro-skip across empty sub-chunk within current Y-slab
        while ((vx >> 3) == cx && (vz >> 3) == cz) {
          if (sideDistX < sideDistZ) {
            if (sideDistX >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistX; sideDistX += deltaDistX; vx += stepX; hit_axis = 0;
          } else {
            if (sideDistZ >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistZ; sideDistZ += deltaDistZ; vz += stepZ; hit_axis = 2;
          }
          if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
          steps_used++;
        }
        continue;
      }

      const SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
      const uint8_t block = subchunkGetVoxel(sc, vx & 7, ly, vz & 7);

      if (block != BLOCK_AIR) {
        if (out_hit) {
          out_hit->hit      = true;
          out_hit->block_id = block;
          out_hit->vx       = (int16_t)vx;
          out_hit->vy       = (int16_t)vy;
          out_hit->vz       = (int16_t)vz;
          out_hit->nx       = (hit_axis == 0) ? (int8_t)(-stepX) : 0;
          out_hit->ny       = (hit_axis == 1) ? (int8_t)(-stepY) : 0;
          out_hit->nz       = (hit_axis == 2) ? (int8_t)(-stepZ) : 0;
        }

        int32_t u_fp = 0, v_fp = 0;
        if (hit_axis == 0) {
          u_fp = eyeZ + (int32_t)(((int64_t)dist_fp * rdz) >> 16);
          v_fp = eyeY + (int32_t)(((int64_t)dist_fp * rdy) >> 16);
        } else if (hit_axis == 1) {
          u_fp = eyeX + (int32_t)(((int64_t)dist_fp * rdx) >> 16);
          v_fp = eyeZ + (int32_t)(((int64_t)dist_fp * rdz) >> 16);
        } else {
          u_fp = eyeX + (int32_t)(((int64_t)dist_fp * rdx) >> 16);
          v_fp = eyeY + (int32_t)(((int64_t)dist_fp * rdy) >> 16);
        }

        const uint8_t tex_u = (uint8_t)((u_fp >> (FP_SHIFT - 4)) & 15);
        const uint8_t tex_v = (uint8_t)(15 - ((v_fp >> (FP_SHIFT - 4)) & 15));
        uint8_t pal_idx;
        if (hit_axis == 1 && stepY < 0) {
          pal_idx = top_atlas[block][(tex_v << 4) | tex_u];
        } else {
          pal_idx = tex_atlas[block][(tex_v << 4) | tex_u];
        }

        uint8_t shade = (hit_axis == 1) ? (stepY < 0 ? 0 : 3) : (hit_axis == 0 ? 1 : 2);
        if (FOG_ENABLED) {
          const int32_t dist_blocks = dist_fp >> FP_SHIFT;
          if (dist_blocks > 20 && shade < 3) shade++;
          if (dist_blocks > 28 && shade < 3) shade++;
        }

        return palette_lut[shade][pal_idx];
      }

      // Advance 1 step in 2D XZ until next crossing hits the Y-slab ceiling/floor
      if (sideDistX < sideDistZ) {
        if (sideDistX >= t_slab_end) break;
        dist_fp = sideDistX; sideDistX += deltaDistX; vx += stepX; hit_axis = 0;
      } else {
        if (sideDistZ >= t_slab_end) break;
        dist_fp = sideDistZ; sideDistZ += deltaDistZ; vz += stepZ; hit_axis = 2;
      }
      if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
      steps_used++;
    }

  advance_y_slab:
    dist_fp = sideDistY;
    sideDistY += deltaDistY;
    vy += stepY;
    hit_axis = 1;
    steps_used++;
  next_hdda_region:;
  }

ray_miss:
  if (out_hit) {
    out_hit->hit = false;
    out_hit->block_id = BLOCK_AIR;
  }

  return (rdy > 7500) ? palette_lut[0][24] : palette_lut[0][25];
}

static uint16_t traceCrosshairRay(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    RayHit *out_hit)
{
  const int32_t stepY = (rdy >= 0) ? 1 : -1;
  const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
  const bool use_hdda = (renderer_mode == 0 && sweep_hierarchy);
  const int32_t deltaDistY = (absY < 16 || (use_hdda && absY < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absY);
  const int32_t fracY = eyeY & (FP_ONE - 1);
  const int32_t initSideDistY = (int32_t)(((int64_t)(stepY > 0 ? (FP_ONE - fracY) : fracY) * deltaDistY) >> FP_SHIFT);

  if (cfg.world_h == 16) {
    return cfg.fog_enabled
      ? traceRaySpecialized<16, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<16, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  } else if (cfg.world_h == 24) {
    return cfg.fog_enabled
      ? traceRaySpecialized<24, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<24, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  } else {
    return cfg.fog_enabled
      ? traceRaySpecialized<32, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<32, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  }
}

template <int WORLD_H_CONST, bool FOG_ENABLED>
static void IRAM_ATTR renderStripsSpecialized(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t fwdX, int32_t fwdY, int32_t fwdZ,
    int32_t rightStepX, int32_t rightStepZ,
    int32_t upStepX, int32_t upStepY, int32_t upStepZ,
    int max_steps, bool draw_xhair, bool interlaced, uint8_t field_phase)
{
  const int y_step = interlaced ? 2 : 1;
  const int y_start = interlaced ? (field_phase & 1) : 0;
  const int32_t fracY = eyeY & (FP_ONE - 1);

  lcd.startWrite();
  for (int strip_y = y_start; strip_y < VIEW_H; strip_y += y_step) {
    uint16_t *dst = strip_buf;

    int py = strip_y;
    int32_t ny = (VIEW_H / 2) - py;

    int32_t rdx = fwdX + ny * upStepX - (SCREEN_W / 2) * rightStepX;
    int32_t rdy = fwdY + ny * upStepY;
    int32_t rdz = fwdZ + ny * upStepZ - (SCREEN_W / 2) * rightStepZ;

    // Shared Y-axis DDA setup computed once per scanline (saves 127 64-bit divisions per row)
    const int32_t stepY = (rdy >= 0) ? 1 : -1;
    const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
    const bool use_hdda = (renderer_mode == 0 && sweep_hierarchy);
    const int32_t deltaDistY = (absY < 16 || (use_hdda && absY < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absY);
    const int32_t initSideDistY = (int32_t)(((int64_t)(stepY > 0 ? (FP_ONE - fracY) : fracY) * deltaDistY) >> FP_SHIFT);

    for (int px = 0; px < SCREEN_W; px++) {
      *dst++ = traceRaySpecialized<WORLD_H_CONST, FOG_ENABLED>(
          eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, max_steps, nullptr);
      rdx += rightStepX;
      rdz += rightStepZ;
    }

    if (draw_xhair) {
      if (strip_y == (VIEW_H / 2)) {
        for (int dx = -3; dx <= 3; dx++) {
          strip_buf[(SCREEN_W / 2) + dx] = 0xFFFF;
        }
      } else if (strip_y >= (VIEW_H / 2 - 2) && strip_y <= (VIEW_H / 2 + 2)) {
        strip_buf[SCREEN_W / 2] = 0xFFFF;
      }
    }

    lcd.pushImage(0, strip_y, SCREEN_W, 1, strip_buf);
    if ((strip_y & 7) == 0) yield();
  }
  lcd.endWrite();
}


// ============================================================================
// Experimental fixed-point vertical sweep. Q12.20 positions/depth,
// Q16.16 directions. One XZ DDA per screen column.
// Intersect each unresolved ray's Y interval with a 32-bit occupancy mask.
// No floating point or division in the inner traversal loop.
// ============================================================================
static int32_t sweep_slope[VIEW_H];
static uint32_t sweep_inv_slope[VIEW_H]; // unsigned Q16.16 reciprocal

static inline uint32_t sweepOccupancy(const ChunkColumn &col, int lx, int lz) {
  uint32_t mask = 0;
  uint32_t resident = col.nonempty_mask;
  while (resident) {
    const int sy = __builtin_ctz(resident);
    resident &= resident - 1;
    const SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
    mask |= (uint32_t)sc->vertical_mask[(lz << 3) | lx] << (sy * 8);
  }
  return mask;
}

// Inclusive bit interval, clipped to the 32-bit world column.
static inline uint32_t sweepRange(int lo, int hi) {
  if (lo > hi || hi < 0 || lo > 31) return 0;
  if (lo < 0) lo = 0;
  if (hi > 31) hi = 31;
  return (~0U << lo) & (~0U >> (31 - hi));
}

static inline int32_t sweepDelta(int32_t d) {
  const uint32_t a = d < 0 ? -d : d;
  if (!a) return 0x3fffffff;
  const uint64_t q = (1ULL << 36) / a;
  return q > 0x3fffffffULL ? 0x3fffffff : (int32_t)q;
}

static inline uint16_t sweepShade(uint8_t block, int axis, int32_t slope,
                                  int32_t t, int32_t u, int32_t v, bool fog) {
  const int tu = (u >> (FP_SHIFT - 4)) & 15;
  const int tv = 15 - ((v >> (FP_SHIFT - 4)) & 15);
  const bool top = axis == 1 && slope < 0;
  const uint8_t pal = (top ? top_atlas : tex_atlas)[block][(tv << 4) | tu];
  int shade = axis == 1 ? (top ? 0 : 3) : (axis == 0 ? 1 : 2);
  if (fog) {
    if (t >= 21 * FP_ONE && shade < 3) ++shade;
    if (t >= 29 * FP_ONE && shade < 3) ++shade;
  }
  return palette_lut[shade][pal];
}

// Saturating advance of a boundary event sequence. No signed overflow.
static inline int32_t sweepAdvance(int32_t t, int32_t delta, int n) {
  const int64_t v = (int64_t)t + (int64_t)delta*n;
  return v >= 0x3fffffff ? 0x3fffffff : (int32_t)v;
}

static inline uint32_t sweepChunkY(const ChunkColumn &col, int size, int lx, int lz) {
  uint32_t mask = 0, bits = col.nonempty_mask;
  while (bits) {
    int sy = __builtin_ctz(bits); bits &= bits-1;
    const SubChunk &sc = subchunk_pool[col.slot_idx[sy]];
    const uint8_t summary = size == 8 ? sc.y_summary : size == 4 ? sc.y4[(lz >> 2)*2 + (lx >> 2)] : sc.y2[(lz >> 1)*4 + (lx >> 1)];
    mask |= (uint32_t)summary << (sy*8);
  }
  return mask;
}

template<bool HIER>
static void sweepColumn(int32_t ox, int32_t oy, int32_t oz,
                        int32_t dx, int32_t dz, int32_t slope_step,
                        uint16_t *dst, int max_steps, bool fog) {
  uint32_t pending[(VIEW_H + 31) / 32] = {};
  int remaining = VIEW_H;
  for (int py = 0; py < VIEW_H; ++py) {
    pending[py >> 5] |= 1U << (py & 31);
    dst[py] = sweep_slope[py] > 7500 ? palette_lut[0][24] : palette_lut[0][25];
  }
  int vx = ox >> FP_SHIFT, vz = oz >> FP_SHIFT;
  const int ey = oy >> FP_SHIFT;
  if ((unsigned)ey >= (unsigned)active_world_h) return;
  const int sx = dx >= 0 ? 1 : -1, sz = dz >= 0 ? 1 : -1;
  const int32_t ddx = sweepDelta(dx), ddz = sweepDelta(dz);
  const int32_t fx = ox & (FP_ONE - 1), fz = oz & (FP_ONE - 1);
  int32_t tx = !dx ? 0x3fffffff : (int32_t)(((int64_t)(sx > 0 ? FP_ONE-fx : fx)*ddx)>>FP_SHIFT);
  int32_t tz = !dz ? 0x3fffffff : (int32_t)(((int64_t)(sz > 0 ? FP_ONE-fz : fz)*ddz)>>FP_SHIFT);
  int32_t enter = 0;
  int axis = 0;
  const int64_t eye36 = (int64_t)oy * 65536;
  const int64_t ceiling36 = (int64_t)active_world_h << 36;
  int first = 0, last = VIEW_H - 1;
  const int32_t depthLimit = max_steps * FP_ONE;
  int cachedX[3] = {-1,-1,-1}, cachedZ[3] = {-1,-1,-1};
  for (int steps = 0; (HIER ? enter < depthLimit : steps < max_steps) && remaining &&
       (unsigned)vx < (unsigned)active_world_w &&
       (unsigned)vz < (unsigned)active_world_d; ++steps) {
    const int32_t next = tx < tz ? tx : tz;
    const int32_t exit = HIER && next > depthLimit ? depthLimit : next;
    if (exit > enter) {
      // Slopes decrease monotonically down the screen. Retire only rays
      // already outside the finite world at the ENTRY of this slab, so
      // intersections in the preceding slab cannot be lost.
      // The eye starts inside the world; an escaped ray cannot re-enter.
      if (enter > 0) {
        while (first <= last) {
          const uint32_t bit = 1U << (first & 31);
          uint32_t &word = pending[first >> 5];
          if (word & bit) {
            const int32_t slope = sweep_slope[first];
            if (slope <= 0 || eye36 + (int64_t)slope * enter < ceiling36) break;
            word &= ~bit;
            --remaining;
          }
          ++first;
        }
        while (last >= first) {
          const uint32_t bit = 1U << (last & 31);
          uint32_t &word = pending[last >> 5];
          if (word & bit) {
            const int32_t slope = sweep_slope[last];
            if (slope >= 0 || eye36 + (int64_t)slope * enter > 0) break;
            word &= ~bit;
            --remaining;
          }
          --last;
        }
        if (!remaining) break;
      }
      const ChunkColumn &col = getRingColumn(vx >> 3, vz >> 3);
      if (HIER) {
        bool jumped = false;
        constexpr int levels = 3;
        for (int level = 0; level < levels; ++level) {
          const int shift = 3-level, size = 1 << shift;
          const int cx = vx >> shift, cz = vz >> shift;
          if (cx == cachedX[level] && cz == cachedZ[level]) continue;
          cachedX[level] = cx; cachedZ[level] = cz;
          const uint32_t chunkY = sweepChunkY(col,size,vx&7,vz&7);
          if (sweep_diagnostics) ++sweep_stats.chunk_tests;
          const int nx = sx > 0 ? size-(vx&(size-1)) : (vx&(size-1))+1;
          const int nz = sz > 0 ? size-(vz&(size-1)) : (vz&(size-1))+1;
          const int32_t bx = sweepAdvance(tx,ddx,nx-1);
          const int32_t bz = sweepAdvance(tz,ddz,nz-1);
          const bool xWins = bx < bz;
          const int32_t boundary = xWins ? bx : bz;
          const int32_t end = boundary < depthLimit ? boundary : depthLimit;
          bool reject = !chunkY;
          if (!reject) {
            const int64_t lowA = eye36 + (int64_t)sweep_slope[last]*enter;
            const int64_t lowB = eye36 + (int64_t)sweep_slope[last]*end;
            const int64_t highA = eye36 + (int64_t)sweep_slope[first]*enter;
            const int64_t highB = eye36 + (int64_t)sweep_slope[first]*end;
            const int lo = (int)(((lowA < lowB ? lowA : lowB)-1)>>36);
            const int hi = (int)((highA > highB ? highA : highB)>>36);
            reject = !(chunkY & sweepRange(lo,hi));
          }
          if (!reject) continue;
          if (sweep_diagnostics) ++sweep_stats.chunk_rejects;
          if (boundary >= depthLimit) return;
          int ax = 0, az = 0;
          if (xWins) {
            ax = nx;
            if (tz <= boundary) az = 1 + (boundary-tz)/ddz;
          } else {
            az = nz;
            if (tx < boundary) ax = 1 + (boundary-1-tx)/ddx;
          }
          if (sweep_diagnostics) sweep_stats.skipped_cells += ax + az;
          vx += sx*ax; vz += sz*az;
          tx = sweepAdvance(tx,ddx,ax); tz = sweepAdvance(tz,ddz,az);
          enter = boundary; axis = xWins ? 0 : 2;
          jumped = true;
          break;
        }
        if (jumped) continue;
      }
      // Empty chunk columns cannot hit any pending ray. Advance through the
      // remainder of this 8x8 chunk with only the cheap XZ DDA recurrence.
      // Preserve the original step budget and tie ordering exactly.
      if (!HIER && !col.nonempty_mask) {
        const int cx = vx >> 3, cz = vz >> 3;
        do {
          if (sweep_diagnostics) ++sweep_stats.skipped_cells;
          enter = tx < tz ? tx : tz;
          if (tx < tz) { tx = tx > 0x3fffffff-ddx ? 0x3fffffff : tx+ddx; vx += sx; axis=0; }
          else         { tz = tz > 0x3fffffff-ddz ? 0x3fffffff : tz+ddz; vz += sz; axis=2; }
          if ((vx >> 3) != cx || (vz >> 3) != cz || steps+1 >= max_steps ||
              (unsigned)vx >= (unsigned)active_world_w || (unsigned)vz >= (unsigned)active_world_d) break;
          ++steps;
        } while (true);
        continue;
      }
      if (sweep_diagnostics) ++sweep_stats.fine_cells;
      const int budget = max_steps - steps - 1;
      const uint32_t occ = sweepOccupancy(col, vx & 7, vz & 7) & (HIER ? ~0U : sweepRange(ey-budget, ey+budget));
      if (occ) {
        // Exact Q36 endpoint numerators. Linear across screen rows.
        const int64_t baseA = eye36 + (int64_t)sweep_slope[0]*enter;
        const int64_t baseB = eye36 + (int64_t)sweep_slope[0]*exit;
        const int64_t stepA = (int64_t)slope_step*enter;
        const int64_t stepB = (int64_t)slope_step*exit;
        const int32_t sideU = axis == 0 ? oz + (int32_t)(((int64_t)dz*enter)>>16)
                                       : ox + (int32_t)(((int64_t)dx*enter)>>16);
        for (int word = first >> 5; word <= (last >> 5); ++word) {
          uint32_t candidates = pending[word];
          if (!candidates) continue;
          // All ray endpoints in this word lie between its extreme slopes.
          // Reject the entire packet if its conservative Y envelope is empty.
          const int lo_py = word*32 + __builtin_ctz(candidates);
          const int hi_py = word*32 + 31 - __builtin_clz(candidates);
          int prev = lo_py;
          int64_t ya = baseA - stepA*prev, yb = baseB - stepB*prev;
          const int64_t endA = ya - stepA*(hi_py-lo_py);
          const int64_t endB = yb - stepB*(hi_py-lo_py);
          const int lowY = (int)(((endA < endB ? endA : endB)-1) >> 36);
          const int highY = (int)((ya > yb ? ya : yb) >> 36);
          if (sweep_diagnostics) ++sweep_stats.packet_tests;
          if (!(occ & sweepRange(lowY, highY))) {
            if (sweep_diagnostics) ++sweep_stats.packet_rejects;
            continue;
          }
          if (sweep_diagnostics) sweep_stats.pixel_tests += __builtin_popcount(candidates);
          while (candidates) {
            const int bit = __builtin_ctz(candidates);
            candidates &= candidates-1;
            const int py = word*32+bit, gap = py-prev;
            ya -= stepA*gap; yb -= stepB*gap; prev = py;
            const int32_t slope = sweep_slope[py];
            // Half-open depth slab [enter,exit). Falling rays at an exact
            // entry boundary enter the lower voxel, except at the eye.
            const int a = (int)((ya - (slope < 0 && enter > 0 ? 1 : 0)) >> 36);
            const int b = (int)((yb - (slope > 0 ? 1 : 0)) >> 36);
            const uint32_t hit = occ & (slope < 0 ? sweepRange(b,a) : sweepRange(a,b));
            if (!hit) continue;
            const int vy = slope < 0 ? 31-__builtin_clz(hit) : __builtin_ctz(hit);
            int hitAxis = axis;
            int32_t t = enter, u = sideU, v = (int32_t)(ya >> 16);
            if (vy != a) {
              if (!slope) continue;
              const int32_t boundary = (vy + (slope < 0 ? 1 : 0))*FP_ONE;
              const uint32_t distance = slope < 0 ? oy-boundary : boundary-oy;
              const uint64_t tt = ((uint64_t)distance*sweep_inv_slope[py]) >> 16;
              if (tt >= (uint32_t)exit) continue;
              t = tt < (uint32_t)enter ? enter : (int32_t)tt;
              hitAxis = 1;
              u = ox + (int32_t)(((int64_t)dx*t)>>16);
              v = oz + (int32_t)(((int64_t)dz*t)>>16);
            }
            const SubChunk *sc = &subchunk_pool[col.slot_idx[vy>>3]];
            const uint8_t block = subchunkGetVoxel(sc,vx&7,vy&7,vz&7);
            dst[py] = sweepShade(block,hitAxis,slope,t,u,v,fog);
            pending[word] &= ~(1U<<bit);
            --remaining;
          }
        }
      }
    }
    if (HIER && exit >= depthLimit) break;
    enter = exit;
    if (tx < tz) { tx = tx > 0x3fffffff-ddx ? 0x3fffffff : tx+ddx; vx += sx; axis=0; }
    else         { tz = tz > 0x3fffffff-ddz ? 0x3fffffff : tz+ddz; vz += sz; axis=2; }
  }
}

static void renderVerticalSweep(int32_t ex, int32_t ey, int32_t ez, float cy, float sy,
                                float pitch, float fov, float aspect) {
  static_assert(VIEW_H <= SCREEN_W * STRIP_LINES, "Column must fit strip buffer");
  const int32_t slope_step = (int32_t)(2.0f*fov/VIEW_H*65536.0f + 0.5f);
  const int32_t slope0 = (int32_t)(tanf(pitch)*65536.0f) + (VIEW_H/2)*slope_step;
  for (int y=0; y<VIEW_H; ++y) {
    const int32_t d = slope0-y*slope_step;
    sweep_slope[y] = d;
    const uint32_t a = d < 0 ? -d : d;
    sweep_inv_slope[y] = a > 1 ? (uint32_t)((1ULL<<32)/a) : (a ? 0xffffffffU : 0);
  }
  const int step = cfg.interlaced_lcd ? 2 : 1;
  const int start = cfg.interlaced_lcd ? (lcd_interlace_phase & 1) : 0;
  const int32_t rightX = (int32_t)(-sy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  const int32_t rightZ = (int32_t)( cy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  int32_t dx = (int32_t)(cy*65536.0f)+(start-SCREEN_W/2)*rightX;
  int32_t dz = (int32_t)(sy*65536.0f)+(start-SCREEN_W/2)*rightZ;
  lcd.startWrite();
  for (int x=start; x<SCREEN_W; x+=step,dx+=rightX*step,dz+=rightZ*step) {
    if (sweep_hierarchy) sweepColumn<true>(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled);
    else sweepColumn<false>(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled);
    if (cfg.show_crosshair) {
      if (x == SCREEN_W/2) {
        for (int y=VIEW_H/2-2; y<=VIEW_H/2+2; ++y) strip_buf[y]=0xFFFF;
      } else if (abs(x-SCREEN_W/2)<=3) strip_buf[VIEW_H/2]=0xFFFF;
    }
    lcd.pushImage(x,0,1,VIEW_H,strip_buf);
    if (((x-start)&7)==0) yield();
  }
  lcd.endWrite();
}


// Set to 0 to compare against V21's scalar compact extraction.
#ifndef HORIZONTAL_SWAR_X
#define HORIZONTAL_SWAR_X 1
#endif

// Little-endian ESP8266: gather bit y of four adjacent bytes into bits 0..3.
// Unsigned multiplication intentionally wraps at 32 bits.
static inline uint32_t horizontalGather4(uint32_t word, unsigned y) {
  return ((((word >> y) & 0x01010101U) * 0x01020408U) >> 24) & 15U;
}

static inline uint8_t horizontalGatherX(const uint8_t *row, unsigned y) {
  uint32_t lo, hi;
  // memcpy avoids strict-aliasing violations. Rows are naturally aligned.
  memcpy(&lo, row, sizeof(lo));
  memcpy(&hi, row + 4, sizeof(hi));
  return (uint8_t)(horizontalGather4(lo, y) | (horizontalGather4(hi, y) << 4));
}

// Number of consecutive boundary events allowed by an inclusive time limit.
// Preserve sweepAdvance saturation and avoid division when the full run fits.
static inline int horizontalRunCount(int32_t t, int32_t delta,
                                     int32_t limit, int n) {
  if (n <= 0 || t > limit) return 0;
  if (n == 1 || limit >= 0x3fffffff ||
      sweepAdvance(t, delta, n - 1) <= limit) return n;
  return 1 + (limit - t) / delta;
}

// Experimental direct HSPI FIFO path; LCD owns the enclosing transaction.
// ESP8266 HSPI register offsets, not SPI0 (flash).
static inline volatile uint32_t &horizontalSPI(unsigned offset) {
  return *reinterpret_cast<volatile uint32_t *>(0x60000100UL + offset);
}
static inline void horizontalSPIWait() {
  while (horizontalSPI(0) & (1UL<<18)) {} // SPI_USR
}
static inline void horizontalSubmitPixels(const uint16_t *pixels, unsigned n) {
  horizontalSPIWait();
  // MSB-first wire bytes: RGB565 high byte then low byte.
  for (unsigned i=0;i<n;i+=2) {
    uint32_t a=pixels[i], b=i+1<n?pixels[i+1]:0;
    horizontalSPI(0x40+2*i) = ((a>>8)&255) | ((a&255)<<8) | ((b>>8)<<16) | ((b&255)<<24);
  }
  horizontalSPI(0x20) = (horizontalSPI(0x20) & ~(0x1ffUL<<17)) | ((n*16-1UL)<<17);
  __sync_synchronize();
  horizontalSPI(0) = 1UL<<18;
}

// Horizontal packet experiment: shared Y slabs, exact XZ crossings per lane.
// Directional masks permit skipping empty runs along either X or Z.
static void renderHorizontalSweep(int32_t ox, int32_t oy, int32_t oz,
    int32_t fx, int32_t fy, int32_t fz, int32_t rx, int32_t rz,
    int32_t ux, int32_t uy, int32_t uz) {
  const int stride = cfg.interlaced_lcd ? 2 : 1;
  const int start = cfg.interlaced_lcd ? (lcd_interlace_phase & 1) : 0;
  const int budget = cfg.max_ray_steps;
  const bool masks = sweep_hierarchy;
  struct Lane { int32_t dx,dz,tx,tz,ddx,ddz,x,z,t; int sx,sz,axis,steps; };
  // Allocate only the selected number of lanes on the heap, outside the ESP stack.
  Lane *l = new (std::nothrow) Lane[horizontal_width];
  if (!l) { bench_render_failed=true; Serial.println(F("H-Sweep: lane allocation failed; reduce packet width")); return; }
  lcd.startWrite();
  for (int py=start; py<VIEW_H; py+=stride) {
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx, bz=fz+ny*uz-SCREEN_W/2*rz;
    const int sy=dy<0?-1:1;
    const int32_t ddy=sweepDelta(dy);
    const int32_t fracY=oy&(FP_ONE-1);
    const int32_t firstY=dy ? (int32_t)(((int64_t)(sy>0?FP_ONE-fracY:fracY)*ddy)>>FP_SHIFT) : INT32_MAX;
    uint32_t savedUser=0, savedUser1=0, savedCtrl=0;
    if(horizontal_async) {
      lcd.setAddrWindow(0,py,SCREEN_W,1);
      horizontalSPIWait();
      digitalWrite(5,HIGH); // configured LCD D/C pin
      savedUser=horizontalSPI(0x1c); savedUser1=horizontalSPI(0x20); savedCtrl=horizontalSPI(0x08);
      horizontalSPI(0x1c)=(savedUser & ((1UL<<7)|(1UL<<6))) | (1UL<<27); // MOSI only, retain clock edge
      horizontalSPI(0x08)=savedCtrl & ~(1UL<<26); // MSB first within byte
    }
    for (int base=0;base<SCREEN_W;base+=horizontal_width) {
      const int n=SCREEN_W-base<horizontal_width?SCREEN_W-base:horizontal_width;
      uint32_t pending=n==32?UINT32_MAX:((1U<<n)-1);
      for(int i=0;i<n;++i) {
        Lane &a=l[i]; a.dx=bx+(base+i)*rx; a.dz=bz+(base+i)*rz;
        a.sx=a.dx<0?-1:1; a.sz=a.dz<0?-1:1;
        a.ddx=sweepDelta(a.dx); a.ddz=sweepDelta(a.dz);
        a.x=ox>>FP_SHIFT; a.z=oz>>FP_SHIFT;
        const int32_t qx=ox&(FP_ONE-1), qz=oz&(FP_ONE-1);
        a.tx=a.dx?(int32_t)(((int64_t)(a.sx>0?FP_ONE-qx:qx)*a.ddx)>>FP_SHIFT):INT32_MAX;
        a.tz=a.dz?(int32_t)(((int64_t)(a.sz>0?FP_ONE-qz:qz)*a.ddz)>>FP_SHIFT):INT32_MAX;
        a.t=0; a.axis=0; a.steps=0;
        strip_buf[base+i]=dy>7500?palette_lut[0][24]:palette_lut[0][25];
      }
      int vy=oy>>FP_SHIFT; int32_t ty=firstY;
      while(pending && (unsigned)vy<(unsigned)active_world_h) {
        // V24: group by aligned regions, largest first. Reject only within
        // the proven empty region and the current Y slab.
        uint8_t rejectSize[32] = {};
        if(horizontal_collective) {
          uint32_t remaining=pending;
          for(int shift=3; shift >= (horizontal_levels==3?1:3) && remaining; --shift) {
            uint32_t groups=remaining;
            while(groups) {
              const int j=__builtin_ctz(groups);
              const int gx=l[j].x>>shift, gz=l[j].z>>shift;
              uint32_t group=0, scan=groups;
              while(scan) {
                int k=__builtin_ctz(scan); scan&=scan-1;
                if((l[k].x>>shift)==gx && (l[k].z>>shift)==gz) group|=1U<<k;
              }
              groups&=~group;
              if(!(group&(group-1)) || (unsigned)l[j].x>=(unsigned)active_world_w || (unsigned)l[j].z>=(unsigned)active_world_d) continue;
              const ChunkColumn &c=getRingColumn(l[j].x>>3,l[j].z>>3);
              const unsigned slab=vy>>3, lx=l[j].x&7, lz=l[j].z&7;
              bool empty=!(c.nonempty_mask&(1U<<slab));
              if(!empty) {
                const SubChunk &sc=subchunk_pool[c.slot_idx[slab]];
                const uint8_t summary=shift==3?sc.y_summary:shift==2?sc.y4[(lz>>2)*2+(lx>>2)]:sc.y2[(lz>>1)*4+(lx>>1)];
                empty=!(summary&(1U<<(vy&7)));
              }
              if(sweep_diagnostics) ++sweep_stats.packet_tests;
              if(empty) {
                remaining&=~group;
                for(uint32_t bits=group;bits;bits&=bits-1) rejectSize[__builtin_ctz(bits)]=1U<<shift;
                if(sweep_diagnostics) { ++sweep_stats.packet_rejects; sweep_stats.pixel_tests+=__builtin_popcount(group); }
              }
            }
          }
        }
        unsigned todo=pending;
        while(todo) {
          const int i=__builtin_ctz(todo); todo&=todo-1;
          Lane &a=l[i];
          const int size=rejectSize[i], rejectMask=size?~(size-1):0;
          const int rejectX=a.x&rejectMask, rejectZ=a.z&rejectMask;
          while(a.steps<budget && (unsigned)a.x<(unsigned)active_world_w && (unsigned)a.z<(unsigned)active_world_d) {
            const int slab=vy>>3, ly=vy&7, lx=a.x&7, lz=a.z&7;
            const bool empty=size && (a.x&rejectMask)==rejectX && (a.z&rejectMask)==rejectZ;
            const SubChunk *sc=nullptr;
            if(!empty) {
              const ChunkColumn &col=getRingColumn(a.x>>3,a.z>>3);
              if(col.nonempty_mask&(1U<<slab)) sc=&subchunk_pool[col.slot_idx[slab]];
            }
            const bool alongX=a.tx<a.tz;
            unsigned occ=0;
            if(sc) {
              // Transpose only the requested line from the existing Y masks.
              if(masks && directional_pool) {
                const uint8_t *m = directional_pool + (sc-subchunk_pool)*128;
                occ = alongX ? m[ly*8+lz] : m[64+ly*8+lx];
              } else if(masks) {
#if HORIZONTAL_SWAR_X
                if (alongX) {
                  occ = horizontalGatherX(&sc->vertical_mask[lz*8], ly);
                } else
#endif
                {
                  const int offset=alongX?lz*8:lx;
                  const int stride=alongX?1:8;
                  for(int k=0;k<8;++k)
                    occ |= ((sc->vertical_mask[offset+k*stride] >> ly)&1U)<<k;
                }
              } else {
                occ = (sc->vertical_mask[lz*8+lx] & (1U<<ly))
                    ? (1U<<(alongX?lx:lz)) : 0;
              }
            }
            const int pos=alongX?lx:lz, dir=alongX?a.sx:a.sz;
            const bool solid=occ&(1U<<pos);
            if(sweep_diagnostics && !empty) ++sweep_stats.fine_cells;
            if(solid) {
              const uint8_t block=subchunkGetVoxel(sc,lx,ly,lz);
              const int32_t px=ox+(int32_t)(((int64_t)a.t*a.dx)>>16);
              const int32_t pz=oz+(int32_t)(((int64_t)a.t*a.dz)>>16);
              const int32_t yy=oy+(int32_t)(((int64_t)a.t*dy)>>16);
              strip_buf[base+i]=sweepShade(block,a.axis,dy,a.t,a.axis==0?pz:px,a.axis==1?pz:yy,cfg.fog_enabled);
              pending&=~(1U<<i); break;
            }
            if(a.tx>=ty && a.tz>=ty) {
              if(!dy) { pending&=~(1U<<i); break; }
              a.t=ty; a.axis=1; ++a.steps; break;
            }
            // Skip consecutive proven-empty cells on the next crossing axis.
            // Stop before another axis event, the chunk edge, or the ray budget.
            int run=1;
            if(empty) {
              const int local=pos&(size-1);
              run=dir>0?size-local:local+1;
            } else if(masks) {
              unsigned ahead=occ & (dir>0?(0xffU<<(pos+1)):((1U<<pos)-1));
              int target=ahead?(dir>0?__builtin_ctz(ahead):31-__builtin_clz(ahead)):(dir>0?8:-1);
              run=dir>0?target-pos:pos-target;
              if(sweep_diagnostics) ++sweep_stats.chunk_tests;
            }
            // X loses ties to Z; both axes lose ties to the Y slab.
            // Cap by the empty run, remaining budget, and competing event.
            const int cap = run < budget-a.steps ? run : budget-a.steps;
            int advanced;
            if (alongX) {
              const int32_t limit = (a.tz < ty ? a.tz : ty) - 1;
              advanced = horizontalRunCount(a.tx, a.ddx, limit, cap);
              if (advanced) {
                a.t = advanced == 1 ? a.tx : sweepAdvance(a.tx,a.ddx,advanced-1);
                a.tx = sweepAdvance(a.tx,a.ddx,advanced);
                a.x += a.sx*advanced; a.axis=0;
              }
            } else {
              const int32_t limit = a.tx < ty ? a.tx : ty-1;
              advanced = horizontalRunCount(a.tz, a.ddz, limit, cap);
              if (advanced) {
                a.t = advanced == 1 ? a.tz : sweepAdvance(a.tz,a.ddz,advanced-1);
                a.tz = sweepAdvance(a.tz,a.ddz,advanced);
                a.z += a.sz*advanced; a.axis=2;
              }
            }
            a.steps += advanced;
            if(sweep_diagnostics && advanced>1) { ++sweep_stats.chunk_rejects; sweep_stats.skipped_cells+=advanced-1; }
          }
          if(a.steps>=budget || (unsigned)a.x>=(unsigned)active_world_w || (unsigned)a.z>=(unsigned)active_world_d) pending&=~(1U<<i);
        }
        vy+=sy; ty=sweepAdvance(ty,ddy,1);
      }
      if(horizontal_async) {
        if(cfg.show_crosshair) for(int i=0;i<n;++i) {
          int x=base+i;
          if((py==VIEW_H/2 && abs(x-SCREEN_W/2)<=3) || (abs(py-VIEW_H/2)<=2 && x==SCREEN_W/2)) strip_buf[x]=0xffff;
        }
        horizontalSubmitPixels(strip_buf+base,n);
      }
    }
    if(cfg.show_crosshair) {
      if(py==VIEW_H/2) for(int x=-3;x<=3;++x) strip_buf[SCREEN_W/2+x]=0xffff;
      else if(abs(py-VIEW_H/2)<=2) strip_buf[SCREEN_W/2]=0xffff;
    }
    if(horizontal_async) {
      horizontalSPIWait(); horizontalSPI(0x1c)=savedUser; horizontalSPI(0x20)=savedUser1; horizontalSPI(0x08)=savedCtrl;
    } else lcd.pushImage(0,py,SCREEN_W,1,strip_buf);
    if(((py-start)&7)==0) yield();
  }
  lcd.endWrite();
  delete[] l;
}

// V25: packets split into X+/X-/Z+/Z- groups. Each group shares its
// dominant voxel coordinate; minor-axis boundary events retain DDA ordering.
template<bool Incremental, bool Footprint = false>
static void renderPlaneSweep(int32_t ox,int32_t oy,int32_t oz,
    int32_t fx,int32_t fy,int32_t fz,int32_t rx,int32_t rz,
    int32_t ux,int32_t uy,int32_t uz) {
  struct PlaneLane { int32_t dx,dz,tm,tn,ty,dm,dn,t; int n,y,sn,axis,steps; };
  PlaneLane *lanes=new(std::nothrow) PlaneLane[horizontal_width];
  if(!lanes) {bench_render_failed=true; return;}
  const int stride=cfg.interlaced_lcd?2:1, start=cfg.interlaced_lcd?(lcd_interlace_phase&1):0;
  const int budget=cfg.max_ray_steps;
  const int32_t inf=INT32_MAX;
  auto first=[&](int32_t o,int32_t d,int32_t delta)->int32_t {
    if(!d) return inf;
    const int32_t frac=o&(FP_ONE-1);
    return (int32_t)(((int64_t)(d>0?FP_ONE-frac:frac)*delta)>>FP_SHIFT);
  };
  auto advance=[&](int32_t t,int32_t delta)->int32_t {
    return t>=inf-delta?inf:t+delta;
  };
  lcd.startWrite();
  for(int py=start;py<VIEW_H;py+=stride) {
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    const int sy=dy<0?-1:1;
    const int32_t ddy=sweepDelta(dy), firstY=first(oy,dy,ddy);
    for(int base=0;base<SCREEN_W;base+=horizontal_width) {
      const int count=SCREEN_W-base<horizontal_width?SCREEN_W-base:horizontal_width;
      uint32_t groups[4]={};
      for(int i=0;i<count;++i) {
        PlaneLane &a=lanes[i]; a.dx=bx+(base+i)*rx; a.dz=bz+(base+i)*rz;
        const bool xmajor=abs(a.dx)>=abs(a.dz);
        const int32_t major=xmajor?a.dx:a.dz, minor=xmajor?a.dz:a.dx;
        const unsigned group=(xmajor?0:2)+(major<0?1:0);
        groups[group]|=1U<<i;
        a.dm=sweepDelta(major); a.dn=sweepDelta(minor);
        a.tm=first(xmajor?ox:oz,major,a.dm); a.tn=first(xmajor?oz:ox,minor,a.dn);
        a.ty=firstY;
        // Incremental mode stores minor event phases relative to the slab exit.
        if (Incremental) { a.tn-=a.tm; a.ty-=a.tm; }
        a.n=(xmajor?oz:ox)>>FP_SHIFT; a.y=oy>>FP_SHIFT;
        a.sn=minor<0?-1:1; a.t=0; a.axis=0; a.steps=0;
        strip_buf[base+i]=dy>7500?palette_lut[0][24]:palette_lut[0][25];
      }
      for(unsigned g=0;g<4;++g) {
        uint32_t pending=groups[g]; if(!pending) continue;
        const bool xm=g<2; const int sm=(g&1)?-1:1;
        int m=(xm?ox:oz)>>FP_SHIFT;
        const unsigned boundM=xm?active_world_w:active_world_d;
        const unsigned boundN=xm?active_world_d:active_world_w;
        // Cache the last visited aligned XZ chunk across lanes and planes.
        int cachedX=-1,cachedZ=-1; const ChunkColumn *col=nullptr;
        // A cached proven-empty 3D region can be reused across lanes.
        int emptyX=-1,emptyY=-1,emptyZ=-1,emptySize=0;
        while(pending && (unsigned)m<boundM) {
          // Conservative union of all lane cells in this major slab.
          // Use the same saturated event times as the reference renderer.
          bool slabEmpty=false;
          if (Footprint && (pending & (pending-1))) {
            int nlo=INT_MAX,nhi=INT_MIN,ylo=INT_MAX,yhi=INT_MIN;
            bool valid=true;
            uint32_t scan=pending;
            while(scan && valid) {
              const int i=__builtin_ctz(scan); scan&=scan-1;
              const PlaneLane &a=lanes[i];
              int en=a.n, ey=a.y;
              auto endpoint=[&](int &v,int sign,int32_t t,int32_t delta) {
                // Include ties conservatively, even when major wins the tie.
                for(int k=0;t!=inf && t<=a.tm;++k) {
                  if(k==4) return false; // expensive footprints fall back
                  v+=sign; t=advance(t,delta);
                }
                return true;
              };
              valid=endpoint(en,a.sn,a.tn,a.dn) && endpoint(ey,sy,a.ty,ddy);
              nlo= min(nlo,min(a.n,en)); nhi=max(nhi,max(a.n,en));
              ylo= min(ylo,min(a.y,ey)); yhi=max(yhi,max(a.y,ey));
            }
            // Only test small rectangles within one resident subchunk.
            if(valid && nlo>=0 && ylo>=0 && (unsigned)nhi<boundN &&
               (unsigned)yhi<(unsigned)active_world_h &&
               (nlo>>3)==(nhi>>3) && (ylo>>3)==(yhi>>3)) {
              const int cx=(xm?m:nlo)>>3, cz=(xm?nlo:m)>>3;
              if(cachedX!=cx || cachedZ!=cz) {cachedX=cx;cachedZ=cz;col=&getRingColumn(cx,cz);}
              const unsigned cy=ylo>>3;
              if(sweep_diagnostics) ++sweep_stats.packet_tests;
              slabEmpty=true;
              if(col->nonempty_mask & (1U<<cy)) {
                const SubChunk &sc=subchunk_pool[col->slot_idx[cy]];
                const unsigned ym=((1U<<((yhi&7)-(ylo&7)+1))-1U)<<(ylo&7);
                if(sc.y_summary & ym) {
                  for(int n=nlo;n<=nhi;++n) {
                    const int lx=(xm?m:n)&7,lz=(xm?n:m)&7;
                    if(sc.vertical_mask[lz*8+lx]&ym) {slabEmpty=false;break;}
                  }
                }
              }
              if(slabEmpty && sweep_diagnostics) {
                ++sweep_stats.packet_rejects;
                sweep_stats.pixel_tests+=__builtin_popcount(pending);
              }
            }
          }
          uint32_t todo=pending;
          while(todo) {
            const int i=__builtin_ctz(todo); todo&=todo-1;
            PlaneLane &a=lanes[i];
            while(a.steps<budget && (unsigned)a.n<boundN && (unsigned)a.y<(unsigned)active_world_h) {
              const int x=xm?m:a.n,z=xm?a.n:m,y=a.y;
              const int lx=x&7,ly=y&7,lz=z&7;
              bool empty=(Footprint && slabEmpty) || (emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ);
              if(Footprint && slabEmpty && sweep_diagnostics) ++sweep_stats.skipped_cells;
              const SubChunk *sc=nullptr;
              if(!empty) {
                if(cachedX!=(x>>3)||cachedZ!=(z>>3)) {cachedX=x>>3;cachedZ=z>>3;col=&getRingColumn(cachedX,cachedZ);}
                if(col->nonempty_mask&(1U<<(y>>3))) sc=&subchunk_pool[col->slot_idx[y>>3]];
                if(sweep_hierarchy) {
                  const int size=sc?hddaEmptySize(*sc,lx,ly,lz):8;
                  if(size) {emptySize=size;emptyX=x&~(size-1);emptyY=y&~(size-1);emptyZ=z&~(size-1);empty=true;}
                  if(sweep_diagnostics) {++sweep_stats.chunk_tests;if(size>1)++sweep_stats.chunk_rejects;}
                }
              }
              if(!empty && sc && (sc->vertical_mask[lz*8+lx]&(1U<<ly))) {
                const uint8_t block=subchunkGetVoxel(sc,lx,ly,lz);
                const int32_t px=ox+(int32_t)(((int64_t)a.t*a.dx)>>16);
                const int32_t pz=oz+(int32_t)(((int64_t)a.t*a.dz)>>16);
                const int32_t yy=oy+(int32_t)(((int64_t)a.t*dy)>>16);
                strip_buf[base+i]=sweepShade(block,a.axis,dy,a.t,a.axis==0?pz:px,a.axis==1?pz:yy,cfg.fog_enabled);
                pending&=~(1U<<i); break;
              }
              if(sweep_diagnostics && !empty) ++sweep_stats.fine_cells;
              // Relative phases are exact differences of V25's quantized
              // boundary depths, not rounded geometric slope estimates.
              if (Incremental) {
                const int32_t ceiling=inf-a.tm;
                if(a.ty<=0 && a.ty<=a.tn && a.ty!=ceiling) {
                  a.t=a.tm+a.ty;
                  a.ty=advance(a.t,ddy)-a.tm;
                  a.y+=sy; a.axis=1; ++a.steps;
                } else if(a.tn!=ceiling && (a.tn<0 || (xm && a.tn==0))) {
                  a.t=a.tm+a.tn;
                  a.tn=advance(a.t,a.dn)-a.tm;
                  a.n+=a.sn; a.axis=xm?2:0; ++a.steps;
                } else if(a.tm!=inf) {
                  a.t=a.tm;
                  const int32_t next=advance(a.tm,a.dm);
                  const int32_t shift=next-a.tm;
                  a.ty-=shift; a.tn-=shift; a.tm=next;
                  a.axis=xm?0:2; ++a.steps; break;
                } else {pending&=~(1U<<i);break;}
              } else {
              // Tie order: Y, Z, X, matching H-Sweep.
              if(a.ty<=a.tm && a.ty<=a.tn && a.ty!=inf) {
                a.t=a.ty; a.ty=advance(a.ty,ddy); a.y+=sy; a.axis=1; ++a.steps;
              } else if(a.tn!=inf && (a.tn<a.tm || (xm && a.tn==a.tm))) {
                a.t=a.tn; a.tn=advance(a.tn,a.dn); a.n+=a.sn; a.axis=xm?2:0; ++a.steps;
              } else if(a.tm!=inf) {
                a.t=a.tm; a.tm=advance(a.tm,a.dm); a.axis=xm?0:2; ++a.steps; break;
              } else {pending&=~(1U<<i);break;}
              }
            }
            if(a.steps>=budget || (unsigned)a.n>=boundN || (unsigned)a.y>=(unsigned)active_world_h) pending&=~(1U<<i);
          }
          m+=sm;
        }
      }
    }
    if(cfg.show_crosshair) {
      if(py==VIEW_H/2) for(int x=-3;x<=3;++x) strip_buf[SCREEN_W/2+x]=0xffff;
      else if(abs(py-VIEW_H/2)<=2) strip_buf[SCREEN_W/2]=0xffff;
    }
    lcd.pushImage(0,py,SCREEN_W,1,strip_buf);
    if(((py-start)&7)==0) yield();
  }
  lcd.endWrite(); delete[] lanes;
}

static const char* getBlockName(uint8_t id) {
  switch (id) {
    case BLOCK_BEDROCK:     return "BEDROCK";
    case BLOCK_STONE:       return "STONE";
    case BLOCK_DIRT:        return "DIRT";
    case BLOCK_GRASS:       return "GRASS";
    case BLOCK_SAND:        return "SAND";
    case BLOCK_WATER:       return "WATER";
    case BLOCK_WOOD:        return "WOOD";
    case BLOCK_LEAVES:      return "LEAVES";
    case BLOCK_COBBLESTONE: return "COBBLE";
    case BLOCK_PLANKS:      return "PLANKS";
    case BLOCK_CLOUD:       return "CLOUD";
    default:                return "SKY";
  }
}

// ============================================================================
// 7. CONFIG PERSISTENCE (EEPROM), DUAL AP+STA WI-FI & MENU UI
// ============================================================================
static void applyWorldPreset(uint8_t preset_id) {
  cfg.world_preset = preset_id % 4;
  if (cfg.world_preset == 0) {
    cfg.world_h = 32; cfg.cols_xz = 5; cfg.base_ground = 11; cfg.water_level = 9;
  } else if (cfg.world_preset == 1) {
    cfg.world_h = 16; cfg.cols_xz = 5; cfg.base_ground = 4;  cfg.water_level = 3;
  } else if (cfg.world_preset == 2) {
    cfg.world_h = 24; cfg.cols_xz = 6; cfg.base_ground = 8;  cfg.water_level = 6;
  } else {
    cfg.world_h = 32; cfg.cols_xz = 6; cfg.base_ground = 13; cfg.water_level = 10;
  }
}

static void setDefaultConfig() {
  cfg.magic          = CFG_MAGIC;
  cfg.max_pool_slots = 40;
  cfg.play_mode      = 1;
  cfg.world_slot     = 0;
  applyWorldPreset(0);
  cfg.fov_pct        = 72;
  cfg.max_ray_steps  = 44;
  cfg.fog_enabled    = true;
  cfg.show_crosshair = true;
  cfg.interlaced_lcd = true;
  cfg.wifi_mode      = 0;
  strncpy(cfg.sta_ssid, DEFAULT_STA_SSID, sizeof(cfg.sta_ssid) - 1);
  strncpy(cfg.sta_pass, DEFAULT_STA_PASS, sizeof(cfg.sta_pass) - 1);
}

static void loadConfig() {
  EEPROM.begin(sizeof(EngineConfig) + 8);
  EEPROM.get(0, cfg);
  const uint8_t modeByte = EEPROM.read(sizeof(EngineConfig));
  renderer_mode = (modeByte == 2 || modeByte == 3 || modeByte == 4 || modeByte == 5) ? modeByte : (modeByte == 1 || modeByte == 0xA9 || modeByte == 0xA8 || modeByte == 0xA7) ? 1 : 0;
  // Compatibility: old builds encoded Sweep/Hier in modeByte; spare byte stores the shared hierarchy toggle.
  const uint8_t hierarchyByte = EEPROM.read(sizeof(EngineConfig) + 1);
  if (modeByte == 0xA7 || modeByte == 0xA8 || modeByte == 0xA9) {
    sweep_hierarchy = renderer_mode == 1 ? modeByte != 0xA7 : hierarchyByte != 0xA0;
  } else {
    sweep_hierarchy = hierarchyByte != 0xA0;
  }
  vertical_sweep = renderer_mode == 1;
  if (cfg.magic != CFG_MAGIC ||
      cfg.play_mode > 2 ||
      (cfg.world_h != 16 && cfg.world_h != 24 && cfg.world_h != 32) ||
      cfg.cols_xz < 4 || cfg.cols_xz > 6 ||
      cfg.max_pool_slots < 24 || cfg.max_pool_slots > MAX_POOL_SLOTS) {
    setDefaultConfig();
    renderer_mode = 0;
    sweep_hierarchy = true;
    vertical_sweep = false;
    EEPROM.write(sizeof(EngineConfig), 0);
    EEPROM.write(sizeof(EngineConfig) + 1, 0xA1);
    EEPROM.put(0, cfg);
    EEPROM.commit();
  }
}

static void saveConfig() {
  cfg.magic = CFG_MAGIC;
  EEPROM.write(sizeof(EngineConfig), renderer_mode);
  EEPROM.write(sizeof(EngineConfig) + 1, sweep_hierarchy ? 0xA1 : 0xA0);
  EEPROM.put(0, cfg);
  EEPROM.commit();
}

static void applyWorldHeightPreset(uint8_t new_h) {
  cfg.world_h = new_h;
  if (new_h == 16) {
    cfg.base_ground = 4; cfg.water_level = 3;
  } else if (new_h == 24) {
    cfg.base_ground = 8; cfg.water_level = 6;
  } else {
    cfg.base_ground = 11; cfg.water_level = 9;
  }
}

static void applyWifiConfig() {
  WiFi.disconnect(false);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.persistent(true);

  bool want_sta = (cfg.wifi_mode == 0 || cfg.wifi_mode == 2) && (cfg.sta_ssid[0] != '\0');
  bool want_ap  = (cfg.wifi_mode == 0 || cfg.wifi_mode == 1);

  if (want_sta && want_ap) WiFi.mode(WIFI_AP_STA);
  else if (want_sta) WiFi.mode(WIFI_STA);
  else { WiFi.mode(WIFI_AP); want_ap = true; }

  if (want_ap) {
    WiFi.softAP(AP_SSID, AP_PASS);
    IPAddress ap_ip = WiFi.softAPIP();
    snprintf(ws_ctrl.ap_ip_str, sizeof(ws_ctrl.ap_ip_str), "%u.%u.%u.%u",
             ap_ip[0], ap_ip[1], ap_ip[2], ap_ip[3]);
  } else {
    strncpy(ws_ctrl.ap_ip_str, "Disabled", sizeof(ws_ctrl.ap_ip_str));
  }

  ws_ctrl.sta_connected  = false;
  ws_ctrl.sta_connecting = want_sta;
  ws_ctrl.sta_start_ms   = millis();
  strncpy(ws_ctrl.sta_ip_str, want_sta ? "Connecting..." : "Not Set", sizeof(ws_ctrl.sta_ip_str));

  if (want_sta) {
    WiFi.begin(cfg.sta_ssid, cfg.sta_pass);
  }
}

static void pollWifiStatusAsync() {
  if (!ws_ctrl.sta_connecting && !ws_ctrl.sta_connected) return;

  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) {
    if (!ws_ctrl.sta_connected) {
      ws_ctrl.sta_connected  = true;
      ws_ctrl.sta_connecting = false;
      IPAddress sta_ip = WiFi.localIP();
      snprintf(ws_ctrl.sta_ip_str, sizeof(ws_ctrl.sta_ip_str), "%u.%u.%u.%u",
               sta_ip[0], sta_ip[1], sta_ip[2], sta_ip[3]);
      menu_dirty = true;
      menu_sync_req = true;
    }
  } else if (ws_ctrl.sta_connecting && (millis() - ws_ctrl.sta_start_ms) > 8000) {
    ws_ctrl.sta_connecting = false;
    ws_ctrl.sta_connected  = false;
    strncpy(ws_ctrl.sta_ip_str, "Failed/Timeout", sizeof(ws_ctrl.sta_ip_str));
    if (cfg.wifi_mode == 2) {
      WiFi.mode(WIFI_AP_STA);
      WiFi.softAP(AP_SSID, AP_PASS);
      IPAddress ap_ip = WiFi.softAPIP();
      snprintf(ws_ctrl.ap_ip_str, sizeof(ws_ctrl.ap_ip_str), "%u.%u.%u.%u",
               ap_ip[0], ap_ip[1], ap_ip[2], ap_ip[3]);
    }
    menu_dirty = true;
    menu_sync_req = true;
  }
}

static void onAsyncWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                           AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_DISCONNECT:
      ws_ctrl.client_count = (uint8_t)server->count();
      if (ws_ctrl.client_count == 0) { ws_ctrl.key_mask = 0; bench_cancel=true; }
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

      char msg[80];
      size_t copy_len = (len < sizeof(msg) - 1) ? len : (sizeof(msg) - 1);
      memcpy(msg, data, copy_len);
      msg[copy_len] = '\0';

      if (bench_hold && msg[0]!='J' && !(msg[0]=='P' && !msg[1])) return;
      if (msg[0] == 'P' && msg[1] == '\0') {
        client->text("P");
      } else if (msg[0] == 'R' && msg[1] == ':' && msg[2] >= '0' && msg[2] <= '5' && msg[3] == '\0') {
        requested_renderer = msg[2] - '0'; // apply only between frames
      } else if (strcmp(msg,"J:stop")==0) {
        bench_cancel=true;
      } else if (msg[0]=='J' && msg[1]==':') {
        BenchRequest r;
        if(sscanf(msg+2,"%u,%u,%u,%u,%u,%u,%u,%u",&r.id,&r.mode,&r.hierarchy,&r.storage,&r.width,&r.levels,&r.fifo,&r.ms)==8 &&
          r.mode<=5 && r.hierarchy<=1 && r.storage<=1 && (r.width==4||r.width==8||r.width==16||r.width==32) &&
          (r.levels==0||r.levels==1||r.levels==3) && r.fifo<=1 && r.ms>=1000 && r.ms<=60000) {
          bench_request=r; bench_requested=true;
        }
      } else if (msg[0]=='V' && !msg[1]) {
        requested_levels=!requested_levels;
      } else if (msg[0] == 'W' && !msg[1]) {
        requested_packet_width = !requested_packet_width;
      } else if (msg[0] == 'C' && !msg[1]) {
        requested_collective = !requested_collective;
      } else if (msg[0] == 'F' && !msg[1]) {
        requested_async = !requested_async;
      } else if (msg[0] == 'X' && msg[1] == '\0') {
        requested_mask_toggle = !requested_mask_toggle;
      } else if (msg[0] == 'H' && msg[1] == '\0') {
        requested_hierarchy_toggle = !requested_hierarchy_toggle;
      } else if (msg[0] == 'T' && msg[1] == '\0') {
        requested_stats_toggle = !requested_stats_toggle;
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
          if (app_state == STATE_PLAYING) {
            saveFullWorldStateToFlash();
            app_state = STATE_MENU_MAIN;
            menu_cursor = 0;
            menu_dirty = true;
          } else if (app_state != STATE_SPLASH) {
            if (!continueSavedWorld()) initNewWorld();
            lcd.fillScreen(TFT_BLACK);
            app_state = STATE_PLAYING;
          }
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
      }
      break;
    }

    default:
      break;
  }
}

static void initWifiAndWebSocket() {
  applyWifiConfig();
  ws_server.onEvent(onAsyncWsEvent);
  http_server.addHandler(&ws_server);
  http_server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", CONTROLLER_HTML);
  });
  http_server.begin();
}

// ============================================================================
// 8. SPLASH SCREEN & INTERACTIVE ST7735 MENU SYSTEM
// ============================================================================
static void drawSplashScreen() {
  lcd.fillScreen(rgb565(8, 12, 21));
  lcd.fillRect(48, 14, 32, 10, rgb565(34, 197, 94));
  lcd.fillRect(48, 24, 32, 20, rgb565(138, 76, 24));
  lcd.drawRect(48, 14, 32, 30, TFT_WHITE);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_CYAN, rgb565(8, 12, 21));
  lcd.setCursor(18, 52);
  lcd.print("ESP VOXEL ENGINE");

  lcd.setTextColor(TFT_GREENYELLOW, rgb565(8, 12, 21));
  lcd.setCursor(16, 65);
  lcd.print("DDA + WebGL v2.6");

  lcd.setTextColor(TFT_LIGHTGREY, rgb565(8, 12, 21));
  lcd.setCursor(14, 96);
  lcd.printf("Free DRAM: %u KB", ESP.getFreeHeap() / 1024);

  lcd.setTextColor(TFT_YELLOW, rgb565(8, 12, 21));
  lcd.setCursor(22, 114);
  lcd.print("Loading Menu...");
}

static void drawMenuHeader(const char* title) {
  lcd.fillScreen(rgb565(10, 15, 28));
  lcd.fillRect(0, 0, SCREEN_W, 16, rgb565(20, 35, 60));
  lcd.drawFastHLine(0, 16, SCREEN_W, TFT_CYAN);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_CYAN, rgb565(20, 35, 60));
  lcd.setCursor(6, 4);
  lcd.print(title);
}

static void drawMenuItem(int idx, int y, const char* label, const char* val = nullptr) {
  bool sel = (menu_cursor == idx);
  uint16_t bg = sel ? rgb565(16, 185, 129) : rgb565(10, 15, 28);
  uint16_t fg = sel ? TFT_BLACK : TFT_WHITE;
  if (sel) {
    lcd.fillRect(4, y - 2, SCREEN_W - 8, 13, bg);
  }
  lcd.setTextColor(fg, bg);
  lcd.setCursor(8, y);
  lcd.print(sel ? "> " : "  ");
  lcd.print(label);
  if (val) {
    int vx = SCREEN_W - (int)strlen(val) * 6 - 8;
    lcd.setCursor(vx, y);
    lcd.print(val);
  }
}

static void renderMenuScreen() {
  if (!menu_dirty) return;
  menu_dirty = false;

  if (app_state == STATE_MENU_MAIN) {
    drawMenuHeader("MINESPCLONE MENU");
    drawMenuItem(0, 22, "Play Game");
    drawMenuItem(1, 36, "Engine Settings");
    drawMenuItem(2, 50, "Render Settings");
    drawMenuItem(3, 64, "Wi-Fi Settings");

    lcd.drawFastHLine(0, 80, SCREEN_W, TFT_DARKGREY);
    lcd.setTextColor(TFT_GREENYELLOW, rgb565(10, 15, 28));
    lcd.setCursor(6, 84);
    lcd.printf("STA: %s", ws_ctrl.sta_ip_str);

    lcd.setTextColor(TFT_ORANGE, rgb565(10, 15, 28));
    lcd.setCursor(6, 95);
    lcd.printf("AP : %s", ws_ctrl.ap_ip_str);

    const char* m_short = (cfg.play_mode == 0) ? "LCD" : ((cfg.play_mode == 2) ? "L+S" : "SRV");
    lcd.setTextColor(TFT_LIGHTGREY, rgb565(10, 15, 28));
    lcd.setCursor(6, 107);
    lcd.printf("Mode:%s %uKB", m_short, ESP.getFreeHeap() / 1024);
    lcd.setCursor(6, 117);
    lcd.printf("WS:%u", ws_ctrl.client_count);
  }
  else if (app_state == STATE_MENU_PLAY) {
    drawMenuHeader("PLAY GAME");
    char buf[20];
    snprintf(buf, sizeof(buf), "Slot %u", cfg.world_slot + 1);
    drawMenuItem(0, 20, "Save Slot", buf);
    const char* m_name = (cfg.play_mode == 0) ? "LCD Only" : ((cfg.play_mode == 2) ? "LCD+Srv" : "Server");
    drawMenuItem(1, 33, "Run Mode", m_name);
    drawMenuItem(2, 46, saved_world_exists ? "Continue World" : "Continue (New)");
    drawMenuItem(3, 59, "New World >");
    drawMenuItem(4, 72, "< Back to Main");

    lcd.drawFastHLine(0, 86, SCREEN_W, TFT_DARKGREY);
    lcd.setTextColor(TFT_CYAN, rgb565(10, 15, 28));
    lcd.setCursor(6, 91);
    lcd.printf("Flash %s | S%u:%s", fs_ready ? "OK" : "NO",
               cfg.world_slot + 1, saved_world_exists ? "Saved" : "Empty");
    lcd.setCursor(6, 104);
    lcd.print(cfg.play_mode == 0 ? "LCD + Remote Ctrl" : "WebGL 3D + Sync");
  }
  else if (app_state == STATE_MENU_NEW_WORLD) {
    drawMenuHeader("NEW WORLD & PRESETS");
    const char* p_names[4] = { "Bal 40x32", "Sky 40x16", "Wide48x24", "Tall48x32" };
    char buf[16];

    drawMenuItem(0, 20, "Preset", p_names[cfg.world_preset % 4]);
    snprintf(buf, sizeof(buf), "%d blk", cfg.world_h);
    drawMenuItem(1, 33, "Vert Height", buf);
    snprintf(buf, sizeof(buf), "%dx%d", cfg.cols_xz * 8, cfg.cols_xz * 8);
    drawMenuItem(2, 46, "Horiz Size", buf);
    snprintf(buf, sizeof(buf), "%d", cfg.base_ground);
    drawMenuItem(3, 59, "Ground Hgt", buf);
    snprintf(buf, sizeof(buf), "%d", cfg.water_level);
    drawMenuItem(4, 72, "Water Level", buf);
    drawMenuItem(5, 86, "START NEW WORLD!");
    drawMenuItem(6, 99, "< Back to Play Menu");

    lcd.setTextColor(TFT_CYAN, rgb565(10, 15, 28));
    lcd.setCursor(6, 114);
    lcd.printf("Sky room: %d blk", cfg.world_h - cfg.base_ground);
  }
  else if (app_state == STATE_MENU_ENGINE) {
    drawMenuHeader("ENGINE / DRAM TWEAK");
    char buf[16];
    snprintf(buf, sizeof(buf), "%d slots", cfg.max_pool_slots);
    drawMenuItem(0, 24, "Slab Pool", buf);
    drawMenuItem(1, 40, "< Back to Main");

    uint32_t pool_kb = (cfg.max_pool_slots * sizeof(SubChunk)) / 1024;
    lcd.drawFastHLine(0, 62, SCREEN_W, TFT_DARKGREY);
    lcd.setTextColor(TFT_GREENYELLOW, rgb565(10, 15, 28));
    lcd.setCursor(6, 70);
    lcd.printf("Pool RAM: ~%u KB", pool_kb);
    lcd.setTextColor(TFT_LIGHTGREY, rgb565(10, 15, 28));
    lcd.setCursor(6, 84);
    lcd.printf("Free Heap: %u KB", ESP.getFreeHeap() / 1024);
    lcd.setCursor(6, 98);
    lcd.print("Hi = denser terrain;");
    lcd.setCursor(6, 109);
    lcd.print("Lo = more Wi-Fi RAM.");
  }
  else if (app_state == STATE_MENU_RENDER) {
    drawMenuHeader("RENDERING SETTINGS");
    char buf[16];
    snprintf(buf, sizeof(buf), "%d%%", cfg.fov_pct);
    drawMenuItem(0, 20, "Camera FOV", buf);
    snprintf(buf, sizeof(buf), "%d", cfg.max_ray_steps);
    drawMenuItem(1, 33, (renderer_mode == 1 && sweep_hierarchy) ? "Max Depth" : "Max Ray Steps", buf);
    drawMenuItem(2, 46, "Distance Fog", cfg.fog_enabled ? "ON" : "OFF");
    drawMenuItem(3, 59, "Crosshair", cfg.show_crosshair ? "ON" : "OFF");
    drawMenuItem(4, 72, "LCD Interlace", cfg.interlaced_lcd ? "ON(2x)" : "OFF");
    drawMenuItem(5, 85, "Renderer", rendererName());
    drawMenuItem(6, 98, "Hierarchy", sweep_hierarchy ? "ON" : "OFF");
    drawMenuItem(7, 111, "< Back to Main");
  }
  else if (app_state == STATE_MENU_WIFI) {
    drawMenuHeader("WI-FI SETTINGS");
    const char* mode_lbl = (cfg.wifi_mode == 0) ? "AP+STA" : ((cfg.wifi_mode == 1) ? "AP Only" : "STA Only");
    drawMenuItem(0, 22, "Wi-Fi Mode", mode_lbl);
    drawMenuItem(1, 36, "Reconnect Wi-Fi");
    drawMenuItem(2, 50, "< Back to Main");

    lcd.drawFastHLine(0, 68, SCREEN_W, TFT_DARKGREY);
    lcd.setTextColor(TFT_GREENYELLOW, rgb565(10, 15, 28));
    lcd.setCursor(6, 74);
    lcd.printf("STA: %s", ws_ctrl.sta_ip_str);
    lcd.setTextColor(TFT_ORANGE, rgb565(10, 15, 28));
    lcd.setCursor(6, 86);
    lcd.printf("AP : %s", ws_ctrl.ap_ip_str);
    lcd.setTextColor(TFT_LIGHTGREY, rgb565(10, 15, 28));
    lcd.setCursor(6, 98);
    lcd.printf("SSID: %s", cfg.sta_ssid[0] ? cfg.sta_ssid : "(none)");
    lcd.setCursor(6, 112);
    lcd.print("Saved in EEPROM/Web");
  }
}

static void handleMenuAction(int nav_dir, int adj_dir, bool select_pressed) {
  int max_items = 4;
  if (app_state == STATE_MENU_PLAY)      max_items = 5;
  if (app_state == STATE_MENU_NEW_WORLD) max_items = 7;
  if (app_state == STATE_MENU_ENGINE)    max_items = 2;
  if (app_state == STATE_MENU_RENDER)    max_items = 8;
  if (app_state == STATE_MENU_WIFI)      max_items = 3;

  if (nav_dir != 0) {
    menu_cursor = (menu_cursor + nav_dir + max_items) % max_items;
    menu_dirty = true;
    menu_sync_req = true;
  }

  if (adj_dir == 0 && !select_pressed) return;
  int delta = (adj_dir != 0) ? adj_dir : 1;

  if (app_state == STATE_MENU_MAIN) {
    if (!select_pressed) return;
    if (menu_cursor == 0) {
      refreshSavedWorldFlag();
      app_state = STATE_MENU_PLAY;
      menu_cursor = saved_world_exists ? 2 : 3;
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1) {
      app_state = STATE_MENU_ENGINE; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2) {
      app_state = STATE_MENU_RENDER; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 3) {
      app_state = STATE_MENU_WIFI; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_PLAY) {
    if (menu_cursor == 0) {
      cfg.world_slot = (cfg.world_slot + (delta > 0 ? 1 : 2)) % 3;
      saveConfig(); refreshSavedWorldFlag(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1) {
      cfg.play_mode = (cfg.play_mode + (delta > 0 ? 1 : 2)) % 3;
      saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2 && select_pressed) {
      if (!continueSavedWorld()) initNewWorld();
      lcd.fillScreen(TFT_BLACK);
      app_state = STATE_PLAYING; menu_sync_req = true;
    } else if (menu_cursor == 3 && select_pressed) {
      app_state = STATE_MENU_NEW_WORLD; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 4 && select_pressed) {
      app_state = STATE_MENU_MAIN; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_NEW_WORLD) {
    if (menu_cursor == 0) {
      applyWorldPreset((cfg.world_preset + (delta > 0 ? 1 : 3)) % 4);
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1) {
      uint8_t next_h = (cfg.world_h == 16) ? (delta > 0 ? 24 : 32)
                     : (cfg.world_h == 24) ? (delta > 0 ? 32 : 16)
                                           : (delta > 0 ? 16 : 24);
      applyWorldHeightPreset(next_h);
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2) {
      cfg.cols_xz += delta;
      if (cfg.cols_xz < 4) cfg.cols_xz = 6;
      if (cfg.cols_xz > 6) cfg.cols_xz = 4;
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 3) {
      int max_g = cfg.world_h - 6;
      int next_g = (int)cfg.base_ground + delta;
      if (next_g < 3) next_g = max_g;
      if (next_g > max_g) next_g = 3;
      cfg.base_ground = (uint8_t)next_g;
      if (cfg.water_level > cfg.base_ground) cfg.water_level = cfg.base_ground - 1;
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 4) {
      int max_w = cfg.world_h - 5;
      int next_w = (int)cfg.water_level + delta;
      if (next_w < 1) next_w = max_w;
      if (next_w > max_w) next_w = 1;
      cfg.water_level = (uint8_t)next_w;
      menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 5 && select_pressed) {
      saveConfig();
      initNewWorld();
      lcd.fillScreen(TFT_BLACK);
      app_state = STATE_PLAYING; menu_sync_req = true;
    } else if (menu_cursor == 6 && select_pressed) {
      app_state = STATE_MENU_PLAY; menu_cursor = 3; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_ENGINE) {
    if (menu_cursor == 0) {
      int next_slots = (int)cfg.max_pool_slots + delta * 4;
      if (next_slots < 24) next_slots = 48;
      if (next_slots > 48) next_slots = 24;
      cfg.max_pool_slots = (uint8_t)next_slots;
      saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1 && select_pressed) {
      app_state = STATE_MENU_MAIN; menu_cursor = 1; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_RENDER) {
    if (menu_cursor == 0) {
      int f = (int)cfg.fov_pct + delta * 4;
      if (f < 56) f = 96; if (f > 96) f = 56;
      cfg.fov_pct = (uint8_t)f; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1) {
      int s = (int)cfg.max_ray_steps + delta * 4;
      if (s < 24) s = 56; if (s > 56) s = 24;
      cfg.max_ray_steps = (uint8_t)s; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2) {
      cfg.fog_enabled = !cfg.fog_enabled; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 3) {
      cfg.show_crosshair = !cfg.show_crosshair; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 4) {
      cfg.interlaced_lcd = !cfg.interlaced_lcd; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 5) {
      renderer_mode = (renderer_mode + 1U) % 6U;
      vertical_sweep = renderer_mode == 1; lcd_interlace_phase = 0; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 6) {
      sweep_hierarchy = !sweep_hierarchy; lcd_interlace_phase = 0; saveConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 7 && select_pressed) {
      app_state = STATE_MENU_MAIN; menu_cursor = 2; menu_dirty = true; menu_sync_req = true;
    }
  }
  else if (app_state == STATE_MENU_WIFI) {
    if (menu_cursor == 0) {
      cfg.wifi_mode = (cfg.wifi_mode + (delta > 0 ? 1 : 2)) % 3;
      saveConfig(); applyWifiConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 1 && select_pressed) {
      applyWifiConfig(); menu_dirty = true; menu_sync_req = true;
    } else if (menu_cursor == 2 && select_pressed) {
      app_state = STATE_MENU_MAIN; menu_cursor = 3; menu_dirty = true; menu_sync_req = true;
    }
  }
}

static void updateMenuInput() {
  static uint16_t prev_ws_mask = 0;
  static uint32_t last_nav_ms = 0;
  uint32_t now = millis();

  int nav_dir = 0, adj_dir = 0;
  bool sel = false;

  uint16_t km = ws_ctrl.key_mask;
  uint16_t rising = km & ~prev_ws_mask;
  prev_ws_mask = km;

  if (rising & ((1U << 0) | (1U << 8))) nav_dir = -1;
  if (rising & ((1U << 1) | (1U << 9))) nav_dir = +1;
  if (rising & ((1U << 2) | (1U << 6))) adj_dir = -1;
  if (rising & ((1U << 3) | (1U << 7))) adj_dir = +1;
  if (rising & (1U << 4)) sel = true;

  if (Serial.available() > 0) {
    if (Serial.peek() == 'S' || Serial.peek() == 'P') {
      String line = Serial.readStringUntil('\n');
      line.trim();
      if (line.startsWith("SSID=")) {
        strncpy(cfg.sta_ssid, line.substring(5).c_str(), sizeof(cfg.sta_ssid) - 1);
        cfg.sta_ssid[sizeof(cfg.sta_ssid) - 1] = '\0';
        saveConfig(); applyWifiConfig(); menu_dirty = true; menu_sync_req = true; return;
      } else if (line.startsWith("PASS=")) {
        strncpy(cfg.sta_pass, line.substring(5).c_str(), sizeof(cfg.sta_pass) - 1);
        cfg.sta_pass[sizeof(cfg.sta_pass) - 1] = '\0';
        saveConfig(); applyWifiConfig(); menu_dirty = true; menu_sync_req = true; return;
      }
    }
    while (Serial.available() > 0) {
      char c = (char)Serial.read();
      if (c == 'w' || c == 'W' || c == 'i' || c == 'I') nav_dir = -1;
      else if (c == 's' || c == 'S' || c == 'k' || c == 'K') nav_dir = +1;
      else if (c == 'a' || c == 'A' || c == 'j' || c == 'J') adj_dir = -1;
      else if (c == 'd' || c == 'D' || c == 'l' || c == 'L') adj_dir = +1;
      else if (c == ' ' || c == '\r' || c == '\n' || c == 'e' || c == 'E') sel = true;
      else if (c == 'm' || c == 'M') {
        app_state = STATE_MENU_MAIN; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
      }
    }
  }

  if ((nav_dir != 0 || adj_dir != 0 || sel) && (now - last_nav_ms > 90)) {
    last_nav_ms = now;
    handleMenuAction(nav_dir, adj_dir, sel);
  }
}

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

  const uint16_t km = ws_ctrl.key_mask;
  if (km & (1U << 0)) move_fwd += 1.0f;
  if (km & (1U << 1)) move_fwd -= 1.0f;
  if (km & (1U << 2)) move_strafe -= 1.0f;
  if (km & (1U << 3)) move_strafe += 1.0f;
  if (km & (1U << 4)) jump_req = true;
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

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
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
        saveFullWorldStateToFlash();
        app_state = STATE_MENU_MAIN;
        menu_cursor = 0;
        menu_dirty = true;
        menu_sync_req = true;
        return;
      case '1': player.selected_block = BLOCK_COBBLESTONE; break;
      case '2': player.selected_block = BLOCK_PLANKS; break;
      case '3': player.selected_block = BLOCK_GRASS; break;
      default: break;
    }
  }

  if (!player.auto_demo && ws_ctrl.client_count == 0 && (now - player.last_input_ms > 12000)) {
    player.auto_demo = true;
  }

  if (player.auto_demo) {
    move_fwd = 0.65f;
    player.yaw += 0.35f * dt;
    player.pitch = -0.08f + sinf(now * 0.0012f) * 0.14f;
  }

  if (player.pitch > 1.25f)  player.pitch = 1.25f;
  if (player.pitch < -1.25f) player.pitch = -1.25f;

  float wish_len = hypotf(move_fwd, move_strafe);
  if (wish_len > 1.0f) {
    move_fwd /= wish_len;
    move_strafe /= wish_len;
  }

  float cos_y = cosf(player.yaw);
  float sin_y = sinf(player.yaw);
  float speed = sprint_req ? 7.8f : 5.5f;
  float dx = (cos_y * move_fwd - sin_y * move_strafe) * speed * dt;
  float dz = (sin_y * move_fwd + cos_y * move_strafe) * speed * dt;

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

  if (!collides(player.x + dx, player.y, player.z)) {
    player.x += dx;
  } else if (player.on_ground && !collides(player.x + dx, floorf(player.y + 0.01f) + 1.0f, player.z)) {
    player.x += dx;
    player.y = floorf(player.y + 0.01f) + 1.0f;
  }

  if (!collides(player.x, player.y, player.z + dz)) {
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
  } else if (!collides(player.x, next_y, player.z)) {
    player.y = next_y;
    player.on_ground = false;
  } else {
    if (player.vy < 0.0f) {
      player.y = floorf(next_y + 0.01f) + 1.0f;
      player.on_ground = true;
    }
    player.vy = 0.0f;
  }

  if (player.x < 8.0f) {
    player.x += CHUNK_W;
    shiftWorldRing(-1, 0);
  } else if (player.x >= active_world_w - 8.0f) {
    player.x -= CHUNK_W;
    shiftWorldRing(+1, 0);
  }
  if (player.z < 8.0f) {
    player.z += CHUNK_W;
    shiftWorldRing(0, -1);
  } else if (player.z >= active_world_d - 8.0f) {
    player.z -= CHUNK_W;
    shiftWorldRing(0, +1);
  }

  // Incrementally load all sub-chunks within full render distance (distSq <= 49), closest first
  update3DChunkStreaming(4);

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
}

static void renderServerStatsDisplay(float fps) {
  static uint32_t last_lcd_ms = 0;
  uint32_t now = millis();
  if (now - last_lcd_ms < 250) return;
  last_lcd_ms = now;

  int used_slots = active_pool_slots - __builtin_popcountll(pool_free_mask);
  uint32_t free_kb = ESP.getFreeHeap() / 1024;
  int wx = (int)floorf(player.x) + stream_offset_x;
  int wy = (int)floorf(player.y);
  int wz = (int)floorf(player.z) + stream_offset_z;

  lcd.fillScreen(rgb565(8, 12, 21));
  lcd.fillRect(0, 0, SCREEN_W, 15, rgb565(20, 45, 70));
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_CYAN, rgb565(20, 45, 70));
  lcd.setCursor(6, 4);
  lcd.printf("SRV MODE  %.1fFPS", fps);

  lcd.setTextColor(TFT_GREENYELLOW, rgb565(8, 12, 21));
  lcd.setCursor(6, 22);
  lcd.printf("Free RAM: %u KB", free_kb);

  lcd.setTextColor(TFT_WHITE, rgb565(8, 12, 21));
  lcd.setCursor(6, 34);
  lcd.printf("Pool: %2d/%2d slabs", used_slots, active_pool_slots);

  lcd.setCursor(6, 46);
  lcd.printf("Pos: X%d Y%d Z%d", wx, wy, wz);

  lcd.setTextColor(TFT_YELLOW, rgb565(8, 12, 21));
  lcd.setCursor(6, 70);
  lcd.printf("Slot:%u W:%dx%dx%d", cfg.world_slot + 1, active_world_w, active_world_h, active_world_d);

  lcd.setTextColor(TFT_CYAN, rgb565(8, 12, 21));
  lcd.setCursor(6, 84);
  lcd.printf("WS Clients: %u", ws_ctrl.client_count);

  lcd.setTextColor(TFT_ORANGE, rgb565(8, 12, 21));
  lcd.setCursor(6, 96);
  lcd.printf("AP : %s", ws_ctrl.ap_ip_str);

  lcd.setTextColor(TFT_GREENYELLOW, rgb565(8, 12, 21));
  lcd.setCursor(6, 108);
  lcd.printf("STA: %s", ws_ctrl.sta_ip_str);
}

static void renderLcdWorld(float fps) {
  const float cp = cosf(player.pitch);
  const float sp = sinf(player.pitch);
  const float cy = cosf(player.yaw);
  const float sy = sinf(player.yaw);

  const float fov_scale = cfg.fov_pct * 0.01f;
  const float aspect = (float)SCREEN_W / (float)VIEW_H;

  const float fx = cp * cy;
  const float fy = sp;
  const float fz = cp * sy;

  const float rx = -sy * fov_scale * aspect;
  const float rz =  cy * fov_scale * aspect;

  const float ux = -sp * cy * fov_scale;
  const float uy =  cp * fov_scale;
  const float uz = -sp * sy * fov_scale;

  const int32_t eyeX = (int32_t)(player.x * FP_ONE);
  const int32_t eyeY = (int32_t)((player.y + 1.62f) * FP_ONE);
  const int32_t eyeZ = (int32_t)(player.z * FP_ONE);

  const int32_t fwdX = (int32_t)(fx * 65536.0f);
  const int32_t fwdY = (int32_t)(fy * 65536.0f);
  const int32_t fwdZ = (int32_t)(fz * 65536.0f);

  const int32_t rightStepX = (int32_t)((rx * 2.0f / SCREEN_W) * 65536.0f);
  const int32_t rightStepZ = (int32_t)((rz * 2.0f / SCREEN_W) * 65536.0f);

  const int32_t upStepX = (int32_t)((ux * 2.0f / VIEW_H) * 65536.0f);
  const int32_t upStepY = (int32_t)((uy * 2.0f / VIEW_H) * 65536.0f);
  const int32_t upStepZ = (int32_t)((uz * 2.0f / VIEW_H) * 65536.0f);

  if (renderer_mode == 5) {
    renderPlaneSweep<false,true>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
  } else if (renderer_mode == 4) {
    renderPlaneSweep<true>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
  } else if (renderer_mode == 3) {
    renderPlaneSweep<false>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
  } else if (renderer_mode == 2) {
    renderHorizontalSweep(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
  } else if (vertical_sweep) {
    renderVerticalSweep(eyeX, eyeY, eyeZ, cy, sy, player.pitch, fov_scale, aspect);
  } else if (cfg.world_h == 16) {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<16, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<16, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  } else if (cfg.world_h == 24) {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<24, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<24, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  } else {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<32, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<32, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  }
  lcd_interlace_phase ^= 1;

  int used_slots = active_pool_slots - __builtin_popcountll(pool_free_mask);
  lcd.fillRect(0, VIEW_H, SCREEN_W, HUD_H, TFT_BLACK);
  lcd.drawFastHLine(0, VIEW_H, SCREEN_W, TFT_DARKGREY);
  lcd.setTextSize(1);

  lcd.setTextColor(TFT_GREENYELLOW, TFT_BLACK);
  lcd.setCursor(2, VIEW_H + 1);
  lcd.printf("%.1fFPS %2d/%dSL %2dKB", fps, used_slots, active_pool_slots, ESP.getFreeHeap() / 1024);

  lcd.setCursor(2, VIEW_H + 9);
  if (ws_ctrl.client_count > 0) {
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.printf("WS:%u X%d Y%d Z%d",
               ws_ctrl.client_count,
               (int)floorf(player.x) + stream_offset_x,
               (int)floorf(player.y),
               (int)floorf(player.z) + stream_offset_z);
  } else {
    lcd.setTextColor(TFT_ORANGE, TFT_BLACK);
    lcd.printf("AP %s", ws_ctrl.ap_ip_str);
  }
}

static void renderFrame(float fps) {
  sweep_stats = {};
  if (cfg.play_mode == 1) renderServerStatsDisplay(fps);
  else renderLcdWorld(fps);
}

static void broadcastTelemetry(float fps) {
  static uint32_t last_tx_ms = 0;
  if (ws_ctrl.client_count == 0 || !ws_server.availableForWriteAll() || ESP.getFreeHeap() < 12000) return;
  uint32_t now = millis();
  if (now - last_tx_ms < 220) return;
  last_tx_ms = now;

  int used_slots = active_pool_slots - __builtin_popcountll(pool_free_mask);
  int yaw_deg = (int)roundf(player.yaw * 57.29578f) % 360;
  int pitch_deg = (int)roundf(player.pitch * 57.29578f);

  char buf[320];
  if (player.target.hit) {
    snprintf(buf, sizeof(buf), "S|%.1f|%d|%d|%u|%.1f|%.1f|%.1f|%d|%d|%s|%d,%d,%d",
             fps, used_slots, active_pool_slots, ESP.getFreeHeap() / 1024,
             player.x + stream_offset_x, player.y, player.z + stream_offset_z,
             yaw_deg, pitch_deg,
             getBlockName(player.target.block_id),
             player.target.vx + stream_offset_x, player.target.vy, player.target.vz + stream_offset_z);
  } else {
    snprintf(buf, sizeof(buf), "S|%.1f|%d|%d|%u|%.1f|%.1f|%.1f|%d|%d|SKY|--",
             fps, used_slots, active_pool_slots, ESP.getFreeHeap() / 1024,
             player.x + stream_offset_x, player.y, player.z + stream_offset_z,
             yaw_deg, pitch_deg);
  }
  const size_t used = strlen(buf);
  snprintf(buf+used, sizeof(buf)-used, "|%u|%s|%u|%lu|%lu|%lu|%lu|%lu|%lu|%lu",
           (unsigned)renderer_mode, renderer_mode == 5 ? (sweep_hierarchy ? "Plane foot hierarchy" : "Plane foot cells") : renderer_mode == 4 ? (sweep_hierarchy ? "Plane inc hierarchy" : "Plane inc cells") : renderer_mode == 3 ? (sweep_hierarchy ? "Plane hierarchy" : "Plane cells") : renderer_mode == 2 ? (sweep_hierarchy ? "XZ masks" : "XZ cells") : renderer_mode == 0 ? (sweep_hierarchy ? "HDDA" : "Classic") : (sweep_hierarchy ? "8/4/2" : "Classic"),
           (unsigned)sweep_diagnostics,
           (unsigned long)sweep_stats.chunk_tests, (unsigned long)sweep_stats.chunk_rejects,
           (unsigned long)sweep_stats.skipped_cells, (unsigned long)sweep_stats.fine_cells,
           (unsigned long)sweep_stats.packet_tests, (unsigned long)sweep_stats.packet_rejects,
           (unsigned long)sweep_stats.pixel_tests);
  const size_t end = strlen(buf);
  snprintf(buf+end, sizeof(buf)-end, "|%s|%u rays|%s|%s|%s", directional_pool ? "Precomputed" : "Compact", (unsigned)horizontal_width, horizontal_collective ? "Collective" : "Individual", horizontal_async ? "FIFO" : "LCD", horizontal_levels==3?"8/4/2":"8 only");
  ws_server.textAll(buf);
}

// ============================================================================
// 10. ARDUINO SETUP & MAIN LOOP
// ============================================================================
static uint32_t splash_start_ms = 0;

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println(F("\n[ESP8266] Initializing Voxel Engine + WebGL Render Server..."));

  fs_ready = LittleFS.begin();
  loadConfig();
  refreshSavedWorldFlag();

  lcd.init();
  lcd.setRotation(2);
  lcd.setSwapBytes(true);
  lcd.fillScreen(rgb565(8, 12, 21));

  initTexturesAndPalette();
  initWifiAndWebSocket();

  app_state = STATE_SPLASH;
  splash_start_ms = millis();
  drawSplashScreen();

  Serial.printf("[ESP8266] Ready! STA: %s | AP IP: %s | Free Heap: %u B\n",
                ws_ctrl.sta_ip_str, ws_ctrl.ap_ip_str, ESP.getFreeHeap());
}

void loop() {
  static uint32_t last_ms = millis();
  static uint32_t last_frame_us = 0;
  static float smooth_frame_us = 0.0f;
  static bool frame_clock_valid = false;

  ws_server.cleanupClients();
  pollWifiStatusAsync();
  // Remote selection is session-only: avoid flash writes during benchmarking.
  const int8_t wanted = requested_renderer;
  if (wanted >= 0 && wanted <= 5) {
    requested_renderer = -1;
    if (wanted != renderer_mode) {
      renderer_mode = wanted;
      vertical_sweep = renderer_mode == 1;
     
      lcd_interlace_phase = 0;
      frame_clock_valid = false;
      smooth_frame_us = 0.0f;
      menu_dirty = true;
      menu_sync_req = true;
    }
  }
  if (requested_hierarchy_toggle) {
    requested_hierarchy_toggle = false;
    sweep_hierarchy = !sweep_hierarchy;
    lcd_interlace_phase = 0;
    frame_clock_valid = false;
    smooth_frame_us = 0.0f;
    menu_dirty = true;
    menu_sync_req = true;
  }
  if (requested_mask_toggle) {
    requested_mask_toggle = false;
    if (toggleDirectionalStorage()) {
      frame_clock_valid = false; smooth_frame_us = 0.0f;
      lcd_interlace_phase = 0;
    }
  }
  if (requested_packet_width || requested_collective || requested_async || requested_levels) {
    if(requested_levels) {requested_levels=false; horizontal_levels=horizontal_levels==3?1:3;}
    if (requested_packet_width) { requested_packet_width=false; horizontal_width=horizontal_width==32?4:horizontal_width*2; }
    if (requested_collective) { requested_collective=false; horizontal_collective=!horizontal_collective; }
    if (requested_async) { requested_async=false; horizontal_async=!horizontal_async; }
    frame_clock_valid=false; smooth_frame_us=0; lcd_interlace_phase=0;
  }
  if (requested_stats_toggle) {
    requested_stats_toggle = false;
    sweep_diagnostics = !sweep_diagnostics;
  }

  if(bench_cancel) {bench_cancel=false;bench_active=false;bench_hold=false;bench_requested=false;}
  if(bench_hold && !bench_active && millis()-bench_hold_since>20000) bench_hold=false;
  if(bench_requested) {
    const BenchRequest r=bench_request; bench_requested=false; bench_active=false;
    bool ok=app_state==STATE_PLAYING && cfg.play_mode!=1;
    if(ok && bool(directional_pool)!=bool(r.storage)) ok=toggleDirectionalStorage();
    if(!ok) {
      char b[96]; snprintf(b,sizeof(b),"J|%u|SKIPPED (not LCD play mode or insufficient heap)",r.id); ws_server.textAll(b);
    } else {
      renderer_mode=r.mode; vertical_sweep=r.mode==1; sweep_hierarchy=r.hierarchy;
      horizontal_width=r.width; horizontal_collective=r.levels!=0; horizontal_levels=r.levels==3?3:1; horizontal_async=r.fifo;
      sweep_diagnostics=false; ws_ctrl.key_mask=0; ws_ctrl.pending_dyaw=0; ws_ctrl.pending_dpitch=0;
      ws_ctrl.mine_req=false; ws_ctrl.place_req=false;
      lcd_interlace_phase=0; frame_clock_valid=false; smooth_frame_us=0;
      bench_id=r.id; bench_duration=r.ms; bench_frames=0; bench_render_us=0; bench_warmup=true; bench_active=true; bench_hold=true;
    }
  }
  uint32_t now = millis();
  float dt = (now - last_ms) * 0.001f;
  last_ms = now;
  if (dt < 0.001f) dt = 0.001f;
  if (dt > 0.1f)   dt = 0.1f;

  if (app_state == STATE_SPLASH) {
    if ((now - splash_start_ms) >= 2200 || Serial.available() > 0 || ws_ctrl.key_mask != 0) {
      while (Serial.available() > 0) Serial.read();
      app_state = STATE_MENU_MAIN;
      menu_cursor = 0;
      menu_dirty = true;
      menu_sync_req = true;
    }
    yield();
    return;
  }

  if (app_state != STATE_PLAYING) {
    frame_clock_valid = false;
    smooth_frame_us = 0.0f;
    updateMenuInput();
    renderMenuScreen();
    yield();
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
    }
  }
  last_frame_us = frame_us;
  frame_clock_valid = true;
  const float smooth_fps = smooth_frame_us > 0.0f ? 1000000.0f / smooth_frame_us : 0.0f;

  if(!bench_hold) updatePlayer(dt);
  bench_render_failed=false;
  const uint32_t render_begin=micros();
  renderFrame(smooth_fps);
  const uint32_t render_elapsed=micros()-render_begin;
  broadcastTelemetry(smooth_fps);
  yield();
  if(bench_active && bench_render_failed) {
    char b[96]; snprintf(b,sizeof(b),"J|%u|SKIPPED (lane allocation failed)",bench_id);
    bench_active=false; bench_hold_since=millis(); ws_server.textAll(b);
  } else if(bench_active) {
    if(bench_warmup) {bench_warmup=false; bench_begin=micros();}
    else {
      ++bench_frames; bench_render_us+=render_elapsed;
      const uint32_t elapsed=micros()-bench_begin;
      if(elapsed>=bench_duration*1000UL) {
        char b[128]; snprintf(b,sizeof(b),"J|%u|%.3f|%.2f|%lu|%lu|%u",bench_id,
          bench_frames*1000000.0/elapsed,bench_render_us/(1000.0*bench_frames),
          (unsigned long)bench_frames,(unsigned long)(elapsed/1000),ESP.getFreeHeap());
        bench_active=false; bench_hold_since=millis(); ws_ctrl.key_mask=0; ws_ctrl.pending_dyaw=0; ws_ctrl.pending_dpitch=0;
        ws_ctrl.mine_req=false; ws_ctrl.place_req=false;
        ws_server.textAll(b);
      }
    }
  }
}

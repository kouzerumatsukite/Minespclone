// device_files.h - /files: read-only LittleFS browser (Stage 1). Included by server.h after adminAuth().
//
// Routes (all behind the admin login):
//   GET /files                      the page (PROGMEM)
//   GET /files/api/list?dir=&start= JSON listing, at most FILES_LIST_PAGE entries per response
//   GET /files/api/stat?path=       JSON {size, dir}
//   GET /files/api/read?path=&off=&len=   raw bytes (<= FILES_READ_MAX) for the hex viewer
//   GET /files/api/download?path=   the file, streamed from flash
// Nothing here writes, renames or deletes. Every handler refuses with 503 when free heap is low, so
// browsing can never starve the engine. Zipping, JSON bundling and R55 inspection are done by the
// browser, which keeps this module small.
#pragma once
#include "platform_flash.h"
#include "route_table.h"

static constexpr unsigned FILES_LIST_PAGE = 32;    // entries per list response (bounds heap use)
static constexpr unsigned FILES_READ_MAX = 1024;   // bytes per read request
#if defined(ESP8266)
// Measured 2026-12-08: the menu idles at about 9.3-10 KB free and a request dips lower, so 9000 refused
// every call. The world pool keeps >= 8192 B free while playing; 5000 leaves room for one small response.
static constexpr uint32_t FILES_MIN_HEAP = 5000;
#else
static constexpr uint32_t FILES_MIN_HEAP = 9000;
#endif

// Only plain names: letters, digits, '.', '_', '-', ' ' and '/' separators; no "..", no "//".
static bool filesPathOk(const String& p) {
  if (!p.length() || p.length() > 63 || p[0] != '/') return false;
  for (unsigned i = 0; i < p.length(); ++i) {
    const char c = p[i];
    const bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    c == '/' || c == '.' || c == '_' || c == '-' || c == ' ';
    if (!ok) return false;
    if (i + 1 < p.length()) {
      if (c == '.' && p[i + 1] == '.') return false;
      if (c == '/' && p[i + 1] == '/') return false;
    }
  }
  return true;
}

static bool filesParam(AsyncWebServerRequest* r, const char* key, String& out) {
  if (!r->hasParam(key)) return false;
  out = r->getParam(key)->value();
  return true;
}
static unsigned long filesNumParam(AsyncWebServerRequest* r, const char* key, unsigned long def, unsigned long maxv) {
  if (!r->hasParam(key)) return def;
  const String v = r->getParam(key)->value();
  if (!v.length() || v.length() > 10) return def;
  unsigned long n = 0;
  for (unsigned i = 0; i < v.length(); ++i) {
    if (v[i] < '0' || v[i] > '9') return def;
    n = n * 10UL + (unsigned long)(v[i] - '0');
  }
  return n > maxv ? maxv : n;
}

// Common gate: auth, heap, and a validated path parameter. Returns false after replying.
static bool filesGate(AsyncWebServerRequest* r, const char* key, String& path) {
  if (!adminAuth(r)) return false;
  const uint32_t freeHeap = (uint32_t)ESP.getFreeHeap();
  if (freeHeap < FILES_MIN_HEAP) {
    char msg[64];
    platformSnprintf(msg, sizeof msg, "Low heap (%lu B free, need %lu); retry", (unsigned long)freeHeap, (unsigned long)FILES_MIN_HEAP);
    r->send(503, "text/plain", msg);
    return false;
  }
  if (!filesParam(r, key, path)) path = "/";
  if (path.length() > 1 && path.endsWith("/")) path.remove(path.length() - 1);
  if (!filesPathOk(path)) { r->send_P(400, "text/plain", platformFlashP("Invalid path")); return false; }
  return true;
}

static void filesJsonName(AsyncResponseStream* s, const char* name) {
  const char* slash = strrchr(name, '/');  // some cores return the full path
  if (slash) name = slash + 1;
  char buf[48];
  unsigned n = 0;
  for (; *name && n + 2 < sizeof(buf); ++name) {
    const char c = *name;
    if (c == '"' || c == '\\') buf[n++] = '\\';
    buf[n++] = (c < 0x20) ? '?' : c;
  }
  buf[n] = 0;
  s->print(buf);
}

static void filesApiList(AsyncWebServerRequest* r) {
  String dir;
  if (!filesGate(r, "dir", dir)) return;
  const unsigned start = (unsigned)filesNumParam(r, "start", 0, 4096);

#if defined(ESP32)
  File d = LittleFS.open(dir);
  if (!d || !d.isDirectory()) { if (d) d.close(); r->send_P(404, "text/plain", platformFlashP("No such directory")); return; }
#else
  if (dir != "/" && !LittleFS.exists(dir)) { r->send_P(404, "text/plain", platformFlashP("No such directory")); return; }
  Dir d = LittleFS.openDir(dir);
#endif

  size_t total = 0, used = 0;
#if defined(ESP32)
  total = LittleFS.totalBytes(); used = LittleFS.usedBytes();
#else
  FSInfo fi;
  if (LittleFS.info(fi)) { total = fi.totalBytes; used = fi.usedBytes; }
#endif

  AsyncResponseStream* s = r->beginResponseStream("application/json");
  s->addHeader("Cache-Control", "no-store");
  s->printf("{\"total\":%lu,\"used\":%lu,\"heap\":%lu,\"running\":%u,\"start\":%u,\"items\":[",
            (unsigned long)total, (unsigned long)used, (unsigned long)ESP.getFreeHeap(),
            (unsigned)(app_state == STATE_PLAYING ? 1U : 0U), start);

  unsigned index = 0, emitted = 0;
  bool more = false;
  auto emit = [&](const char* name, unsigned long size, bool isDir) {
    if (index++ < start) return true;
    if (emitted >= FILES_LIST_PAGE) { more = true; return false; }
    if (emitted++) s->print(",");
    s->print("{\"n\":\"");
    filesJsonName(s, name);
    s->printf("\",\"s\":%lu,\"d\":%u}", size, isDir ? 1U : 0U);
    return true;
  };
#if defined(ESP32)
  for (File f = d.openNextFile(); f; f = d.openNextFile()) {
    const String nm = f.name();
    const unsigned long sz = (unsigned long)f.size();
    const bool isDir = f.isDirectory();
    f.close();
    if (!emit(nm.c_str(), sz, isDir)) break;
  }
  d.close();
#else
  while (d.next()) {
    const String nm = d.fileName();
    if (!emit(nm.c_str(), (unsigned long)d.fileSize(), d.isDirectory())) break;
  }
#endif
  s->printf("],\"more\":%u}", more ? 1U : 0U);
  r->send(s);
}

static void filesApiStat(AsyncWebServerRequest* r) {
  String path;
  if (!filesGate(r, "path", path)) return;
  File f = LittleFS.open(path, "r");
  if (!f) { r->send_P(404, "text/plain", platformFlashP("Not found")); return; }
  const unsigned long size = (unsigned long)f.size();
  const bool isDir = f.isDirectory();
  f.close();
  char b[64];
  platformSnprintf(b, sizeof(b), "{\"size\":%lu,\"dir\":%u}", size, isDir ? 1U : 0U);
  auto* resp = r->beginResponse(200, "application/json", b);
  resp->addHeader("Cache-Control", "no-store");
  r->send(resp);
}

static void filesApiRead(AsyncWebServerRequest* r) {
  String path;
  if (!filesGate(r, "path", path)) return;
  unsigned long off = filesNumParam(r, "off", 0, 0x7fffffffUL);
  unsigned long len = filesNumParam(r, "len", 256, FILES_READ_MAX);
  File f = LittleFS.open(path, "r");
  if (!f || f.isDirectory()) { if (f) f.close(); r->send_P(404, "text/plain", platformFlashP("Not a file")); return; }
  const unsigned long size = (unsigned long)f.size();
  if (off > size) off = size;
  if (len > size - off) len = size - off;
  AsyncResponseStream* s = r->beginResponseStream("application/octet-stream");
  s->addHeader("Cache-Control", "no-store");
  s->addHeader("X-File-Size", String(size));
  if (len && f.seek((uint32_t)off)) {
    uint8_t buf[128];  // small stack buffer; the response stream holds the copy
    while (len) {
      const size_t want = len < sizeof(buf) ? (size_t)len : sizeof(buf);
      const int n = f.read(buf, want);
      if (n <= 0) break;
      s->write(buf, (size_t)n);
      len -= (unsigned long)n;
    }
  }
  f.close();
  r->send(s);
}

static void filesApiDownload(AsyncWebServerRequest* r) {
  String path;
  if (!filesGate(r, "path", path)) return;
  File f = LittleFS.open(path, "r");
  const bool bad = !f || f.isDirectory();
  if (f) f.close();
  if (bad) { r->send_P(404, "text/plain", platformFlashP("Not a file")); return; }
  auto* resp = r->beginResponse(LittleFS, path, "application/octet-stream", true);
  resp->addHeader("Cache-Control", "no-store");
  r->send(resp);
}

static const char FILES_HTML[] PROGMEM = R"FILES(<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Minespclone Files</title><style>
body{background:#101827;color:#e2e8f0;font:15px system-ui;max-width:900px;margin:auto;padding:12px}
a{color:#93c5fd;cursor:pointer}section{border:1px solid #475569;border-radius:8px;padding:10px;margin:10px 0}
table{width:100%;border-collapse:collapse}td,th{padding:4px 6px;border-bottom:1px solid #334155;text-align:left}td.n{text-align:right}
button{font:inherit;padding:5px 9px;margin:2px}pre{white-space:pre;overflow:auto;margin:6px 0;font:13px ui-monospace,monospace}
.bar{height:8px;background:#334155;border-radius:4px;overflow:hidden}.bar i{display:block;height:100%;background:#38bdf8}
.warn{background:#7c2d12;border-radius:6px;padding:6px;margin:6px 0}.mut{color:#94a3b8}input{font:inherit;padding:4px;width:7em}
</style></head><body>
<h2>Files <span class="mut">(read-only)</span></h2><a href="/">Remote controls</a> · <a href="/admin">Administration</a> · <a href="/bench">Benchmark</a>
<div id="warn" class="warn" hidden>A world is running: files may be mid-write, so reads are a snapshot. Stop the world in /admin for a consistent copy.</div>
<section><div id="crumbs"></div><div class="bar"><i id="use"></i></div><div id="fsinfo" class="mut"></div>
<table><thead><tr><th><input type="checkbox" id="all" style="width:auto"></th><th>Name</th><th class="n">Size</th><th></th></tr></thead><tbody id="rows"></tbody></table>
<div id="msg" class="mut" role="status"></div>
<button id="refresh">Refresh</button><button id="up">Up</button>
<button id="zip">Export ZIP (selected, or this folder)</button><button id="mapjson">Export map JSON (this world folder)</button></section>
<section id="info" hidden><b id="ititle"></b><pre id="itext"></pre></section>
<section id="hex" hidden><b id="htitle"></b> <input id="hoff" value="0"> <button id="hgo">Go</button><button id="hprev">Prev</button><button id="hnext">Next</button><pre id="hbody"></pre></section>
<script>
const $=id=>document.getElementById(id);let cwd='/',sel=new Set(),hexPath='',hexOff=0,hexSize=0;
const join=(d,n)=>d==='/'?'/'+n:d+'/'+n,base=p=>p.slice(p.lastIndexOf('/')+1);
const say=t=>{$('msg').textContent=t};
async function getJSON(u){const r=await fetch(u,{cache:'no-store'});if(!r.ok)throw Error(u+' -> '+r.status+' '+await r.text());return r.json()}
const LIST_HARD_MAX=4000;/* server accepts start<=4096; exports must never be silently incomplete */
async function listDir(dir,cap){const out=[];let start=0,meta=null,truncated=false;for(;;){const j=await getJSON('/files/api/list?dir='+encodeURIComponent(dir)+'&start='+start);meta=j;for(const it of j.items){it.n=base(it.n);out.push(it)}
 if(cap&&out.length>cap){out.length=cap;truncated=true;break}
 if(!j.more)break;if(!j.items.length)throw Error('Listing stalled in '+dir);start=out.length;
 if(cap&&out.length>=cap){truncated=true;break}if(out.length>=LIST_HARD_MAX)throw Error('Too many entries in '+dir+' (>'+LIST_HARD_MAX+'); refusing to export an incomplete list')}return{items:out,meta,truncated}}
async function getBytes(path,off,len){const r=await fetch('/files/api/read?path='+encodeURIComponent(path)+'&off='+off+'&len='+len,{cache:'no-store'});if(!r.ok)throw Error('read '+r.status);return{bytes:new Uint8Array(await r.arrayBuffer()),size:+r.headers.get('X-File-Size')}}
async function getFile(path){const r=await fetch('/files/api/download?path='+encodeURIComponent(path),{cache:'no-store'});if(!r.ok)throw Error('download '+path+' '+r.status);return new Uint8Array(await r.arrayBuffer())}
async function walk(dir,out){const {items}=await listDir(dir,0);for(const it of items){const p=join(dir,it.n);if(it.d)await walk(p,out);else out.push({path:p,size:it.s})}return out}
async function show(dir){try{say('Loading...');const {items,meta,truncated}=await listDir(dir,600);cwd=dir;sel.clear();$('all').checked=false;
 items.sort((a,b)=>b.d-a.d||a.n.localeCompare(b.n));$('warn').hidden=!meta.running;
 $('use').style.width=(meta.total?100*meta.used/meta.total:0)+'%';$('fsinfo').textContent=`LittleFS ${meta.used} / ${meta.total} B used · free heap ${meta.heap} B`;
 const c=$('crumbs');c.textContent='';let acc='';const root=document.createElement('a');root.textContent='/';root.onclick=()=>show('/');c.append(root);
 for(const part of dir.split('/').filter(Boolean)){acc+='/'+part;const p=acc,a=document.createElement('a');a.textContent=part;a.onclick=()=>show(p);c.append(' / ',a)}
 const tb=$('rows');tb.textContent='';for(const it of items){const p=join(dir,it.n),tr=tb.insertRow();
  const cb=document.createElement('input');cb.type='checkbox';cb.style.width='auto';cb.onchange=()=>{cb.checked?sel.add(p):sel.delete(p)};tr.insertCell().append(cb);
  const nc=tr.insertCell();if(it.d){const a=document.createElement('a');a.textContent=it.n+'/';a.onclick=()=>show(p);nc.append(a)}else nc.textContent=it.n;
  const sc=tr.insertCell();sc.className='n';sc.textContent=it.d?'':it.s;const ac=tr.insertCell();
  if(!it.d){for(const [t,f] of [['Props',()=>props(p)],['Hex',()=>hexOpen(p)],['Download',()=>{location.href='/files/api/download?path='+encodeURIComponent(p)}]]){const b=document.createElement('button');b.textContent=t;b.onclick=f;ac.append(b)}}}
 say(items.length+' entries'+(truncated?' (display capped at 600; exports still include every file)':''))}catch(e){say(String(e))}}
$('all').onchange=e=>{for(const cb of document.querySelectorAll('#rows input')){if(cb.checked!==e.target.checked)cb.click()}};
$('refresh').onclick=()=>show(cwd);$('up').onclick=()=>show(cwd.slice(0,cwd.lastIndexOf('/'))||'/');
// ---- hex viewer
async function hexOpen(p){hexPath=p;hexOff=0;$('hex').hidden=false;$('htitle').textContent=p;await hexDraw()}
async function hexDraw(){try{const {bytes,size}=await getBytes(hexPath,hexOff,256);hexSize=size;$('hoff').value=hexOff;let s='';
 for(let i=0;i<bytes.length;i+=16){const row=bytes.subarray(i,i+16);let h='',a='';for(const v of row){h+=v.toString(16).padStart(2,'0')+' ';a+=v>=32&&v<127?String.fromCharCode(v):'.'}
  s+=(hexOff+i).toString(16).padStart(8,'0')+'  '+h.padEnd(48)+' '+a+'\n'}
 $('hbody').textContent=s+'\n'+hexSize+' bytes total'}catch(e){$('hbody').textContent=String(e)}}
$('hgo').onclick=()=>{const v=parseInt($('hoff').value.trim().replace(/^0x/i,''),/^0x/i.test($('hoff').value.trim())?16:10);hexOff=Math.max(0,isNaN(v)?0:v&~15);hexDraw()};
$('hprev').onclick=()=>{hexOff=Math.max(0,hexOff-256);hexDraw()};$('hnext').onclick=()=>{if(hexOff+256<hexSize){hexOff+=256;hexDraw()}};
// ---- properties and R55 / meta inspection (parsed here, in the browser)
const dvv=b=>new DataView(b.buffer,b.byteOffset,b.byteLength);
function fnv(bytes,seed){let h=seed;for(const v of bytes)h=Math.imul(h^v,16777619);return h>>>0}
function recHash(k,p){return fnv(p,Math.imul(Math.imul(2166136261^k,16777619)^p.length,16777619))}
function rec(b,off,k){if(off+10>b.length)return{err:'truncated header'};const v=dvv(b),n=v.getUint16(off+4,true);
 if(!(b[off]===77&&b[off+1]===82&&b[off+3]===1&&b[off+2]<64&&n<=260))return{err:'bad header'};if(k!==undefined&&b[off+2]!==k)return{err:'key mismatch'};
 if(off+10+n>b.length)return{err:'truncated payload',key:b[off+2]};
 return{key:b[off+2],n,ok:v.getUint32(off+6,true)===recHash(b[off+2],b.subarray(off+10,off+10+n)),next:off+10+n}}
function inspectR55(b){const L=[];const v=dvv(b);let good=0,bad=0;
 if(b.length>=260&&v.getUint32(0,true)===0x3535524d){L.push('R55 snapshot (indexed)');for(let k=0;k<64;k++){const p=v.getUint32(4+k*4,true);if(!p)continue;const r=rec(b,p,k);
   if(r.err||!r.ok){bad++;L.push(`  key ${k} @${p}: ${r.err||'CHECKSUM MISMATCH'}`)}else good++}
  L.push(`${good} records OK, ${bad} damaged`)}
 else{L.push('R55 record log (dirty overlay / backup)');let off=0;while(off<b.length){const r=rec(b,off);if(r.err){L.push(`  @${off}: ${r.err} (torn tail?)`);bad++;break}
   if(!r.ok){bad++;L.push(`  key ${r.key} @${off}: CHECKSUM MISMATCH`)}else good++;off=r.next}L.push(`${good} records OK, ${bad} damaged`)}
 return L.join('\n')}
function inspectMeta(b){if(b.length!==48&&b.length!==40)return'Unexpected metadata length '+b.length;const v=dvv(b);
 const magic=v.getUint32(0,true);if(magic!==(b.length===48?0x4d435345:0x4d433959))return'Metadata magic mismatch';
 const pl=[0,1,2,3,4].map(i=>v.getFloat32(16+4*i,true).toFixed(2));
 return`height ${b[4]} · columns ${b[5]} · baseGround ${b[6]} · water ${b[7]}\norigin ${v.getInt32(8,true)}, ${v.getInt32(12,true)} · player ${pl.join(', ')}\npreset ${b[36]}`+(b.length===48?` · seed ${v.getUint32(40,true)} · generator ${b[44]}`:'')}
async function props(p){$('info').hidden=false;$('ititle').textContent=p;$('itext').textContent='Loading...';try{
 const st=await getJSON('/files/api/stat?path='+encodeURIComponent(p));let t=`size ${st.size} B`;const head=(await getBytes(p,0,16)).bytes;
 t+='\nfirst bytes '+[...head].map(v=>v.toString(16).padStart(2,'0')).join(' ');
 if(/\.r55$/.test(p)){if(st.size>98304)t+='\n(too large to inspect here)';else t+='\n'+inspectR55(await getFile(p))}
 else if(/meta\.(bin|bak|tmp)$/.test(p)&&st.size<=64)t+='\n'+inspectMeta(await getFile(p));
 $('itext').textContent=t}catch(e){$('itext').textContent=String(e)}}
// ---- ZIP export (store method, no external libraries)
const crcT=(()=>{const t=new Uint32Array(256);for(let n=0;n<256;n++){let c=n;for(let k=0;k<8;k++)c=c&1?0xedb88320^(c>>>1):c>>>1;t[n]=c>>>0}return t})();
const crc32=b=>{let c=0xffffffff;for(const v of b)c=crcT[(c^v)&255]^(c>>>8);return(c^0xffffffff)>>>0};
function zipStore(entries){const te=new TextEncoder(),d=new Date(),dt=((d.getFullYear()-1980)<<9|(d.getMonth()+1)<<5|d.getDate())&0xffff,tm=(d.getHours()<<11|d.getMinutes()<<5|d.getSeconds()>>1)&0xffff;
 const parts=[],cen=[];let off=0;for(const e of entries){const nm=te.encode(e.name),crc=crc32(e.data),lh=new Uint8Array(30),v=dvv(lh);
  v.setUint32(0,0x04034b50,true);v.setUint16(4,20,true);v.setUint16(6,0x0800,true);v.setUint16(8,0,true);v.setUint16(10,tm,true);v.setUint16(12,dt,true);v.setUint32(14,crc,true);v.setUint32(18,e.data.length,true);v.setUint32(22,e.data.length,true);v.setUint16(26,nm.length,true);
  parts.push(lh,nm,e.data);const ch=new Uint8Array(46),c=dvv(ch);c.setUint32(0,0x02014b50,true);c.setUint16(4,20,true);c.setUint16(6,20,true);c.setUint16(8,0x0800,true);c.setUint16(12,tm,true);c.setUint16(14,dt,true);c.setUint32(16,crc,true);c.setUint32(20,e.data.length,true);c.setUint32(24,e.data.length,true);c.setUint16(28,nm.length,true);c.setUint32(42,off,true);
  cen.push(ch,nm);off+=30+nm.length+e.data.length}
 let cs=0;for(const p of cen)cs+=p.length;const end=new Uint8Array(22),ev=dvv(end);ev.setUint32(0,0x06054b50,true);ev.setUint16(8,entries.length,true);ev.setUint16(10,entries.length,true);ev.setUint32(12,cs,true);ev.setUint32(16,off,true);
 return new Blob([...parts,...cen,end],{type:'application/zip'})}
function save(blob,name){const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),10000)}
async function collect(){let files=[];if(sel.size){const picked=[...sel].filter(p=>![...sel].some(q=>q!==p&&p.startsWith(q+'/')));
 for(const p of picked){const st=await getJSON('/files/api/stat?path='+encodeURIComponent(p));if(st.dir)await walk(p,files);else files.push({path:p,size:st.size})}}else await walk(cwd,files);
 const seen=new Set();files=files.filter(f=>!seen.has(f.path)&&seen.add(f.path));return files}
$('zip').onclick=async()=>{try{const files=await collect();if(!files.length){say('Nothing to export');return}const out=[];let i=0;
 for(const f of files){say(`Fetching ${++i}/${files.length}: ${f.path}`);out.push({name:f.path.slice(1),data:await getFile(f.path)})}
 save(zipStore(out),'minespclone-files.zip');say(`Exported ${out.length} files`)}catch(e){say(String(e))}};
// ---- map JSON bundle: the format web/map.js already imports (world folder /wN is remapped to /w0)
function b64(b){let s='';for(let i=0;i<b.length;i+=8192)s+=String.fromCharCode(...b.subarray(i,i+8192));return btoa(s)}
$('mapjson').onclick=async()=>{try{const m=/^\/w(\d+)$/.exec(cwd);if(!m){say('Open a world folder such as /w0 first');return}
 const files=await walk(cwd,[]),bundle={version:1,files:{}},skipped=[];let i=0;
 for(const f of files){const n=base(f.path);if(n==='meta.bin'||/^r_-?\d+_-?\d+(_(dirty|bak|temp))?\.r55$/.test(n)){say(`Fetching ${++i}: ${f.path}`);bundle.files['/w0/'+n]=b64(await getFile(f.path))}else skipped.push(n)}
 if(!bundle.files['/w0/meta.bin']){say('No meta.bin in this folder; not a complete world');return}
 save(new Blob([JSON.stringify(bundle)],{type:'application/json'}),`world-w${m[1]}-map.json`);say(`Exported ${i} files for the map${skipped.length?'; skipped '+skipped.join(', '):''}`)}catch(e){say(String(e))}};
show('/');
</script></body></html>)FILES";

static void fileRoutes() {
  // Routes match the exact path (route_table.h), so registration order does not matter. (The old per-route
  // ESPAsyncWebServer handlers matched "/files/..." too, which is why the page had to come last.)
  MSC_ROUTE("/files/api/list", HTTP_GET, filesApiList);
  MSC_ROUTE("/files/api/stat", HTTP_GET, filesApiStat);
  MSC_ROUTE("/files/api/read", HTTP_GET, filesApiRead);
  MSC_ROUTE("/files/api/download", HTTP_GET, filesApiDownload);
  MSC_ROUTE("/files", HTTP_GET, [](AsyncWebServerRequest* r) { if (adminAuth(r)) r->send_P(200, "text/html", FILES_HTML); });
}

/* Portable Minespclone scene formats, MES2 and mixed MES3. Browser and Node 22+.
 * Only the legacy adapter knows R55. The transport stores stable packed
 * material IDs, world coordinates, generator identity and verified chunks.
 */
(function(root){'use strict';
const PREFIX='ME2:', MIXED_PREFIX='ME3:', KEY='minespclone:scene:', MAX=32*1024*1024, MAX_CHUNKS=65536;
const te=new TextEncoder(),td=new TextDecoder('utf-8',{fatal:true});
const fail=m=>{throw Error(m)}, need=(v,m)=>{if(!v)fail(m)}, int=(v,a,b)=>Number.isInteger(v)&&v>=a&&v<=b;
const dv=b=>new DataView(b.buffer,b.byteOffset,b.byteLength), key=(x,y,z)=>`${x},${y},${z}`;
const equal=(a,b)=>a.length===b.length&&a.every((v,i)=>v===b[i]);
function b64(b){let s='';for(let i=0;i<b.length;i+=8192)s+=String.fromCharCode(...b.subarray(i,i+8192));return btoa(s);}
function un64(s){need(typeof s==='string'&&s.length<=MAX*2&&/^[A-Za-z0-9+/]*={0,2}$/.test(s),'Invalid Base64');return Uint8Array.from(atob(s),c=>c.charCodeAt(0));}
function code64(b){return b64(b).replace(/\+/g,'-').replace(/\//g,'_').replace(/=+$/,'');}
function uncode64(s){need(/^[A-Za-z0-9_-]+$/.test(s),'Invalid scene code');return un64(s.replace(/-/g,'+').replace(/_/g,'/'));}
function memoryStorage(files={}){const m=new Map(Object.entries(files).map(([p,v])=>['minespclone:v59:'+p,v]));return {get length(){return m.size},key:i=>[...m.keys()][i]??null,getItem:k=>m.get(k)??null,setItem:(k,v)=>m.set(k,String(v)),removeItem:k=>m.delete(k),files:()=>Object.fromEntries([...m].map(([k,v])=>[k.slice('minespclone:v59:'.length),v]))};}
function concat(parts){const n=parts.reduce((s,p)=>s+p.length,0);need(n<=MAX,'Scene exceeds transport size limit');const out=new Uint8Array(n);let off=0;for(const p of parts){out.set(p,off);off+=p.length;}return out;}
async function transform(bytes,decode=false){const C=decode?globalThis.DecompressionStream:globalThis.CompressionStream;need(C,'This browser does not support gzip streams');const reader=new Blob([bytes]).stream().pipeThrough(new C('gzip')).getReader();let n=0,parts=[];try{for(;;){const {value,done}=await reader.read();if(done)break;n+=value.length;need(n<=MAX,'Scene exceeds transport size limit');parts.push(value);}}catch(e){await reader.cancel().catch(()=>{});throw e;}return concat(parts);}
function hash(bytes,seed=2166136261){let h=seed;for(const v of bytes)h=Math.imul(h^v,16777619);return h>>>0;}
function recordHash(k,p){return hash(p,Math.imul(Math.imul(2166136261^k,16777619)^p.length,16777619));}
function validateWorld(w){need(w&&int(w.seed,0,4294967295)&&int(w.generator,0,10)&&int(w.preset,0,8)&&[32,64,128].includes(w.height)&&int(w.columns,4,Math.floor(Math.sqrt(255*255/(w.height/32))))&&int(w.baseGround,3,26)&&int(w.waterLevel,0,27),'Unsupported world configuration / generator');need(w.preset<5||(w.generator>=3&&w.preset<7)||(w.generator>=4&&w.preset<8)||(w.generator>=5&&w.preset<9),'Preset requires newer generator');need(w.generator!==0||w.seed===0,'Legacy generator requires zero seed');need(Array.isArray(w.origin)&&w.origin.length===2&&w.origin.every(v=>int(v,-800000,800000)&&v%8===0),'Invalid world origin');need(Array.isArray(w.player)&&w.player.length===5&&w.player.every(v=>Number.isFinite(v)&&Math.abs(v)<=1000000),'Invalid player coordinates');return w;}
const defaults=()=>({limits:[255,2048,31],render:[72,1,1,1],ray:{axis:'Y',index:56,chosen:64,rayLocked:false},block:9,ui:{outputMode:'0',mode:'2,16',hsweepCache:'2',planeCache:'2',screenSize:'512',showPlot:false,rayGrid:true,rayGrid2:false,rayGrid4:false,rayGrid8:false,rayHierarchy:true,raySteps:true,rayLines:true,rayHits:true}});

// VNEXT: optional Render Lab view state ("lab"). Absent in older codes, and an absent field leaves the page as it is.
const finite=(lo,hi)=>v=>typeof v==='number'&&Number.isFinite(v)&&v>=lo&&v<=hi, bool=v=>typeof v==='boolean', oneOf=(...o)=>v=>o.includes(v);
const LAB_SPEC={night:oneOf(0,1),clouds:oneOf(0,1,2),heat:bool,metricMax:v=>int(v,1,1024),metricAuto:bool,metricGamma:finite(.2,5),rayTrace:oneOf('auto','hdda','sweep','plane'),viewZoom:v=>v==='fit'||int(v,1,8),plot:bool,chunks:bool,uiScale:v=>int(v,50,125)};
const PLOT_SPEC={scale:finite(.25,32),auto:bool,panX:finite(-1e6,1e6),panY:finite(-1e6,1e6)};
const INSPECTOR_SPEC={yaw:v=>v===null||finite(-1e6,1e6)(v),pitch:finite(-4,4),dist:finite(0,1e6),panX:finite(-1e6,1e6),panZ:finite(-1e6,1e6),follow:bool,renderer:oneOf('webgl','2d'),fills:bool,edges:bool,blocks:bool,grid:bool,cut:oneOf('none','low','high','plane'),cutAxis:oneOf('x','y','z'),cutIndex:v=>int(v,0,100000)};
function pick(src,spec,what){need(src&&typeof src==='object'&&!Array.isArray(src),'Invalid '+what);const o={};for(const k of Object.keys(spec))if(src[k]!==undefined){need(spec[k](src[k]),'Invalid '+what+': '+k);o[k]=src[k];}return o;}
function labSettings(d){const a=pick(d,LAB_SPEC,'view settings');if(d.rayPlot!==undefined)a.rayPlot=pick(d.rayPlot,PLOT_SPEC,'ray plot view');if(d.inspector!==undefined){const i=pick(d.inspector,INSPECTOR_SPEC,'chunk inspector view'),h=d.inspector.hidden;if(h!==undefined){need(h&&typeof h==='object'&&Object.keys(h).length<=16&&Object.entries(h).every(([k,v])=>/^\w{1,24}$/.test(k)&&typeof v==='boolean'),'Invalid chunk inspector view: hidden');i.hidden={...h};}a.inspector=i;}return a;}
function settings(d){const a=defaults();need(d&&typeof d==='object','Missing scene settings');if(d.limits!==undefined){need(Array.isArray(d.limits)&&d.limits.length===3&&d.limits.every((v,i)=>int(v,[1,16,4][i],[1024,3844,255][i])),'Invalid scene limits');a.limits=d.limits.slice();}if(d.render!==undefined){need(Array.isArray(d.render)&&d.render.length===4&&int(d.render[0],56,96)&&d.render.slice(1).every(v=>v===0||v===1||typeof v==='boolean'),'Invalid rendering settings');a.render=d.render.map(Number);}if(d.ray!==undefined){const r=d.ray;need(r&&['X','Y'].includes(r.axis)&&int(r.index,0,r.axis==='X'?127:111)&&int(r.chosen,-1,r.axis==='X'?111:127),'Invalid ray selection');a.ray={axis:r.axis,index:r.index,chosen:r.chosen,rayLocked:!!r.rayLocked};}if(d.block!==undefined){need(int(d.block,1,15),'Invalid selected material');a.block=d.block;}if(d.ui!==undefined){need(d.ui&&typeof d.ui==='object','Invalid UI settings');for(const k of Object.keys(a.ui)){const v=d.ui[k];if(v===undefined)continue;if(typeof a.ui[k]==='boolean')a.ui[k]=!!v;else if(k==='outputMode'&&/^(?:[0-9]|[12][0-9]|3[0-2])$/.test(String(v)))a.ui[k]=String(v);else if((k==='hsweepCache'||k==='planeCache')&&/^[012]$/.test(String(v)))a.ui[k]=String(v);else if(k==='mode'&&/^(?:0,4|4,16|[123],(?:4|8|16|32|64|128))$/.test(String(v)))a.ui[k]=String(v);else if(k==='screenSize'&&int(+v,256,960))a.ui[k]=String(v);}}
if(d.lab!==undefined)a.lab=labSettings(d.lab);
return a;}
// Current storage metadata adapter only. MES2 never stores these bytes.
function readMeta(b){need(b.length===48||b.length===40,'Invalid R55 metadata length');const v=dv(b);need(v.getUint32(0,true)===(b.length===40?0x4d433959:b[4]===32?0x4d435345:0x54435345),'Invalid world metadata magic');return validateWorld({height:b[4],columns:b[5],baseGround:b[6],waterLevel:b[7],origin:[v.getInt32(8,true),v.getInt32(12,true)],player:Array.from({length:5},(_,i)=>v.getFloat32(16+4*i,true)),preset:b[36],seed:b.length===48?v.getUint32(40,true):0,generator:b.length===48?b[44]:0});}
function workingHeight(files,preferred){const p=preferred>32?files["/t0/meta.bin"]:files["/w0/meta.bin"];const chosen=p||files["/w0/meta.bin"]||files["/t0/meta.bin"];return chosen?readMeta(un64(chosen)).height:32;}
function writeMeta(w){validateWorld(w);const b=new Uint8Array(48),v=dv(b);v.setUint32(0,w.height===32?0x4d435345:0x54435345,true);b.set([w.height,w.columns,w.baseGround,w.waterLevel],4);w.origin.forEach((n,i)=>v.setInt32(8+i*4,n,true));w.player.forEach((n,i)=>v.setFloat32(16+i*4,n,true));b[36]=w.preset;v.setUint32(40,w.seed,true);b[44]=w.generator;return b;}
function configure(lab,w){validateWorld(w);need((lab.mapHeight?lab.mapHeight(w.height):w.height===32)&&lab.mapSeed(w.seed,w.generator)&&lab.mapPreset(w.preset)&&lab.mapConfig(w.baseGround,w.waterLevel),'Generator unavailable');}
function validateRecord(b,off,k){need(off>=0&&off+10<=b.length,'Truncated R55 record');const v=dv(b),n=v.getUint16(off+4,true);need(b[off]===77&&b[off+1]===82&&b[off+2]===k&&b[off+3]===1&&k<64&&n<=260&&off+10+n<=b.length,'Invalid R55 record header');need(v.getUint32(off+6,true)===recordHash(k,b.subarray(off+10,off+10+n)),'R55 record checksum mismatch');return off+10+n;}
function snapshotKeys(b){need(b.length>=260&&dv(b).getUint32(0,true)===0x3535524d,'Invalid R55 snapshot');const keys=[],v=dv(b);let off=260;for(let k=0;k<64;k++){const p=v.getUint32(4+k*4,true);if(!p)continue;need(p===off,'Invalid R55 offset table (no silent recovery)');off=validateRecord(b,p,k);keys.push(k);}need(off===b.length,'Unindexed R55 data');return keys;}
function crc32(bytes){let c=0xffffffff;for(const x of bytes){c^=x;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return (~c)>>>0;}
// Interchange must validate the whole supplied log, not just the newest
// checkpoint. Each checkpoint must name the latest previously seen record.
function dirtyKeys(b,tall=false){
 let off=0;const keys=new Set();
 if(!tall||b.length<4||dv(b).getUint32(0,true)!==0x31533552){
  while(off<b.length){const k=b[off+2];off=validateRecord(b,off,k);keys.add(k);}return keys;
 }
 const v=dv(b),latest=new Uint32Array(64);
 for(let start=0;start<b.length;start+=4096){
  const limit=start+4096,stop=Math.min(limit,b.length);
  need(start+20<=stop&&v.getUint32(start,true)===0x31533552&&b[start+4]===1,'Invalid R55 segment framing');
  const mode=b[start+5],n=v.getUint16(start+6,true);
  need(mode<16&&n<=256&&start+20+n<=stop&&v.getUint32(start+8,true)===start&&v.getUint32(start+16,true)===crc32(b.subarray(start,start+16)),'Invalid R55 checkpoint header');
  need((start===0?n===0&&mode===0:n>0)&&v.getUint32(start+12,true)===crc32(b.subarray(start+20,start+20+n)),'R55 checkpoint checksum mismatch');
  off=start+20;const end=off+n,width=(mode&3)+1;
  if(n){
   let base=0,bitmap=-1;if(mode&8){need(off+4<=end,'Invalid R55 checkpoint base');base=v.getUint32(off,true);off+=4;need(base>0&&base<=start,'Invalid R55 checkpoint base');}
   if(mode&4){need(off+8<=end,'Invalid R55 checkpoint bitmap');bitmap=off;off+=8;}
   for(let k=0;k<64;k++){
    if(bitmap>=0&&!(b[bitmap+(k>>3)]&(1<<(k&7)))){need(!latest[k],'Missing R55 checkpoint key');continue;}
    need(off+width<=end,'Truncated R55 checkpoint offset');let a=0;for(let j=0;j<width;j++)a+=b[off++]*2**(8*j);
    need(bitmap<0||a>0,'Invalid R55 checkpoint offset');if(a&&base)a+=base-1;
    need(a===latest[k],'Incorrect R55 checkpoint offset');
   }
   need(off===end,'Trailing R55 checkpoint data');
  }
  while(off<stop){
   if(!b[off]){need(stop===limit&&limit-off<270&&b.subarray(off,stop).every(x=>x===0),'Invalid R55 segment padding');off=stop;break;}
   const k=b[off+2],next=validateRecord(b,off,k);need(next<=stop,'R55 record crosses checkpoint boundary');
   latest[k]=off+1;keys.add(k);off=next;
  }
 }
 return keys;
}
function validateCoord(x,y,z,height=32){need(int(x,-100000,100000)&&int(z,-100000,100000)&&int(y,0,height/8-1),'Chunk outside supported coordinates');}
function validateRaw(raw){need(raw instanceof Uint8Array&&raw.length===256&&raw.every(v=>(v&15)<=15&&(v>>4)<=15),'Unknown material ID or invalid packed chunk');return raw;}
function sorted(chunks,height=32){need(chunks instanceof Map&&chunks.size<=MAX_CHUNKS,'Too many chunks');return [...chunks].map(([k,raw])=>{const [x,y,z]=k.split(',').map(Number);validateCoord(x,y,z,height);validateRaw(raw);return {x,y,z,raw};}).sort((a,b)=>a.z-b.z||a.x-b.x||a.y-b.y);}
async function fromLegacy(d,wasm,makeLab){
 need(d&&d.version===1&&d.files&&typeof d.files==='object'&&!Array.isArray(d.files),'Invalid legacy scene');
 const files=d.files,root=d.worldHeight>32?'/t0':d.worldHeight===32?'/w0':files['/w0/meta.bin']?'/w0':'/t0',world=readMeta(un64(files[root+'/meta.bin']));
 need((root==='/w0')===(world.height===32)&&(!d.worldHeight||d.worldHeight===world.height),'Mismatched scene height');
 let total=0,regions=new Map();for(const [p,s] of Object.entries(files)){total+=typeof s==='string'?s.length:MAX*3;need(total<=MAX*2,'Legacy scene too large');if(p===root+'/meta.bin')continue;
 // Working storage can contain the inactive height namespace; transport only the selected world.
 if(d.worldHeight&&((root==='/w0'&&p.startsWith('/t0/'))||(root==='/t0'&&p.startsWith('/w0/'))))continue;
 const re=world.height===32?/^\/w0\/r_(-?\d+)_(-?\d+)(?:_(dirty|bak|temp))?\.r55$/:/^\/t0\/r_(-?\d+)_(-?\d+)_b(\d+)(?:_(dirty|bak|temp))?\.r55$/;
 const m=re.exec(p);need(m,'Unknown legacy file: '+p);const x=+m[1],z=+m[2],bank=world.height===32?0:+m[3],kind=m[world.height===32?3:4]||'base';
 need(int(x,-25000,25000)&&int(z,-25000,25000)&&int(bank,0,world.height/32-1),'Region outside supported bounds');const rk=`${x},${z},${bank}`,r=regions.get(rk)||{x,z,bank};r[kind]=un64(s);regions.set(rk,r);}
 const lab=await makeLab(wasm,memoryStorage(files));configure(lab,world);const chunks=new Map();for(const r of regions.values()){let keys=new Set();if(r.base||r.bak)for(const k of snapshotKeys(r.base||r.bak))keys.add(k);if(r.dirty)for(const k of dirtyKeys(r.dirty,world.height>32))keys.add(k);for(const k of keys){const x=r.x*4+((k>>2)&3),y=r.bank*4+(k&3),z=r.z*4+(k>>4);validateCoord(x,y,z,world.height);const raw=lab.storedChunk(x,y,z);need(raw,'Missing indexed R55 record');chunks.set(key(x,y,z),validateRaw(raw));need(chunks.size<=MAX_CHUNKS,'Too many saved chunks');}}
 return {world,settings:settings(d),chunks,kind:'compact'};}
const MODES=['raw4','raw8','xor4','sparse'], MIXED=['grouped','columnar'];
function recordHeader(r){const b=new Uint8Array(13),v=dv(b);v.setInt32(0,r.x,true);b[4]=r.y;v.setInt32(5,r.z,true);v.setUint32(9,hash(r.raw),true);return b;}
function packRows(scene,rows,encoding,kind,bounds,groups){
 const mixed=MIXED.includes(encoding),header=te.encode(JSON.stringify({format:mixed?3:2,materialSchema:1,kind,encoding,world:scene.world,settings:settings(scene.settings),count:rows.length,...(bounds?{bounds}:{}),...(mixed?{groups:groups.map(g=>g.length)}:{})})),h=new Uint8Array(4);dv(h).setUint32(0,header.length,true);const parts=[h,header];
 if(!mixed){for(const r of rows)parts.push(recordHeader(r),r[encoding]);}
 else for(let i=0;i<MODES.length;i++){const g=groups[i],mode=MODES[i];if(encoding==='columnar'){for(const r of g)parts.push(recordHeader(r));for(const r of g)parts.push(r[mode]);}else for(const r of g)parts.push(recordHeader(r),r[mode]);}
 return concat(parts);
}
// Raw-size selection: stable tie order Raw4, Raw8, XOR, Sparse.
// XOR ties Raw4 at 256 bytes; the four uniform candidates remain available.
function groupRows(rows){const groups=MODES.map(()=>[]);for(const r of rows){let best=0;for(let i=1;i<MODES.length;i++)if(r[MODES[i]].length<r[MODES[best]].length)best=i;groups[best].push(r);}return groups;}
function unpack(raw){const a=new Uint8Array(512);for(let i=0;i<512;i++)a[i]=(raw[i>>1]>>((i&1)*4))&15;return a;}
function xor(a,b){return a.map((v,i)=>v^b[i]);}
function sparse(a,b){const edits=[];for(let i=0;i<512;i++){const shift=(i&1)*4,v=(a[i>>1]>>shift)&15;if(v!==((b[i>>1]>>shift)&15))edits.push((i<<4)|v);}const out=new Uint8Array(2+edits.length*2),v=dv(out);v.setUint16(0,edits.length,true);edits.forEach((e,i)=>v.setUint16(2+i*2,e,true));return out;}
function validateBounds(b,height=32){need(b&&int(b.x0,-100000,100000)&&int(b.x1,b.x0,100000)&&int(b.z0,-100000,100000)&&int(b.z1,b.z0,100000),'Invalid archive bounds');const n=(b.x1-b.x0+1)*(b.z1-b.z0+1)*(height/8);need(n<=MAX_CHUNKS,'Archive region too large');return n;}
async function encode(scene,lab,{archive=null,force=null}={}){configure(lab,scene.world);const rows=[];if(archive){validateBounds(archive,scene.world.height);for(let z=archive.z0;z<=archive.z1;z++)for(let x=archive.x0;x<=archive.x1;x++)for(let y=0;y<scene.world.height/8;y++){const raw=scene.chunks.get(key(x,y,z))||lab.chunk(x,y,z).raw;rows.push({x,y,z,raw,raw4:raw,raw8:unpack(raw)});}}else{for(const r of sorted(scene.chunks,scene.world.height)){const base=lab.chunk(r.x,r.y,r.z).raw;if(equal(r.raw,base))continue;rows.push({...r,raw4:r.raw,raw8:unpack(r.raw),xor4:xor(r.raw,base),sparse:sparse(r.raw,base)});}}
 const available=archive?['raw4','raw8']:[...MODES,...MIXED];need(force===null||available.includes(force),'Unsupported forced encoding');const candidates=force?[force]:available;let best=null,results={};const groups=archive?null:groupRows(rows);for(const encoding of candidates){const mixed=MIXED.includes(encoding);const size=mixed?groups.reduce((n,g,i)=>n+g.reduce((t,r)=>t+13+r[MODES[i]].length,0),65540):rows.reduce((n,r)=>n+13+r[encoding].length,65540);if(size>MAX)continue;const payload=packRows(scene,rows,encoding,archive?'archive':'compact',archive,groups),bytes=await transform(payload);results[encoding]=bytes.length;if(!best||bytes.length<best.bytes.length)best={bytes,encoding};}
 need(best,'No encoding fits the transport size limit');const code=(MIXED.includes(best.encoding)?MIXED_PREFIX:PREFIX)+code64(best.bytes);return {...best,code,results,count:rows.length,kind:archive?'archive':'compact'};}
function binaryArchive(result){need(result.kind==='archive','Expected archive export');return concat([te.encode('MES2'),result.bytes]);}
async function decode(input,wasm,makeLab){let bytes,expectedFormat=2;if(typeof input==='string'){const s=input.trim();if(s.startsWith('{'))return fromLegacy(JSON.parse(s),wasm,makeLab);need(s.startsWith(PREFIX)||s.startsWith(MIXED_PREFIX),'Unknown scene format (experimental ME1 codes are not supported)');expectedFormat=s.startsWith(MIXED_PREFIX)?3:2;bytes=uncode64(s.slice(PREFIX.length));}else{const b=new Uint8Array(input);if(b.length>=4&&td.decode(b.subarray(0,4))==='MES2')bytes=b.subarray(4);else return decode(td.decode(b),wasm,makeLab);}
 const payload=await transform(bytes,true),v=dv(payload);need(payload.length>=4,'Truncated scene');const n=v.getUint32(0,true);need(n<=65536&&4+n<=payload.length,'Invalid scene header');const h=JSON.parse(td.decode(payload.subarray(4,4+n)));need(h.format===expectedFormat,'Scene prefix / format mismatch');const mixed=h.format===3&&MIXED.includes(h.encoding);need((mixed||h.format===2&&MODES.includes(h.encoding))&&h.materialSchema===1&&['compact','archive'].includes(h.kind)&&int(h.count,0,MAX_CHUNKS),'Unsupported portable scene format');if(mixed)need(h.kind==='compact'&&Array.isArray(h.groups)&&h.groups.length===4&&h.groups.every(n=>int(n,0,h.count))&&h.groups.reduce((a,b)=>a+b,0)===h.count,'Invalid mixed group counts');validateWorld(h.world);if(h.kind==='archive'){need(['raw4','raw8'].includes(h.encoding)&&h.count===validateBounds(h.bounds,h.world.height),'Invalid archival snapshot');}
 const chunks=new Map();let lab;if(h.encoding==='xor4'||h.encoding==='sparse'||mixed&&(h.groups[2]||h.groups[3])){lab=await makeLab(wasm,memoryStorage());configure(lab,h.world);}let off=4+n;const take=n=>{need(off+n<=payload.length,'Truncated chunk data');const b=payload.subarray(off,off+n);off+=n;return b;};function readChunk(header,encoding){const r=dv(header),x=r.getInt32(0,true),y=r.getUint8(4),z=r.getInt32(5,true),checksum=r.getUint32(9,true);validateCoord(x,y,z,h.world.height);const k=key(x,y,z);need(!chunks.has(k),'Duplicate chunk');if(h.kind==='archive')need(x>=h.bounds.x0&&x<=h.bounds.x1&&z>=h.bounds.z0&&z<=h.bounds.z1,'Chunk outside archive');let raw;if(encoding==='raw4')raw=take(256).slice();else if(encoding==='raw8'){const a=take(512);raw=new Uint8Array(256);for(let j=0;j<512;j++){need(a[j]<16,'Invalid material ID');raw[j>>1]|=a[j]<<((j&1)*4);}}else {const base=lab.chunk(x,y,z).raw;if(encoding==='xor4')raw=xor(base,take(256));else{raw=base.slice();const count=dv(take(2)).getUint16(0,true);need(count<=512,'Invalid sparse edit count');const data=dv(take(count*2));let last=-1;for(let j=0;j<count;j++){const e=data.getUint16(2*j,true),idx=e>>4,sh=(idx&1)*4;need(idx<512&&idx>last,'Invalid sparse edit index');last=idx;raw[idx>>1]=(raw[idx>>1]&~(15<<sh))|((e&15)<<sh);}}}
 need(hash(raw)===checksum,'Reconstructed voxel checksum mismatch (generator or payload differs)');chunks.set(k,validateRaw(raw));}
 if(mixed){for(let i=0;i<4;i++){const count=h.groups[i],mode=MODES[i];if(h.encoding==='columnar'){const headers=take(count*13);for(let j=0;j<count;j++)readChunk(headers.subarray(j*13,j*13+13),mode);}else for(let j=0;j<count;j++)readChunk(take(13),mode);}}else for(let i=0;i<h.count;i++)readChunk(take(13),h.encoding);
 need(off===payload.length,'Unexpected trailing scene bytes');return {world:h.world,settings:settings(h.settings),chunks,kind:h.kind,bounds:h.bounds};}
function toLegacy(scene,lab){validateWorld(scene.world);const groups=new Map();for(const r of sorted(scene.chunks,scene.world.height)){const rx=Math.floor(r.x/4),rz=Math.floor(r.z/4),k=((r.z&3)*4+(r.x&3))*4+(r.y&3),p=scene.world.height===32?`/w0/r_${rx}_${rz}.r55`:`/t0/r_${rx}_${rz}_b${r.y>>2}.r55`;if(!groups.has(p))groups.set(p,[]);const encoded=r.raw.every(v=>v===0)?new Uint8Array():lab.analyzeRaw(r.raw).encoded;groups.get(p).push({k,encoded});}const files={[scene.world.height===32?'/w0/meta.bin':'/t0/meta.bin']:b64(writeMeta(scene.world))};for(const [p,records] of groups){records.sort((a,b)=>a.k-b.k);const table=new Uint8Array(260),v=dv(table);v.setUint32(0,0x3535524d,true);let off=260;const parts=[table];for(const {k,encoded} of records){v.setUint32(4+k*4,off,true);const h=new Uint8Array(10),d=dv(h);h.set([77,82,k,1]);d.setUint16(4,encoded.length,true);d.setUint32(6,recordHash(k,encoded),true);parts.push(h,encoded);off+=10+encoded.length;}files[p]=b64(concat(parts));}return {version:1,worldHeight:scene.world.height,files,...settings(scene.settings)};}
function namedKeys(storage){return Array.from({length:storage.length},(_,i)=>storage.key(i)).filter(k=>k&&k.startsWith(KEY)).sort();}
function downloadArchive(result,name='world'){const blob=new Blob([binaryArchive(result)],{type:'application/octet-stream'}),url=URL.createObjectURL(blob),a=document.createElement('a');a.href=url;a.download=name.replace(/[^a-zA-Z0-9_-]+/g,'_')+'.mescene';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);}
function camera(w){return {x:w.origin[0]+w.player[0],y:w.player[1],z:w.origin[1]+w.player[2],yaw:w.player[3],pitch:w.player[4]};}
const api={PREFIX,MIXED_PREFIX,KEY,key,memoryStorage,fromLegacy,toLegacy,encode,decode,configure,defaults,settings,namedKeys,downloadArchive,binaryArchive,camera,equal,readMeta,writeMeta,workingHeight,validateBounds};if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.SceneCodec=api;
})(globalThis);

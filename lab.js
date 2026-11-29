// Shared browser/Node host. Storage uses a dedicated namespace.
async function createLab(bytes, storage) {
  let e; const handles=new Map(); let next=1; const prefix='minespclone:v59:';
  const mem=()=>new Uint8Array(e.memory.buffer);
  const path=p=>{const m=mem();let end=p;while(m[end])end++;return new TextDecoder().decode(m.subarray(p,end));};
  const keys=()=>Array.from({length:storage.length},(_,i)=>storage.key(i)).filter(k=>k&&k.startsWith(prefix));
  const env={sinf:Math.sin,cosf:Math.cos,tanf:Math.tan,hostMicros:()=>Math.floor(performance.now()*1000)>>>0,
    hostExists(p){const k=prefix+path(p);return keys().some(x=>x===k||x.startsWith(k+'/'))?1:0;},
    hostRemove(p){const k=prefix+path(p);for(const x of keys())if(x===k||x.startsWith(k+'/'))storage.removeItem(x);},
    hostRename(a,b){const x=prefix+path(a),y=prefix+path(b),v=storage.getItem(x);if(v===null||storage.getItem(y)!==null)return 0;try{storage.setItem(y,v);storage.removeItem(x);return 1;}catch(e){return 0;}},
    hostNextDirty(d,p,n){const dir=prefix+path(d)+'/';const k=keys().find(k=>k.startsWith(dir)&&k.endsWith('_dirty.r55'));if(!k)return 0;const a=new TextEncoder().encode(k.slice(prefix.length,-10)+'.r55');if(a.length>=n)return 0;mem().set(a,p);mem()[p+a.length]=0;return 1;},
    hostOpen(p,w){const k=prefix+path(p),s=storage.getItem(k);if(!w&&s===null)return 0;const id=next++;handles.set(id,{k,w,data:w===1||s===null?new Uint8Array():Uint8Array.from(atob(s),c=>c.charCodeAt(0))});return id;},
    hostSize(id){return handles.get(id).data.length;},
    hostRead(id,pos,p,n){const d=handles.get(id).data.subarray(pos,pos+n);mem().set(d,p);return d.length;},
    hostWrite(id,pos,p,n){const h=handles.get(id);if(!h.w)return 0;if(pos+n>h.data.length){const d=new Uint8Array(pos+n);d.set(h.data);h.data=d;}h.data.set(mem().subarray(p,p+n),pos);return n;},
    hostClose(id){const h=handles.get(id);try{if(h.w)storage.setItem(h.k,btoa(Array.from(h.data,c=>String.fromCharCode(c)).join('')));return 1;}catch(err){return 0;}finally{handles.delete(id);}}
  };
  e=(await WebAssembly.instantiate(bytes,{env})).instance.exports;e.labInit();
  return {limits:(steps,slots,cols)=>e.labLimits(steps,slots,cols),limitInfo:()=>Array.from({length:5},(_,i)=>e.labLimitInfo(i)),step:(dt,yaw,pitch,keys=0,actions=0)=>e.labStep(dt,yaw,pitch,keys,actions),traceRay(x,y){const n=e.labTraceRay(x,y);const info=Array.from(new Int32Array(e.memory.buffer,e.labRayInfo(),7));const a=new Int32Array(e.memory.buffer,e.labRayEvents(),n*6);return {x,y,origin:info.slice(0,3).map(v=>v/1048576),dir:info.slice(3,6).map(v=>v/65536),color:info[6],events:Array.from({length:n},(_,i)=>({kind:a[i*6],cell:Array.from(a.slice(i*6+1,i*6+4)),t:a[i*6+4]/1048576,value:a[i*6+5]}))};},seed:(s,v=7)=>e.labSeed(s,v),mapSeed:(s,v=7)=>e.labMapSeed(s,v),worldSeed:()=>e.labWorldSeed()>>>0,activePreset:()=>e.labActivePreset(),generator:()=>e.labGenerator(),volumeField:(f,x,y,z)=>e.labVolumeField(f,x,y,z),field:(f,x,z)=>e.labMapField(f,x,z),riverDistance:(x,z)=>e.labRiverDistance(x,z),preset:p=>e.labPreset(p),mapPreset:p=>e.labMapPreset(p),storageTest:stage=>e.labStorageTest(stage),chunk(x,y,z){const p=e.labChunk(x,y,z);if(!p)throw Error('Chunk outside map bounds');const a=Array.from(new Uint32Array(e.memory.buffer,p,24));if(!a[4])throw Error('Codec round-trip mismatch');return {genUs:a[0],encodeUs:a[1],bytes:a[2],decodeUs:a[3],counts:a.slice(5,8),materials:a.slice(8,24),encoded:new Uint8Array(e.memory.buffer,e.labChunkEncoded(),a[2]).slice(),raw:new Uint8Array(e.memory.buffer,e.labChunkPixels(),256).slice()};},scene:fresh=>e.labScene(fresh?1:0),render(mode,width,pairs=1){const start=performance.now();const checksum=e.labRender(mode,width,pairs)>>>0;const ms=performance.now()-start;const p=Array.from(new Uint32Array(e.memory.buffer,e.labProfile(),26));return {checksum:checksum.toString(16).padStart(8,'0'),msPerPass:ms/(pairs*2),pixels:new Uint16Array(e.memory.buffer,e.labPixels(),128*112).slice(),profile:p,histogram:Array.from(new Uint32Array(e.memory.buffer,e.labHistogram(),9*23))};}};
}
if(typeof module!=='undefined')module.exports={createLab};

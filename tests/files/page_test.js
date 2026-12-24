// /files page logic test (Node 22+). Usage: node page_test.js <savesDir> [webDir]
//   savesDir : a LittleFS-like tree containing w0/meta.bin and w0/r_*.r55 (e.g. ./saves from the native build)
//   webDir   : optional path to the project's web/ folder (lab.js, scene.js, engine.wasm) to also check that
//              the exported map JSON bundle is accepted by the real SceneCodec importer.
// Extracts the page script from device_files.h, so it always tests what the firmware serves.
const vm=require('vm'),fs=require('fs'),path=require('path');
const SAVES=process.argv[2]||path.join(__dirname,'fixtures'),WEB=process.argv[3];
const hdr=fs.readFileSync(path.join(__dirname,'../../firmware/minespclone/src/net/device_files.h'),'utf8');
const html=/R"FILES\(([\s\S]*)\)FILES";/.exec(hdr)[1],script=/<script>([\s\S]*)<\/script>/.exec(html)[1];
let failed=0;const check=(c,m)=>{if(!c){failed++;console.log('FAIL:',m)}};
const stub=new Proxy(function(){},{get:(t,k)=>k==='style'?{}:k==='insertRow'?()=>({insertCell:()=>stub}):stub,set:()=>true,apply:()=>stub});
const ctx={document:{getElementById:()=>stub,createElement:()=>stub,querySelectorAll:()=>[]},fetch:async()=>({ok:false,status:0,text:async()=>'stub'}),
 location:{},URL:{createObjectURL:()=>'',revokeObjectURL(){}},Blob,TextEncoder,TextDecoder,btoa,console,setTimeout,clearTimeout,Uint8Array,Int32Array,DataView,Math,Set,Promise,Error};
vm.createContext(ctx);vm.runInContext(script+';this.api={inspectR55,inspectMeta,zipStore,crc32,b64,walk,listDir,collect,sel,px1Encode,px1Decode,PX1Dec,viewStep,getFile,getFiles,parseBundle}',ctx);
const {inspectR55,inspectMeta,zipStore,walk,listDir,collect,sel}=ctx.api;
// Export completeness: a fake /files/api/list that pages like the firmware (32 per page).
function fakeList(n){return async u=>{const q=new URL(u,'http://x'),start=+q.searchParams.get('start')||0,items=[];
 for(let i=start;i<Math.min(n,start+32);i++)items.push({n:'f'+i,s:1,d:0});return{ok:true,status:200,json:async()=>({total:1,used:1,heap:1,running:0,start,items,more:start+32<n?1:0})}}}
ctx.fetch=fakeList(700);
// ---- V63bm: PX1 codec in the page (matches firmware px1.h), viewer stepping, PX1 downloads.
{const {px1Encode,px1Decode,PX1Dec,viewStep}=ctx.api,P=path.join(__dirname,'px1'),txt=new Uint8Array(fs.readFileSync(path.join(P,'sample.txt'))),cpp=new Uint8Array(fs.readFileSync(path.join(P,'sample_cpp.px1')));
 const eq=(a,b)=>a.length===b.length&&a.every((v,i)=>v===b[i]);
 check(eq(px1Decode(cpp),txt),'JS decoder vs firmware encoder output');
 const js=px1Encode(txt);check(eq(js,cpp),'JS encoder must match the firmware encoder byte for byte ('+js.length+' vs '+cpp.length+' B)');
 fs.writeFileSync(path.join(require('os').tmpdir(),'files_page_js.px1'),Buffer.from(js));
 for(const data of [new Uint8Array(0),new Uint8Array(3000).fill(7),Uint8Array.from({length:4000},(_,i)=>(i*131+i*i)&255),Uint8Array.from({length:2000},()=>Math.random()*256|0)])check(eq(px1Decode(px1Encode(data)),data),'round trip '+data.length);
 let threw=false;try{const b=cpp.slice();b[20]^=0x40;b[6]=0x55;px1Decode(b)}catch(e){threw=true}check(threw,'corrupt block header must throw');
 threw=false;try{px1Decode(cpp.subarray(0,cpp.length-4))}catch(e){threw=/mid-block/.test(e.message)}check(threw,'torn stream must be reported');
 // live view of a growing .px1 log: raw tails in any split feed one decoder
 const v={off:0,wire:0,size:0,text:'',td:new TextDecoder(),dec:new PX1Dec()};for(let p=0;p<cpp.length;){const n=1+Math.floor(Math.random()*400);viewStep(v,{px1:false,bytes:cpp.subarray(p,p+n),size:cpp.length});p+=n}
 check(v.text===new TextDecoder().decode(txt)&&v.off===cpp.length,'viewer on a growing .px1');
 // live view of a plain file: each poll is a fresh PX1 stream of the tail from v.off
 const w={off:0,wire:0,size:0,text:'',td:new TextDecoder(),dec:null};while(w.off<txt.length){const n=1+Math.floor(Math.random()*3000);viewStep(w,{px1:true,bytes:px1Encode(txt.subarray(w.off,w.off+n)),size:txt.length})}
 check(w.text===new TextDecoder().decode(txt)&&w.wire<txt.length,'viewer on a plain file (wire '+w.wire+' B for '+txt.length+' B)');
 console.log('px1 checks done: '+txt.length+' B text, '+cpp.length+' B PX1 ('+Math.round(100*cpp.length/txt.length)+'%)')}
const done=(async()=>{
 {const raw=new Uint8Array(fs.readFileSync(path.join(__dirname,'px1','sample.txt')));ctx.fetch=async()=>({ok:true,status:200,headers:{get:k=>({'X-PX1':'1','X-File-Size':String(raw.length)})[k]||null},arrayBuffer:async()=>ctx.api.px1Encode(raw).buffer});
  const got=await ctx.api.getFile('/logs/x.txt');check(got.length===raw.length&&got.every((v,i)=>v===raw[i]),'getFile must decode a PX1 download');ctx.fetch=fakeList(700)}
 // V63bo: mass fetch packs the small files of a folder into one bundle request (PX1 stream of F/E records)
 {const root=path.join(__dirname,'fixtures'),u32=v=>[v&255,v>>>8&255,v>>>16&255,v>>>24&255];let reqs={bundle:0,download:0},bundleFail=false;
  const bundleOf=(dir,start,small,max)=>{const names=fs.readdirSync(path.join(root,dir)).sort();const recs=[];let files=0,idx=0,next=0xFFFFFFFF;
   for(const n of names){const at=idx++;if(at<start)continue;const fp=path.join(root,dir,n),st=fs.statSync(fp);if(st.isDirectory()||st.size>small)continue;
    if(files>=max){next=at;break}const d=fs.readFileSync(fp),nb=Buffer.from(n);recs.push(70,nb.length,...nb,...u32(d.length),...d);files++}
   recs.push(69,...u32(next));return ctx.api.px1Encode(Uint8Array.from(recs))};
  ctx.fetch=async(url)=>{const u=new URL(url,'http://x'),q=k=>u.searchParams.get(k);
   if(u.pathname==='/files/api/bundle'){reqs.bundle++;if(bundleFail)return{ok:false,status:503,text:async()=>'low heap'};const z=bundleOf(q('dir'),+q('start'),+q('small'),2);
    return{ok:true,status:200,headers:{get:k=>k==='X-PX1'?'1':null},arrayBuffer:async()=>z.buffer}}
   if(u.pathname==='/files/api/download'){reqs.download++;const d=new Uint8Array(fs.readFileSync(path.join(root,q('path'))));
    return{ok:true,status:200,headers:{get:k=>({'X-PX1':'0','X-File-Size':String(d.length)})[k]||null},arrayBuffer:async()=>d.buffer.slice(d.byteOffset,d.byteOffset+d.length)}}
   throw Error('unexpected '+url)};
  const list=fs.readdirSync(path.join(root,'w0')).sort().map(n=>({path:'/w0/'+n,size:fs.statSync(path.join(root,'w0',n)).size}));
  const got=await ctx.api.getFiles(list);let same=list.every(f=>Buffer.compare(Buffer.from(got.get(f.path)),fs.readFileSync(path.join(root,f.path)))===0);
  check(same&&reqs.download===0&&reqs.bundle>0,'getFiles via bundles: '+JSON.stringify(reqs));console.log('getFiles: '+list.length+' files in '+reqs.bundle+' bundle requests (2 files per bundle in this test)');
  bundleFail=true;reqs={bundle:0,download:0};const g2=await ctx.api.getFiles(list);check(list.every(f=>g2.has(f.path))&&reqs.download===list.length,'bundle failure falls back to single downloads');
  let threw=false;try{ctx.api.parseBundle(Uint8Array.from([70,1,65,9,0,0,0,1]))}catch(e){threw=true}check(threw,'truncated bundle must throw');
  ctx.fetch=fakeList(700)}const all=await walk('/big',[]);check(all.length===700,'walk returned '+all.length+' of 700 (silent truncation)');
 const capped=await listDir('/big',600);check(capped.truncated&&capped.items.length>=600,'display cap not flagged as truncated');
 ctx.fetch=fakeList(5000);let threw=false;try{await walk('/big',[])}catch(e){threw=/Too many entries/.test(e.message)}check(threw,'walk over the hard limit must throw, not truncate');
 ctx.fetch=async()=>({ok:true,status:200,json:async()=>({items:[],more:1})});threw=false;try{await walk('/x',[])}catch(e){threw=/stalled/.test(e.message)}check(threw,'stalled listing must throw');
 console.log('export completeness checks done')})();
const done2=done.then(async()=>{for(const n of [0,1,31,32,33,599,600,601,607,608,609,640,641,700,1000]){ctx.fetch=fakeList(n);const c=await listDir('/big',600),want=Math.min(n,600);
  check(c.items.length===want&&c.truncated===(n>600),'cap boundary n='+n+': shown '+c.items.length+' truncated='+c.truncated+' (want '+want+', '+(n>600)+')')}
 for(const n of [0,1,608,609,700,3999]){ctx.fetch=fakeList(n);const w=await walk('/big',[]);check(w.length===n,'uncapped walk n='+n+' got '+w.length)}
 console.log('cap boundary checks done');ctx.fetch=fakeList(700);const c=await listDir('/big',600);check(c.items.length===600&&c.truncated,'display cap must be exactly 600, got '+c.items.length);
 // selection dedupe: a folder plus one of its children (and the same file twice) must not duplicate
 ctx.fetch=async u=>{const q=new URL(u,'http://x'),p=q.searchParams.get('path')||q.searchParams.get('dir');
  if(u.includes('/stat'))return{ok:true,status:200,json:async()=>({size:1,dir:p==='/d'?1:0})};
  return{ok:true,status:200,json:async()=>({items:[{n:'a',s:1,d:0},{n:'b',s:1,d:0}],more:0})}};
 sel.clear();sel.add('/d');sel.add('/d/a');sel.add('/d/b');const got=await collect();check(got.length===2&&new Set(got.map(f=>f.path)).size===2,'selection dedupe: got '+got.map(f=>f.path).join(','));
 console.log('cap and dedupe checks done')});
const files=[];(function walk(d){for(const f of fs.readdirSync(d,{withFileTypes:true})){const p=path.join(d,f.name);f.isDirectory()?walk(p):files.push(p)}})(SAVES);
const entries=[];let r55=0;
for(const p of files){const b=new Uint8Array(fs.readFileSync(p)),name=path.basename(p);entries.push({name:path.relative(SAVES,p),data:b});
 if(/\.r55$/.test(name)){r55++;const o=inspectR55(b);check(/ 0 damaged/.test(o),'clean file reported damaged: '+name+'\n'+o);
  if(b.length>300){const c=b.slice();c[c.length-5]^=0xff;check(/CHECKSUM MISMATCH/.test(inspectR55(c)),'flipped byte not detected in '+name);
   check(/torn tail|truncated/.test(inspectR55(b.slice(0,b.length-3))),'torn tail not detected in '+name)}}
 else if(name==='meta.bin')check(/seed/.test(inspectMeta(b)),'meta decode')}
let snaps=0;for(const e of entries)if(/\.r55$/.test(e.name)&&!/_dirty|_bak|_temp/.test(e.name)){snaps++;const o=inspectR55(e.data);check(/R55 snapshot \(indexed\)/.test(o),'not parsed as snapshot: '+e.name+' '+o)}
console.log('inspected',r55,'r55 files ('+snaps+' indexed snapshots); zip entries',entries.length);
done2.then(()=>zipStore(entries).arrayBuffer()).then(ab=>{const out=process.env.ZIP_OUT||path.join(require('os').tmpdir(),'files_page_test.zip');fs.writeFileSync(out,Buffer.from(ab));console.log('zip written to',out,'(verify with python3 -m zipfile -t)');
 if(!WEB){console.log(failed?'FAILED':'page tests passed (map import skipped: no webDir)');process.exit(failed?1:0)}
 for(const f of ['lab.js','scene.js'])vm.runInThisContext(fs.readFileSync(path.join(WEB,f),'utf8'),{filename:f});
 const wasm=new Uint8Array(fs.readFileSync(path.join(WEB,'engine.wasm')));const w0=path.join(SAVES,'w0'),bundle={version:1,files:{}};
 for(const n of fs.readdirSync(w0))if(n==='meta.bin'||/^r_-?\d+_-?\d+(_(dirty|bak|temp))?\.r55$/.test(n))bundle.files['/w0/'+n]=fs.readFileSync(path.join(w0,n)).toString('base64');
 globalThis.SceneCodec.fromLegacy(JSON.parse(JSON.stringify(bundle)),wasm,(b,s)=>globalThis.createLab(b,s)).then(s=>{console.log('map import OK: stored subchunks',s.chunks.size);check(s.chunks.size>0,'no chunks imported');console.log(failed?'FAILED':'page tests passed');process.exit(failed?1:0)}).catch(e=>{console.log('map import FAILED:',e.message);process.exit(1)})});

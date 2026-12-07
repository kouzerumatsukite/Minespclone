// /files page logic test (Node 22+). Usage: node page_test.js <savesDir> [webDir]
//   savesDir : a LittleFS-like tree containing w0/meta.bin and w0/r_*.r55 (e.g. ./saves from the native build)
//   webDir   : optional path to the project's web/ folder (lab.js, scene.js, engine.wasm) to also check that
//              the exported map JSON bundle is accepted by the real SceneCodec importer.
// Extracts the page script from device_files.h, so it always tests what the firmware serves.
const vm=require('vm'),fs=require('fs'),path=require('path');
const SAVES=process.argv[2]||path.join(__dirname,'fixtures'),WEB=process.argv[3];
const hdr=fs.readFileSync(path.join(__dirname,'../../firmware/minespclone/device_files.h'),'utf8');
const html=/R"FILES\(([\s\S]*)\)FILES";/.exec(hdr)[1],script=/<script>([\s\S]*)<\/script>/.exec(html)[1];
let failed=0;const check=(c,m)=>{if(!c){failed++;console.log('FAIL:',m)}};
const stub=new Proxy(function(){},{get:(t,k)=>k==='style'?{}:k==='insertRow'?()=>({insertCell:()=>stub}):stub,set:()=>true,apply:()=>stub});
const ctx={document:{getElementById:()=>stub,createElement:()=>stub,querySelectorAll:()=>[]},fetch:async()=>({ok:false,status:0,text:async()=>'stub'}),
 location:{},URL:{createObjectURL:()=>'',revokeObjectURL(){}},Blob,TextEncoder,btoa,console,setTimeout,Uint8Array,DataView,Math,Set,Promise};
vm.createContext(ctx);vm.runInContext(script+';this.api={inspectR55,inspectMeta,zipStore,crc32,b64,walk,listDir,collect,sel}',ctx);
const {inspectR55,inspectMeta,zipStore,walk,listDir,collect,sel}=ctx.api;
// Export completeness: a fake /files/api/list that pages like the firmware (32 per page).
function fakeList(n){return async u=>{const q=new URL(u,'http://x'),start=+q.searchParams.get('start')||0,items=[];
 for(let i=start;i<Math.min(n,start+32);i++)items.push({n:'f'+i,s:1,d:0});return{ok:true,status:200,json:async()=>({total:1,used:1,heap:1,running:0,start,items,more:start+32<n?1:0})}}}
ctx.fetch=fakeList(700);
const done=(async()=>{const all=await walk('/big',[]);check(all.length===700,'walk returned '+all.length+' of 700 (silent truncation)');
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

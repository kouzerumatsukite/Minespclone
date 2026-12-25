const fs=require('fs'),assert=require('assert/strict'),{createLab}=require('./lab'),S=require('./scene');
const airLab=async(...a)=>{const l=await createLab(...a);if(l.resFeatures)l.resFeatures(l.resFeatures()&~1);return l;}; /* Unknown chunks default to Fog; these tests compare renderer output against Air-era references */
(async()=>{
 const old=fs.readFileSync(process.argv[2]),next=fs.readFileSync('engine.wasm');
 const sa=S.memoryStorage(),sb=S.memoryStorage(),a=await airLab(old,sa),b=await airLab(next,sb);
 let chunks=0,pixels=0;
 for(const preset of [0,2,4,8]){
  for(const l of [a,b]){l.seed(123456,7);l.preset(preset);assert(l.scene(true));}
  for(let x=-4;x<4;x++)for(let z=-4;z<4;z++)for(let y=0;y<4;y++){
   const u=a.chunk(x,y,z),v=b.chunk(x,y,z);for(const k of ['raw','encoded','counts','materials','bytes'])assert.deepEqual(u[k],v[k]);chunks++;
  }
  for(const [m,w] of [[0,4],[1,4],[2,4],[2,8],[2,16],[2,32]]){assert.deepEqual(a.render(m,w).pixels,b.render(m,w).pixels);pixels+=128*112;}
  for(const l of [a,b]){assert(l.storageTest(0));assert(l.saveScene());}
  const dump=s=>Object.fromEntries(Array.from({length:s.length},(_,i)=>s.key(i)).sort().map(k=>[k,s.getItem(k)]));assert.deepEqual(dump(sa),dump(sb));
  const cross=await airLab(next,sa);assert(cross.scene(false));assert(cross.storageTest(1));
 }
 console.log(`PASS ${chunks} identical raw/encoded chunks, ${pixels} identical rendered pixels, identical saved files and old-to-new reload across four presets`);
})().catch(e=>{console.error(e);process.exitCode=1});

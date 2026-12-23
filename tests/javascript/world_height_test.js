const fs=require('fs'),assert=require('assert'),{createLab}=require('./lab.js');
const m=new Map(),storage={get length(){return m.size},key:i=>[...m.keys()][i],getItem:k=>m.get(k)??null,setItem:(k,v)=>m.set(k,v),removeItem:k=>m.delete(k)};
(async()=>{
 const lab=await createLab(fs.readFileSync('engine.wasm'),storage);
 lab.limits(64,96,9);lab.preset(1);lab.seed(2,8);
 assert(lab.worldHeight(32));assert(lab.scene(true));const legacy=[...m];
 for(const h of [64,128]){
   assert(lab.worldHeight(h));assert(lab.scene(true));assert.equal(lab.chunkInspect().subY,h/8);
   lab.command('/set player freefly true');lab.command('/tp 30,'+(h-4)+',30');
   for(let i=0;i<20;i++)lab.step(0.02,0,0,0,0);
   for(let r=0;r<5;r++)assert.notEqual(lab.render(r,16).checksum,'00000000');
   assert(lab.saveScene());assert([...m.keys()].some(k=>k.endsWith('/t0/meta.bin')));
   assert(lab.scene(false));assert.equal(lab.chunkInspect().subY,h/8);
   for(const [k,v] of legacy)assert.equal(m.get(k),v);
 }
 assert(lab.worldHeight(32));assert(lab.scene(false));assert.equal(lab.chunkInspect().subY,4);
 for(const h of [64,128]){
   assert(lab.mapHeight(h));assert(lab.mapPreset(1));assert(lab.mapSeed(2,8));assert.equal(lab.chunk(0,4,0).materials[0],512);
   assert(lab.mapSeed(2,9));let upper=false;
   for(let x=-4;x<=4&&!upper;x++)for(let z=-4;z<=4&&!upper;z++)upper=lab.chunk(x,4,z).materials[0]<512;
   assert(upper,'V9 should generate upper-bank terrain');
   assert.equal(lab.activeHeight(),h/2,'map configuration must not mutate active world height');
   assert(lab.worldHeight(h));assert(lab.seed(2,9));assert(lab.scene(true));assert.equal(lab.activeHeight(),h);assert.equal(lab.generator(),9);
   assert(lab.saveScene());assert(lab.scene(false));assert.equal(lab.generator(),9);assert.equal(lab.activeHeight(),h);
 }
 console.log('PASS: WASM tall scenes, upper-bank streaming/rendering, metadata round-trip, legacy namespace unchanged');
})().catch(e=>{console.error(e);process.exitCode=1});

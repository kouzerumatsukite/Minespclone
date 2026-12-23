const assert=require('node:assert/strict'),fs=require('node:fs'),{createLab}=require('./lab'),S=require('./scene');
(async()=>{
 const wasm=fs.readFileSync('engine.wasm'),lab=await createLab(wasm,S.memoryStorage());
 for(const h of [32,64,128]){
   assert(lab.mapHeight(h));assert(lab.mapPreset(2));assert(lab.mapSeed(1,10));
   let witness=null;
   for(let x=-16;x<=16&&!witness;x++)for(let z=-16;z<=16&&!witness;z++)if(lab.chunk(x,0,z).materials[11])witness=[x,z];
   assert(witness,'expected V10 natural lava');const [x,z]=witness,raw=lab.chunk(x,0,z).raw;
   assert(lab.mapSeed(1,9));assert.equal(lab.chunk(x,0,z).materials[11],0);
   assert(lab.mapSeed(1,10));assert.deepEqual(lab.chunk(x,0,z).raw,raw);
   assert(lab.worldHeight(h));assert(lab.seed(1,10));assert(lab.preset(2));assert(lab.scene(true));assert(lab.saveScene());assert(lab.scene(false));assert.equal(lab.generator(),10);assert.equal(lab.activeHeight(),h);
 }
 assert.equal(lab.block(11),11);
 console.log('PASS: deterministic natural lava at all world heights; prior generator unchanged; V10 persists');
})().catch(e=>{console.error(e);process.exitCode=1});

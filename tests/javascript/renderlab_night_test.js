'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {createLab}=require('../../web/lab.js'), {memoryStorage}=require('../../web/scene.js');
async function setup(wasm){
 const lab=await airLab(wasm,memoryStorage());
 lab.seed(42,7);lab.preset(4);assert(lab.scene(true));
 assert(lab.limits(255,1024,31));lab.renderOptions(72,1,0,0);lab.setPlayerMode(3);
 for(let i=0;i<180;i++)lab.step(0,0,0);
 const p=lab.chunkInspect().player;lab.step(0,0.2-p.yaw,0.1-p.pitch);
 assert(lab.command('/set chunks freeze true'));
 return lab;
}
const airLab=async(...a)=>{const l=await createLab(...a);if(l.resFeatures)l.resFeatures(l.resFeatures()&~1);return l;}; /* Unknown chunks default to Fog; these tests compare renderer output against Air-era references */
(async()=>{
 const lab=await setup(fs.readFileSync(process.argv[2]||path.join(__dirname,'../../web/engine.wasm')));
 const old=process.argv[3]?await setup(fs.readFileSync(process.argv[3])):null;
 assert.equal(lab.skyNight(),0);
 const swatches=Array.from({length:256},(_,i)=>lab.texture(11,i));
 const stone=Array.from({length:256},(_,i)=>lab.texture(2,i));
 for(const cloud of [0,1,2]){
   lab.skyClouds(cloud);old?.skyClouds(cloud);
   for(const renderer of [0,1,2,3,4]){
      const day=lab.render(renderer,16).pixels;
      if(old)assert.deepEqual(day,old.render(renderer,16).pixels,'day must retain original pixels');
      lab.diagnostic(8,renderer,16); const counts=lab.metricFrame().values;
      assert.equal(lab.skyNight(1),1);assert.equal(lab.skyClouds(),cloud);
      const night=lab.render(renderer,16).pixels;
      if(old && old.skyNight()!==-1){old.skyNight(1);assert.deepEqual(night,old.render(renderer,16).pixels,'night must retain original pixels');old.skyNight(0);}
      assert.deepEqual(Array.from({length:256},(_,i)=>lab.texture(11,i)),swatches);
      assert.deepEqual(Array.from({length:256},(_,i)=>lab.texture(2,i)),stone);
      assert.notDeepEqual(night,day);
      assert.deepEqual(lab.render(renderer,16).pixels,night,'night is deterministic');
      lab.diagnostic(8,renderer,16); assert.deepEqual(lab.metricFrame().values,counts,'night must not alter traversal');
      assert.equal(lab.skyNight(0),0);assert.deepEqual(lab.render(renderer,16).pixels,day);
   }
 }
 const p=lab.chunkInspect().player;lab.step(0,0,0.55-p.pitch);
 lab.skyNight(1);lab.skyClouds(0);const plain=lab.render(0,16).pixels;
 lab.skyClouds(1);const fast=lab.render(0,16).pixels;
 lab.skyClouds(2);const fancy=lab.render(0,16).pixels;
 assert.notDeepEqual(fast,plain,'night retains cloud pattern');
 assert.notDeepEqual(fancy,plain,'night retains fancy cloud pattern');
 console.log('PASS: Day/Night all renderers, three cloud modes, fog, deterministic and traversal-independent day restoration');
})().catch(e=>{console.error(e);process.exitCode=1;});

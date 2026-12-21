'use strict';
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
const {createLab}=require('../../web/lab.js');
const {memoryStorage}=require('../../web/scene.js');

(async()=>{
  const binary=fs.readFileSync(path.join(__dirname,'../../web/engine.wasm'));
  async function travel(keys,flags,forward=null,strafe=0){
    const lab=await createLab(binary,memoryStorage());
    lab.preset(3);
    assert(lab.scene(true));
    lab.setPlayerMode(flags);
    lab.command('/set chunks freeze true');
    const where=()=>{const s=lab.chunkInspect();return [s.offsetX+s.player.x,s.player.y,s.offsetZ+s.player.z];};
    const a=where();
    for(let i=0;i<10;i++){
      if(forward===null)lab.step(.02,0,0,keys);
      else lab.stepAnalog(.02,0,0,keys,0,forward,strafe);
    }
    return where().map((v,i)=>v-a[i]);
  }
  const dist=p=>Math.hypot(p[0],p[2]);
  assert(dist(await travel(65,1))>1.25*dist(await travel(1,1)),'forward sprint moves faster');
  assert(dist(await travel(64,1,.8,.3))>1.25*dist(await travel(0,1,.8,.3)),'touch forward diagonal can sprint');
  assert.deepEqual(await travel(66,1),await travel(2,1),'the gesture cannot sprint backwards');
  assert.deepEqual(await travel(72,1),await travel(8,1),'the gesture cannot sprint in a pure strafe');
  assert.deepEqual(await travel(65,3),await travel(1,3),'the gesture never descends or changes speed in free-fly');
  assert((await travel(33,3))[1]<(await travel(1,3))[1],'physical Shift still descends in free-fly');
  console.log('PASS: actual WASM forward and diagonal sprint, backwards/strafe exclusions, and free-fly compatibility');
})().catch(e=>{console.error(e);process.exitCode=1;});

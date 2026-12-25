'use strict';
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {createLab}=require('../../web/lab.js'),{memoryStorage}=require('../../web/scene.js');
const wasm=fs.readFileSync(path.join(__dirname,'../../web/engine.wasm'));
async function setup(preset,seed=42){
 const l=await airLab(wasm,memoryStorage());assert(l.seed(seed,7));assert(l.preset(preset));assert(l.scene(true));
 assert(l.limits(255,1024,31));l.skyClouds(0);l.renderOptions(72,0,0,0);l.setPlayerMode(3);
 for(let i=0;i<180;i++)l.step(0,0,0);
 return l;
}
function counts(l){
 l.diagnostic(32,4,16);return l.hsweepCacheColumns();
}
function pose(l,yaw,pitch){
 const p=l.chunkInspect().player;l.step(0,yaw-p.yaw,pitch-p.pitch);
}
function mineEdge(l){
 const p=l.chunkInspect().player,hit=l.traceRay(0,56).events.at(-1);assert.equal(hit.kind,3);
 const [x,y,z]=hit.cell,dx=x+.5-p.x,dy=y+.5-(p.y+1.62),dz=z+.5-p.z;
 pose(l,Math.atan2(dz,dx),Math.atan2(dy,Math.hypot(dx,dz)));
 assert.deepEqual(l.traceRay(64,56).events.at(-1).cell,hit.cell);
 l.step(0,0,0,0,1);assert.notDeepEqual(l.traceRay(64,56).events.at(-1).cell,hit.cell);
 pose(l,p.yaw,p.pitch);
}
const airLab=async(...a)=>{const l=await createLab(...a);if(l.resFeatures)l.resFeatures(l.resFeatures()&~1);return l;}; /* Unknown chunks default to Fog; these tests compare renderer output against Air-era references */
(async()=>{
 const l=await setup(4);pose(l,0,-.29);assert(l.command('/set chunks freeze true'));
 assert.equal(l.hsweepCache(),2);
 l.hsweepCache(1);const row=counts(l),rowPixels=l.render(4,16).pixels;
 l.hsweepCache(2);const cold=counts(l),warm=counts(l),again=counts(l);
 const starts=d=>d.fills.reduce((s,v,x)=>s+(x%16===0?v:0),0);
 assert(starts(warm)<starts(row));assert(warm.totalFills<row.totalFills);
 assert.deepEqual(l.render(4,16).pixels,rowPixels);
 l.hsweepCache(0);const off=counts(l);assert.equal(off.totalHits,0);assert.deepEqual(l.render(4,16).pixels,rowPixels);
 l.hsweepCache(2);assert.deepEqual(l.render(4,16).pixels,l.render(3,16).pixels);
 const beforeEdit=await setup(3),coldEdit=await setup(3);
 for(const e of [beforeEdit,coldEdit]){pose(e,.2,-.75);assert(e.command('/set chunks freeze true'));}
 const before=beforeEdit.render(4,16,4).pixels;
 mineEdge(beforeEdit);mineEdge(coldEdit);
 const after=beforeEdit.render(4,16).pixels;assert.notEqual(before[56*128],after[56*128]);assert.deepEqual(after,coldEdit.render(4,16).pixels);
 // Ring shifts, stream replacement and toggled compression/fog on actual WASM.
 for(const mode of [false,true]){
  assert(l.command('/set chunks freeze false'));assert(l.command('/set chunks binary '+mode));assert(l.command('/set chunks inline '+mode));
  assert(l.command('/tp 200,24,200'));for(let i=0;i<120;i++)l.step(0,0,0);
  for(const fog of [0,1]){l.renderOptions(72,fog,0,0);pose(l,.45,-.33);assert.deepEqual(l.render(4,16).pixels,l.render(3,16).pixels);}
  assert(l.command('/tp -100,24,-100'));for(let i=0;i<120;i++)l.step(0,0,0);
  assert.deepEqual(l.render(4,16).pixels,l.render(3,16).pixels);
 }
 assert(l.seed(123,7));assert(l.preset(8));assert(l.scene(true));l.setPlayerMode(3);for(let i=0;i<120;i++)l.step(0,0,0);
 assert.deepEqual(l.render(4,16).pixels,l.render(3,16).pixels);
 console.log('PASS H-Sweep off/row/shared, packet-start fills',starts(row),'→',starts(warm),'; exact mining/ring/format/new world parity');
})().catch(e=>{console.error(e);process.exitCode=1});

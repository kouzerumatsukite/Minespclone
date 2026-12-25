'use strict';
// Issue #160 on the real WASM engine: H-Sweep with warm shared history must match the same view
// rendered cold (history cleared by switching the cache off and back on). Between checks the test
// turns, mines, places, walks, teleports across the ring, toggles binary/inline storage and chunk
// freezing, and switches worlds without clearing history. Small pools force slot reuse. Each cold
// frame must also match Plane AoS or HDDA. Each world height the engine accepts (32, plus 64/128 once
// taller worlds exist) is covered.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const {createLab}=require('../../web/lab.js'),{memoryStorage}=require('../../web/scene.js');
const wasm=fs.readFileSync(path.join(__dirname,'../../web/engine.wasm'));
let rng=0x1234abcd;
const rnd=()=>{rng^=rng<<13;rng>>>=0;rng^=rng>>>17;rng^=rng<<5;rng>>>=0;return rng;};
const rndi=(lo,hi)=>lo+rnd()%(hi-lo+1);
const blocks=[1,2,3,4,14];
let checks=0;const matched={plane:0,hdda:0};
function check(l,what,height){
 assert.equal(l.hsweepCache(),2);
 const warm=l.render(4,16).pixels;
 l.hsweepCache(0);l.hsweepCache(2);
 const cold=l.render(4,16).pixels;
 let diff=0;for(let i=0;i<warm.length;i++)diff+=warm[i]!==cold[i];
 checks++;
 assert.equal(diff,0,`H-Sweep warm/cold mismatch after ${what} at height ${height}: ${diff} px`);
 // Independent references for bugs warm and cold would share: Plane AoS and HDDA. Each differs from
 // H-Sweep in a few known spots (Plane with Unknown chunks Fog, HDDA on near-vertical ties), so the
 // cold frame must match at least one exactly.
 const same=(a,b)=>{let n=0;for(let i=0;i<a.length;i++)n+=a[i]!==b[i];return n;};
 const dPlane=same(cold,l.render(3,16).pixels),dHdda=dPlane?same(cold,l.render(0,16).pixels):-1;
 if(!dPlane)matched.plane++;else if(!dHdda)matched.hdda++;
 assert(!dPlane||!dHdda,`H-Sweep differs from Plane AoS (${dPlane} px) and HDDA (${dHdda} px) after ${what} at height ${height}`);
}
function pose(l,yaw,pitch){const p=l.chunkInspect().player;l.step(0,yaw-p.yaw,pitch-p.pitch);}
// Engines without taller worlds have no worldHeight control; they only accept 32.
const setHeight=(l,h)=>typeof l.worldHeight==='function'?!!l.worldHeight(h):h===32;
function stream(l,n){for(let i=0;i<n;i++)l.step(0,0,0);}
async function world(l,height,preset,seed,slots,cols,iters){
 assert(l.seed(seed,7));assert(l.preset(preset));assert(l.scene(true));
 assert(l.limits(128,slots,cols));
 l.setPlayerMode(3);stream(l,120);
 check(l,'new world',height);
 for(let i=0;i<iters;i++){
  let what;
  switch(rnd()%10){
   case 0:case 1:what='turn';pose(l,(rnd()%6283)/1000,rndi(-70,30)/100);break;
   case 2:what='mine';l.step(0,0,0,0,1);break;
   case 3:what='place';l.block(blocks[rnd()%blocks.length]);l.step(0,0,0,0,2);break;
   case 4:what='walk';for(let k=rndi(2,12);k--;)l.step(.05,0,0,1);stream(l,4);break;
   case 5:{what='teleport';const p=l.chunkInspect().player;
    assert(l.command(`/tp ${Math.round(p.x+rndi(-40,40))},${rndi(4,height+6)},${Math.round(p.z+rndi(-40,40))}`));stream(l,rndi(4,40));break;}
   case 6:what='formats';assert(l.command('/set chunks binary '+(rnd()&1?'true':'false')));assert(l.command('/set chunks inline '+(rnd()&1?'true':'false')));break;
   case 7:what='freeze';assert(l.command('/set chunks freeze '+(rnd()&1?'true':'false')));break;
   case 8:{what='dig';
    // Dig straight down and refill with stone, with binary and inline storage on: stone/air
    // records are rewritten in place. A stale slice could only hide a placed block, because
    // stale occupied bits fall through to the voxel read.
    assert(l.command('/set chunks binary true'));assert(l.command('/set chunks inline true'));
    const p=l.chunkInspect().player;pose(l,p.yaw,-1.5);l.block(1);
    for(let k=rndi(4,12);k--;){
     l.step(0,0,0,0,1);check(l,'dig',height);l.step(0,0,0,0,2);check(l,'refill',height);
     l.step(0,0,0,0,1);l.step(0,0,0,0,1);check(l,'dig',height);
     if(k%5===4)l.step(.05,0,0,1);
    }
    break;}
   default:what='stream';stream(l,rndi(1,20));break;
  }
  l.renderOptions(72,rnd()&1,0,(rnd()&3)===0);l.skyClouds((rnd()&3)===0?2:0);
  check(l,what,height);
 }
 assert(l.command('/set chunks freeze false'));
}
const airLab=async(...a)=>{const l=await createLab(...a);if(l.resFeatures)l.resFeatures(l.resFeatures()&~1);return l;}; /* Unknown chunks default to Fog; these tests compare renderer output against Air-era references */
(async()=>{
 const l=await airLab(wasm,memoryStorage());
 l.renderOptions(72,0,0,0);l.skyClouds(0);
 const covered=[],missing=[];
 for(const height of [32,64,128]){
  if(!setHeight(l,height)){missing.push(height);continue;}
  covered.push(height);
  const scale=height/32;
  for(const [r,preset] of [4,2,6,8].entries())
   await world(l,height,preset,42+r*7,[40,90,160,60][r]*scale,r&1?9:7,height===32?120:40);
 }
 setHeight(l,32);
 assert(covered.includes(32));
 console.log(`PASS H-Sweep warm/cold history + reference parity on WASM: ${checks} checks (Plane AoS ${matched.plane}, HDDA only ${matched.hdda}), heights ${covered.join('/')}`+
  (missing.length?`; heights not in this engine: ${missing.join('/')}`:''));
})().catch(e=>{console.error(e);process.exitCode=1});

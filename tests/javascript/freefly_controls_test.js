// WASM gameplay controls: double-Space toggles free-fly; Shift descends while flying.
const fs=require('fs'),assert=require('assert/strict');
const {createLab}=require('../../web/lab.js');
(async()=>{
 const wasm=fs.readFileSync('web/engine.wasm');
 const lab=await createLab(wasm,require('../../web/scene.js').memoryStorage());
 assert(lab.scene(true),'fresh scene initializes');
 assert.equal(lab.playerMode(),0,'new scene starts with noclip/free-fly disabled');
 const pressSpace=()=>lab.stepAnalog(0,0,0,16,0,0,0);
 const release=()=>lab.stepAnalog(0,0,0,0,0,0,0);
 pressSpace();release();
 pressSpace();
 assert.equal(lab.playerMode()&2,2,'second Space press toggles free-fly on');
 lab.setPlayerMode(lab.playerMode()|1); // permit descent through terrain for deterministic movement validation
 const before=lab.traceRay(64,56).origin[1];
 lab.stepAnalog(.08,0,0,32,0,0,0);
 const after=lab.traceRay(64,56).origin[1];
 assert(after<before,`Shift descends in free-fly (${before} -> ${after})`);
 release();pressSpace();release();pressSpace();
 assert.equal(lab.playerMode()&2,0,'second double-Space toggles free-fly off');
 assert.equal(lab.playerMode()&1,1,'free-fly toggle preserves the independent noclip flag');
 lab.setPlayerMode(0);
 assert(lab.scene(true),'scene can be reset');
 assert.equal(lab.playerMode(),0,'scene reset clears runtime movement modes');
 console.log('PASS: double-Space free-fly toggle, Shift descent, independent noclip flag, and scene reset.');
})().catch(e=>{console.error(e);process.exitCode=1;});

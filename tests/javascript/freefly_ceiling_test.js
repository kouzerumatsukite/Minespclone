const fs=require('fs'),assert=require('assert/strict');
const {createLab}=require('../../web/lab.js');
const SceneCodec=require('../../web/scene.js');
(async()=>{
 const wasm=fs.readFileSync('web/engine.wasm');
 const lab=await createLab(wasm,SceneCodec.memoryStorage()); assert(lab.scene(true));
 lab.setPlayerMode(2);
 for(let i=0;i<120;i++) lab.stepAnalog(.1,0,0,16,0,0,0);
 const eyeY=lab.traceRay(64,56).origin[1];
 console.log('camera eye Y:',eyeY.toFixed(2));
 assert(eyeY>32,'free-fly should pass above configured world ceiling');
 console.log('PASS: free-fly ascends above world ceiling');
})().catch(e=>{console.error(e);process.exit(1)});

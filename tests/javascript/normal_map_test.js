const fs=require('fs'),assert=require('assert/strict');
const {createLab}=require('./lab');
const S=require('./scene');
(async()=>{
 const lab=await createLab(fs.readFileSync('engine.wasm'),S.memoryStorage());
 const globalAllowed=new Set([0xff000000,0xff8080ff,0xff808000,0xff80ff80,0xff800080,0xffff8080,0xff008080]);
 let frames=0,localWhite=0,localColors=new Set();
 for(const preset of [0,4,8]){
  assert(lab.preset(preset)); assert(lab.scene(true)); assert(lab.limits(255,2048,31));
  lab.renderOptions(72,0,0,1);
  for(const renderer of [0,1,2,3,4]){
   const global=lab.diagnostic(30,renderer,16);
   assert.equal(global.length,128*112);
   assert(global.every(v=>(v>>>24)===255));
   for(const color of new Set(global))assert(globalAllowed.has(color),`unexpected global normal-map color 0x${color.toString(16)}`);
   const local=lab.diagnostic(31,renderer,16);
   assert.equal(local.length,128*112);
   assert(local.every(v=>(v>>>24)===255));
   for(const color of local){localColors.add(color);if(color===0xffffffff)localWhite++;}
   frames++;
  }
 }
 assert(localColors.size>3,`local map has too few colors: ${localColors.size}`);
 assert(localWhite>0,'expected camera-facing surfaces to render white');
 console.log(`PASS ${frames} global/local diagnostic pairs across HDDA, Y-Sweep, Plane SoA, Plane AoS and H-Sweep`);
 console.log(`PASS local map produced ${localColors.size} colors, including ${localWhite} camera-facing white pixels`);
})().catch(e=>{console.error(e);process.exit(1)});

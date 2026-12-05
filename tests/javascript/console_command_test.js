// Shared command executor, help output and command-path registry.
const fs=require('fs'),assert=require('assert/strict');
const {createLab}=require('../../web/lab.js');
const SceneCodec=require('../../web/scene.js');
(async()=>{
 const lab=await createLab(fs.readFileSync('web/engine.wasm'),SceneCodec.memoryStorage());
 assert(lab.scene(true),'fresh scene initializes');
 const paths=Array.from({length:lab.commandPathCount()},(_,i)=>lab.commandPath(i));
 assert(paths.includes('set player freefly'),'C++ registry exposes nested player command');
 assert(paths.includes('set chunks status'),'C++ registry exposes chunk status command');
 lab.consoleClear();assert.equal(lab.command('/help'),1);assert.match(lab.consoleRead(),/Available root commands/);
 lab.consoleClear();assert.equal(lab.command('/help set player'),1);assert.match(lab.consoleRead(),/noclip/);assert.match(lab.consoleRead(),/freefly/);
 lab.consoleClear();assert.equal(lab.command('/help set chunks'),1);assert.match(lab.consoleRead(),/freeze/);assert.match(lab.consoleRead(),/status/);
 console.log('PASS: shared C++ command execution, hierarchical help and registry-backed autocomplete paths.');
})().catch(e=>{console.error(e);process.exit(1)});

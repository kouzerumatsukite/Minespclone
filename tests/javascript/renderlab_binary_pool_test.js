const fs=require('fs'),assert=require('node:assert/strict'),{createLab}=require('../../web/lab.js'),S=require('../../web/scene.js');
(async()=>{
  const e=await createLab(fs.readFileSync(require('node:path').resolve(__dirname,'../../web/engine.wasm')),S.memoryStorage());
  assert(e.preset(2));assert(e.scene(true)); // Mountains contains exact binary records
  assert(e.command('/set chunks surface off'));assert(e.command('/set chunks inline false'));
  assert(e.command('/set chunks binary true'));
  assert.match(e.consoleRead(),/binary pool=true/);
  assert(e.scene(true));assert(e.limits(128,120,9));
  const s=e.chunkInspect(),r=s.ram;assert(r.binary>0);
  assert.equal(r.binaryBytes,120);
  assert.equal(r.poolOccupied,r.binary*120+r.compact*240+r.extended*360);
  assert.equal(r.unitUsed*120,r.poolOccupied);
  assert.equal(r.unitCapacity,2*s.poolSlots);
  assert.equal(r.freePairs,s.poolSlots-s.poolUsed);
  let n=0;
  for(let i=0;i<s.cells.length;i++)if(s.cells[i]&512){
    const c=Math.floor(i/s.subY),v=e.chunkVoxels(c%s.cols,i%s.subY,Math.floor(c/s.cols));
    assert(v&&new Set(v).size<=2);++n;
  }
  assert.equal(n,r.binary);
  // Disabling is safe even with old binary owners: those remain readable.
  assert(e.command('/set chunks binary false'));assert.equal(e.chunkInspect().ram.binary,r.binary);
  console.log('PASS live binary flag, exact tags, RAM units, free pairs and voxel inspector');
})().catch(e=>{console.error(e);process.exitCode=1});

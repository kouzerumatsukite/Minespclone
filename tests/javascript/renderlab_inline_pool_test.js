const fs=require('fs'),assert=require('node:assert/strict'),{createLab}=require('../../web/lab.js'),S=require('../../web/scene.js');
(async()=>{
  const web=require('node:path').resolve(__dirname,'../../web');
  const wasm=fs.readFileSync(web+'/engine.wasm');
  const codec=await createLab(wasm,S.memoryStorage());
  const legacy=JSON.parse(fs.readFileSync(web+'/renderlab.html','utf8').match(/const embeddedDefaultScene=(.*);/)[1]);
  const scene=await S.fromLegacy(legacy,wasm,createLab);
  scene.world.columns=5;scene.world.origin=[0,0];scene.world.player=[20.5,10,20.5,.6,-.4];scene.chunks.clear();
  for(let z=0;z<5;z++)for(let x=0;x<5;x++)for(let sy=0;sy<4;sy++){
    const raw=new Uint8Array(256);if(sy===0)raw.fill(0x22,0,32*(1+(x+z)%8));
    scene.chunks.set(S.key(x,sy,z),raw);
  }
  const files=S.toLegacy(scene,codec).files;
  const results=[];
  for(const enabled of [false,true]){
    const e=await createLab(wasm,S.memoryStorage(files));assert(e.scene(false));assert(e.command('/set chunks surface off'));assert(e.command('/set chunks binary true'));
    assert(e.command('/set chunks inline '+enabled));assert(e.scene(false));assert(e.limits(128,100,5));
    for(let i=0;i<24;i++)e.step(0,0,0);
    assert(e.command('/set chunks freeze true'));e.renderOptions(72,0,0,0);
    const s=e.chunkInspect(),r=s.ram;
    assert.equal(r.poolOccupied,r.binary*120+r.compact*240+r.extended*360);
    let n=0;
    for(let i=0;i<s.cells.length;i++)if(s.cells[i]&1024){
      const c=Math.floor(i/s.subY),x=c%s.cols,z=Math.floor(c/s.cols);
      const v=e.chunkVoxels(x,i%s.subY,z);assert(v);
      const raw=scene.chunks.get(S.key(x+s.offsetX/8,i%s.subY,z+s.offsetZ/8));assert(raw);
      for(let j=0;j<512;j++)assert.equal(v[j],(raw[j>>1]>>((j&1)*4))&15);
      ++n;
    }
    assert.equal(n,r.inlineCount);if(enabled){assert(n>0);assert.equal(r.poolOccupied,0);}else assert.equal(n,0);
    const pixels=[];
    for(const mode of [0,1,2,3]){
      let frame=e.render(mode,16,2).pixels;
      const warm=e.render(mode,16,2).pixels;assert.deepEqual(warm,frame);
      pixels.push(frame);
    }
    if(enabled){assert(e.command('/set chunks inline false'));assert.equal(e.chunkInspect().ram.inlineCount,n);}
    results.push(pixels);
  }
  assert.deepEqual(results[0],results[1]);
  console.log('PASS inline inspector flags, zero pool bytes, exact voxel data, four renderer and warm cache parity');
})().catch(e=>{console.error(e);process.exitCode=1});

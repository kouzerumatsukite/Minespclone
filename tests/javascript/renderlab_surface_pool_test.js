const fs=require('fs'),assert=require('node:assert/strict'),{createLab}=require('../../web/lab.js'),S=require('../../web/scene.js');
(async()=>{
  const web=require('node:path').resolve(__dirname,'../../web'), wasm=fs.readFileSync(web+'/engine.wasm');
  const codec=await createLab(wasm,S.memoryStorage());
  const legacy=JSON.parse(fs.readFileSync(web+'/renderlab.html','utf8').match(/const embeddedDefaultScene=(.*);/)[1]);
  const scene=await S.fromLegacy(legacy,wasm,createLab);
  scene.world.columns=5;scene.world.origin=[0,0];scene.world.player=[20.5,8,20.5,.6,-.6];scene.chunks.clear();
  function set(raw,i,id){raw[i>>1]=(raw[i>>1]&~(15<<((i&1)*4)))|(id<<((i&1)*4));}
  for(let z=0;z<5;z++)for(let x=0;x<5;x++)for(let sy=0;sy<4;sy++){
    const raw=new Uint8Array(256);
    if(sy===0){
      if((x+z)%2){raw.fill(0x33,0,64);raw.fill(0x44,64,96);set(raw,192,7);set(raw,64+x+z,0);}
      else {raw.fill(0x23);for(let i=0;i<14;i++)set(raw,i===13?511:i*3,7+i%3);}
    }
    scene.chunks.set(S.key(x,sy,z),raw);
  }
  const files=S.toLegacy(scene,codec).files, results=[];
  for(const cap of ['off','full']){
    const e=await createLab(wasm,S.memoryStorage(files));assert(e.scene(false));
    assert(e.command('/set chunks status'));let status=e.consoleRead();assert.match(status,/binary=on inline=on/);assert.match(status,/surface-cap=14/);
    assert(e.command('/set chunks binary true'));assert(e.command('/set chunks inline true'));
    assert(e.command('/set chunks surface '+cap));assert(e.scene(false));assert(e.limits(128,100,5));
    for(let i=0;i<32;i++)e.step(0,0,0);
    assert(e.command('/set chunks freeze true'));e.renderOptions(72,0,0,0);
    const s=e.chunkInspect(),r=s.ram;
    assert.equal(r.poolOccupied,r.binary*120+r.compact*240+r.extended*360);
    let n=0;
    for(let i=0;i<s.cells.length;i++)if(s.cells[i]&512){
      const c=Math.floor(i/s.subY),x=c%s.cols,z=Math.floor(c/s.cols);
      const v=e.chunkVoxels(x,i%s.subY,z),raw=scene.chunks.get(S.key(x+s.offsetX/8,i%s.subY,z+s.offsetZ/8));
      assert(v&&raw);for(let j=0;j<512;j++)assert.equal(v[j],(raw[j>>1]>>((j&1)*4))&15);++n;
    }
    assert.equal(n,r.binary);if(cap==='full')assert(n>0);else assert.equal(n,0);
    const frames=[];
    for(const renderer of [0,1,2,3,4]){
      const frame=e.render(renderer,16,2).pixels;
      assert.deepEqual(e.render(renderer,16,2).pixels,frame);frames.push(frame);
    }
    if(cap==='full'){assert(e.command('/set chunks surface off'));assert.equal(e.chunkInspect().ram.binary,n);}
    results.push(frames);
  }
  assert.deepEqual(results[0],results[1]);
  console.log('PASS live surface + sparse exceptions, exact inspector, RAM accounting and all renderer/warm-cache parity');
})().catch(e=>{console.error(e);process.exitCode=1});

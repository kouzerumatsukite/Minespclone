const fs=require('fs'),assert=require('assert/strict'),{createLab}=require('./lab'),S=require('./scene');
(async()=>{
  const wasm=fs.readFileSync('engine.wasm');
  async function setup(preset,fog,interlace){
    const lab=await createLab(wasm,S.memoryStorage());
    assert(lab.preset(preset));assert(lab.seed(42,7));assert(lab.scene(true));assert(lab.limits(255,1024,31));
    lab.skyClouds(0);lab.setPlayerMode(3);
    for(let i=0;i<100;i++)lab.step(0,0,0);
    assert(lab.renderOptions(72,fog,0,interlace));return lab;
  }
  let frames=0,active=0,none=0,lab;
  for(const preset of [0,4,8]){
    for(const fog of [0,1])for(const interlace of [0,1]){
      // All diagnostics must start from the same history. Warm x=0 now
      // survives frames, so sequential renders need not have identical
      // counts. Independent instances also avoid stale cache contamination.
      lab=await setup(preset,fog,interlace);
      const original=lab.render(4,16).pixels;
      const fillLab=await setup(preset,fog,interlace);fillLab.render(4,16);fillLab.diagnostic(9,4,16);
      const fills=fillLab.metricFrame().values;
      const hitLab=await setup(preset,fog,interlace);hitLab.render(4,16);hitLab.diagnostic(20,4,16);
      const hits=hitLab.metricFrame().values;
      const colors=lab.diagnostic(32,4,16),metric=lab.metricFrame(),raw=lab.visitRGBFrame(),cols=lab.hsweepCacheColumns();
      let tf=0,th=0,sum=0,n=0,lo=100,hi=0;const cf=new Uint32Array(128),ch=new Uint32Array(128);
      for(let i=0;i<14336;i++){
        const f=fills[i],h=hits[i],t=f+h,x=i&127;
        assert.equal(raw[i*4],f);assert.equal(raw[i*4+1],h);assert.equal(raw[i*4+2],0);assert.equal(raw[i*4+3],0);
        tf+=f;th+=h;cf[x]+=f;ch[x]+=h;assert.equal(colors[i]>>>24,255);
        if(!t){assert.equal(metric.values[i],65535);assert.equal(colors[i],0xff21170f);none++;continue;}
        const v=Math.round(100*h/t);assert.equal(metric.values[i],v);
        lo=Math.min(lo,v);hi=Math.max(hi,v);sum+=v;n++;active++;
        if(v===0)assert.equal(colors[i],0xff2841cd);
        if(v===100)assert.equal(colors[i],0xffd2d72c);
      }
      assert.deepEqual(cols.fills,cf);assert.deepEqual(cols.hits,ch);assert.equal(cols.totalFills,tf);assert.equal(cols.totalHits,th);
      assert.deepEqual(metric.summary,[n?lo:0,hi,sum,100]);assert.equal(metric.histogram.reduce((a,b)=>a+b,0),n);
      assert.deepEqual(lab.render(4,16).pixels,original,'diagnostic must not change texture output');
      // RGB mode uses the same raw fills when compared from the same history.
      const rgbLab=await setup(preset,fog,interlace);rgbLab.render(4,16);rgbLab.diagnostic(26,4,16);
      const refRgb=rgbLab.visitRGBFrame();
      for(let i=0;i<14336;i++)assert.equal(refRgb[i*4+3],fills[i]);
      // Shared scratch must be restored on switching modes even when warm.
      lab.diagnostic(26,4,16);const rgb=lab.visitRGBFrame();
      for(let i=0;i<14336;i++){assert.equal(rgb[i*4],refRgb[i*4]);assert.equal(rgb[i*4+1],0);assert.equal(rgb[i*4+2],0);}

      frames++;
    }
  }
  // An upward view above the world has no traversal: do not report 0% as a cache miss.
  lab.setPlayerMode(3);assert(lab.command('/tp 0,80,0'));lab.step(0,0,1.3);
  const noLookups=lab.diagnostic(32,4,16),empty=lab.metricFrame(),ec=lab.hsweepCacheColumns();
  assert(empty.values.every(v=>v===65535));assert(noLookups.every(v=>v===0xff21170f));
  assert.deepEqual(empty.summary,[0,0,0,100]);assert.equal(empty.histogram.reduce((a,b)=>a+b,0),0);
  assert.equal(ec.totalFills,0);assert.equal(ec.totalHits,0);none+=14336;
  for(const renderer of [0,1,2,3])assert.throws(()=>lab.diagnostic(32,renderer,16),/Unsupported/);
  assert(active>0);
  console.log('PASS',frames,'actual H-Sweep diagnostic cases,',active,'rays with lookups,',none,'rays without lookups; exact totals, texture parity, RGB scratch restoration.');
})().catch(e=>{console.error(e);process.exit(1)});

const fs=require('fs'),assert=require('assert/strict'),{createLab}=require('./lab'),S=require('./scene');
(async()=>{const lab=await createLab(fs.readFileSync('engine.wasm'),S.memoryStorage()),old=await createLab(fs.readFileSync(process.argv[2]),S.memoryStorage());let checked=0;
for(const e of [lab,old]){e.preset(4);assert(e.scene(true));assert(e.limits(255,2048,31));e.renderOptions(72,0,0,1);}
for(const [m,w] of [[0,16],[1,16],[2,4],[2,8],[2,16],[2,32]]){
 // Warm the persistent Plane edge history before comparing independent frames.
 lab.render(m,w);const arrays=[13,12,11,10].map(mode=>{lab.diagnostic(mode,m,w);return lab.metricFrame().values});const cap=Math.max(1,...arrays.map(a=>Math.max(...a)));const rgb=lab.diagnostic(26,m,w);assert.equal(lab.metricFrame().summary[3],cap);
 for(let i=0;i<rgb.length;i++){const [a,b,c,d]=arrays.map(v=>v[i]);const [r,g,h]=[b,c,d].map(v=>Math.floor(255*(a+2*v)/(3*cap)));assert.equal(rgb[i],(0xff000000|r|g<<8|h<<16)>>>0);checked++;}
 assert.deepEqual(lab.render(m,w).pixels,old.render(m,w).pixels);lab.renderOptions(72,0,1,1);assert.equal(lab.diagnostic(26,m,w)[56*128+64],0xffffffff);lab.renderOptions(72,0,0,1);console.log('PASS renderer',m,w,'cap',cap);
}console.log('PASS',checked,'composite pixels and unchanged normal outputs');})().catch(e=>{console.error(e);process.exit(1)});

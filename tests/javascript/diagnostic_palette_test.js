// V63hi: the render lab's diagnostic outputs (flat block ID, N×N×N shaded occupancy, voxel wireframe) use the
// Chunk inspector's block colours and face shades. Run from web/ (node ../tests/javascript/diagnostic_palette_test.js).
const fs=require('fs'),path=require('path'),assert=require('assert');
const dir=fs.existsSync(path.join(__dirname,'lab.js'))?__dirname:path.join(__dirname,'../../web');
const {createLab}=require(path.join(dir,'lab.js')),S=require(path.join(dir,'scene.js'));
// The palette in chunk_inspector.js is the source: read it from there so the two can't drift apart.
const src=fs.readFileSync(path.join(dir,'chunk_inspector.js'),'utf8'),hex=JSON.parse(src.match(/const BLOCK_COLORS=(\[[^\]]*\])/)[1].replace(/'/g,'"'));
const shades=[...src.matchAll(/\{n:\[[^\]]*\],shade:([\d.]+)\}/g)].map(m=>+m[1]);
assert.equal(hex.length,16);assert.deepEqual(shades,[1,.55,.78,.78,.9,.9],'inspector face shades: top, bottom, ±X, ±Z');
const C=hex.map(h=>[1,3,5].map(i=>parseInt(h.slice(i,i+2),16))),pack=c=>c[0]|c[1]<<8|c[2]<<16;
const flat=new Set(C.slice(1).map(pack)),shaded=new Set();
for(const c of C.slice(1))for(const k of [1,.78,.9,.55])shaded.add(pack(c.map(v=>Math.floor((v*k*1000+500)/1000))));
(async()=>{
  const lab=await createLab(fs.readFileSync(path.join(dir,'engine.wasm')),S.memoryStorage());
  assert(lab.scene(true));lab.renderOptions(72,0,0,1);
  const id=lab.diagnostic(2),sky=new Set();let blocks=0;
  for(const v of id){const c=v&0xffffff;if(flat.has(c))blocks++;else sky.add(c);}
  assert(blocks>id.length/8,`flat block ID shows inspector colours (${blocks} pixels)`);
  assert(sky.size<=8,'the rest is sky and crosshair: '+[...sky].map(c=>c.toString(16)).join(' '));
  const faces=new Set();
  for(const mode of [3,4,5,6]){
    const px=lab.diagnostic(mode);let solid=0;
    for(const v of px){const c=v&0xffffff;if(shaded.has(c)){solid++;faces.add(c);}else assert(sky.has(c),`mode ${mode}: ${c.toString(16)} is neither a shaded inspector colour nor sky`);}
    assert(solid>px.length/8,`mode ${mode} shows blocks`);
  }
  assert(faces.size>=2,'more than one face shade shows');
  // The native renderers' diagnostics share the colours.
  for(const r of [1,2,3]){const px=lab.diagnostic(3,r,16);let solid=0;for(const v of px)if(shaded.has(v&0xffffff))solid++;assert(solid>px.length/8,`renderer ${r} occupancy uses the inspector colours`);}
  // Grass top: the inspector's #71a54d unshaded.
  assert(lab.diagnostic(3).some(v=>(v&0xffffff)===pack([0x71,0xa5,0x4d])),'grass top in the inspector colour');
  console.log(`PASS: flat block ID and 1–8 shaded occupancy use the Chunk inspector palette (${blocks} block pixels)`);
})().catch(e=>{console.error(e);process.exitCode=1});

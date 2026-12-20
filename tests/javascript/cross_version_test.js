// With a base WASM argument, compare the PR to its base across the V59
// generators. Standalone historical mode expects sibling V59b..V59i folders.
const fs=require('fs'),assert=require('assert'),root=require('path').resolve(__dirname,'..');
const m=new Map(),storage={get length(){return m.size},key:i=>[...m.keys()][i],getItem:k=>m.get(k)??null,setItem:(k,v)=>m.set(k,v),removeItem:k=>m.delete(k)};
async function open(v){
  if (process.argv[2]) {
    const wasm = v === 'i' ? 'engine.wasm' : process.argv[2];
    return require('./lab.js').createLab(fs.readFileSync(wasm), storage);
  }
  const p=`${root}/minespclone_v59${v}`;return require(p+'/lab.js').createLab(fs.readFileSync(p+'/engine.wasm'),storage)}
(async()=>{const latest=await open('i');let count=0;for(const [i,v] of [...'bcdefgh'].entries()){const old=await open(v),n=[5,5,5,7,8,9,9][i];for(let p=0;p<n;p++){old.mapPreset(p);latest.mapPreset(p);if(i||process.argv[2])old.mapSeed(i?0xdeadbeef:0,i);latest.mapSeed(i?0xdeadbeef:0,i);for(let z=-3;z<4;z++)for(let x=-3;x<4;x++)for(let y=0;y<4;y++){assert.deepStrictEqual(old.chunk(x,y,z).raw,latest.chunk(x,y,z).raw,`${v} ${p} ${x} ${y} ${z}`);count++;}if(i||process.argv[2])old.seed(i?0xdeadbeef:0,i);old.preset(p);old.scene(true);assert(old.scene(false));const ref=old.render(0,4);assert(latest.scene(false));assert.equal(latest.generator(),i);assert.equal(latest.worldSeed(),i?0xdeadbeef:0);const rr=latest.render(0,4);console.log(v,p,ref.checksum,rr.checksum);assert.deepStrictEqual(rr.pixels,ref.pixels,`frame ${v} ${p}`);}}console.log('Cross-version exact chunk matches:',count,'and saved-world frame matches for every prior preset');})().catch(e=>{console.error(e);process.exitCode=1});

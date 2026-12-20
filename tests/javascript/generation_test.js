const {createLab}=require('./lab.js'),fs=require('fs'),assert=require('assert');
const m=new Map(),storage={get length(){return m.size},key:i=>[...m.keys()][i],getItem:k=>m.get(k)??null,setItem:(k,v)=>m.set(k,v),removeItem:k=>m.delete(k)};
const bytes=fs.readFileSync(__dirname+'/engine.wasm');
const get=(c,x,y,z)=>{const i=(y&7)*64+z*8+x;return(c[y>>3].raw[i>>1]>>((i&1)*4))&15};
(async()=>{
let lab=await createLab(bytes,storage);const version=lab.generator(),num=[5,5,7,8,9,9,9,9][version-1];let samples=[];
for(let p=0;p<num;p++){
 assert(lab.mapPreset(p));assert(lab.mapSeed(123456789,version));let sum=0,materials=Array(16).fill(0),treePositions=new Set(),cross=0,high=0,low=32;const cases=[];
 for(let z=-8;z<8;z++)for(let x=-8;x<8;x++){
  const cs=Array.from({length:4},(_,y)=>lab.chunk(x,y,z));
  for(let y=0;y<4;y++){const c=cs[y];sum+=c.bytes;for(let i=0;i<16;i++)materials[i]+=c.materials[i];if((x+z+y)%17===0)cases.push({x,y,z,raw:c.raw});}
  for(let zz=0;zz<8;zz++)for(let xx=0;xx<8;xx++){
   assert.equal(get(cs,xx,0,zz),1);let h=31;while(h&&!get(cs,xx,h,zz))h--;high=Math.max(high,h);low=Math.min(low,h);
   if(p===3){assert.equal(h,5);assert.equal(get(cs,xx,5,zz),4);}
   for(let y=1;y<=31;y++){if(get(cs,xx,y,zz)===7)treePositions.add(`${xx},${zz}`);if(get(cs,xx,y,zz)===8&&(xx===0||zz===0||xx===7||zz===7))cross++;}
  }
 }
 for(const {x,y,z,raw} of cases.reverse())assert.deepStrictEqual(lab.chunk(x,y,z).raw,raw);
 assert(lab.mapSeed(4294967295,version));let changes=0;for(const {x,y,z,raw} of cases){if(!Buffer.from(lab.chunk(x,y,z).raw).equals(Buffer.from(raw)))changes++;}if(p!==3)assert(changes>0,`seed changes ${p}`);else assert.equal(changes,0);
 if(p===5){assert(materials[5]>0);assert.equal(materials[4]+materials[7]+materials[8]+materials[6],0);if(version>=8)assert(materials[15]>0);}
 if(p===6){assert(materials[12]>0);assert.equal(materials[7]+materials[8],0);}
 if(p===7)assert(materials[6]>0);
 if(p===4)assert(materials[6]>0);
 if(version>=2&&p===0){assert(treePositions.size>1);assert(cross>0);}
 assert(lab.seed(123456789,version));assert(lab.preset(p));assert(lab.scene(true));const ref=lab.render(0,4);for(const w of [4,8,16,32])assert.deepStrictEqual(lab.render(2,w).pixels,ref.pixels,`preset ${p}, plane ${w}`);
 assert(lab.seed(4294967295,version));assert(lab.scene(false));assert.equal(lab.worldSeed(),123456789);assert.equal(lab.generator(),version);assert.equal(lab.activePreset(),p);assert.deepStrictEqual(lab.render(0,4).pixels,ref.pixels);
 samples.push({preset:p,bytes:sum,ratio:262144/sum,low,high,treePositions:treePositions.size,cross,materials,checksum:ref.checksum});
}
console.log(JSON.stringify({version,samples},null,2));
// Recreate lab from actual storage, validate seed + preset restore.
lab=await createLab(bytes,storage);assert(lab.scene(false));assert.equal(lab.worldSeed(),123456789);assert.equal(lab.generator(),version);assert.equal(lab.activePreset(),num-1);
})().catch(e=>{console.error(e);process.exitCode=1});

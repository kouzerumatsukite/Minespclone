const assert=require('assert/strict'),fs=require('fs'),zlib=require('zlib'),{createLab}=require('./lab'),S=require('./scene');
(async()=>{
const wasm=fs.readFileSync('engine.wasm'),mk=()=>createLab(wasm,S.memoryStorage()),lab=await mk();
const legacy=JSON.parse(fs.readFileSync('renderlab.html','utf8').match(/const embeddedDefaultScene=(.*);/)[1]);
const scene=await S.fromLegacy(legacy,wasm,createLab);assert.equal(scene.chunks.size,1);assert.equal(scene.world.generator,7);assert.equal(scene.world.seed,1652417071);S.configure(lab,scene.world);
// Include negative world coordinates, explicit air and a few edits.
const raw=lab.chunk(-5,1,-3).raw;raw[7]=0x99;raw[12]=0x44;scene.chunks.set('-5,1,-3',raw);scene.chunks.set('-5,0,-3',new Uint8Array(256));
const expect=(a,b)=>{assert.deepEqual(a.world,b.world);assert.deepEqual(a.settings,b.settings);assert.equal(a.chunks.size,b.chunks.size);for(const [k,r] of a.chunks)assert(S.equal(r,b.chunks.get(k)),k);};
for(const encoding of ['raw4','raw8','xor4','sparse']){const r=await S.encode(scene,lab,{force:encoding});assert.equal(r.encoding,encoding);const restored=await S.decode(r.code,wasm,createLab);expect(scene,restored);console.log('PASS',encoding,r.code.length,'characters');}
const best=await S.encode(scene,lab);assert.equal(best.bytes.length,Math.min(...Object.values(best.results)));console.log('PASS adaptive selection',best.encoding,best.results);
const converted=S.toLegacy(await S.decode(best.code,wasm,createLab),lab);expect(scene,await S.fromLegacy(converted,wasm,createLab));const player=await createLab(wasm,S.memoryStorage(converted.files));assert(player.scene(false));assert.equal(player.worldSeed(),scene.world.seed);assert.equal(player.generator(),scene.world.generator);assert.equal(player.activePreset(),scene.world.preset);assert(player.limits(...scene.settings.limits));console.log('PASS canonical -> R55 -> actual engine load');
const bounds={x0:-5,x1:-4,z0:-3,z1:-2},archive=await S.encode(scene,lab,{archive:bounds}),arch=await S.decode(S.binaryArchive(archive),wasm,createLab);assert.equal(arch.kind,'archive');assert.deepEqual(arch.bounds,bounds);assert.equal(arch.chunks.size,16);for(let x=-5;x<=-4;x++)for(let z=-3;z<=-2;z++)for(let y=0;y<4;y++){const k=S.key(x,y,z);assert(S.equal(arch.chunks.get(k),scene.chunks.get(k)||lab.chunk(x,y,z).raw));}console.log('PASS 2x2x4 archive coverage including generated voxels and explicit air',archive.bytes.length+4,'bytes');
// Tall portable scenes preserve absolute Y and independent R55 banks.
for(const h of [64,128]){
 const tall={world:{...scene.world,height:h,generator:9,preset:1},settings:scene.settings,chunks:new Map()};
 S.configure(lab,tall.world);const top=h/8-1;
 const edit=new Uint8Array(256).fill(0x44);
 let airKey;for(let x=-5;x<=5&&!airKey;x++)for(let z=-5;z<=5&&!airKey;z++)if(lab.chunk(x,4,z).materials[0]<512)airKey=S.key(x,4,z);assert(airKey);tall.chunks.set(airKey,new Uint8Array(256));tall.chunks.set(S.key(-5,top,-3),edit);
 for(const force of ['raw4','columnar'])expect(tall,await S.decode((await S.encode(tall,lab,{force})).code,wasm,createLab));
 const files=S.toLegacy(tall,lab);assert(Object.keys(files.files).some(p=>p.endsWith('_b'+(top>>2)+'.r55')));
 expect(tall,await S.fromLegacy({...files,files:{...converted.files,...files.files}},wasm,createLab));
 const loaded=await createLab(wasm,S.memoryStorage(files.files));assert(loaded.worldHeight(h));assert(loaded.scene(false));assert.equal(loaded.activeHeight(),h);assert.equal(loaded.generator(),9);
 const a=await S.decode(S.binaryArchive(await S.encode(tall,lab,{archive:{x0:-5,x1:-5,z0:-3,z1:-3}})),wasm,createLab);assert.equal(a.chunks.size,h/8);assert(S.equal(a.chunks.get(S.key(-5,top,-3)),edit));
}
console.log('PASS: 64/128 block portable scenes, explicit air, upper-bank edits, archives and actual engine Continue');
S.configure(lab,scene.world);
const bad=structuredClone(legacy),p=Object.keys(bad.files).find(x=>x.endsWith('.r55')),b=Buffer.from(bad.files[p],'base64');for(let i=4;i<260;i+=4)if(b.readUInt32LE(i)){b.writeUInt32LE(261,i);break;}bad.files[p]=b.toString('base64');await assert.rejects(S.fromLegacy(bad,wasm,createLab),/offset table/);
const r=await S.encode(scene,lab,{force:'xor4'}),payload=zlib.gunzipSync(r.bytes);payload[payload.length-1]^=1;await assert.rejects(S.decode(S.PREFIX+zlib.gzipSync(payload).toString('base64url'),wasm,createLab),/checksum/);console.log('PASS malformed legacy offset table and reconstructed checksum rejection');
})().catch(e=>{console.error(e);process.exitCode=1;});

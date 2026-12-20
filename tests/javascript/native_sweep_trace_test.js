const fs=require('fs'),assert=require('assert/strict'),{createLab}=require('./lab'),S=require('./scene');
(async()=>{
const lab=await createLab(fs.readFileSync('engine.wasm'),S.memoryStorage());let rays=0,events=0,hits=0,misses=0;
for(const preset of [0,2,4,8]){
 lab.preset(preset);assert(lab.scene(true));assert(lab.limits(255,2048,31));
 for(const interlace of [0,1]){
 lab.renderOptions(72,0,0,interlace);lab.step(0,.17,.08);
 const normal=lab.render(1,16).pixels;
 const maps={};for(const m of [8,10,11,12,13,14,15,16,17,19,22,23,24]){lab.diagnostic(m,1,16);maps[m]=lab.metricFrame().values;}
 for(const [axis,index] of [['Y',0],['Y',56],['Y',111],['X',0],['X',64],['X',127]]){
  const slice=lab.traceSweepSlice(axis,index,0,16);assert.equal(slice.length,axis==='Y'?128:112);
  for(const r of slice){rays++;events+=r.events.length;assert(!r.truncated);const i=r.y*128+r.x,c=r.counters;
   assert.equal(r.steps,maps[8][i]);for(const [m,j] of [[10,3],[11,2],[12,1],[13,0],[14,5],[15,6],[17,4],[19,7],[22,10],[23,11],[24,12]])assert.equal(c[j],maps[m][i],`${axis} ${index} ${i} metric ${m}`);
   assert.equal(c[0]+2*c[1]+3*c[2]+4*c[3]+2*c[4]+2*c[5]+c[6],maps[16][i]);
   const count=(k,v)=>r.events.filter(e=>e.kind===k&&(v===undefined||e.value===v)).length;
   for(const [size,j] of [[2,1],[4,2],[8,3]])assert.equal(count(4,size)+count(5,size),c[j]);
   assert.equal(count(5),c[7]);assert.equal(count(6),c[10]);assert.equal(count(7),c[11]);assert.equal(count(8),c[0]);assert.equal(count(10),c[12]);assert.equal(count(3),c[5]);
   const last=r.events.at(-1);assert([3,9].includes(last.kind));assert(r.dir.every(Number.isFinite));assert(r.origin.every(Number.isFinite));
   for(let j=1;j<r.events.length;j++)assert(r.events[j].t>=r.events[j-1].t,JSON.stringify(r.events.slice(j-1,j+1)));
   if(last.kind===3){hits++;assert(last.value>0);assert(last.cell[1]>=0&&last.cell[1]<r.worldHeight);}else misses++;
  }
 }
 assert.deepEqual(lab.render(1,16).pixels,normal);assert.equal(lab.renderOptionInfo()[3],interlace);
 }
}
console.log(`PASS ${rays} native slice rays, ${events} events, ${hits} hits, ${misses} misses; counters match native metric frames; rendering and interlace retained`);
})().catch(e=>{console.error(e);process.exitCode=1});

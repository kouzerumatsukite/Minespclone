// V63gv/V63gx/V63hb/V63he/V63hf/V63hg chunk inspector: real WASM residency snapshot + canvas controls with a stub 2D context.
// Run from web/ (node ../tests/javascript/chunk_inspector_test.js) or with the web files beside it.
const fs=require('fs'),path=require('path'),assert=require('assert');
const dir=fs.existsSync(path.join(__dirname,'lab.js'))?__dirname:path.join(__dirname,'../../web');
const {createLab}=require(path.join(dir,'lab.js')),{createChunkInspector,CHUNK_INSPECTOR_STATES,chunkInspectorSliceRange}=require(path.join(dir,'chunk_inspector.js'));
const m=new Map(),storage={get length(){return m.size},key:i=>[...m.keys()][i],getItem:k=>m.get(k)??null,setItem:(k,v)=>m.set(k,String(v)),removeItem:k=>m.delete(k)};
(async()=>{
  const lab=await createLab(fs.readFileSync(path.join(dir,'engine.wasm')),storage);
  assert(lab.scene(true));
  const s=lab.chunkInspect();
  assert.equal(s.version,1);assert.equal(s.cells.length,s.cols*s.cols*s.subY);
  const resident=[...s.cells].filter(v=>(v&3)>=2).length;
  assert.equal(resident,s.poolUsed+[...s.cells].filter(v=>(v&3)===2).length,'every DATA cell owns one pool slot');
  assert(s.player.x>0&&s.player.x<s.cols*8&&Number.isFinite(s.player.yaw));
  // Walking forward streams more chunks in.
  for(let i=0;i<40;i++)lab.step(.05,0,0,1,0);
  const after=lab.chunkInspect();assert(after.player.x!==s.player.x||after.player.z!==s.player.z,'player moved');
  // Canvas wiring with a stub context.
  let fills=0,strokes=0;const ctx={fillRect(){},fillText(){},beginPath(){},moveTo(){},lineTo(){},closePath(){},stroke(){strokes++},fill(){fills++},arc(){},setLineDash(){}};
  const canvas={width:960,height:600,style:{},getContext:()=>ctx,getBoundingClientRect(){return {left:0,top:0,width:960,height:600}}};
  const details={textContent:''},follow={checked:false};
  const ins=createChunkInspector(lab,{canvas,details,follow},storage);
  ins.refresh(true);
  const counts=ins.counts();assert.equal(Object.values(counts).slice(0,CHUNK_INSPECTOR_STATES.length).reduce((a,b)=>a+b,0),after.cells.length,'every cell has exactly one state');
  assert(fills>0&&strokes>0);assert(details.textContent.includes('window'));
  const v0=ins.view();assert(v0.dist===0||v0.dist>0);
  canvas.onwheel?canvas.onwheel({deltaY:-500}):null;
  // Orbit, pan and zoom change the camera and persist.
  canvas.onpointerdown({button:0,clientX:100,clientY:100});canvas.onpointermove({clientX:160,clientY:120});canvas.onpointerup();
  const v1=ins.view();assert(v1.yaw!==v0.yaw&&v1.pitch>v0.pitch);
  canvas.onpointerdown({button:2,clientX:100,clientY:100});canvas.onpointermove({clientX:140,clientY:100});canvas.onpointerup();
  const v2=ins.view();assert(v2.panX!==0||v2.panZ!==0);
  assert(JSON.parse(storage.getItem('minespclone:chunk-inspector:v1')).panX===v2.panX);
  // V63hb touch: two fingers spreading apart zoom in, moving together pans, lifting one keeps orbiting without a jump.
  {
    const t=(id,x,y)=>({pointerId:id,button:0,clientX:x,clientY:y});
    const d0=ins.view().dist,y0=ins.view().yaw;
    canvas.onpointerdown(t(1,400,300));canvas.onpointerdown(t(2,500,300));
    canvas.onpointermove(t(2,600,300));canvas.onpointerup(t(2,600,300));
    const z=ins.view();assert(Math.abs(z.dist-d0/2)<1e-6*d0,'pinch to twice the spread halves the distance');assert.equal(z.yaw,y0,'pinch does not orbit');
    canvas.onpointermove(t(1,430,300));assert(ins.view().yaw!==y0,'remaining finger orbits');
    canvas.onpointerup(t(1,430,300));
    const px=ins.view().panX,pz=ins.view().panZ,dz=ins.view().dist;
    canvas.onpointerdown(t(3,300,300));canvas.onpointerdown(t(4,400,300));
    canvas.onpointermove(t(3,350,340));canvas.onpointermove(t(4,450,340));
    canvas.onpointerup(t(3,350,340));canvas.onpointerup(t(4,450,340));
    const pv=ins.view();assert(pv.panX!==px||pv.panZ!==pz,'two-finger drag pans');assert(Math.abs(pv.dist-dz)<1e-6*dz,'same spread keeps zoom');
    assert.equal(JSON.parse(storage.getItem('minespclone:chunk-inspector:v1')).dist,pv.dist,'pinch zoom is saved');
  }
  // Hover reports a chunk.
  const c=ins.hover(0);assert(c);assert(details.textContent.includes('window cell'));
  ins.resetView();assert.equal(ins.view().panX,0);
  // WebGL path (V63gx): a mock WebGL 2 context records what is drawn. WebGL is the default renderer.
  function mockGL(){
    const rec={draws:[],uniforms:{},uploads:0,listeners:{}};
    const gl={VERTEX_SHADER:1,FRAGMENT_SHADER:2,COMPILE_STATUS:3,LINK_STATUS:4,ARRAY_BUFFER:5,DYNAMIC_DRAW:6,STATIC_DRAW:14,FLOAT:7,BLEND:8,SRC_ALPHA:9,ONE_MINUS_SRC_ALPHA:10,COLOR_BUFFER_BIT:11,DEPTH_BUFFER_BIT:17,LEQUAL:18,TRIANGLES:12,LINES:13,DEPTH_TEST:15,CULL_FACE:16,
      createShader:()=>({}),shaderSource(){},compileShader(){},getShaderParameter:()=>true,getShaderInfoLog:()=>'',createProgram:()=>({}),attachShader(){},linkProgram(){},getProgramParameter:()=>true,getProgramInfoLog:()=>'',
      createBuffer:()=>({}),bindBuffer(){},bufferData(t,d){rec.uploads++;rec.last=d;},getAttribLocation:(_,n)=>({a_pos:0,a_normal:1,a_cell:2})[n],getUniformLocation:(_,n)=>n,
      viewport(){},clearColor(){},clear(){},enable(){},disable(){},blendFunc(){},depthMask(){},depthFunc(){},useProgram(){},enableVertexAttribArray(){},disableVertexAttribArray(){},vertexAttribPointer(){},vertexAttribDivisor(){},
      uniformMatrix4fv(l,t,m){rec.uniforms[l]=m},uniform3f(l,...v){rec.uniforms[l]=v},uniform1f(l,v){rec.uniforms[l]=v},uniform4f(l,...v){rec.uniforms[l]=v},
      drawArraysInstanced(mode,first,count,n){rec.draws.push({mode,first,count,n,size:rec.uniforms.u_size,color:rec.uniforms.u_color});}};
    const canvas={width:960,height:600,style:{},getContext:k=>k==='webgl2'?gl:null,addEventListener(t,f){rec.listeners[t]=f;}};
    return {rec,canvas};
  }
  const {rec,canvas:glCanvas}=mockGL(),m2=new Map(),storage2={getItem:k=>m2.get(k)??null,setItem:(k,v)=>m2.set(k,String(v))};
  const opt={disabled:false,textContent:'WebGL'},renderer={value:'2d',querySelector:()=>opt};
  const canvas2={...canvas,style:{}},layered=createChunkInspector(lab,{canvas:canvas2,glCanvas,details:{textContent:''},renderer},storage2);
  layered.refresh(true);
  assert(layered.rendererAvailable);assert.equal(layered.renderer(),'webgl','WebGL is the default');assert.equal(renderer.value,'webgl');
  assert.equal(glCanvas.style.display,'block');assert.equal(canvas2.style.background,'transparent');
  assert(rec.draws.length>=3,'footprint plus state draws');
  const cnt=layered.counts(),boxes=rec.draws.filter(d=>d.mode===12).reduce((a,d)=>a+d.n,0);
  assert.equal(boxes,cnt.data+cnt.empty+cnt.failed+cnt.loading,'one instanced filled box per visible cell with a fill');
  // The shader's matrix puts a cell centre where the 2D overlay (picking, hover) projects it.
  const mtx=rec.uniforms.u_viewProj,c0=layered.hover(5);assert(c0);
  const w=[c0.cx*8+4,c0.sy*8+4,c0.cz*8+4,1],clip=[0,1,2,3].map(r=>w.reduce((a,v,c)=>a+mtx[c*4+r]*v,0));
  const sx=(clip[0]/clip[3]+1)/2*canvas2.width,sy=(1-clip[1]/clip[3])/2*canvas2.height;
  assert(Math.abs(sx-c0.x)<1e-3&&Math.abs(sy-c0.y)<1e-3,`GL projection matches the 2D camera (${sx},${sy}) vs (${c0.x},${c0.y})`);
  assert(clip[2]/clip[3]>-1&&clip[2]/clip[3]<1,'cell centre lies inside the depth range');
  // Choosing Canvas 2D is remembered; switching back draws with WebGL again.
  renderer.value='2d';renderer.onchange();assert.equal(layered.renderer(),'2d');assert.equal(glCanvas.style.display,'none');
  assert(JSON.parse(m2.get('minespclone:chunk-inspector:v1')).renderer==='2d');
  renderer.value='webgl';renderer.onchange();assert.equal(layered.renderer(),'webgl');
  // Losing the WebGL context falls back to Canvas 2D; a restored context switches back.
  rec.listeners.webglcontextlost({preventDefault(){}});assert.equal(layered.renderer(),'2d');assert(opt.disabled);
  rec.listeners.webglcontextrestored();assert.equal(layered.renderer(),'webgl');assert(!opt.disabled);
  // V63ha: Fills / Outlines toggles and the cutaway thin out what is drawn.
  {
    const {rec:r3,canvas:gc3}=mockGL(),m3=new Map(),st3={getItem:k=>m3.get(k)??null,setItem:(k,v)=>m3.set(k,String(v))};
    const btn=()=>({attrs:{},setAttribute(k,v){this.attrs[k]=v}});
    const fillsT=btn(),edgesT=btn(),cutMode={value:'none'},cutAxis={value:'z'},cutIndex={value:'0'},cutLabel={textContent:''};
    const ci=createChunkInspector(lab,{canvas:{...canvas,style:{}},glCanvas:gc3,details:{textContent:''},fillsToggle:fillsT,edgesToggle:edgesT,cutMode,cutAxis,cutIndex,cutLabel},st3);
    ci.refresh(true);
    const snap3=ci.snapshot(),n=snap3.cols,sy=snap3.subY,inst=(kind)=>{const d=r3.draws.slice(-drawsLast);return d.filter(x=>x.mode===kind).reduce((a,x)=>a+x.n,0);};
    let drawsLast=0;const redraw=()=>{const before=r3.draws.length;ci.redraw();drawsLast=r3.draws.length-before;};
    redraw();const allFilled=inst(12);assert(allFilled>0);assert.equal(fillsT.attrs['aria-pressed'],'true');
    fillsT.onclick();redraw();assert.equal(inst(12),0,'Fills off draws no filled faces');assert.equal(fillsT.attrs['aria-pressed'],'false');
    fillsT.onclick();edgesT.onclick();redraw();assert.equal(inst(12),allFilled,'fills back');
    const lineBoxes=inst(13);edgesT.onclick();redraw();assert(inst(13)>lineBoxes,'Outlines on draws more outline boxes');
    // Slice only at Y = 0: just the bottom layer is left.
    const cells=snap3.cells,filledAt=f=>{let c=0;for(let cz=0;cz<n;cz++)for(let cx=0;cx<n;cx++)for(let y=0;y<sy;y++){const v=cells[(cz*n+cx)*sy+y];if((v&8)||(v&3)>=1)if(f(cx,y,cz))c++;}return c;};
    cutAxis.value='y';cutAxis.onchange();cutMode.value='plane';cutMode.onchange();cutIndex.value='0';cutIndex.oninput();redraw();
    assert.equal(inst(12),filledAt((x,y)=>y===0),'Slice only keeps one layer');assert(cutLabel.textContent.startsWith('Y 0'));
    cutAxis.value='z';cutAxis.onchange();cutMode.value='low';cutMode.onchange();cutIndex.value='2';cutIndex.oninput();redraw();
    assert.equal(inst(12),filledAt((x,y,z)=>z<=2),'Keep lower side along Z');assert.equal(cutIndex.max,String(n-1));
    cutMode.value='high';cutMode.onchange();redraw();assert.equal(inst(12),filledAt((x,y,z)=>z>=2),'Keep upper side along Z');
    // Moving the slider while Cut is off turns the cut on.
    cutMode.value='none';cutMode.onchange();cutIndex.value='1';cutIndex.oninput();assert.equal(cutMode.value,'low');
    assert.equal(JSON.parse(m3.get('minespclone:chunk-inspector:v1')).cutIndex,1,'cut is saved with the view');
  }
  // V63he: Blocks draws the block faces that touch air, the cut or an unloaded neighbour.
  // V63hf: same-block faces are merged into rectangles, back-facing slices are skipped, and Grid toggles the lines.
  {
    const {rec:r4,canvas:gl4}=mockGL(),det4={textContent:''},m4=new Map(),st4={getItem:k=>m4.get(k)??null,setItem:(k,v)=>m4.set(k,String(v))};
    const blocksBtn={attrs:{},setAttribute(k,v){this.attrs[k]=v},disabled:false},gridBtn={attrs:{},setAttribute(k,v){this.attrs[k]=v},disabled:false},cutMode={value:'none'},cutAxis={value:'z'},cutIndex={value:'0'};
    const ins4=createChunkInspector(lab,{canvas:{...canvas,style:{}},glCanvas:gl4,details:det4,blocksToggle:blocksBtn,gridToggle:gridBtn,cutMode,cutAxis,cutIndex},st4);
    ins4.refresh(true);assert.equal(ins4.blocks(),null,'blocks are off by default');assert.equal(blocksBtn.attrs['aria-pressed'],'false');assert(!blocksBtn.disabled);assert(gridBtn.disabled,'Grid waits for Blocks');
    const snap4=ins4.snapshot(),n=snap4.cols,sy=snap4.subY;
    // Reference: count exposed faces straight from lab.chunkVoxels.
    const vox=new Map();for(let cz=0;cz<n;cz++)for(let cx=0;cx<n;cx++)for(let y=0;y<sy;y++){const v=snap4.cells[(cz*n+cx)*sy+y];if((v&3)===3){const a=lab.chunkVoxels(cx,y,cz);if(a)vox.set(`${cx},${y},${cz}`,a);}}
    assert(vox.size>0,'some data subchunks have blocks');
    const faces=(keep)=>{const at=(x,y,z)=>{const a=vox.get(`${x>>3},${y>>3},${z>>3}`);if(x<0||y<0||z<0||!a||!keep(x>>3,y>>3,z>>3))return 0;return a[((y&7)*8+(z&7))*8+(x&7)];};let f=0;
      for(const k of vox.keys()){const [cx,cy,cz]=k.split(',').map(Number);if(!keep(cx,cy,cz))continue;for(let y=0;y<8;y++)for(let z=0;z<8;z++)for(let x=0;x<8;x++){const X=cx*8+x,Y=cy*8+y,Z=cz*8+z;if(!at(X,Y,Z))continue;for(const d of [[1,0,0],[-1,0,0],[0,1,0],[0,-1,0],[0,0,1],[0,0,-1]])if(!at(X+d[0],Y+d[1],Z+d[2]))f++;}}return f;};
    const DIRS=[[0,1,0],[0,-1,0],[1,0,0],[-1,0,0],[0,0,1],[0,0,-1]];
    const faceSet=()=>{const set=new Set(),at=(x,y,z)=>{const a=vox.get(`${x>>3},${y>>3},${z>>3}`);if(x<0||y<0||z<0||!a)return 0;return a[((y&7)*8+(z&7))*8+(x&7)];};
      for(const k of vox.keys()){const [cx,cy,cz]=k.split(',').map(Number);for(let y=0;y<8;y++)for(let z=0;z<8;z++)for(let x=0;x<8;x++){const X=cx*8+x,Y=cy*8+y,Z=cz*8+z,id=at(X,Y,Z);if(!id)continue;
        DIRS.forEach((d,i)=>{if(!at(X+d[0],Y+d[1],Z+d[2]))set.add(`${i},${X},${Y},${Z},${id&15}`);});}}return set;};
    r4.draws.length=0;blocksBtn.onclick();
    const b=ins4.blocks();assert(b&&b.exposed>0);assert.equal(b.exposed,faces(()=>true),'every block face next to air, and no other');assert.equal(blocksBtn.attrs['aria-pressed'],'true');
    assert(!gridBtn.disabled);assert.equal(gridBtn.attrs['aria-pressed'],'true');
    // Merging: every merged rectangle covers only exposed faces of one block colour, and together they cover each exactly once.
    const ref=faceSet(),seen=new Set(),ids=new Set();let k=0;
    b.slices.forEach((d,di)=>{for(let q=0;q<b.dirs[di];q++,k++){const o=k*9,p=[...b.quads.subarray(o,o+3)],sz=[...b.quads.subarray(o+3,o+6)],u=(d.axis+1)%3,v=(d.axis+2)%3;
      assert.equal(sz[d.axis],1);
      for(let i=0;i<sz[u];i++)for(let j=0;j<sz[v];j++){const c=[...p];c[u]+=i;c[v]+=j;const key=`${di},${c[0]},${c[1]},${c[2]}`;
        const hit=[...Array(16).keys()].find(id=>ref.has(`${key},${id}`));assert(hit!==undefined,'merged face is an exposed face '+key);assert(!seen.has(key),'covered once '+key);seen.add(key);
        ids.add(hit);}
      assert.equal(ids.size,1,'one block colour per merged rectangle');ids.clear();}});
    assert.equal(seen.size,b.exposed,'merged rectangles cover all exposed faces');
    assert(b.faces<b.exposed/2,`merging cuts the faces a lot (${b.exposed} → ${b.faces})`);
    // Back-face culling: only slices that can face the camera are drawn.
    // The slice range keeps exactly the faces whose plane the eye is in front of.
    for(const e of [-3.5,0,0.5,4,7.25,8,31.9,40])for(const sign of [1,-1]){const [lo,hi]=chunkInspectorSliceRange(sign,e,32);
      for(let sl=0;sl<32;sl++){const plane=sign>0?sl+1:sl,facing=sign>0?e>plane:e<plane;assert.equal(sl>=lo&&sl<hi,facing,`slice ${sl} sign ${sign} eye ${e}`);}}
    const quads=r4.draws.filter(d=>d.count===6&&d.first%6===0&&d.mode===12);
    const drawn=quads.reduce((a,d)=>a+d.n,0);assert.equal(drawn,b.drawn);
    const L=v=>v.toLocaleString('en-US');assert(det4.textContent.includes(`blocks: ${L(b.exposed)} faces · ${L(b.faces)} rects merged · ${L(b.faces-b.drawn)} culled · ${L(b.drawn)} rects drawn · ${L(b.drawCalls)} draw calls`),'details show the pipeline counters: '+det4.textContent);
    assert(drawn>0&&drawn<b.faces,`culling skips back faces (${drawn} of ${b.faces})`);
    const cnt4=ins4.counts(),boxes4=r4.draws.filter(d=>d.mode===12&&d.count===36).reduce((a,d)=>a+d.n,0);
    assert.equal(boxes4,cnt4.empty+cnt4.failed+cnt4.loading,'with Blocks on, data boxes keep only their outlines');
    {const before=r4.draws.length;ins4.redraw();const calls=r4.draws.length-before;assert(calls>0);assert.equal(ins4.blocks().drawCalls,calls,'draw calls count one frame');
     assert(det4.textContent.includes(`${L(calls)} draw calls`),'live counters after a redraw');}
    assert.equal(r4.uniforms.u_grid,1,'Grid on by default');gridBtn.onclick();assert.equal(r4.uniforms.u_grid,0,'Grid off');
    assert.equal(JSON.parse(m4.get('minespclone:chunk-inspector:v1')).grid,false,'Grid is saved');gridBtn.onclick();
    // Nothing changed: the mesh is reused.
    ins4.refresh(true);assert.equal(ins4.blocks().version,b.version,'unchanged blocks are not rebuilt');
    // The cut opens the blocks: slice only at Y 0.
    cutAxis.value='y';cutAxis.onchange();cutMode.value='plane';cutMode.onchange();cutIndex.value='0';cutIndex.oninput();ins4.redraw();
    assert.equal(ins4.blocks().exposed,faces((x,y,z)=>y===0),'cut faces show');assert(ins4.blocks().version>b.version);
    assert.equal(JSON.parse(m4.get('minespclone:chunk-inspector:v1')).blocks,true,'Blocks is saved with the view');
    blocksBtn.onclick();assert.equal(ins4.blocks(),null,'Blocks off frees the mesh');
    // An old engine.wasm without the block export: the button is disabled.
    const old={chunkInspect:()=>lab.chunkInspect()},btn2={attrs:{},setAttribute(k,v){this.attrs[k]=v},disabled:false};
    createChunkInspector(old,{canvas:{...canvas,style:{}},details:{textContent:''},blocksToggle:btn2},null).refresh(true);assert(btn2.disabled);
  }
  // No WebGL at all: Canvas 2D, and the WebGL option is marked unavailable.
  const opt2={disabled:false,textContent:''},sel2={value:'webgl',querySelector:()=>opt2};
  const noGL=createChunkInspector(lab,{canvas:{...canvas,style:{}},glCanvas:{style:{},getContext:()=>null,addEventListener(){}},details:{textContent:''},renderer:sel2},null);
  noGL.refresh(true);assert.equal(noGL.renderer(),'2d');assert(opt2.disabled);assert.equal(sel2.value,'2d');
  // A missing export (old engine.wasm) degrades to a message.
  createChunkInspector({},{canvas,details:{textContent:''}},null).refresh(true);
  console.log(`PASS: ${after.cols}x${after.subY}x${after.cols} window, ${after.poolUsed}/${after.poolSlots} slots, states ${JSON.stringify(counts)}; orbit, pan, pinch, blocks, hover, persistence`);
})().catch(e=>{console.error(e);process.exitCode=1});

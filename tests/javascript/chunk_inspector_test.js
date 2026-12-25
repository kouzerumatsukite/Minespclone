// V63gv/V63gx/V63hb/V63he/V63hf/V63hg/V63hh chunk inspector: real WASM residency snapshot + canvas controls with a stub 2D context.
// Run from web/ (node ../tests/javascript/chunk_inspector_test.js) or with the web files beside it.
const fs=require('fs'),path=require('path'),assert=require('assert');
const dir=fs.existsSync(path.join(__dirname,'lab.js'))?__dirname:path.join(__dirname,'../../web');
const {createLab}=require(path.join(dir,'lab.js')),{createChunkInspector,CHUNK_INSPECTOR_STATES,chunkInspectorSliceRange}=require(path.join(dir,'chunk_inspector.js'));
const m=new Map(),storage={get length(){return m.size},key:i=>[...m.keys()][i],getItem:k=>m.get(k)??null,setItem:(k,v)=>m.set(k,String(v)),removeItem:k=>m.delete(k)};
(async()=>{
  const lab=await createLab(fs.readFileSync(path.join(dir,'engine.wasm')),storage);
  assert(lab.scene(true));
  // This fixture exercises the legacy compact/extended color and split-slot arithmetic.
  for(const cmd of ["/set chunks surface off","/set chunks binary false","/set chunks inline false"]) assert(lab.command(cmd));
  assert(lab.scene(true));
  const s=lab.chunkInspect();
  assert.equal(s.version,1);assert.equal(s.cells.length,s.cols*s.cols*s.subY);
  const resident=[...s.cells].filter(v=>(v&3)>=2).length;
  assert.equal(resident,s.poolUsed-s.poolSplit+[...s.cells].filter(v=>(v&3)===2).length,'every DATA cell owns one pool slot (V64at: split slots hold half slots)');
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
  const ram=after.ram;
  assert(details.textContent.includes('RAM · '+ram.allocated.toLocaleString('en-US')+' B allocated'));
  assert(details.textContent.includes(ram.compact.toLocaleString('en-US')+' compact × 240 B'));
  assert(details.textContent.includes(ram.extended.toLocaleString('en-US')+' extended × 360 B'));
  assert(details.textContent.includes('Window metadata: '+ram.windowMetadata.toLocaleString('en-US')+' B'));
  assert.match(details.title,/not browser process RAM/);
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
  // The slider and the Reset button control framing, without changing the orbit.
  {
    const zoom={disabled:true,attrs:{},setAttribute(k,v){this.attrs[k]=v;}};
    const zoomValue={textContent:''},resetFrameButton={disabled:true},mock={...canvas,style:{}};
    const viewportStore=new Map(),mem={getItem:k=>viewportStore.get(k)||null,setItem:(k,v)=>viewportStore.set(k,v)};
    const framing=createChunkInspector(lab,{canvas:mock,details:{textContent:''},zoom,zoomValue,resetFrameButton},mem);
    framing.refresh(true);
    const base=framing.view().dist;
    assert(!zoom.disabled&&!resetFrameButton.disabled);
    assert.equal(+zoom.value,0);
    assert.equal(zoomValue.textContent,'1×');
    zoom.value='1';zoom.oninput();zoom.onchange();
    assert.equal(framing.view().dist,base/2);
    assert.equal(zoom.attrs['aria-valuetext'],'2×');
    mock.onwheel({deltaY:-120});
    const wheelDist=framing.view().dist;
    assert(wheelDist<base/2&&+zoom.value>1);
    const t=(pointerId,clientX,clientY)=>({pointerId,clientX,clientY,button:0});
    mock.onpointerdown(t(5,100,100));mock.onpointerdown(t(6,200,100));
    mock.onpointermove(t(6,250,100));mock.onpointerup(t(6,250,100));mock.onpointerup(t(5,100,100));
    assert(framing.view().dist<wheelDist&&+zoom.value>1);
    mock.onpointerdown({button:2,clientX:100,clientY:100});
    mock.onpointermove({clientX:160,clientY:130});mock.onpointerup();
    mock.onpointerdown({button:0,clientX:160,clientY:180});
    mock.onpointermove({clientX:200,clientY:50});mock.onpointerup();
    const moved=framing.view();
    assert(moved.panX!==0||moved.panZ!==0);
    assert(moved.pitch<0,'test reset preserves an underside angle');
    resetFrameButton.onclick();
    const home=framing.view();
    assert.equal(home.panX,0);assert.equal(home.panZ,0);
    assert.equal(home.dist,base);
    assert.equal(home.yaw,moved.yaw);assert.equal(home.pitch,moved.pitch);
    assert.equal(zoomValue.textContent,'1×');assert.equal(+zoom.value,0);
    const reread=createChunkInspector(lab,{canvas:{...canvas,style:{}},details:{textContent:''}},mem);
    reread.refresh(true);
    assert.equal(reread.view().yaw,home.yaw);assert.equal(reread.view().pitch,home.pitch);
    mock.ondblclick();
    assert.equal(framing.view().pitch,.62,'double click still restores the full default angle');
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
  assert.equal(boxes,cnt.compact+cnt.extended+cnt.data+cnt.empty+cnt.failed+cnt.loading,'one instanced filled box per visible cell with a fill');
  // Real WASM storage flags drive separate colors, counts and toggles, not split-slot math.
  {
    const {rec:formats,canvas:formatGL}=mockGL(),rows=[];
    const legend={dataset:{},appendChild(b){rows.push(b);},querySelectorAll(){return rows;}};
    global.document={createElement(){const children=new Map();return {dataset:{},setAttribute(){},querySelector(sel){if(!children.has(sel))children.set(sel,{});return children.get(sel);}};}};
    try{
      const memory={getItem(){return null;},setItem(){}};
      const btn={setAttribute(){},disabled:false};
      const controls={canvas:{...canvas,style:{}},glCanvas:formatGL,legend,blocksToggle:btn,details:{textContent:''}};
      const colored=createChunkInspector(lab,controls,memory);
      colored.refresh(true);
      const state=id=>rows.find(b=>b.dataset.state===id);
      const {compact,extended}=colored.snapshot().ram;
      assert(compact>0&&extended>0,'the fixture has both formats');
      assert.equal(colored.counts().compact,compact);
      assert.equal(colored.counts().extended,extended);
      const stateColor=id=>CHUNK_INSPECTOR_STATES.find(s=>s.id===id).color;
      const matches=color=>color.slice(1).match(/../g).map(n=>parseInt(n,16)/255);
      const fillsFor=id=>formats.draws.filter(d=>d.mode===12&&d.count===36&&matches(stateColor(id)).every((v,i)=>v===d.color[i])).reduce((n,d)=>n+d.n,0);
      assert.notEqual(stateColor('compact'),stateColor('extended'));
      assert.equal(+state('compact').querySelector('.chunk-key-count').textContent,compact);
      assert.equal(+state('extended').querySelector('.chunk-key-count').textContent,extended);
      assert(state('data').hidden&&!state('compact').hidden&&!state('extended').hidden);
      assert.equal(fillsFor('compact'),compact);assert.equal(fillsFor('extended'),extended);
      formats.draws.length=0;state('extended').onclick();
      assert.equal(fillsFor('extended'),0);assert.equal(fillsFor('compact'),compact);
      assert.equal(colored.counts().extended,extended,'hiding does not change the actual count');
      btn.onclick();
      assert(colored.blocks().faces>0,'compact voxel mesh still visible');
      state('compact').onclick();
      assert.equal(colored.blocks().faces,0,'hiding both formats also hides their per-block geometry');

      rows.length=0;delete legend.dataset.built;
      const old={chunkInspect:()=>({...lab.chunkInspect(),ram:null})};
      const generic=createChunkInspector(old,controls,null);
      generic.refresh(true);
      assert(state('compact').hidden&&state('extended').hidden&&!state('data').hidden);
      assert.equal(generic.counts().data,compact+extended,'old WASM does not incorrectly label every chunk compact');
    }finally{delete global.document;}
  }
  // The shader's matrix puts a cell centre where the 2D overlay (picking, hover) projects it.
  const mtx=rec.uniforms.u_viewProj,c0=layered.hover(5);assert(c0);
  const w=[c0.cx*8+4,c0.sy*8+4,c0.cz*8+4,1],clip=[0,1,2,3].map(r=>w.reduce((a,v,c)=>a+mtx[c*4+r]*v,0));
  const sx=(clip[0]/clip[3]+1)/2*canvas2.width,sy=(1-clip[1]/clip[3])/2*canvas2.height;
  assert(Math.abs(sx-c0.x)<1e-3&&Math.abs(sy-c0.y)<1e-3,`GL projection matches the 2D camera (${sx},${sy}) vs (${c0.x},${c0.y})`);
  assert(clip[2]/clip[3]>-1&&clip[2]/clip[3]<1,'cell centre lies inside the depth range');
  // A mouse drag or one-finger orbit can look from below the world.
  {
    canvas2.onpointerdown({button:0,clientX:350,clientY:550});
    canvas2.onpointermove({clientX:350,clientY:200});
    canvas2.onpointerup();
    assert(layered.view().pitch < -1.4, 'mouse orbit reaches the underside');
    assert(rec.uniforms.u_eye[1]<0, 'the WebGL camera is physically below the floor');
    assert(rec.uniforms.u_viewProj.every(Number.isFinite), 'the view matrix stays finite near the bottom pole');
    assert(layered.hover(5), 'chunks remain pickable from below');
    const savedPitch=layered.view().pitch;
    const reloaded=createChunkInspector(lab,{canvas:{...canvas,style:{}},details:{textContent:''}},storage2);
    reloaded.refresh(true);
    assert.equal(reloaded.view().pitch,savedPitch,'a negative pitch is persisted');
    layered.resetView();
    canvas2.onpointerdown({pointerId:9,pointerType:'touch',button:0,clientX:300,clientY:450});
    canvas2.onpointermove({pointerId:9,pointerType:'touch',clientX:300,clientY:220});
    canvas2.onpointerup({pointerId:9});
    assert(layered.view().pitch<0,'one-finger orbit crosses the horizon');
    renderer.value='2d';renderer.onchange();
    const oldStrokes=strokes; layered.redraw();
    assert(strokes>oldStrokes,'Canvas 2D still draws from below');
    layered.resetView();
    assert.equal(layered.view().pitch,.62,'reset returns to the original above-ground view');
    renderer.value='webgl';renderer.onchange();
  }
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
  // V63hh: Canvas 2D draws the blocks too, one face at a time, farthest voxels first on every axis.
  {
    const CW=192,CH=120,BC=['#172b45','#43474e','#81868b','#976c45','#71a54d','#d7c38c','#438cc2','#966431','#4e8b43','#a2a2a2','#bd9564','#e85f0f','#eef7ff','#a3d8ee','#c4e6e8','#346e46'],SHD=[1,.55,.78,.78,.9,.9];
    const SH=BC.map(c=>SHD.map(k=>`rgb(${[1,3,5].map(o=>Math.round(parseInt(c.slice(o,o+2),16)/255*k*255)).join(',')})`));
    let faces5=[],cur=null,nfill=0;
    const ctx5={beginPath(){cur=[]},moveTo(x,y){if(cur)cur.push([x,y])},lineTo(x,y){if(cur)cur.push([x,y])},closePath(){},fill(p){nfill++;if(!p&&cur&&cur.length>=3&&/^rgb\(/.test(this.fillStyle))faces5.push({pts:cur,c:this.fillStyle});},
      stroke(){},clearRect(){},fillRect(){},fillText(){},setLineDash(){},arc(){}};
    const c5={width:CW,height:CH,style:{},getContext:()=>ctx5,getBoundingClientRect(){return {left:0,top:0,width:CW,height:CH}}};
    const m5=new Map(),st5={getItem:k=>m5.get(k)??null,setItem:(k,v)=>m5.set(k,String(v))},det5={textContent:''};
    const bb5={setAttribute(){},disabled:false},gb5={setAttribute(){},disabled:false};
    const ins5=createChunkInspector(lab,{canvas:c5,glCanvas:null,details:det5,blocksToggle:bb5,gridToggle:gb5},st5);
    ins5.refresh(true);faces5=[];bb5.onclick();
    assert.equal(ins5.renderer(),'2d');const b5=ins5.blocks(),f2=b5.faces2D;assert(f2&&f2.drawn>0,'2D draws block faces');
    // Facing faces = the merged rectangles on the slices that face the eye, counted as single faces.
    let facing=0,k5=0;b5.slices.forEach((d,di)=>{const [lo,hi]=chunkInspectorSliceRange(d.sign,f2.eye[d.axis],d.slices.length-1);
      for(let q=0;q<b5.dirs[di];q++,k5++){const o=k5*9,sl=b5.quads[o+d.axis];if(sl>=lo&&sl<hi)facing+=b5.quads[o+3]*b5.quads[o+4]*b5.quads[o+5];}});
    assert.equal(f2.faces,facing,'2D keeps the same facing faces as WebGL');assert(f2.drawn<=f2.faces);
    assert.equal(faces5.length,f2.drawn,'with Grid on, one fill per face');
    const L=v=>v.toLocaleString('en-US');assert(det5.textContent.includes(`${L(f2.drawn)} faces drawn`),'2D counters: '+det5.textContent);
    // Painter order: the picture matches a ray cast through the same blocks, pixel by pixel.
    const s5=ins5.snapshot(),n5=s5.cols,W=n5*8,H=s5.subY*8,vol=new Uint8Array(W*H*W);
    for(let cz=0;cz<n5;cz++)for(let cx=0;cx<n5;cx++)for(let y=0;y<s5.subY;y++){const v=s5.cells[(cz*n5+cx)*s5.subY+y];if((v&3)!==3)continue;const a=lab.chunkVoxels(cx,y,cz);if(!a)continue;
      for(let ly=0;ly<8;ly++)for(let lz=0;lz<8;lz++)for(let lx=0;lx<8;lx++)vol[((y*8+ly)*W+cz*8+lz)*W+cx*8+lx]=a[(ly*8+lz)*8+lx];}
    const img=new Array(CW*CH).fill(null),inside=(p,x,y)=>{let sg=0;for(let i=0;i<p.length;i++){const a=p[i],b=p[(i+1)%p.length],c=(b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0]);if(c>1e-9)sg|=1;else if(c<-1e-9)sg|=2;}return sg!==3;};
    for(const f of faces5){const xs=f.pts.map(p=>p[0]),ys=f.pts.map(p=>p[1]);
      for(let y=Math.max(0,Math.floor(Math.min(...ys)));y<=Math.min(CH-1,Math.ceil(Math.max(...ys)));y++)for(let x=Math.max(0,Math.floor(Math.min(...xs)));x<=Math.min(CW-1,Math.ceil(Math.max(...xs)));x++)if(inside(f.pts,x+.5,y+.5))img[y*CW+x]=f.c;}
    const e=f2.eye,v5=ins5.view(),p5=s5.player,tgt=[p5.x+v5.panX,0,p5.z+v5.panZ];tgt[1]=e[1]-v5.dist*Math.sin(v5.pitch);
    const nrm=a=>{const l=Math.hypot(...a);return a.map(v=>v/l);},fwd=nrm(tgt.map((t,i)=>t-e[i])),right=nrm([-fwd[2],0,fwd[0]]),up=[right[1]*fwd[2]-right[2]*fwd[1],right[2]*fwd[0]-right[0]*fwd[2],right[0]*fwd[1]-right[1]*fwd[0]],fl=Math.min(CW,CH)*1.1;
    let compared=0,wrong=0;
    for(let py=0;py<CH;py++)for(let px=0;px<CW;px++){
      const sx=(px+.5-CW/2)/fl,sy=-(py+.5-CH/2)/fl,d=[0,1,2].map(i=>fwd[i]+sx*right[i]+sy*up[i]);
      let t0=0,t1=1e9;for(let i=0;i<3;i++){const lim=i===1?H:W;if(Math.abs(d[i])<1e-12){if(e[i]<0||e[i]>lim)t0=t1=0;continue;}let a=(0-e[i])/d[i],b=(lim-e[i])/d[i];if(a>b)[a,b]=[b,a];t0=Math.max(t0,a);t1=Math.min(t1,b);}
      if(!(t0<t1))continue;
      const c=[0,1,2].map(i=>Math.min((i===1?H:W)-1,Math.max(0,Math.floor(e[i]+d[i]*(t0+1e-7))))),step=d.map(v=>v>0?1:-1),tD=d.map(v=>Math.abs(1/v)),tN=[0,1,2].map(i=>((d[i]>0?c[i]+1:c[i])-e[i])/d[i]);
      let face=[0,1,2].filter(i=>Math.abs(d[i])>=1e-12).reduce((best,i)=>{const tt=((d[i]>0?0:(i===1?H:W))-e[i])/d[i];return tt>best[1]?[i,tt]:best;},[-1,-1e9])[0],hit=null;
      for(let k=0;k<4*W;k++){const id=vol[(c[1]*W+c[2])*W+c[0]];if(id){hit=SH[id&15][face===1?(d[1]>0?1:0):face===0?(d[0]>0?3:2):(d[2]>0?5:4)];break;}
        const i=tN[0]<tN[1]?(tN[0]<tN[2]?0:2):(tN[1]<tN[2]?1:2);c[i]+=step[i];if(c[i]<0||c[i]>=(i===1?H:W))break;tN[i]+=tD[i];face=i;}
      const got=img[py*CW+px];if(hit&&got){compared++;if(hit!==got)wrong++;}
    }
    assert(compared>CW*CH/4,`enough block pixels compared (${compared})`);assert(wrong<=compared*.002,`2D blocks overlap like a ray cast (${wrong} of ${compared} pixels differ)`);
    // Grid off: runs of one colour share a fill.
    gb5.onclick();const g5=ins5.blocks().faces2D;assert.equal(g5.drawn,f2.drawn);assert(g5.fills<g5.drawn/2,`fewer fills without the grid (${g5.fills} for ${g5.drawn} faces)`);
  }
  // V64i: Chunk loading switch buttons flip one engine bit each and follow the engine's state.
  {
    assert(lab.resFeatures,'lab.resFeatures export');
    const m0=lab.resFeatures();assert.equal(m0,0b1111111111,'defaults: Fog, View order, all eight V64 parts on (V64bv: Swap guard, bit 7; V64cg: Near ring 8, Skip buried 9)');
    const mkBtn=bit=>{const a={};return {dataset:{bit:String(bit)},disabled:false,title:'',setAttribute:(k,v)=>{a[k]=v;},attr:a};};
    const btns=[0,1,2,3,4,5,6,7,8,9].map(mkBtn),feat={querySelectorAll:()=>btns};
    const ci=createChunkInspector(lab,{canvas:{...canvas,style:{}},details:{textContent:''},features:feat},storage);
    ci.refresh(true);
    btns.forEach(b=>assert.equal(b.attr['aria-pressed'],String(((m0>>+b.dataset.bit)&1)===1),'button '+b.dataset.bit+' shows the engine bit'));
    btns[3].onclick();assert.equal(lab.resFeatures(),m0^8,'Predict empty off');assert.equal(btns[3].attr['aria-pressed'],'false');
    btns[0].onclick();assert.equal(lab.resFeatures()&1,0,'Unknown as fog off (Air)');
    btns[7].onclick();assert.equal(lab.resFeatures()&128,0,'Swap guard off');assert.equal(btns[7].attr['aria-pressed'],'false');
    btns[8].onclick();assert.equal(lab.resFeatures()&256,0,'Near ring off');btns[9].onclick();assert.equal(lab.resFeatures()&512,0,'Skip buried off');
    for(let i=0;i<20;i++)lab.step(.05,0,0,1,0);   // the engine keeps running with parts off
    lab.resFeatures(m0);ci.refresh(true);assert.equal(btns[3].attr['aria-pressed'],'true');assert.equal(ci.features(),m0);
    // An engine.wasm without the export: the buttons are disabled.
    const old=[mkBtn(2)];createChunkInspector({chunkInspect:()=>null},{canvas:{...canvas,style:{}},details:{textContent:''},features:{querySelectorAll:()=>old}},null).refresh(true);
    assert(old[0].disabled&&old[0].attr['aria-pressed']==='false');
  }
  // Wide windows count every cell, but don't mesh hundreds of thousands of blank outlines.
  {
    const {rec,canvas:wideGL}=mockGL(),wideDetails={textContent:''};
    const blocksToggle={setAttribute(){}};
    const ci=createChunkInspector(lab,{canvas:{...canvas,style:{}},glCanvas:wideGL,details:wideDetails,blocksToggle},null);
    ci.refresh(true);
    assert(!blocksToggle.disabled);
    assert(lab.limits(255,64,255));
    rec.draws.length=0;
    ci.refresh(true);
    const totals=ci.counts();
    assert.equal(CHUNK_INSPECTOR_STATES.reduce((n,state)=>n+totals[state.id],0),260100);
    assert(totals.unloaded>250000);
    assert(rec.draws.every(d=>d.n<10000),'no giant draw for ordinary unloaded cells');
    assert(blocksToggle.disabled);
    assert.match(wideDetails.textContent,/255×4×255 window.*Blocks view available through 63/);
    assert(lab.limits(255,64,31));
    ci.refresh(true);
    assert(!blocksToggle.disabled);
  }
  // V64ez: setView restores a captured view (scene codes) and rejects ill-typed fields.
  {
    const a=createChunkInspector(lab,{canvas:{...canvas,style:{}},details:{textContent:''},follow:{checked:false}},{getItem:()=>null,setItem(){}});
    a.refresh(true);
    assert(a.setView({yaw:1.25,pitch:.3,dist:42,panX:2,panZ:-3,follow:true,fills:false,cut:'high',cutAxis:'x',cutIndex:2,hidden:{inline:true},pitch2:'x',renderer:'bogus',edges:'no'}));
    const v=a.view();assert.equal(v.yaw,1.25);assert.equal(v.dist,42);assert.equal(v.follow,true);assert.equal(v.fills,false);assert.equal(v.cut,'high');assert.equal(v.cutAxis,'x');assert.equal(v.hidden.inline,true);assert.equal(v.edges,true);assert.notEqual(v.renderer,'bogus');
    assert.equal(a.setView(null),false);
  }
  // A missing export (old engine.wasm) degrades to a message.
  createChunkInspector({},{canvas,details:{textContent:''}},null).refresh(true);
  console.log(`PASS: ${after.cols}x${after.subY}x${after.cols} window, ${after.poolUsed}/${after.poolSlots} slots, states ${JSON.stringify(counts)}; orbit, pan, pinch, blocks, hover, persistence, chunk loading switches`);
})().catch(e=>{console.error(e);process.exitCode=1});

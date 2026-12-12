// V63gv chunk inspector: real WASM residency snapshot + canvas controls with a stub 2D context.
// Run from web/ (node ../tests/javascript/chunk_inspector_test.js) or with the web files beside it.
const fs=require('fs'),path=require('path'),assert=require('assert');
const dir=fs.existsSync(path.join(__dirname,'lab.js'))?__dirname:path.join(__dirname,'../../web');
const {createLab}=require(path.join(dir,'lab.js')),{createChunkInspector,CHUNK_INSPECTOR_STATES}=require(path.join(dir,'chunk_inspector.js'));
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
  // Hover reports a chunk.
  const c=ins.hover(0);assert(c);assert(details.textContent.includes('window cell'));
  ins.resetView();assert.equal(ins.view().panX,0);
  // WebGL path: a tiny mock verifies context creation, batched uploads and renderer selection.
  const calls={draw:0,upload:0};
  const gl={VERTEX_SHADER:1,FRAGMENT_SHADER:2,COMPILE_STATUS:3,LINK_STATUS:4,ARRAY_BUFFER:5,DYNAMIC_DRAW:6,FLOAT:7,BLEND:8,SRC_ALPHA:9,ONE_MINUS_SRC_ALPHA:10,COLOR_BUFFER_BIT:11,TRIANGLES:12,LINES:13,
    createShader:()=>({}),shaderSource(){},compileShader(){},getShaderParameter:()=>true,getShaderInfoLog:()=>'',createProgram:()=>({}),attachShader(){},linkProgram(){},getProgramParameter:()=>true,getProgramInfoLog:()=>'',createBuffer:()=>({}),getAttribLocation:(_,n)=>n==='a_pos'?0:1,viewport(){},clearColor(){},clear(){},enable(){},blendFunc(){},useProgram(){},bindBuffer(){},enableVertexAttribArray(){},vertexAttribPointer(){},bufferData(){calls.upload++},drawArrays(){calls.draw++}};
  const glCanvas={width:960,height:600,style:{},getContext:()=>gl};
  const renderer={value:'2d',disabled:false};
  const layered=createChunkInspector(lab,{canvas,glCanvas,details:{textContent:''},renderer},storage);
  assert(layered.rendererAvailable);renderer.value='webgl';renderer.onchange();layered.refresh(true);
  assert.equal(layered.renderer(),'webgl');assert(calls.upload>=1&&calls.draw>=1,'WebGL batches are uploaded and drawn');
  // A missing export (old engine.wasm) degrades to a message.
  createChunkInspector({},{canvas,details:{textContent:''}},null).refresh(true);
  console.log(`PASS: ${after.cols}x${after.subY}x${after.cols} window, ${after.poolUsed}/${after.poolSlots} slots, states ${JSON.stringify(counts)}; orbit, pan, hover, persistence`);
})().catch(e=>{console.error(e);process.exitCode=1});

/* Chunk inspector (V63gv): third-person 3D view of the streaming window, one box per subchunk,
 * coloured by its residency state. State comes from the engine: lab.chunkInspect() reads
 * labChunkInspect()/labChunkInspectCells() in engine/simulator.cpp. Draws with WebGL (instanced cubes,
 * V63gx) by default and falls back to Canvas 2D; the player, hover and text stay on a 2D overlay. No libraries.
 *
 * Controls: wheel zooms, left drag orbits (horizontal; vertical drag tilts), right drag,
 * middle drag or Shift + left drag pans, double click resets the view. On touch: one finger orbits, two fingers
 * pinch to zoom and drag together to pan (V63hb).
 *
 * Fills / Outlines buttons and a map.html-style cutaway (axis, keep lower / upper side or one slice, index slider)
 * thin out the view (V63ha).
 *
 * Blocks (V63he): draws the blocks inside loaded subchunks as voxels, like map.html's volumetric view. Only faces
 * next to air (or the cut) are kept. V63hf merges same-block faces into rectangles (greedy meshing) for WebGL,
 * draws only the slices of faces that can face the camera (back-face culling), and adds a Grid toggle for the
 * per-block lines. V63hh draws them in Canvas 2D too, as single faces in back-to-front voxel order (drawVoxels2D).
 *
 * Adding a state (V64): set a free bit (8..15) in chunkInspectCell() in engine/simulator.cpp,
 * then add a row to STATES (a fill colour) or MARKS (an outline drawn on top), placed by priority.
 */
(function(root){'use strict';
// A cell takes the FIRST row whose test matches. Cell bits: 0-1 residency (0 unloaded, 1 loading,
// 2 resident empty, 3 resident data), 2 dirty, 3 load failed, 4 column save victim, 5 nonempty data, 6 extended slab, 9 binary half, 10 inline slab.
const STATES=[
  {id:'failed',  label:'Load failed, retrying', color:'#ff5d5d', test:v=>(v&8)!==0,  fill:.50, edge:.95},
  {id:'loading', label:'Loading',               color:'#f2c94c', test:v=>(v&3)===1, fill:.50, edge:.95},
  {id:'inline', label:'Loaded, inline slab', color:'#65d7d6', test:(v,formats)=>formats&&(v&3)===3&&(v&1024)!==0, fill:.30, edge:.7, blocks:true},
  {id:'binary', label:'Loaded, binary', color:'#e7c86a', test:(v,formats)=>formats&&(v&3)===3&&(v&512)!==0, fill:.30, edge:.7, blocks:true},
  {id:'compact', label:'Loaded, compact',       color:'#5fbf6f', test:(v,formats)=>formats&&(v&3)===3&&(v&96)===32, fill:.28, edge:.6, blocks:true},
  {id:'extended',label:'Loaded, extended',      color:'#df88ae', test:(v,formats)=>formats&&(v&3)===3&&(v&96)===96, fill:.36, edge:.8, blocks:true},
  {id:'data',    label:'Loaded, has blocks',     color:'#5fbf6f', test:v=>(v&3)===3, fill:.28, edge:.6, blocks:true},
  {id:'empty',   label:'Loaded, known air',     color:'#56a8e8', test:v=>(v&3)===2, fill:.04, edge:.22},
  {id:'unloaded',label:'Unloaded (unknown)',    color:'#7a8694', test:()=>true,     fill:0,   edge:.4},
];
const MARKS=[
  {id:'dirty', label:'Unsaved edit',          color:'#ff9f43', test:v=>(v&4)!==0},
  {id:'victim',label:'Column save failed',    color:'#d17bff', test:v=>(v&16)!==0},
  {id:'rayfirst',label:'Rays met it first (V64b)', color:'#ffffff', test:v=>(v&256)!==0},
];
const STORAGE_KEY='minespclone:chunk-inspector:v1', CHUNK=8, INSET=.45, EYE=1.62;
// Stop just short of straight up/down so the cross product with world-up
// still defines camera right. The bounds are symmetric around the horizon.
const ORBIT_PITCH_LIMIT=1.5;
const clampOrbitPitch=p=>Math.max(-ORBIT_PITCH_LIMIT,Math.min(ORBIT_PITCH_LIMIT,p));

// Block colours by block id, the same table as map.html's volumetric view (web/map.js).
const BLOCK_COLORS=['#172b45','#43474e','#81868b','#976c45','#71a54d','#d7c38c','#438cc2','#966431','#4e8b43','#a2a2a2','#bd9564','#e85f0f','#eef7ff','#a3d8ee','#c4e6e8','#346e46'];   // V63hk: 14 glass, 15 cactus
// Voxel faces: normal and shade (top brightest, bottom darkest), as in web/volume_gl.js.
const VOX_DIRS=[{n:[0,1,0],shade:1},{n:[0,-1,0],shade:.55},{n:[1,0,0],shade:.78},{n:[-1,0,0],shade:.78},{n:[0,0,1],shade:.9},{n:[0,0,-1],shade:.9}];
const VOX_MAX_FACES=1500000, VOX_PULL_MS=500;
function hexRGBA(hex,a){return [parseInt(hex.slice(1,3),16)/255,parseInt(hex.slice(3,5),16)/255,parseInt(hex.slice(5,7),16)/255,a];}

/* WebGL renderer (V63gx). The GPU does the 3D work: one shared unit cube (fill triangles and
 * face outlines, each vertex carrying its face normal) is drawn instanced, once per state, at every
 * cell of that state; the vertex shader applies the same camera as the Canvas 2D path and drops the
 * faces that look away from the eye, so a box shows the same up-to-three faces as in 2D. No depth
 * test: states are drawn back to front (unloaded first), exactly like the 2D layering.
 * Needs WebGL 2, or WebGL 1 with ANGLE_instanced_arrays; otherwise it returns null and the
 * inspector stays on Canvas 2D. */
const GL_VS='attribute vec3 a_pos;attribute vec3 a_normal;attribute vec3 a_cell;'+
  'uniform mat4 u_viewProj;uniform vec3 u_eye;uniform float u_size;uniform float u_inset;uniform float u_cull;'+
  'void main(){vec3 w=a_cell+vec3(u_inset)+a_pos*u_size;'+
  'if(u_cull>0.5&&dot(a_normal,u_eye-w)<=0.0){gl_Position=vec4(2.0,2.0,2.0,1.0);return;}'+
  'gl_Position=u_viewProj*vec4(w,1.0);}';
const GL_FS='precision mediump float;uniform vec4 u_color;void main(){gl_FragColor=u_color;}';
// Blocks (V63he, merged faces V63hf): one instance per merged rectangle of same-block faces. The template is a
// unit quad for each of the 6 directions; a_size stretches it along the face's two in-plane axes (a_u, a_v pick
// them out) and the grid repeats once per block, so a merged face still shows its block lines when Grid is on.
const VOX_VS='attribute vec3 a_pos;attribute vec2 a_uv;attribute vec3 a_u;attribute vec3 a_v;attribute vec3 a_vox;attribute vec3 a_size;attribute vec3 a_col;uniform mat4 u_viewProj;'+
  'varying vec3 v_col;varying vec2 v_uv;void main(){v_col=a_col;v_uv=a_uv*vec2(dot(a_size,a_u),dot(a_size,a_v));gl_Position=u_viewProj*vec4(a_vox+a_pos*a_size,1.0);}';
const VOX_FS='#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n'+
  'uniform float u_grid;varying vec3 v_col;varying vec2 v_uv;void main(){vec2 f=fract(v_uv);'+
  'float e=min(min(f.x,1.0-f.x),min(f.y,1.0-f.y));gl_FragColor=vec4(v_col*(1.0-u_grid*.22*(1.0-smoothstep(.015,.07,e))),1.0);}';
const VOX_TPL_STRIDE=11, VOX_INST=9;
// 6 vertices (xyz, uv, u axis, v axis) per direction, in VOX_DIRS order, each face on the voxel's side facing n.
function voxTemplate(){
  const out=[];
  for(const d of VOX_DIRS){
    const a=d.n.findIndex(v=>v!==0),side=d.n[a]>0?1:0,u=(a+1)%3,v=(a+2)%3;
    const um=[0,0,0],vm=[0,0,0];um[u]=1;vm[v]=1;
    const corner=(i,j)=>{const p=[0,0,0];p[a]=side;p[u]=i;p[v]=j;return [...p,i,j,...um,...vm];};
    const q=[corner(0,0),corner(1,0),corner(1,1),corner(0,1)];
    for(const i of [0,1,2,0,2,3])out.push(...q[i]);
  }
  return new Float32Array(out);
}
// Which slices of one direction's faces can face the camera: a +n face on plane s+1 is seen only from eye > s+1,
// a −n face on plane s only from eye < s. Returns [from, to) in slices.
function voxSliceRange(sign,eye,dim){
  const c=(v)=>Math.max(0,Math.min(dim,v));
  return sign>0?[0,c(Math.ceil(eye-1))]:[c(Math.floor(eye)+1),dim];
}
// Unit cube faces (normal + 4 corners), then: 36 fill vertices, 48 outline vertices, 8 footprint vertices.
function glTemplate(){
  const out=[],faces=[];
  for(let a=0;a<3;a++)for(let side=0;side<2;side++){
    const u=(a+1)%3,v=(a+2)%3,n=[0,0,0];n[a]=side?1:-1;
    const corner=(i,j)=>{const p=[0,0,0];p[a]=side;p[u]=i;p[v]=j;return p;};
    faces.push({n,q:[corner(0,0),corner(1,0),corner(1,1),corner(0,1)]});
  }
  for(const f of faces)for(const i of [0,1,2,0,2,3])out.push(...f.q[i],...f.n);
  for(const f of faces)for(let i=0;i<4;i++)out.push(...f.q[i],...f.n,...f.q[(i+1)&3],...f.n);
  const sq=[[0,0,0],[1,0,0],[1,0,1],[0,0,1]];
  for(let i=0;i<4;i++)out.push(...sq[i],0,0,0,...sq[(i+1)&3],0,0,0);
  return {data:new Float32Array(out),tri:[0,36],lines:[36,48],foot:[84,8]};
}
// Column-major matrix matching camera().project: x = cx + f·(v·right)/z, y = cy − f·(v·up)/z.
function glViewProj(cam,w,h,far){
  const N=.2,F=Math.max(far,N*4),A=(F+N)/(F-N),B=-2*F*N/(F-N),e=cam.eye;
  const d=(a)=>-(a[0]*e[0]+a[1]*e[1]+a[2]*e[2]),sx=2*cam.f/w,sy=2*cam.f/h,R=cam.right,U=cam.up,W=cam.fwd;
  const rows=[[sx*R[0],sx*R[1],sx*R[2],sx*d(R)],[sy*U[0],sy*U[1],sy*U[2],sy*d(U)],
    [A*W[0],A*W[1],A*W[2],A*d(W)+B],[W[0],W[1],W[2],d(W)]];
  const m=new Float32Array(16);for(let c=0;c<4;c++)for(let r=0;r<4;r++)m[c*4+r]=rows[r][c];return m;
}
function createWebGLRenderer(canvas){
  if(!canvas||!canvas.getContext)return null;
  const opts={alpha:false,antialias:true,depth:true,preserveDrawingBuffer:false};
  let gl=null,inst=null;
  try{gl=canvas.getContext('webgl2',opts);}catch(e){gl=null;}
  if(gl&&gl.drawArraysInstanced)inst={divisor:(i,d)=>gl.vertexAttribDivisor(i,d),draw:(m,f,c,n)=>gl.drawArraysInstanced(m,f,c,n)};
  else{
    try{gl=canvas.getContext('webgl',opts)||canvas.getContext('experimental-webgl',opts);}catch(e){gl=null;}
    const ext=gl&&gl.getExtension&&gl.getExtension('ANGLE_instanced_arrays');
    if(ext)inst={divisor:(i,d)=>ext.vertexAttribDivisorANGLE(i,d),draw:(m,f,c,n)=>ext.drawArraysInstancedANGLE(m,f,c,n)};
  }
  if(!gl||!inst)return null;
  try{
    const compile=(type,src)=>{const sh=gl.createShader(type);gl.shaderSource(sh,src);gl.compileShader(sh);if(!gl.getShaderParameter(sh,gl.COMPILE_STATUS))throw new Error(gl.getShaderInfoLog(sh));return sh;};
    const program=gl.createProgram();gl.attachShader(program,compile(gl.VERTEX_SHADER,GL_VS));gl.attachShader(program,compile(gl.FRAGMENT_SHADER,GL_FS));
    gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(program));
    const T=glTemplate(),tpl=gl.createBuffer(),cells=gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER,tpl);gl.bufferData(gl.ARRAY_BUFFER,T.data,gl.STATIC_DRAW);
    const A={pos:gl.getAttribLocation(program,'a_pos'),normal:gl.getAttribLocation(program,'a_normal'),cell:gl.getAttribLocation(program,'a_cell')};
    const U={};for(const k of ['viewProj','eye','size','inset','cull','color'])U[k]=gl.getUniformLocation(program,'u_'+k);
    // Blocks program, built the first time blocks are drawn.
    let vox=null;
    function voxSetup(){
      const p=gl.createProgram();gl.attachShader(p,compile(gl.VERTEX_SHADER,VOX_VS));gl.attachShader(p,compile(gl.FRAGMENT_SHADER,VOX_FS));
      gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw new Error(gl.getProgramInfoLog(p));
      const t=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,t);gl.bufferData(gl.ARRAY_BUFFER,voxTemplate(),gl.STATIC_DRAW);
      const A={};for(const k of ['pos','uv','u','v','vox','size','col'])A[k]=gl.getAttribLocation(p,'a_'+k);
      vox={program:p,tpl:t,faces:gl.createBuffer(),version:-1,A,viewProj:gl.getUniformLocation(p,'u_viewProj'),grid:gl.getUniformLocation(p,'u_grid')};
    }
    // mesh: {version, data:Float32Array (x,y,z, sx,sy,sz, r,g,b per merged face, grouped by direction),
    //   dirs:[{off,count,axis,sign,slices:Int32Array}] with slices[s] = faces before slice s}.
    // Back faces are culled per slice range (voxSliceRange), so only faces that can face the eye are drawn.
    function drawVoxels(mesh,viewProj,eye,grid){
      if(!vox)voxSetup();
      gl.useProgram(vox.program);gl.uniformMatrix4fv(vox.viewProj,false,viewProj);gl.uniform1f(vox.grid,grid?1:0);
      gl.bindBuffer(gl.ARRAY_BUFFER,vox.faces);
      if(vox.version!==mesh.version){gl.bufferData(gl.ARRAY_BUFFER,mesh.data,gl.STATIC_DRAW);vox.version=mesh.version;}
      const A=vox.A,B=4*VOX_INST,T=4*VOX_TPL_STRIDE;
      for(const k of ['vox','size','col']){gl.enableVertexAttribArray(A[k]);inst.divisor(A[k],1);}
      gl.bindBuffer(gl.ARRAY_BUFFER,vox.tpl);
      [['pos',3,0],['uv',2,12],['u',3,20],['v',3,32]].forEach(([k,n,o])=>{gl.enableVertexAttribArray(A[k]);gl.vertexAttribPointer(A[k],n,gl.FLOAT,false,T,o);inst.divisor(A[k],0);});
      gl.bindBuffer(gl.ARRAY_BUFFER,vox.faces);
      let drawn=0;
      mesh.dirs.forEach((d,i)=>{if(!d.count)return;
        const r=voxSliceRange(d.sign,eye[d.axis],d.slices.length-1),first=d.slices[r[0]],n=r[1]>r[0]?d.slices[r[1]]-first:0;if(n<=0)return;
        const o=(d.off+first)*B;
        gl.vertexAttribPointer(A.vox,3,gl.FLOAT,false,B,o);gl.vertexAttribPointer(A.size,3,gl.FLOAT,false,B,o+12);gl.vertexAttribPointer(A.col,3,gl.FLOAT,false,B,o+24);
        inst.draw(gl.TRIANGLES,i*6,6,n);api.drawCalls++;drawn+=n;});
      for(const k of ['vox','size','col']){inst.divisor(A[k],0);gl.disableVertexAttribArray(A[k]);}
      for(const k of ['uv','u','v'])gl.disableVertexAttribArray(A[k]);
      return drawn;
    }
    const api={lost:false,voxDrawn:0,drawCalls:0,webgl2:typeof WebGL2RenderingContext!=='undefined'&&gl instanceof WebGL2RenderingContext,
    /* scene: {cam, far, groups:[{cells:Float32Array (xyz per box), kind:'tri'|'lines'|'foot', color:[r,g,b,a], size, inset, cull}]} */
    draw(scene){
      const w=canvas.width,h=canvas.height;
      gl.viewport(0,0,w,h);gl.clearColor(11/255,17/255,24/255,1);gl.depthMask(true);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
      if(!scene||!scene.groups.length)return;
      const vp=glViewProj(scene.cam,w,h,scene.far),blocks=scene.voxels&&scene.voxels.data.length>0;
      // Blocks first, opaque with depth; boxes and outlines then test against them without writing depth.
      api.voxDrawn=0;api.drawCalls=0;
      if(blocks){gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);gl.disable(gl.BLEND);api.voxDrawn=drawVoxels(scene.voxels,vp,scene.cam.eye,scene.grid!==false);}
      let total=0;for(const g of scene.groups)total+=g.cells.length;
      const all=new Float32Array(total);let off=0;for(const g of scene.groups){g.off=off;all.set(g.cells,off);off+=g.cells.length;}
      if(blocks)gl.depthMask(false);else gl.disable(gl.DEPTH_TEST);
      gl.disable(gl.CULL_FACE);gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);
      gl.useProgram(program);
      gl.uniformMatrix4fv(U.viewProj,false,vp);gl.uniform3f(U.eye,scene.cam.eye[0],scene.cam.eye[1],scene.cam.eye[2]);
      gl.bindBuffer(gl.ARRAY_BUFFER,tpl);
      gl.enableVertexAttribArray(A.pos);gl.vertexAttribPointer(A.pos,3,gl.FLOAT,false,24,0);inst.divisor(A.pos,0);
      gl.enableVertexAttribArray(A.normal);gl.vertexAttribPointer(A.normal,3,gl.FLOAT,false,24,12);inst.divisor(A.normal,0);
      gl.bindBuffer(gl.ARRAY_BUFFER,cells);gl.bufferData(gl.ARRAY_BUFFER,all,gl.DYNAMIC_DRAW);
      gl.enableVertexAttribArray(A.cell);inst.divisor(A.cell,1);
      for(const g of scene.groups){
        const n=g.cells.length/3;if(!n)continue;
        gl.vertexAttribPointer(A.cell,3,gl.FLOAT,false,12,g.off*4);
        gl.uniform1f(U.size,g.size);gl.uniform1f(U.inset,g.inset);gl.uniform1f(U.cull,g.cull===false?0:1);gl.uniform4f(U.color,g.color[0],g.color[1],g.color[2],g.color[3]);
        const r=T[g.kind];inst.draw(g.kind==='tri'?gl.TRIANGLES:gl.LINES,r[0],r[1],n);api.drawCalls++;
      }
      inst.divisor(A.cell,0);gl.depthMask(true);
    }};
    return api;
  }catch(e){if(root.console&&root.console.warn)root.console.warn('Chunk inspector: WebGL setup failed, using Canvas 2D.',e);return null;}
}

function createChunkInspector(lab,els,storage){
  const {canvas,glCanvas,legend,details,follow,renderer,fillsToggle,edgesToggle,blocksToggle,gridToggle,cutMode,cutAxis,cutIndex,cutLabel,features,zoom,zoomValue,resetFrameButton}=els;
  // V64i: the Chunk loading switch buttons (see syncFeatures).
  const featureButtons=features&&features.querySelectorAll?[...features.querySelectorAll('button[data-bit]')]:[];
  const featureMask=()=>lab.resFeatures?lab.resFeatures(-1):-1;
  const ctx=canvas.getContext('2d');
  let glState=null,glNote='';
  const view={yaw:0,pitch:.62,dist:0,panX:0,panZ:0,follow:false,renderer:'webgl',fills:true,edges:true,blocks:false,grid:true,cut:'none',cutAxis:'z',cutIndex:0,hidden:{}};
  let snap=null,lastPull=0,centers=[],hover=-1,drag=null,missing=false,counts={};
  // Blocks (V63he): voxel ids per data cell, the face mesh built from them, and when they were last read.
  let voxCells=null,voxMesh=null,voxKey='',voxPull=-1e9,voxVersion=0,voxNote='',vox2D=null;
  const hasVoxels=()=>!!lab.chunkVoxels;
  const wide=()=>snap&&snap.cols>63;
  // The dense Blocks mesh would need 127 MiB of voxel storage alone at 255.
  const canDrawBlocks=()=>hasVoxels()&&!wide();
  try{const saved=JSON.parse(storage&&storage.getItem(STORAGE_KEY)||'null');if(saved&&typeof saved==='object')for(const k of Object.keys(view))if(typeof saved[k]===typeof view[k])view[k]=saved[k];}catch(e){}
  view.pitch=clampOrbitPitch(view.pitch);
  // The old single Loaded filter applies to both types until changed separately.
  if(view.hidden.data)for(const id of ['inline','binary','compact','extended'])if(!(id in view.hidden))view.hidden[id]=true;
  if(view.renderer!=='2d')view.renderer='webgl';
  if(!['none','low','high','plane'].includes(view.cut))view.cut='none';
  if(!['x','y','z'].includes(view.cutAxis))view.cutAxis='z';
  if(follow)follow.checked=view.follow;
  // WebGL is the default; Canvas 2D is used when it is chosen, or when WebGL can't start or its context is lost.
  const useGL=()=>view.renderer==='webgl'&&!!glState&&!glState.lost;
  function startGL(){glState=createWebGLRenderer(glCanvas);glNote=glState?'':(glCanvas?'WebGL is not available in this browser':'');syncRenderer();}
  function syncRenderer(){
    const gl=useGL();
    if(glCanvas&&glCanvas.style)glCanvas.style.display=gl?'block':'none';
    if(canvas.style)canvas.style.background=gl?'transparent':'#0b1118';
    if(renderer){
      renderer.value=gl?'webgl':'2d';
      const opt=renderer.querySelector&&renderer.querySelector('option[value="webgl"]');
      const ok=!!glState&&!glState.lost;
      if(opt){opt.disabled=!ok;opt.textContent=ok?'WebGL':'WebGL (unavailable)';}
      renderer.title=glNote?glNote+'; drawing with Canvas 2D.':'';
    }
  }
  if(renderer)renderer.onchange=()=>{view.renderer=renderer.value==='2d'?'2d':'webgl';save();syncRenderer();draw();};
  if(glCanvas&&glCanvas.addEventListener){
    glCanvas.addEventListener('webglcontextlost',e=>{if(e&&e.preventDefault)e.preventDefault();if(glState)glState.lost=true;glNote='WebGL context lost';syncRenderer();draw();});
    glCanvas.addEventListener('webglcontextrestored',()=>{startGL();draw();});
  }
  const save=()=>{try{storage&&storage.setItem(STORAGE_KEY,JSON.stringify(view));}catch(e){}};

  const hasFormats=()=>!!(snap&&snap.ram);
  const stateOf=v=>{const formats=hasFormats();for(let i=0;i<STATES.length;i++)if(STATES[i].test(v,formats))return i;return STATES.length-1;};
  const hiddenFormatMask=()=>Number(!!view.hidden.data)+2*Number(!!view.hidden.compact)+4*Number(!!view.hidden.extended)+8*Number(!!view.hidden.binary)+16*Number(!!view.hidden.inline);
  // Cutaway (V63ha), as in map.html: keep the cells on one side of a plane across X, Y or Z, or only that plane.
  const cutMax=()=>snap&&snap.cols?(view.cutAxis==='y'?snap.subY:snap.cols)-1:0;
  // The cut as a chunk coordinate in the world (X and Z add the streaming offset), e.g. "Z 16".
  function cutWorld(){const k=Math.max(0,Math.min(cutMax(),view.cutIndex|0)),off=snap?(view.cutAxis==='x'?snap.offsetX>>3:view.cutAxis==='z'?snap.offsetZ>>3:0):0;return `${view.cutAxis.toUpperCase()} ${k+off}`;}
  function kept(cx,y,cz){
    if(view.cut==='none')return true;
    const i=view.cutAxis==='x'?cx:view.cutAxis==='y'?y:cz,k=Math.max(0,Math.min(cutMax(),view.cutIndex|0));
    return view.cut==='low'?i<=k:view.cut==='high'?i>=k:i===k;
  }
  // Blocks (V63he). pullVoxels() reads every data subchunk's 512 block ids from the engine (at most every
  // VOX_PULL_MS, or at once when asked) and hashes them; ensureVoxMesh() rebuilds the face list only when the
  // window, the blocks or the cut changed. A face is kept where the next voxel is air, outside the window,
  // in a subchunk that isn't loaded with data, or on the far side of the cut.
  function pullVoxels(force){
    if(!view.blocks||!canDrawBlocks()||!snap||!snap.cols)return;
    const t=root.performance?root.performance.now():Date.now(),base=`${snap.cols}x${snap.subY}@${snap.offsetX},${snap.offsetZ}`;
    if(!force&&voxCells&&voxCells.base===base&&t-voxPull<VOX_PULL_MS)return;
    voxPull=t;
    const n=snap.cols,sy=snap.subY,arr=new Array(n*n*sy).fill(null);let h=2166136261>>>0;
    for(let cz=0;cz<n;cz++)for(let cx=0;cx<n;cx++)for(let y=0;y<sy;y++){
      const i=(cz*n+cx)*sy+y,v=snap.cells[i];if((v&3)!==3)continue;
      const a=lab.chunkVoxels(cx,y,cz);if(!a)continue;arr[i]=a;
      h=Math.imul(h^i^(v&608),16777619);for(let k=0;k<512;k++)h=Math.imul(h^a[k],16777619);
    }
    voxCells={base,arr,hash:h>>>0};
  }
  function ensureVoxMesh(){
    if(!view.blocks||!voxCells){voxMesh=null;voxKey='';return;}
    const k=Math.max(0,Math.min(cutMax(),view.cutIndex|0));
    const key=`${voxCells.base}|${voxCells.hash}|${hiddenFormatMask()}|${view.cut==='none'?'none':view.cut+view.cutAxis+k}`;
    if(key===voxKey&&voxMesh)return;
    voxKey=key;voxMesh=buildVoxMesh();
  }
  // Greedy meshing (V63hf): per direction and slice, a mask of exposed faces (block id, 0 = none) is merged into
  // rectangles of the same block, widest first then as tall as the whole row still matches. Exposed means the
  // next voxel that way is air, outside the window, in a subchunk that isn't loaded with data, or cut away.
  function buildVoxMesh(){
    const n=snap.cols,sy=snap.subY,W=n*CHUNK,H=sy*CHUNK,dims=[W,H,W],strides=[1,W*W,W],vol=new Uint8Array(W*H*W);
    // yLo..yHi: the block layers that hold anything; the layers above and below are skipped.
    let yLo=H,yHi=-1;
    voxCells.arr.forEach((a,i)=>{
      if(!a||view.hidden[STATES[stateOf(snap.cells[i])].id])return;const y=i%sy,c=(i-y)/sy,cx=c%n,cz=(c-cx)/n;if(!kept(cx,y,cz))return;
      for(let ly=0;ly<8;ly++){let any=0;for(let lz=0;lz<8;lz++){const s=((y*8+ly)*W+cz*8+lz)*W+cx*8,t=(ly*8+lz)*8;for(let lx=0;lx<8;lx++)any|=vol[s+lx]=a[t+lx];}
        if(any){yLo=Math.min(yLo,y*8+ly);yHi=Math.max(yHi,y*8+ly);}}
    });
    const shades=BLOCK_COLORS.map(c=>{const r=hexRGBA(c,1);return VOX_DIRS.map(d=>[r[0]*d.shade,r[1]*d.shade,r[2]*d.shade]);});
    let exposed=0,faces=0,capped=false,buf=new Float32Array(VOX_INST*8192),len=0;const dirs=[];
    for(let d=0;d<6;d++){
      const nv=VOX_DIRS[d].n,a=nv.findIndex(v=>v!==0),sign=nv[a],o2=[0,1,2].filter(k=>k!==a).sort((p,q)=>strides[p]-strides[q]),u=o2[0],v=o2[1];
      const da=dims[a],du=dims[u],dv=dims[v],sa=strides[a],su=strides[u],sv=strides[v],mask=new Uint8Array(du*dv);
      const slices=new Int32Array(da+1),off=faces,jLo=v===1?yLo:0,jHi=v===1?yHi+1:dv;
      for(let sl=0;sl<da;sl++){
        slices[sl]=faces-off;if(capped||(a===1&&(sl<yLo||sl>yHi)))continue;
        // Mask axes: u is the one with the smaller stride in vol, so the inner loop walks memory in order.
        const nb=sl+sign>=0&&sl+sign<da?sign*sa:0;let any=false;
        for(let j=jLo,mi=jLo*du;j<jHi;j++){let q=sl*sa+j*sv;for(let i=0;i<du;i++,q+=su,mi++){
          const id=vol[q],m=id&&!(nb&&vol[q+nb])?id:0;mask[mi]=m;if(m){exposed++;any=true;}
        }}
        if(!any)continue;
        for(let j=jLo;j<jHi;j++)for(let i=0;i<du;){
          const m=mask[j*du+i];if(!m){i++;continue;}
          let w=1;while(i+w<du&&mask[j*du+i+w]===m)w++;
          let h=1;grow:while(j+h<jHi){for(let k=0;k<w;k++)if(mask[(j+h)*du+i+k]!==m)break grow;h++;}
          for(let jj=0;jj<h;jj++)mask.fill(0,(j+jj)*du+i,(j+jj)*du+i+w);
          if(faces>=VOX_MAX_FACES){capped=true;break;}
          if(len+VOX_INST>buf.length){const b=new Float32Array(buf.length*2);b.set(buf);buf=b;}
          const p=[0,0,0],sz=[1,1,1];p[a]=sl;p[u]=i;p[v]=j;sz[u]=w;sz[v]=h;const c3=shades[m&15][d];
          buf[len++]=p[0];buf[len++]=p[1];buf[len++]=p[2];buf[len++]=sz[0];buf[len++]=sz[1];buf[len++]=sz[2];
          buf[len++]=c3[0];buf[len++]=c3[1];buf[len++]=c3[2];faces++;i+=w;
        }
      }
      slices[da]=faces-off;
      dirs.push({off,count:faces-off,axis:a,sign,slices});
    }
    return {version:++voxVersion,data:buf.slice(0,len),dirs,faces,exposed,capped,vol,W,H,yLo,yHi,exp:null};
  }
  const sub=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]], dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
  const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
  const norm=a=>{const n=Math.hypot(a[0],a[1],a[2])||1;return [a[0]/n,a[1]/n,a[2]/n];};
  const rgba=(hex,a)=>`rgba(${parseInt(hex.slice(1,3),16)},${parseInt(hex.slice(3,5),16)},${parseInt(hex.slice(5,7),16)},${a})`;

  // Camera orbits a target at the player (plus pan). Basis matches the engine (right = forward × up),
  // so the inspector is not mirrored against the viewport.
  function camera(){
    const p=snap.player;
    if(!(view.dist>0))view.dist=defaultDistance();
    const target=[p.x+view.panX,p.y+EYE*.5,p.z+view.panZ];
    const yaw=view.yaw+(view.follow?p.yaw+Math.PI:0), cp=Math.cos(view.pitch);
    const eye=[target[0]+view.dist*cp*Math.cos(yaw),target[1]+view.dist*Math.sin(view.pitch),target[2]+view.dist*cp*Math.sin(yaw)];
    const fwd=norm(sub(target,eye)), right=norm(cross(fwd,[0,1,0])), up=cross(right,fwd);
    const w=canvas.width,h=canvas.height,f=Math.min(w,h)*1.1;
    return {eye,fwd,right,up,f,cx:w/2,cy:h/2,project(q){const v=sub(q,eye),z=dot(v,fwd);if(z<.2)return null;return [this.cx+this.f*dot(v,right)/z,this.cy-this.f*dot(v,up)/z,z];}};
  }
  // The up-to-three faces of an axis-aligned box that face the eye, as projected quads.
  function boxFaces(cam,lo,hi){
    const P=[];for(let i=0;i<8;i++){const q=cam.project([i&1?hi[0]:lo[0],i&2?hi[1]:lo[1],i&4?hi[2]:lo[2]]);if(!q)return null;P.push(q);}
    const faces=[],e=cam.eye;
    if(e[0]<lo[0])faces.push([0,2,6,4]);else if(e[0]>hi[0])faces.push([1,3,7,5]);
    if(e[1]<lo[1])faces.push([0,1,5,4]);else if(e[1]>hi[1])faces.push([2,3,7,6]);
    if(e[2]<lo[2])faces.push([0,1,3,2]);else if(e[2]>hi[2])faces.push([4,5,7,6]);
    return faces.map(f=>f.map(i=>P[i]));
  }
  // Blocks in Canvas 2D (V63hh). Merged rectangles can't be sorted back to front reliably (a big floor rectangle and
  // a small wall on it each lie partly nearer the eye), so 2D draws single block faces, as map.html does, but in
  // an order that is exact for a voxel grid: on every axis, the voxels farther from the eye come first. A voxel can
  // only hide one that lies, on each axis, on its far side, so that order always paints the hidden one first.
  // exp holds, per voxel, the exposed faces as bits in VOX_DIRS order; it is built once per mesh.
  const FACE_CORNERS=[[2,3,7,6],[0,1,5,4],[1,3,7,5],[0,2,6,4],[4,5,7,6],[0,1,3,2]];
  let shade2D=null;
  function voxExposure(m){
    const {W,H,vol}=m,exp=new Uint8Array(vol.length);
    for(let y=Math.max(0,m.yLo);y<=m.yHi;y++)for(let z=0;z<W;z++)for(let x=0,i=(y*W+z)*W;x<W;x++,i++){
      if(!vol[i])continue;
      exp[i]=(y+1>=H||!vol[i+W*W]?1:0)|(y<1||!vol[i-W*W]?2:0)|(x+1>=W||!vol[i+1]?4:0)|(x<1||!vol[i-1]?8:0)|(z+1>=W||!vol[i+W]?16:0)|(z<1||!vol[i-W]?32:0);
    }
    return exp;
  }
  function drawVoxels2D(cam,grid){
    const m=voxMesh,st={drawn:0,fills:0,faces:0,eye:[...cam.eye]};if(!m||!m.vol||m.yHi<m.yLo)return st;
    if(!m.exp)m.exp=voxExposure(m);
    if(!shade2D)shade2D=BLOCK_COLORS.map(c=>{const r=hexRGBA(c,1);return VOX_DIRS.map(d=>`rgb(${Math.round(r[0]*d.shade*255)},${Math.round(r[1]*d.shade*255)},${Math.round(r[2]*d.shade*255)})`);});
    const {W,vol,exp}=m,e=cam.eye,R=cam.right,U=cam.up,F=cam.fwd,f=cam.f,ox=cam.cx,oy=cam.cy,cw=canvas.width,ch=canvas.height,scale=(root.devicePixelRatio||1);
    const order=(lo,hi,ev)=>{const a=[];for(let i=lo;i<hi;i++)a.push(i);return a.sort((p,q)=>Math.abs(q+.5-ev)-Math.abs(p+.5-ev));};
    const xs=order(0,W,e[0]),ys=order(m.yLo,m.yHi+1,e[1]),zs=order(0,W,e[2]);
    // Eye-space offsets of the 8 corners of a unit voxel (corner bit 1 = +x, 2 = +y, 4 = +z).
    const K=[];for(let c=0;c<8;c++){const d=[c&1,(c>>1)&1,(c>>2)&1];K.push([dot(d,R),dot(d,U),dot(d,F)]);}
    const P=new Float64Array(16),E=new Float64Array(24),ok=new Int8Array(8),NEAR=.2;
    // A face that crosses the near plane is cut at it (in eye space), so blocks right by the camera still cover what is behind them.
    const clipNear=q=>{const out=[];for(let k=0;k<4;k++){const a=q[k],b=q[(k+1)&3],za=E[a*3+2],zb=E[b*3+2];
      if(za>=NEAR)out.push([ox+f*E[a*3]/za,oy-f*E[a*3+1]/za]);
      if((za>=NEAR)!==(zb>=NEAR)){const t=(NEAR-za)/(zb-za),X=E[a*3]+t*(E[b*3]-E[a*3]),Y=E[a*3+1]+t*(E[b*3+1]-E[a*3+1]);out.push([ox+f*X/NEAR,oy-f*Y/NEAR]);}}
      return out;};
    let path=null,color='';
    const flush=()=>{if(!path)return;ctx.fillStyle=color;ctx.fill(path);ctx.strokeStyle=color;ctx.lineWidth=.75*scale;ctx.stroke(path);st.fills++;path=null;};
    ctx.lineJoin='round';
    for(const y of ys)for(const z of zs){const row=(y*W+z)*W;for(const x of xs){
      const i=row+x,bits=exp[i];if(!bits)continue;
      // Faces that look at the eye: +n is seen from beyond the voxel's far side, −n from before its near side.
      const vis=bits&((e[1]>y+1?1:0)|(e[1]<y?2:0)|(e[0]>x+1?4:0)|(e[0]<x?8:0)|(e[2]>z+1?16:0)|(e[2]<z?32:0));
      if(!vis)continue;
      st.faces+=(vis&1)+(vis>>1&1)+(vis>>2&1)+(vis>>3&1)+(vis>>4&1)+(vis>>5&1);
      const vx=x-e[0],vy=y-e[1],vz=z-e[2],bx=vx*R[0]+vy*R[1]+vz*R[2],by=vx*U[0]+vy*U[1]+vz*U[2],bz=vx*F[0]+vy*F[1]+vz*F[2];
      for(let c=0;c<8;c++){const X=bx+K[c][0],Y=by+K[c][1],zz=bz+K[c][2];E[c*3]=X;E[c*3+1]=Y;E[c*3+2]=zz;ok[c]=zz>=NEAR?1:0;if(ok[c]){P[c*2]=ox+f*X/zz;P[c*2+1]=oy-f*Y/zz;}}
      const id=vol[i]&15;
      for(let d=0;d<6;d++){
        if(!(vis&(1<<d)))continue;const q=FACE_CORNERS[d];
        const nIn=ok[q[0]]+ok[q[1]]+ok[q[2]]+ok[q[3]];if(!nIn)continue;
        const pts=nIn===4?[[P[q[0]*2],P[q[0]*2+1]],[P[q[1]*2],P[q[1]*2+1]],[P[q[2]*2],P[q[2]*2+1]],[P[q[3]*2],P[q[3]*2+1]]]:clipNear(q);
        let x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;for(const [px,py] of pts){if(px<x0)x0=px;if(px>x1)x1=px;if(py<y0)y0=py;if(py>y1)y1=py;}
        if(x1<0||x0>cw||y1<0||y0>ch)continue;
        const col=shade2D[id][d];st.drawn++;
        if(grid){
          // Grid lines go on each face before the next one is painted, so nearer faces cover them.
          ctx.beginPath();ctx.moveTo(pts[0][0],pts[0][1]);for(let k=1;k<pts.length;k++)ctx.lineTo(pts[k][0],pts[k][1]);ctx.closePath();
          ctx.fillStyle=col;ctx.fill();ctx.strokeStyle=col;ctx.lineWidth=.75*scale;ctx.stroke();ctx.strokeStyle='rgba(0,0,0,.24)';ctx.stroke();st.fills++;
        }else{
          // Without the grid, runs of faces of one colour share one path: overlaps within it are the same colour.
          if(path&&col!==color)flush();
          if(!path){path=makePath();color=col;}
          path.moveTo(pts[0][0],pts[0][1]);for(let k=1;k<pts.length;k++)path.lineTo(pts[k][0],pts[k][1]);path.closePath();
        }
      }
    }}
    flush();
    return st;
  }
  const quad=(path,q)=>{path.moveTo(q[0][0],q[0][1]);for(let i=1;i<4;i++)path.lineTo(q[i][0],q[i][1]);path.closePath();};
  const makePath=()=>typeof Path2D!=='undefined'?new Path2D():{ops:0,moveTo(){this.ops++},lineTo(){},closePath(){}};

  function resize(){
    if(typeof canvas.getBoundingClientRect!=='function')return;
    const r=canvas.getBoundingClientRect(),dpr=(root.devicePixelRatio||1);
    const w=Math.max(160,Math.round(r.width*dpr)),h=Math.max(120,Math.round(r.height*dpr));
    if(r.width&&(canvas.width!==w||canvas.height!==h)){canvas.width=w;canvas.height=h;}
  }

  function draw(){
    resize();
    const gl=useGL();
    if(gl&&glCanvas&&(glCanvas.width!==canvas.width||glCanvas.height!==canvas.height)){glCanvas.width=canvas.width;glCanvas.height=canvas.height;}
    if(ctx.clearRect)ctx.clearRect(0,0,canvas.width,canvas.height);
    if(!gl){ctx.fillStyle='#0b1118';ctx.fillRect(0,0,canvas.width,canvas.height);}
    if(!snap||!snap.cols){
      syncZoom();
      if(gl)tryGL(null);
      ctx.fillStyle='#9aa8b6';ctx.font='14px system-ui';ctx.fillText(missing?'This engine.wasm has no chunk inspector export. Rebuild it with build-wasm.sh.':'No world loaded.',16,28);centers=[];return;
    }
    const cam=camera(),n=snap.cols,sy=snap.subY,cells=snap.cells,scale=(root.devicePixelRatio||1),wideWindow=wide();
    syncZoom();
    counts={};for(const s of STATES)counts[s.id]=0;for(const m of MARKS)counts[m.id]=0;
    centers=[];
    if(gl){
      // GPU path: only the box positions per state go to the GPU; projection and face culling run in the shader.
      const per=STATES.map(()=>[]),perMark=MARKS.map(()=>[]);
      for(let cz=0;cz<n;cz++)for(let cx=0;cx<n;cx++)for(let y=0;y<sy;y++){
        const v=cells[(cz*n+cx)*sy+y];
        if(wideWindow&&!v){counts.unloaded++;continue;} // Count ordinary unknown cells without drawing every outline.
        const s=stateOf(v);counts[STATES[s].id]++;
        MARKS.forEach((m,i)=>{if(m.test(v)){counts[m.id]++;if(!view.hidden[m.id]&&!view.hidden[STATES[s].id]&&kept(cx,y,cz))perMark[i].push(cx*CHUNK,y*CHUNK,cz*CHUNK);}});
        if(view.hidden[STATES[s].id]||!kept(cx,y,cz))continue;
        per[s].push(cx*CHUNK,y*CHUNK,cz*CHUNK);
        const c=cam.project([cx*CHUNK+4,y*CHUNK+4,cz*CHUNK+4]);if(c)centers.push({x:c[0],y:c[1],z:c[2],cx,sy:y,cz,v});
      }
      const blocks=view.blocks&&canDrawBlocks();
      if(blocks){if(!voxCells)pullVoxels(true);ensureVoxMesh();}
      const size=CHUNK-2*INSET,groups=[{kind:'foot',cells:new Float32Array([0,0,0]),color:hexRGBA('#2a3a4a',1),size:n*CHUNK,inset:0,cull:false}];
      for(let s=STATES.length-1;s>=0;s--){
        const st=STATES[s],at=new Float32Array(per[s]);if(!at.length)continue;
        // With Blocks on, the blocks themselves show the loaded-with-blocks cells, so their box fill is left out.
        if(st.fill&&view.fills&&!(blocks&&st.blocks))groups.push({kind:'tri',cells:at,color:hexRGBA(st.color,st.fill),size,inset:INSET});
        if(view.edges||!st.fill)groups.push({kind:'lines',cells:at,color:hexRGBA(st.color,view.edges?st.edge:st.edge*.5),size,inset:INSET});
      }
      // Marks: two outlines, as GL lines are one pixel wide where Canvas 2D draws them two pixels wide.
      MARKS.forEach((m,i)=>{const at=new Float32Array(perMark[i]);if(!at.length)return;for(const k of [INSET,INSET*.6])groups.push({kind:'lines',cells:at,color:hexRGBA(m.color,1),size:CHUNK-2*k,inset:k});});
      if(!tryGL({cam,far:view.dist*2+n*CHUNK*3,groups,voxels:blocks?voxMesh:null,grid:view.grid}))return draw();
    }else{
      const blocks=view.blocks&&canDrawBlocks();
      if(blocks){if(!voxCells)pullVoxels(true);ensureVoxMesh();vox2D=drawVoxels2D(cam,view.grid!==false);}else vox2D=null;
      const fills=STATES.map(makePath),edges=STATES.map(makePath),marks=MARKS.map(makePath);
      // Window footprint on the ground plane.
      const foot=[[0,0,0],[n*CHUNK,0,0],[n*CHUNK,0,n*CHUNK],[0,0,n*CHUNK]].map(q=>cam.project(q));
      if(foot.every(Boolean)){ctx.strokeStyle='#2a3a4a';ctx.lineWidth=scale;ctx.beginPath();foot.forEach((q,i)=>i?ctx.lineTo(q[0],q[1]):ctx.moveTo(q[0],q[1]));ctx.closePath();ctx.stroke();}
      for(let cz=0;cz<n;cz++)for(let cx=0;cx<n;cx++)for(let y=0;y<sy;y++){
        const v=cells[(cz*n+cx)*sy+y];
        if(wideWindow&&!v){counts.unloaded++;continue;} // Count ordinary unknown cells without drawing every outline.
        const s=stateOf(v);counts[STATES[s].id]++;
        MARKS.forEach(m=>{if(m.test(v))counts[m.id]++;});
        if(view.hidden[STATES[s].id]||!kept(cx,y,cz))continue;
        const lo=[cx*CHUNK+INSET,y*CHUNK+INSET,cz*CHUNK+INSET],hi=[cx*CHUNK+CHUNK-INSET,y*CHUNK+CHUNK-INSET,cz*CHUNK+CHUNK-INSET];
        const faces=boxFaces(cam,lo,hi);if(!faces)continue;
        for(const q of faces){if(STATES[s].fill)quad(fills[s],q);quad(edges[s],q);}
        MARKS.forEach((m,i)=>{if(m.test(v)&&!view.hidden[m.id])for(const q of faces)quad(marks[i],q);});
        const c=cam.project([cx*CHUNK+4,y*CHUNK+4,cz*CHUNK+4]);if(c)centers.push({x:c[0],y:c[1],z:c[2],cx,sy:y,cz,v});
      }
      // Back to front by state: unloaded first so loaded chunks read on top.
      for(let s=STATES.length-1;s>=0;s--){const st=STATES[s];if(st.fill&&view.fills&&!(blocks&&st.blocks)){ctx.fillStyle=rgba(st.color,st.fill);ctx.fill(fills[s]);}if(view.edges||!st.fill){ctx.strokeStyle=rgba(st.color,view.edges?st.edge:st.edge*.5);ctx.lineWidth=scale;ctx.stroke(edges[s]);}}
      MARKS.forEach((m,i)=>{ctx.strokeStyle=m.color;ctx.lineWidth=2*scale;ctx.stroke(marks[i]);});
    }
    drawPlayer(cam,scale);
    if(hover>=0&&centers[hover]){const c=centers[hover],faces=boxFaces(cam,[c.cx*CHUNK,c.sy*CHUNK,c.cz*CHUNK],[c.cx*CHUNK+CHUNK,c.sy*CHUNK+CHUNK,c.cz*CHUNK+CHUNK]);if(faces){ctx.strokeStyle='#ffffff';ctx.lineWidth=2*scale;ctx.beginPath();for(const q of faces)quad(ctx,q);ctx.stroke();}}
    updateLegend();updateDetails();syncControls();
  }

  function drawPlayer(cam,scale){
    const p=snap.player,cp=Math.cos(p.pitch),eye=[p.x,p.y+EYE,p.z];
    // Current chunk outline.
    const pc=[Math.floor(p.x/CHUNK),Math.floor((p.y+1)/CHUNK),Math.floor(p.z/CHUNK)];
    const faces=boxFaces(cam,pc.map(v=>v*CHUNK),pc.map(v=>v*CHUNK+CHUNK));
    if(faces){ctx.strokeStyle='rgba(255,255,255,.55)';ctx.setLineDash&&ctx.setLineDash([4*scale,3*scale]);ctx.lineWidth=scale;ctx.beginPath();for(const q of faces)quad(ctx,q);ctx.stroke();ctx.setLineDash&&ctx.setLineDash([]);}
    // View direction and horizontal field-of-view wedge, 12 blocks long.
    const dirAt=a=>[Math.cos(p.yaw+a)*cp,Math.sin(p.pitch),Math.sin(p.yaw+a)*cp];
    const tip=d=>[eye[0]+d[0]*12,eye[1]+d[1]*12,eye[2]+d[2]*12];
    const e=cam.project(eye),wing=[dirAt(-.6),dirAt(.6)].map(d=>cam.project(tip(d))),ahead=cam.project(tip(dirAt(0)));
    if(e&&wing.every(Boolean)){ctx.fillStyle='rgba(255,224,138,.16)';ctx.beginPath();ctx.moveTo(e[0],e[1]);ctx.lineTo(wing[0][0],wing[0][1]);ctx.lineTo(wing[1][0],wing[1][1]);ctx.closePath();ctx.fill();}
    if(e&&ahead){ctx.strokeStyle='#ffe08a';ctx.lineWidth=2*scale;ctx.beginPath();ctx.moveTo(e[0],e[1]);ctx.lineTo(ahead[0],ahead[1]);ctx.stroke();}
    // Body: the real 0.6 × 1.8 × 0.6 box, plus a ring so it stays visible when zoomed out.
    const body=boxFaces(cam,[p.x-.3,p.y,p.z-.3],[p.x+.3,p.y+1.8,p.z+.3]);
    if(body){ctx.fillStyle='#ffd36a';ctx.beginPath();for(const q of body)quad(ctx,q);ctx.fill();}
    const mid=cam.project([p.x,p.y+.9,p.z]);
    if(mid){ctx.strokeStyle='#ffd36a';ctx.lineWidth=1.5*scale;ctx.beginPath();ctx.arc(mid[0],mid[1],7*scale,0,Math.PI*2);ctx.stroke();}
  }

  function updateLegend(){
    if(!legend)return;
    if(!legend.dataset||legend.dataset.built!=='1'){
      legend.innerHTML='';
      for(const row of [...STATES,...MARKS]){
        const b=root.document.createElement('button');b.type='button';b.dataset.state=row.id;b.className='chunk-key'+(MARKS.includes(row)?' mark':'');
        b.innerHTML=`<span class="chunk-swatch" style="${MARKS.includes(row)?'border-color':'background'}:${row.color}"></span><span class="chunk-key-label"></span><span class="chunk-key-count">0</span>`;
        b.querySelector('.chunk-key-label').textContent=row.label;
        b.onclick=()=>{view.hidden[row.id]=!view.hidden[row.id];save();draw();};
        legend.appendChild(b);
      }
      if(legend.dataset)legend.dataset.built='1';
    }
    for(const b of legend.querySelectorAll('button')){const id=b.dataset.state;b.hidden=id==='data'?hasFormats()&&counts.data===0:(id==='inline'||id==='binary'||id==='compact'||id==='extended')&&!hasFormats();b.setAttribute('aria-pressed',String(!view.hidden[id]));b.title=(view.hidden[id]?'Show ':'Hide ')+b.querySelector('.chunk-key-label').textContent.toLowerCase();b.querySelector('.chunk-key-count').textContent=counts[id]??0;}
  }

  function describe(v){const s=STATES[stateOf(v)].label,m=MARKS.filter(k=>k.test(v)).map(k=>k.label.toLowerCase());return s+(m.length?' · '+m.join(', '):'');}
  function blocksText(){
    if(wide())return ' · unmarked unloaded cells not drawn · Blocks view available through 63 chunks/side';
    if(!view.blocks)return '';
    if(!hasVoxels())return ' · blocks: this engine.wasm has no block export';
    const f=v=>v.toLocaleString('en-US');
    if(!useGL()){
      // Canvas 2D draws single faces (see drawVoxels2D), so its counters are faces, not rectangles.
      const r=vox2D||{faces:0,drawn:0,fills:0};
      return voxMesh?` · blocks: ${f(voxMesh.exposed)} faces · ${f(voxMesh.exposed-r.faces)} culled · ${f(r.faces-r.drawn)} off screen · ${f(r.drawn)} faces drawn · ${f(r.fills)} fills`+(voxMesh.capped?` (stopped at ${f(VOX_MAX_FACES)}; use Cut)`:''):'';
    }
    // Pipeline counters, live per frame: block faces → merged rectangles → rectangles drawn after back-face culling,
    // and the frame's draw calls (blocks, boxes and outlines together).
    const drawn=glState&&glState.voxDrawn||0,calls=glState&&glState.drawCalls||0;
    return voxMesh?` · blocks: ${f(voxMesh.exposed)} faces · ${f(voxMesh.faces)} rects merged · ${f(voxMesh.faces-drawn)} culled · ${f(drawn)} rects drawn · ${f(calls)} draw calls`+(voxMesh.capped?` (stopped at ${f(VOX_MAX_FACES)}; use Cut)`:''):'';
  }
  const ramBytes=n=>n.toLocaleString('en-US')+' B';
  function describeRam(r){
    if(!r)return '';
    const count=n=>n.toLocaleString('en-US');
    return `
RAM · ${ramBytes(r.allocated)} allocated / ${ramBytes(r.linearBytes)} total WASM memory`
      + `
Pool: ${ramBytes(r.poolOccupied)} occupied / ${ramBytes(r.poolAllocated)} allocated`
      + (r.unitCapacity ? ` · ${r.unitUsed}/${r.unitCapacity} units · ${r.freePairs} free pairs` : '')
      + ` · ${count(r.inlineCount || 0)} inline × 0 B · ${count(r.binary || 0)} binary × ${ramBytes(r.binaryBytes || 120)} · ${count(r.compact)} compact × ${ramBytes(r.compactBytes)} · ${count(r.extended)} extended × ${ramBytes(r.extendedBytes)}`
      + `
Window metadata: ${ramBytes(r.windowMetadata)} · Other allocations: ${ramBytes(r.otherAllocations)} · WASM static, stack & reserve: ${ramBytes(r.staticStackReserved)}`;
  }
  function updateDetails(){
    if(!details)return;
    const s=snap,p=s.player,gx=Math.floor(p.x/CHUNK)+(s.offsetX>>3),gz=Math.floor(p.z/CHUNK)+(s.offsetZ>>3);
    let text=`${s.cols}×${s.subY}×${s.cols} window · ${s.poolUsed}/${s.poolSlots} pool slots${s.poolSplit?` (${s.poolSplit} split into halves)`:''} · player chunk (${gx}, ${Math.floor((p.y+1)/CHUNK)}, ${gz})`+(s.frozen?' · streamer frozen':'')+(s.failed?` · ${s.failed} failed`:'')+(useGL()?' · WebGL':' · Canvas 2D'+(glNote?` (${glNote})`:''))+(view.cut==='none'?'':` · cut: ${view.cut==='plane'?'only':view.cut==='low'?'up to':'from'} ${cutWorld()}`)+blocksText();
    text+=describeRam(s.ram);
    if(s.ram)details.title='The total is WASM linear memory, not browser process RAM. It includes the pool, window metadata, live renderer allocations, static buffers, stack and reserved space. JavaScript, WebGL and browser overhead are separate.';
    const c=centers[hover];
    if(c){
      text+=`\nChunk (${c.cx+(s.offsetX>>3)}, ${c.sy}, ${c.cz+(s.offsetZ>>3)}), window cell (${c.cx}, ${c.sy}, ${c.cz}): ${describe(c.v)}`;
      if(s.ram&&(c.v&3)===3&&(c.v&32))text+=` · ${ramBytes((c.v&1024)?0:(c.v&512)?s.ram.binaryBytes:(c.v&64)?s.ram.extendedBytes:s.ram.compactBytes)} of pool`;
    }
    else text+='\nHover a chunk for its state. Wheel or pinch zooms, drag orbits, right drag, Shift + drag or two fingers pan, double click resets.';
    details.textContent=text;
  }

  function pick(x,y){let best=-1,bd=18*(root.devicePixelRatio||1);centers.forEach((c,i)=>{const d=Math.hypot(c.x-x,c.y-y);if(d<bd-1e-6||(best>=0&&Math.abs(d-bd)<1e-6&&c.z<centers[best].z)){bd=d;best=i;}});return best;}
  function local(e){const r=canvas.getBoundingClientRect();return [(e.clientX-r.left)*canvas.width/(r.width||canvas.width),(e.clientY-r.top)*canvas.height/(r.height||canvas.height)];}

  // Pointers: one pointer orbits (or pans with right / middle button or Shift); two touching pointers pinch to
  // zoom and drag together to pan (V63hb). Lifting one finger after a pinch continues from where it is, no jump.
  const pointers=new Map();let pinch=null;
  function panBy(dx,dy){
    // Pan along the ground, in screen directions, at a speed that keeps the target under the cursor.
    const cam=camera(),k=view.dist/(cam.f/(root.devicePixelRatio||1));
    const r=norm([cam.right[0],0,cam.right[2]]),fw=norm([cam.fwd[0],0,cam.fwd[2]]);
    view.panX-=(r[0]*dx-fw[0]*dy)*k;view.panZ-=(r[2]*dx-fw[2]*dy)*k;
  }
  const defaultDistance=()=>snap&&snap.cols?snap.cols*CHUNK*.7:40;
  const farDistance=()=>snap.cols*CHUNK*4;
  function zoomTo(d){view.dist=Math.max(4,Math.min(farDistance(),d));}
  // Slider units are zoom doublings; its label is relative to the default framing.
  function syncZoom(){
    const ready=!!(snap&&snap.cols);
    if(resetFrameButton)resetFrameButton.disabled=!ready;
    if(!zoom)return;
    zoom.disabled=!ready;
    if(!ready){if(zoomValue)zoomValue.textContent='1×';return;}
    const base=defaultDistance(),ratio=base/view.dist,stops=Math.log2(ratio);
    zoom.min=(Math.log2(base/farDistance())).toFixed(2);
    zoom.max=(Math.log2(base/4)).toFixed(2);
    zoom.value=stops.toFixed(2);
    const label=Number(ratio.toFixed(2))+'×';
    if(zoomValue)zoomValue.textContent=label;
    if(zoom.setAttribute)zoom.setAttribute('aria-valuetext',label);
  }
  if(zoom)zoom.oninput=()=>{
    if(!snap||!snap.cols||!Number.isFinite(+zoom.value))return;
    zoomTo(defaultDistance()/Math.pow(2,+zoom.value));draw();
  };
  if(zoom)zoom.onchange=save;
  if(resetFrameButton)resetFrameButton.onclick=()=>resetFrame();
  function pinchState(){const [a,b]=[...pointers.values()];return {d:Math.max(1,Math.hypot(a.x-b.x,a.y-b.y)),mx:(a.x+b.x)/2,my:(a.y+b.y)/2};}
  function startPinch(){const p=pinchState();pinch={d0:p.d,dist0:view.dist||defaultDistance(),mx:p.mx,my:p.my};drag=null;}
  canvas.onpointerdown=e=>{
    const id=e.pointerId===undefined?0:e.pointerId;
    pointers.set(id,{x:e.clientX,y:e.clientY});
    if(canvas.setPointerCapture&&e.pointerId!==undefined)try{canvas.setPointerCapture(e.pointerId);}catch(err){}
    if(e.preventDefault)e.preventDefault();
    if(pointers.size>=2){if(snap&&snap.cols)startPinch();return;}
    const pan=e.button===1||e.button===2||e.shiftKey;drag={x:e.clientX,y:e.clientY,pan};
  };
  canvas.onpointermove=e=>{
    const id=e.pointerId===undefined?0:e.pointerId;
    if(pointers.has(id))pointers.set(id,{x:e.clientX,y:e.clientY});
    if(pinch&&pointers.size>=2&&snap&&snap.cols){
      const p=pinchState();
      zoomTo(pinch.dist0*pinch.d0/p.d);
      panBy(p.mx-pinch.mx,p.my-pinch.my);pinch.mx=p.mx;pinch.my=p.my;
      draw();return;
    }
    if(drag&&snap&&snap.cols){
      const dx=e.clientX-drag.x,dy=e.clientY-drag.y;drag.x=e.clientX;drag.y=e.clientY;
      if(drag.pan)panBy(dx,dy);
      else{view.yaw+=dx*.008;view.pitch=clampOrbitPitch(view.pitch+dy*.006);}
      draw();return;
    }
    if(!snap)return;const [x,y]=local(e),h=pick(x,y);if(h!==hover){hover=h;draw();}
  };
  canvas.onpointerup=canvas.onpointercancel=e=>{
    const id=e&&e.pointerId!==undefined?e.pointerId:0;
    pointers.delete(id);
    if(pinch&&pointers.size<2){
      pinch=null;
      // One finger left: carry on orbiting from where it is now.
      const rest=[...pointers.values()][0];drag=rest?{x:rest.x,y:rest.y,pan:false}:null;
      save();return;
    }
    if(pointers.size===0&&drag){drag=null;save();}
  };
  canvas.onpointerleave=()=>{if(!drag&&hover>=0){hover=-1;draw();}};
  canvas.oncontextmenu=e=>{if(e.preventDefault)e.preventDefault();};
  canvas.ondblclick=()=>resetView();
  const wheel=e=>{if(e.preventDefault)e.preventDefault();if(!snap||!snap.cols)return;zoomTo((view.dist||defaultDistance())*Math.exp((e.deltaY||0)*.0012));save();draw();};
  if(canvas.addEventListener)canvas.addEventListener('wheel',wheel,{passive:false});else canvas.onwheel=wheel;
  // Fills / Outlines toggle buttons. With both off a state with no fill (unloaded) still shows faint outlines.
  function syncControls(){
    if(fillsToggle&&fillsToggle.setAttribute)fillsToggle.setAttribute('aria-pressed',String(view.fills));
    if(edgesToggle&&edgesToggle.setAttribute)edgesToggle.setAttribute('aria-pressed',String(view.edges));
    if(blocksToggle&&blocksToggle.setAttribute){blocksToggle.setAttribute('aria-pressed',String(view.blocks&&canDrawBlocks()));blocksToggle.disabled=!canDrawBlocks();
      blocksToggle.title=wide()?'Blocks view is available through 63 chunks/side':!hasVoxels()?'This engine.wasm has no block export; rebuild it with build-wasm.sh':'Draw the blocks inside loaded chunks';}
    if(gridToggle&&gridToggle.setAttribute){gridToggle.setAttribute('aria-pressed',String(view.grid));gridToggle.disabled=!view.blocks||!canDrawBlocks();}
    if(cutMode)cutMode.value=view.cut;
    if(cutAxis)cutAxis.value=view.cutAxis;
    const max=cutMax();view.cutIndex=Math.max(0,Math.min(max,view.cutIndex|0));
    if(cutIndex){cutIndex.min='0';cutIndex.max=String(max);cutIndex.value=String(view.cutIndex);}
    if(cutLabel)cutLabel.textContent=snap&&snap.cols?cutWorld()+(view.cut==='none'?' (off)':''):'';
    syncFeatures();
  }
  // V64i: Chunk loading switches. Buttons with data-bit inside els.features flip one bit of lab.resFeatures (bit 0
  // Unknown fog, 1 View order, 2..9 the engine's RES_F_* parts, 10 binary pool, 11 inline slabs). The engine owns the state, so it is read back each draw.
  function syncFeatures(){
    if(!featureButtons.length)return;
    const m=featureMask();
    for(const b of featureButtons){
      b.disabled=m<0;b.setAttribute('aria-pressed',String(m>=0&&((m>>(+b.dataset.bit))&1)===1));
      if(m<0)b.title='This engine.wasm has no chunk loading switches; rebuild it with build-wasm.sh';
    }
  }
  for(const b of featureButtons)b.onclick=()=>{const m=featureMask();if(m<0)return;lab.resFeatures(m^(1<<(+b.dataset.bit)));syncFeatures();draw();};
  if(fillsToggle)fillsToggle.onclick=()=>{view.fills=!view.fills;save();syncControls();draw();};
  if(edgesToggle)edgesToggle.onclick=()=>{view.edges=!view.edges;save();syncControls();draw();};
  if(blocksToggle)blocksToggle.onclick=()=>{
    if(!canDrawBlocks())return;
    view.blocks=!view.blocks;save();
    if(view.blocks)pullVoxels(true);else{voxCells=voxMesh=null;voxKey='';}
    syncControls();draw();
  };
  if(gridToggle)gridToggle.onclick=()=>{view.grid=!view.grid;save();syncControls();draw();};
  if(cutMode)cutMode.onchange=()=>{view.cut=cutMode.value;save();syncControls();draw();};
  if(cutAxis)cutAxis.onchange=()=>{
    // Keep the cut near the player's cell on the new axis.
    view.cutAxis=cutAxis.value;
    if(snap&&snap.cols){const p=snap.player;view.cutIndex=view.cutAxis==='x'?Math.floor(p.x/CHUNK):view.cutAxis==='y'?Math.floor((p.y+1)/CHUNK):Math.floor(p.z/CHUNK);}
    save();syncControls();draw();
  };
  if(cutIndex)cutIndex.oninput=()=>{view.cutIndex=+cutIndex.value|0;if(view.cut==='none')view.cut='low';save();syncControls();draw();};
  if(follow)follow.onchange=()=>{
    // Keep the camera where it is while switching between a free orbit and one that turns with the player.
    const py=snap?snap.player.yaw+Math.PI:0;view.yaw+=follow.checked?-py:py;view.follow=follow.checked;save();draw();
  };

  // A GL error drops back to Canvas 2D for this page; returns false so the caller redraws in 2D.
  function tryGL(scene){
    try{glState.draw(scene);return true;}
    catch(e){if(root.console&&root.console.warn)root.console.warn('Chunk inspector: WebGL draw failed, using Canvas 2D.',e);glState=null;glNote='WebGL failed';syncRenderer();return false;}
  }
  startGL();

  function resetFrame(){
    if(!snap||!snap.cols)return;
    view.dist=defaultDistance();view.panX=view.panZ=0;hover=-1;save();draw();
  }
  // Scene view (V64ez): setView restores a view captured with view(); unknown or ill-typed fields are ignored.
  function setView(v){
    if(!v||typeof v!=='object')return false;
    const num=(x,a,b)=>typeof x==='number'&&Number.isFinite(x)&&x>=a&&x<=b;
    if(v.yaw===null)view.yaw=NaN;else if(num(v.yaw,-1e6,1e6))view.yaw=v.yaw;
    if(num(v.pitch,-4,4))view.pitch=clampOrbitPitch(v.pitch);
    if(num(v.dist,0,1e6))view.dist=v.dist;
    if(num(v.panX,-1e6,1e6))view.panX=v.panX;
    if(num(v.panZ,-1e6,1e6))view.panZ=v.panZ;
    for(const k of ['follow','fills','edges','blocks','grid'])if(typeof v[k]==='boolean')view[k]=v[k];
    if(v.renderer==='2d'||v.renderer==='webgl')view.renderer=v.renderer;
    if(['none','low','high','plane'].includes(v.cut))view.cut=v.cut;
    if(['x','y','z'].includes(v.cutAxis))view.cutAxis=v.cutAxis;
    if(Number.isInteger(v.cutIndex)&&v.cutIndex>=0&&v.cutIndex<=100000)view.cutIndex=v.cutIndex;
    if(v.hidden&&typeof v.hidden==='object')for(const k of Object.keys(view.hidden))delete view.hidden[k],0;
    if(v.hidden&&typeof v.hidden==='object')for(const k of Object.keys(v.hidden))if(typeof v.hidden[k]==='boolean'&&/^\w{1,24}$/.test(k))view.hidden[k]=v.hidden[k];
    if(follow)follow.checked=view.follow;
    if(renderer)renderer.value=view.renderer;
    if(!view.blocks||!canDrawBlocks()){voxCells=voxMesh=null;voxKey='';}
    save();syncRenderer();if(snap&&view.blocks)pullVoxels(true);syncControls();draw();return true;
  }
  function resetView(){
    view.yaw=snap&&!view.follow?snap.player.yaw+Math.PI:0;view.pitch=.62;
    resetFrame();
  }
  if(!(view.dist>0)&&!view.follow){view.yaw=NaN;} // first use: start behind the player
  return {
    refresh(force){
      const t=root.performance?root.performance.now():Date.now();
      if(!force&&t-lastPull<90)return;lastPull=t;
      const wasWide=wide();
      const s=lab.chunkInspect?lab.chunkInspect():null;missing=!s;snap=s;
      if(wasWide!==wide()) { voxCells=voxMesh=null; voxKey=''; syncControls(); }
      if(s&&Number.isNaN(view.yaw))view.yaw=s.player.yaw+Math.PI;
      if(s&&view.blocks)pullVoxels(!!force);
      syncFeatures();draw();
    },
    redraw:draw, resetView, setView, features:featureMask, get rendererAvailable(){return !!glState&&!glState.lost;}, renderer:()=>useGL()?'webgl':'2d',
    snapshot:()=>snap, view:()=>({...view,hidden:{...view.hidden}}), counts:()=>({...counts}),
    hover:i=>{hover=i;draw();return centers[i]||null;},
    blocks:()=>voxMesh?{faces:voxMesh.faces,exposed:voxMesh.exposed,capped:voxMesh.capped,dirs:voxMesh.dirs.map(d=>d.count),version:voxMesh.version,
      drawn:useGL()?glState.voxDrawn||0:vox2D?vox2D.drawn:0,drawCalls:useGL()?glState.drawCalls||0:vox2D?vox2D.fills:0,faces2D:useGL()?null:vox2D&&{...vox2D},quads:voxMesh.data,slices:voxMesh.dirs.map(d=>({axis:d.axis,sign:d.sign,slices:d.slices}))}:null,
  };
}
const api={createChunkInspector,CHUNK_INSPECTOR_STATES:STATES,CHUNK_INSPECTOR_MARKS:MARKS,chunkInspectorSliceRange:voxSliceRange};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else Object.assign(root,api);
})(typeof window!=='undefined'?window:globalThis);

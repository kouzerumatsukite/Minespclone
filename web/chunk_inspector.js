/* Chunk inspector (V63gv): third-person 3D view of the streaming window, one box per subchunk,
 * coloured by its residency state. State comes from the engine: lab.chunkInspect() reads
 * labChunkInspect()/labChunkInspectCells() in engine/simulator.cpp. Canvas 2D only, no libraries.
 *
 * Controls: wheel zooms, left drag orbits (horizontal; vertical drag tilts), right drag,
 * middle drag or Shift + left drag pans, double click resets the view.
 *
 * Adding a state (V64): set a free bit (8..15) in chunkInspectCell() in engine/simulator.cpp,
 * then add a row to STATES (a fill colour) or MARKS (an outline drawn on top), placed by priority.
 */
(function(root){'use strict';
// A cell takes the FIRST row whose test matches. Cell bits: 0-1 residency (0 unloaded, 1 loading,
// 2 resident empty, 3 resident data), 2 dirty, 3 load failed, 4 column save victim, 5 slab allocated.
const STATES=[
  {id:'failed',  label:'Load failed, retrying', color:'#ff5d5d', test:v=>(v&8)!==0,  fill:.50, edge:.95},
  {id:'loading', label:'Loading',               color:'#f2c94c', test:v=>(v&3)===1, fill:.50, edge:.95},
  {id:'data',    label:'Loaded, has blocks',    color:'#5fbf6f', test:v=>(v&3)===3, fill:.28, edge:.6},
  {id:'empty',   label:'Loaded, known air',     color:'#56a8e8', test:v=>(v&3)===2, fill:.04, edge:.22},
  {id:'unloaded',label:'Unloaded (unknown)',    color:'#7a8694', test:()=>true,     fill:0,   edge:.4},
];
const MARKS=[
  {id:'dirty', label:'Unsaved edit',          color:'#ff9f43', test:v=>(v&4)!==0},
  {id:'victim',label:'Column save failed',    color:'#d17bff', test:v=>(v&16)!==0},
];
const STORAGE_KEY='minespclone:chunk-inspector:v1', CHUNK=8, INSET=.45, EYE=1.62;

function createChunkInspector(lab,els,storage){
  const {canvas,legend,details,follow}=els;
  const ctx=canvas.getContext('2d');
  const view={yaw:0,pitch:.62,dist:0,panX:0,panZ:0,follow:false,hidden:{}};
  let snap=null,lastPull=0,centers=[],hover=-1,drag=null,missing=false,counts={};
  try{const saved=JSON.parse(storage&&storage.getItem(STORAGE_KEY)||'null');if(saved&&typeof saved==='object')for(const k of Object.keys(view))if(typeof saved[k]===typeof view[k])view[k]=saved[k];}catch(e){}
  if(follow)follow.checked=view.follow;
  const save=()=>{try{storage&&storage.setItem(STORAGE_KEY,JSON.stringify(view));}catch(e){}};

  const stateOf=v=>{for(let i=0;i<STATES.length;i++)if(STATES[i].test(v))return i;return STATES.length-1;};
  const sub=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]], dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
  const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
  const norm=a=>{const n=Math.hypot(a[0],a[1],a[2])||1;return [a[0]/n,a[1]/n,a[2]/n];};
  const rgba=(hex,a)=>`rgba(${parseInt(hex.slice(1,3),16)},${parseInt(hex.slice(3,5),16)},${parseInt(hex.slice(5,7),16)},${a})`;

  // Camera orbits a target at the player (plus pan). Basis matches the engine (right = forward × up),
  // so the inspector is not mirrored against the viewport.
  function camera(){
    const p=snap.player, span=snap.cols*CHUNK;
    if(!(view.dist>0))view.dist=span*.7;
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
    ctx.fillStyle='#0b1118';ctx.fillRect(0,0,canvas.width,canvas.height);
    if(!snap||!snap.cols){ctx.fillStyle='#9aa8b6';ctx.font='14px system-ui';ctx.fillText(missing?'This engine.wasm has no chunk inspector export. Rebuild it with build-wasm.sh.':'No world loaded.',16,28);centers=[];return;}
    const cam=camera(),n=snap.cols,sy=snap.subY,cells=snap.cells,scale=(root.devicePixelRatio||1);
    const fills=STATES.map(makePath),edges=STATES.map(makePath),marks=MARKS.map(makePath);
    counts={};for(const s of STATES)counts[s.id]=0;for(const m of MARKS)counts[m.id]=0;
    centers=[];
    // Window footprint on the ground plane.
    const foot=[[0,0,0],[n*CHUNK,0,0],[n*CHUNK,0,n*CHUNK],[0,0,n*CHUNK]].map(q=>cam.project(q));
    if(foot.every(Boolean)){ctx.strokeStyle='#2a3a4a';ctx.lineWidth=scale;ctx.beginPath();foot.forEach((q,i)=>i?ctx.lineTo(q[0],q[1]):ctx.moveTo(q[0],q[1]));ctx.closePath();ctx.stroke();}
    for(let cz=0;cz<n;cz++)for(let cx=0;cx<n;cx++)for(let y=0;y<sy;y++){
      const v=cells[(cz*n+cx)*sy+y],s=stateOf(v);counts[STATES[s].id]++;
      MARKS.forEach(m=>{if(m.test(v))counts[m.id]++;});
      if(view.hidden[STATES[s].id])continue;
      const lo=[cx*CHUNK+INSET,y*CHUNK+INSET,cz*CHUNK+INSET],hi=[cx*CHUNK+CHUNK-INSET,y*CHUNK+CHUNK-INSET,cz*CHUNK+CHUNK-INSET];
      const faces=boxFaces(cam,lo,hi);if(!faces)continue;
      for(const q of faces){if(STATES[s].fill)quad(fills[s],q);quad(edges[s],q);}
      MARKS.forEach((m,i)=>{if(m.test(v)&&!view.hidden[m.id])for(const q of faces)quad(marks[i],q);});
      const c=cam.project([cx*CHUNK+4,y*CHUNK+4,cz*CHUNK+4]);if(c)centers.push({x:c[0],y:c[1],z:c[2],cx,sy:y,cz,v});
    }
    // Back to front by state: unloaded first so loaded chunks read on top.
    for(let s=STATES.length-1;s>=0;s--){const st=STATES[s];if(st.fill){ctx.fillStyle=rgba(st.color,st.fill);ctx.fill(fills[s]);}ctx.strokeStyle=rgba(st.color,st.edge);ctx.lineWidth=scale;ctx.stroke(edges[s]);}
    MARKS.forEach((m,i)=>{ctx.strokeStyle=m.color;ctx.lineWidth=2*scale;ctx.stroke(marks[i]);});
    drawPlayer(cam,scale);
    if(hover>=0&&centers[hover]){const c=centers[hover],faces=boxFaces(cam,[c.cx*CHUNK,c.sy*CHUNK,c.cz*CHUNK],[c.cx*CHUNK+CHUNK,c.sy*CHUNK+CHUNK,c.cz*CHUNK+CHUNK]);if(faces){ctx.strokeStyle='#ffffff';ctx.lineWidth=2*scale;ctx.beginPath();for(const q of faces)quad(ctx,q);ctx.stroke();}}
    updateLegend();updateDetails();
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
    for(const b of legend.querySelectorAll('button')){const id=b.dataset.state;b.setAttribute('aria-pressed',String(!view.hidden[id]));b.title=(view.hidden[id]?'Show ':'Hide ')+b.querySelector('.chunk-key-label').textContent.toLowerCase();b.querySelector('.chunk-key-count').textContent=counts[id]??0;}
  }

  function describe(v){const s=STATES[stateOf(v)].label,m=MARKS.filter(k=>k.test(v)).map(k=>k.label.toLowerCase());return s+(m.length?' · '+m.join(', '):'');}
  function updateDetails(){
    if(!details)return;
    const s=snap,p=s.player,gx=Math.floor(p.x/CHUNK)+(s.offsetX>>3),gz=Math.floor(p.z/CHUNK)+(s.offsetZ>>3);
    let text=`${s.cols}×${s.subY}×${s.cols} window · ${s.poolUsed}/${s.poolSlots} pool slots · player chunk (${gx}, ${Math.floor((p.y+1)/CHUNK)}, ${gz})`+(s.frozen?' · streamer frozen':'')+(s.failed?` · ${s.failed} failed`:'');
    const c=centers[hover];
    if(c)text+=`\nChunk (${c.cx+(s.offsetX>>3)}, ${c.sy}, ${c.cz+(s.offsetZ>>3)}), window cell (${c.cx}, ${c.sy}, ${c.cz}): ${describe(c.v)}`;
    else text+='\nHover a chunk for its state. Wheel zooms, drag orbits, right drag or Shift + drag pans, double click resets.';
    details.textContent=text;
  }

  function pick(x,y){let best=-1,bd=18*(root.devicePixelRatio||1);centers.forEach((c,i)=>{const d=Math.hypot(c.x-x,c.y-y);if(d<bd-1e-6||(best>=0&&Math.abs(d-bd)<1e-6&&c.z<centers[best].z)){bd=d;best=i;}});return best;}
  function local(e){const r=canvas.getBoundingClientRect();return [(e.clientX-r.left)*canvas.width/(r.width||canvas.width),(e.clientY-r.top)*canvas.height/(r.height||canvas.height)];}

  canvas.onpointerdown=e=>{const pan=e.button===1||e.button===2||e.shiftKey;drag={x:e.clientX,y:e.clientY,pan};if(canvas.setPointerCapture&&e.pointerId!==undefined)try{canvas.setPointerCapture(e.pointerId);}catch(err){}if(e.preventDefault)e.preventDefault();};
  canvas.onpointermove=e=>{
    if(drag&&snap&&snap.cols){
      const dx=e.clientX-drag.x,dy=e.clientY-drag.y;drag.x=e.clientX;drag.y=e.clientY;
      if(drag.pan){
        // Pan along the ground, in screen directions, at a speed that keeps the target under the cursor.
        const cam=camera(),k=view.dist/(cam.f/(root.devicePixelRatio||1));
        const r=norm([cam.right[0],0,cam.right[2]]),fw=norm([cam.fwd[0],0,cam.fwd[2]]);
        view.panX-=(r[0]*dx-fw[0]*dy)*k;view.panZ-=(r[2]*dx-fw[2]*dy)*k;
      }else{view.yaw+=dx*.008;view.pitch=Math.max(.05,Math.min(1.5,view.pitch+dy*.006));}
      draw();return;
    }
    if(!snap)return;const [x,y]=local(e),h=pick(x,y);if(h!==hover){hover=h;draw();}
  };
  canvas.onpointerup=canvas.onpointercancel=()=>{if(drag){drag=null;save();}};
  canvas.onpointerleave=()=>{if(!drag&&hover>=0){hover=-1;draw();}};
  canvas.oncontextmenu=e=>{if(e.preventDefault)e.preventDefault();};
  canvas.ondblclick=()=>resetView();
  const wheel=e=>{if(e.preventDefault)e.preventDefault();if(!snap||!snap.cols)return;const span=snap.cols*CHUNK;view.dist=Math.max(4,Math.min(span*4,(view.dist||span*.7)*Math.exp((e.deltaY||0)*.0012)));save();draw();};
  if(canvas.addEventListener)canvas.addEventListener('wheel',wheel,{passive:false});else canvas.onwheel=wheel;
  if(follow)follow.onchange=()=>{
    // Keep the camera where it is while switching between a free orbit and one that turns with the player.
    const py=snap?snap.player.yaw+Math.PI:0;view.yaw+=follow.checked?-py:py;view.follow=follow.checked;save();draw();
  };

  function resetView(){view.yaw=snap&&!view.follow?snap.player.yaw+Math.PI:0;view.pitch=.62;view.dist=0;view.panX=view.panZ=0;save();draw();}
  if(!(view.dist>0)&&!view.follow){view.yaw=NaN;} // first use: start behind the player
  return {
    refresh(force){
      const t=root.performance?root.performance.now():Date.now();
      if(!force&&t-lastPull<90)return;lastPull=t;
      const s=lab.chunkInspect?lab.chunkInspect():null;missing=!s;snap=s;
      if(s&&Number.isNaN(view.yaw))view.yaw=s.player.yaw+Math.PI;
      draw();
    },
    redraw:draw, resetView,
    snapshot:()=>snap, view:()=>({...view,hidden:{...view.hidden}}), counts:()=>({...counts}),
    hover:i=>{hover=i;draw();return centers[i]||null;},
  };
}
const api={createChunkInspector,CHUNK_INSPECTOR_STATES:STATES,CHUNK_INSPECTOR_MARKS:MARKS};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else Object.assign(root,api);
})(typeof window!=='undefined'?window:globalThis);

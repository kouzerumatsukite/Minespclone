// Simulated DOM with actual WASM and portable scene codec; not browser visual testing.
const fs=require('fs'),vm=require('vm'),assert=require('assert/strict'),{createLab}=require('./lab'),SceneCodec=require('./scene');
const storage=SceneCodec.memoryStorage(),wasm=fs.readFileSync('engine.wasm');
(async()=>{
 const engine=await createLab(wasm,SceneCodec.memoryStorage());assert(engine.scene(true));let a=engine.traceRay(64,56);engine.step(0,.3,.1);assert.notDeepEqual(engine.traceRay(64,56).dir,a.dir);for(let i=0;i<10;i++)engine.step(.02,0,0,1);assert.notDeepEqual(engine.traceRay(64,56).origin,a.origin);
 const html=fs.readFileSync('renderlab.html','utf8'),scripts=[...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m=>m[1]),els={},handlers={},frames=[],prompts=[];let copied='';
 const ctx={createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),putImageData(){},clearRect(){},fillRect(){},strokeRect(){},beginPath(){},moveTo(){},lineTo(){},stroke(){},arc(){},fill(){},closePath(){},fillText(){},save(){},restore(){},setLineDash(){}};
 class Element{constructor(id='',tag='div'){this.id=id;this.tagName=tag.toUpperCase();this.type='';this.value='';this.checked=false;this.width=id==='view'?128:900;this.height=id==='view'?112:540;this.style={setProperty(){},getPropertyValue(){return '';}};this.classList={toggle(){},add(){}};this.children=[];this.validity={valid:true};this.parentElement={classList:{add(){}}};this.textContent='';}get options(){return this.children;}get selectedOptions(){return this.options.filter(x=>x.value===this.value);}setAttribute(k,v){(this.attrs??={})[k]=String(v);}getAttribute(k){return this.attrs?.[k]??null;}getContext(){return ctx;}getBoundingClientRect(){return {left:0,top:0,width:this.width,height:this.height};}setPointerCapture(){}hasPointerCapture(){return false;}addEventListener(k,f){this[k]=f;}append(...a){this.children.push(...a);}replaceChildren(){this.children=[];}requestPointerLock(){doc.pointerLockElement=this;handlers.pointerlockchange();}}
 const doc={querySelector:()=>new Element(),querySelectorAll:()=>[{value:'X',checked:false},{value:'Y',checked:true}],pointerLockElement:null,getElementById:id=>els[id],createElement:t=>new Element('',t),addEventListener:(k,f)=>handlers[k]=f,exitPointerLock(){this.pointerLockElement=null;handlers.pointerlockchange();}};
 for(const m of html.matchAll(/<(input|select|canvas|button|div|span|small|p|h\d|section|table|tbody|label|svg|form|textarea|pre|output|details)[^>]*\bid="([^\"]+)"[^>]*>/g)){const [tag,id]=m.slice(1),e=els[id]=new Element(id,tag),v=m[0].match(/\bvalue="([^\"]*)"/),t=m[0].match(/\btype="([^\"]*)"/);if(v)e.value=v[1];if(t)e.type=t[1];e.checked=/\bchecked\b/.test(m[0]);}
 for(const m of html.matchAll(/<select\b[^>]*\bid="([^\"]+)"[^>]*>([\s\S]*?)<\/select>/g)){const e=els[m[1]];for(const o of m[2].matchAll(/<option\s+value="([^\"]*)"([^>]*)>([^<]*)<\/option>/g)){const x=new Element('','option');x.value=o[1];x.textContent=o[3];e.append(x);if(/selected/.test(o[2])||!e.value)e.value=x.value;}}
 const sandbox={innerWidth:1280,innerHeight:720,document:doc,Event,window:{addEventListener(){},dispatchEvent(){}},requestAnimationFrame:f=>frames.push(f),createLab,SceneCodec,fetch:async()=>({arrayBuffer:async()=>wasm}),localStorage:storage,console,navigator:{userAgent:'Node test',clipboard:{writeText:async t=>{copied=t;}}},performance,setTimeout,clearTimeout,setInterval(){},clearInterval(){},prompt:()=>prompts.shift()??null,confirm:()=>true};vm.createContext(sandbox);for(const script of scripts)vm.runInContext(script,sandbox);
 for(let i=0;i<100&&!frames.length;i++)await new Promise(r=>setTimeout(r,20));assert.equal(els.status.textContent,'Playground ready.');assert(els.renderStats.textContent.includes('Plane SoA 16'));
 // Cloud buttons are a mutually exclusive segmented group and apply directly to WASM.
 for(const [i,id] of ['skyCloudOff','skyCloudFast','skyCloudFancy'].entries()){
  els[id].onclick();assert.equal(vm.runInContext('lab.skyClouds()',sandbox),i);
  for(const [j,other] of ['skyCloudOff','skyCloudFast','skyCloudFancy'].entries())assert.equal(els[other].getAttribute('aria-pressed'),String(i===j));
 }
 vm.runInContext('restorePreferences({skyClouds:0})',sandbox);
 assert.equal(vm.runInContext('lab.skyClouds()',sandbox),0);
 assert.equal(els.skyCloudOff.getAttribute('aria-pressed'),'true');
 els.skyCloudFast.onclick();
 assert.deepEqual(els.mode.options.map(o=>o.value),['0,4','1,4','1,8','1,16','1,32','1,64','1,128','2,16','3,16','4,16']);
 for(const [old,next] of [['3,128','3,16'],['2,4','2,16'],['0,4','0,4'],['1,64','1,64'],['4,16','4,16']]){
  vm.runInContext('applySceneSnapshot({ui:{mode:'+JSON.stringify(old)+'}})',sandbox);
  assert.equal(els.mode.value,next);
  els.mode.onchange();
  assert(els.renderStats.textContent.includes({'0':'HDDA','1':'Vertical Sweep 64','2':'Plane SoA 16','3':'Plane AoS 16','4':'H-Sweep 16'}[next[0]]));
 }
 els.mode.value='4,16';els.outputMode.value='8';els.mode.onchange();
 assert(els.renderStats.textContent.includes('H-Sweep 16 native diagnostic'));
 assert(els.rayTraceTitle.textContent.includes('HDDA reference'));
 assert(!els.outputMode.options.find(o=>o.value==='20').hidden);
 els.outputMode.value='20';els.mode.onchange();assert(els.renderStats.textContent.includes('H-Sweep 16 native diagnostic'));
 assert(!els.hsweepCacheControl.hidden);assert(els.planeCacheControl.hidden);
 for(const cache of ['0','1','2']){els.hsweepCache.value=cache;els.hsweepCache.onchange();assert.equal(els.hsweepCache.value,cache);}
 assert.equal(SceneCodec.settings({ui:{hsweepCache:'1',planeCache:'0'}}).ui.hsweepCache,'1');
 assert.equal(SceneCodec.settings({ui:{hsweepCache:'1',planeCache:'0'}}).ui.planeCache,'0');
 els.outputMode.value='32';els.mode.onchange();assert.equal(els.outputMode.value,'32');
 assert(!els.hsweepCachePanel.hidden);assert(els.metricPanel.hidden);assert(els.metricLegend.hidden);assert(els.hsweepCacheSummary.textContent.includes('weighted'));assert(els.hsweepCacheColumnInfo.textContent.startsWith('x=0'));
 els.hsweepCacheColumns.onpointermove({clientX:els.hsweepCacheColumns.width/2});assert(els.hsweepCacheColumnInfo.textContent.startsWith('x=64'));
 els.hsweepCacheColumns.onpointerleave();assert(els.hsweepCacheColumnInfo.textContent.startsWith('x=0'));
 assert.equal(SceneCodec.settings({ui:{outputMode:'32',mode:'4,16'}}).ui.outputMode,'32');
 els.mode.value='3,16';els.mode.onchange();assert(!els.planeCacheControl.hidden);assert(els.hsweepCacheControl.hidden);for(const cache of ['0','1','2']){els.planeCache.value=cache;els.planeCache.onchange();assert.equal(els.planeCache.value,cache);}assert.equal(els.outputMode.value,'0');assert(els.hsweepCachePanel.hidden);assert(els.outputMode.options.find(o=>o.value==='32').hidden);
 els.mode.value='4,16';els.outputMode.value='26';els.mode.onchange();assert(els.visitRGBRG.hidden);assert(els.visitRGBBlue.textContent.includes('Y-slice fills'));
 els.outputMode.value='0';els.mode.onchange();
 prompts.push('Named test');await els.saveScene.onclick();const k=SceneCodec.KEY+'Named test';assert([SceneCodec.PREFIX,SceneCodec.MIXED_PREFIX].some(p=>storage.getItem(k).startsWith(p)));const s=await SceneCodec.decode(storage.getItem(k),wasm,createLab);assert.equal(s.world.generator,7);await els.copyScene.onclick();assert([SceneCodec.PREFIX,SceneCodec.MIXED_PREFIX].some(p=>copied.startsWith(p)));assert.equal((await SceneCodec.decode(copied,wasm,createLab)).world.seed,s.world.seed);
 const mixed=await SceneCodec.encode(s,await createLab(wasm,SceneCodec.memoryStorage()),{force:'columnar'});storage.setItem(k,mixed.code);els.sceneList.value=k;await els.reload.onclick();assert(els.status.textContent.includes('Loaded scene'),els.status.textContent);assert.equal(+els.seed.value,s.world.seed);assert.equal(els.pauseText.textContent,'Resume game');els.mode.value='1,4';els.outputMode.value='8';els.mode.onchange();assert(els.renderStats.textContent.includes('Vertical Sweep 4 native diagnostic'));assert(els.rayTraceTitle.textContent.includes('Y-Sweep native'));assert.equal(els.rayPacketsRow.hidden,false);els.rayAxis.value='X';els.rayAxis.onchange();assert(els.raySliceInfo.textContent.startsWith('X = 64 · 112 rays'));els.rayTraceSource.value='hdda';els.rayTraceSource.onchange();assert(els.rayTraceTitle.textContent.includes('HDDA reference'));assert.equal(els.rayPacketsRow.hidden,true);els.rayTraceSource.value='auto';els.rayTraceSource.onchange();assert(els.rayTraceTitle.textContent.includes('Y-Sweep native'));els.rayAxis.value='Y';els.rayAxis.onchange();els.mode.value='2,16';els.outputMode.value='20';els.mode.onchange();assert(els.renderStats.textContent.includes('Plane SoA 16 native diagnostic'));assert(els.rayTraceTitle.textContent.includes('Plane SoA 16 native'));assert.equal(els.rayCacheRow.hidden,false);assert.equal(els.rayCacheMissRow.hidden,false);assert.equal(els.rayReuseRow.hidden,false);assert.equal(els.rayPlanesRow.hidden,false);assert.equal(els.rayPacketsRow.hidden,true);for(const w of [4,8,32,64,128,16]){els.mode.value='2,'+w;els.mode.onchange();assert(els.rayTraceTitle.textContent.includes('Plane SoA '+w+' native'));}els.rayTraceSource.value='hdda';els.rayTraceSource.onchange();assert(els.rayCacheRow.hidden);els.rayTraceSource.value='plane';els.rayTraceSource.onchange();assert(!els.rayCacheRow.hidden);els.rayTraceSource.value='auto';els.rayTraceSource.onchange();els.outputMode.value='4';els.outputMode.onchange();assert.equal(els.outputMode.value,'0');assert(els.outputMode.options.find(o=>o.value==='4').hidden);assert(els.outputMode.options.find(o=>o.value==='22').hidden);els.mode.value='0,4';els.mode.onchange();assert(!els.outputMode.options.find(o=>o.value==='4').hidden);assert(els.outputMode.options.find(o=>o.value==='20').hidden);els.outputMode.value='25';els.outputMode.onchange();assert.equal(els.outputMode.value,'25');assert(els.metricPanel.hidden);assert(els.metricLegend.hidden);assert(!els.outputMode.options.find(o=>o.value==='25').hidden);els.mode.value='1,4';els.mode.onchange();assert.equal(els.outputMode.value,'0');assert(els.outputMode.options.find(o=>o.value==='25').hidden);els.mode.value='2,16';els.mode.onchange();assert(els.outputMode.options.find(o=>o.value==='25').hidden);els.outputMode.value='0';els.mode.onchange();
 for(const mode of ['0,4','1,4','2,16']){els.mode.value=mode;els.outputMode.value='26';els.mode.onchange();assert.equal(els.outputMode.value,'26');assert(!els.outputMode.options.find(o=>o.value==='26').hidden);assert(!els.visitRGBLegend.hidden);assert(!els.metricLegend.hidden);assert(els.viewportTitle.textContent.includes('RGB888'));}assert.equal(SceneCodec.settings({ui:{outputMode:'26'}}).ui.outputMode,'26');els.outputMode.value='0';els.outputMode.onchange();assert(els.visitRGBLegend.hidden);assert(els.viewportTitle.textContent.includes('RGB565'));
 for(const m of ['0,4','1,128','2,128','3,128']){els.mode.value=m;for(const o of ['27','28']){els.outputMode.value=o;els.mode.onchange();assert.equal(els.outputMode.value,o);assert(els.metricPanel.hidden);assert.equal(SceneCodec.settings({ui:{outputMode:o,mode:m}}).ui.mode,m);assert.equal(SceneCodec.settings({ui:{outputMode:o,mode:m}}).ui.outputMode,o);}}
 // Drive both forms of the World window control, with real WASM under the UI.
 const prior=+els.worldCols.value, priorSlots=+els.maxSlots.value;
 const sliderTag=html.match(/<input id="worldCols"[^>]+>/)[0];
 for(const attr of ['min','max'])els.worldCols[attr]=sliderTag.match(new RegExp(attr+'="([0-9]+)"'))[1];
 els.worldColsValue.value='255';els.worldColsValue.onchange();
 assert.equal(+els.worldCols.value,255);
 assert.equal(+els.worldColsValue.value,255);
 assert.equal(+els.maxSlots.value,priorSlots);
 assert.match(els.limitInfo.textContent,/2040×32×2040 blocks/);
 els.worldCols.value=String(prior);els.worldCols.oninput();els.worldCols.onchange();
 assert.equal(+els.worldColsValue.value,prior);
 assert.match(els.limitInfo.textContent,new RegExp(`${prior*8}×32×${prior*8} blocks`));
 // Test the actual key and joystick event bindings and the masks sent to WASM.
 const inputMasks=[];sandbox.inputMasks=inputMasks;sandbox.globalForward=0;
 let inputTime=1000,frameTime=1000;
 sandbox.performance={now:()=>inputTime};
 vm.runInContext(`setPaused(false); const savedStep=lab.step,savedAnalog=lab.stepAnalog;
 lab.step=(dt,y,p,mask,actions)=>{inputMasks.push(mask);return savedStep(dt,y,p,mask,actions);};
 lab.stepAnalog=(dt,y,p,mask,actions,f,s)=>{globalForward=f;inputMasks.push(mask);return savedAnalog(dt,y,p,mask,actions,f,s);};`,sandbox);
 const sendKey=(type,code,ms,repeat=false)=>{
   inputTime=ms;let consumed=false;
   handlers[type]({code,repeat,preventDefault(){consumed=true;}});
   return consumed;
 };
 const mask=()=>{vm.runInContext('tick('+(frameTime+=40)+')',sandbox);return inputMasks.at(-1);};
 assert(!sendKey('keydown','ArrowUp',1000),'outside the viewport ArrowUp is not captured');
 els.view.requestPointerLock();
 assert(sendKey('keydown','ArrowUp',1100));
 assert.equal(mask()&65,1);
 sendKey('keydown','ArrowUp',1110,true);
 assert.equal(mask()&65,1,'key repeat is not a second tap');
 sendKey('keyup','ArrowUp',1150);sendKey('keydown','ArrowUp',1260);
 assert.equal(mask()&65,65,'double ArrowUp starts sprint');
 sendKey('keydown','KeyD',1280);
 assert.equal(mask()&73,73,'forward-diagonal retains sprint');
 sendKey('keyup','ArrowUp',1300);
 assert.equal(mask()&64,0,'release ends sprint; strafe by itself does not sprint');
 sendKey('keyup','KeyD',1350);
 sendKey('keydown','KeyW',1600);sendKey('keyup','KeyW',1640);
 sendKey('keydown','KeyW',2010);
 assert.equal(mask()&65,1,'slow taps just walk');
 sendKey('keyup','KeyW',2040);sendKey('keydown','KeyW',2070);
 assert.equal(mask()&65,65);
 sendKey('keydown','KeyS',2080);
 assert.equal(mask()&64,0,'opposing movement cancels the gesture');
 doc.exitPointerLock();
 // Touch: first Forward tap walks, then tap and hold to sprint.
 handlers.pointerdown({pointerType:'touch'});
 const touch=(type,ms,id=1)=>{inputTime=ms;els.touchForward['onpointer'+type]({pointerId:id,button:0,preventDefault(){}});};
 touch('down',3000);assert.equal(mask()&64,0);assert.equal(sandbox.globalForward,1);
 touch('up',3040);assert.equal(mask()&64,0);assert.equal(sandbox.globalForward,0);
 touch('down',3150,2);assert.equal(mask()&64,64);assert.equal(sandbox.globalForward,1);
 touch('up',3190,9);assert.equal(mask()&64,64,'other fingers do not release Forward');
 assert.equal(mask()&64,64,'holding the second tap sustains sprint');
 touch('up',3400,2);assert.equal(mask()&64,0);assert.equal(sandbox.globalForward,0);
 touch('down',4000);touch('cancel',4020);
 touch('down',4070,2);assert.equal(mask()&64,0,'cancelled input cannot arm sprint');touch('up',4130,2);
 const joy=(type,y,ms)=>{inputTime=ms;els.joystick['onpointer'+type]({pointerId:1,clientX:100,clientY:y,preventDefault(){}});};
 joy('down',100,5000);joy('move',64,5010);joy('move',100,5050);joy('move',64,5110);
 assert.equal(mask()&64,0,'the joystick remains ordinary analog movement');
 assert.equal(sandbox.globalForward,1);
 joy('up',64,5140);mask();assert.equal(sandbox.globalForward,0);
 console.log('PASS: actual WASM startup, compact named save/copy/reload, selected renderer diagnostics and reference labels (mock DOM).');
})().catch(e=>{console.error(e);process.exitCode=1;});

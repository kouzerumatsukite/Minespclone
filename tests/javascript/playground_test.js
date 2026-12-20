// Simulated DOM with actual WASM and portable scene codec; not browser visual testing.
const fs=require('fs'),vm=require('vm'),assert=require('assert/strict'),{createLab}=require('./lab'),SceneCodec=require('./scene');
const storage=SceneCodec.memoryStorage(),wasm=fs.readFileSync('engine.wasm');
(async()=>{
 const engine=await createLab(wasm,SceneCodec.memoryStorage());assert(engine.scene(true));let a=engine.traceRay(64,56);engine.step(0,.3,.1);assert.notDeepEqual(engine.traceRay(64,56).dir,a.dir);for(let i=0;i<10;i++)engine.step(.02,0,0,1);assert.notDeepEqual(engine.traceRay(64,56).origin,a.origin);
 const html=fs.readFileSync('renderlab.html','utf8'),scripts=[...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m=>m[1]),els={},handlers={},frames=[],prompts=[];let copied='';
 const ctx={createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),putImageData(){},clearRect(){},fillRect(){},strokeRect(){},beginPath(){},moveTo(){},lineTo(){},stroke(){},arc(){},fill(){},closePath(){},fillText(){},save(){},restore(){},setLineDash(){}};
 class Element{constructor(id='',tag='div'){this.id=id;this.tagName=tag.toUpperCase();this.type='';this.value='';this.checked=false;this.width=id==='view'?128:900;this.height=id==='view'?112:540;this.style={setProperty(){},getPropertyValue(){return '';}};this.classList={toggle(){},add(){}};this.children=[];this.validity={valid:true};this.parentElement={classList:{add(){}}};this.textContent='';}get options(){return this.children;}get selectedOptions(){return this.options.filter(x=>x.value===this.value);}setAttribute(){}getContext(){return ctx;}getBoundingClientRect(){return {left:0,top:0,width:this.width,height:this.height};}setPointerCapture(){}hasPointerCapture(){return false;}addEventListener(k,f){this[k]=f;}append(...a){this.children.push(...a);}replaceChildren(){this.children=[];}requestPointerLock(){doc.pointerLockElement=this;handlers.pointerlockchange();}}
 const doc={querySelectorAll:()=>[{value:'X',checked:false},{value:'Y',checked:true}],querySelector:()=>new Element(),pointerLockElement:null,getElementById:id=>els[id],createElement:t=>new Element('',t),addEventListener:(k,f)=>handlers[k]=f,exitPointerLock(){this.pointerLockElement=null;handlers.pointerlockchange();}};
 for(const m of html.matchAll(/<(input|select|canvas|button|div|span|small|p|h\d|section|table|tbody|label|svg|form|textarea|pre|output|details)[^>]*\bid="([^\"]+)"[^>]*>/g)){const [tag,id]=m.slice(1),e=els[id]=new Element(id,tag),v=m[0].match(/\bvalue="([^\"]*)"/),t=m[0].match(/\btype="([^\"]*)"/);if(v)e.value=v[1];if(t)e.type=t[1];e.checked=/\bchecked\b/.test(m[0]);}
 for(const m of html.matchAll(/<select\b[^>]*\bid="([^\"]+)"[^>]*>([\s\S]*?)<\/select>/g)){const e=els[m[1]];for(const o of m[2].matchAll(/<option\s+value="([^\"]*)"([^>]*)>([^<]*)<\/option>/g)){const x=new Element('','option');x.value=o[1];x.textContent=o[3];e.append(x);if(/selected/.test(o[2])||!e.value)e.value=x.value;}}
 const sandbox={innerWidth:1280,innerHeight:720,document:doc,Event,window:{addEventListener(){},dispatchEvent(){}},requestAnimationFrame:f=>frames.push(f),createLab,SceneCodec,fetch:async()=>({arrayBuffer:async()=>wasm}),localStorage:storage,console,navigator:{userAgent:'Node test',clipboard:{writeText:async t=>{copied=t;}}},performance,setTimeout,clearTimeout,setInterval(){},clearInterval(){},prompt:()=>prompts.shift()??null,confirm:()=>true};vm.createContext(sandbox);for(const script of scripts)vm.runInContext(script,sandbox);
 for(let i=0;i<100&&!frames.length;i++)await new Promise(r=>setTimeout(r,20));assert.equal(els.status.textContent,'Playground ready.');assert(els.renderStats.textContent.includes('Plane SoA 16'));
 prompts.push('Named test');await els.saveScene.onclick();const k=SceneCodec.KEY+'Named test';assert([SceneCodec.PREFIX,SceneCodec.MIXED_PREFIX].some(p=>storage.getItem(k).startsWith(p)));const s=await SceneCodec.decode(storage.getItem(k),wasm,createLab);assert.equal(s.world.generator,7);await els.copyScene.onclick();assert([SceneCodec.PREFIX,SceneCodec.MIXED_PREFIX].some(p=>copied.startsWith(p)));assert.equal((await SceneCodec.decode(copied,wasm,createLab)).world.seed,s.world.seed);
 const mixed=await SceneCodec.encode(s,await createLab(wasm,SceneCodec.memoryStorage()),{force:'columnar'});storage.setItem(k,mixed.code);els.sceneList.value=k;await els.reload.onclick();assert(els.status.textContent.includes('Loaded scene'),els.status.textContent);assert.equal(+els.seed.value,s.world.seed);assert.equal(els.pauseText.textContent,'Resume game');els.mode.value='1,4';els.outputMode.value='8';els.mode.onchange();assert(els.renderStats.textContent.includes('Vertical Sweep 4 native diagnostic'));els.mode.value='2,16';els.outputMode.value='20';els.mode.onchange();assert(els.renderStats.textContent.includes('Plane SoA 16 native diagnostic'));els.outputMode.value='4';els.outputMode.onchange();assert.equal(els.outputMode.value,'0');assert(els.outputMode.options.find(o=>o.value==='4').hidden);assert(els.outputMode.options.find(o=>o.value==='22').hidden);els.mode.value='0,4';els.mode.onchange();assert(!els.outputMode.options.find(o=>o.value==='4').hidden);assert(els.outputMode.options.find(o=>o.value==='20').hidden);els.outputMode.value='25';els.outputMode.onchange();assert.equal(els.outputMode.value,'25');assert(els.metricPanel.hidden);assert(els.metricLegend.hidden);assert(!els.outputMode.options.find(o=>o.value==='25').hidden);els.mode.value='1,4';els.mode.onchange();assert.equal(els.outputMode.value,'0');assert(els.outputMode.options.find(o=>o.value==='25').hidden);els.mode.value='2,16';els.mode.onchange();assert(els.outputMode.options.find(o=>o.value==='25').hidden);els.outputMode.value='0';els.mode.onchange();
 for(const mode of ['0,4','1,4','2,16']){els.mode.value=mode;els.outputMode.value='26';els.mode.onchange();assert.equal(els.outputMode.value,'26');assert(!els.outputMode.options.find(o=>o.value==='26').hidden);assert(!els.visitRGBLegend.hidden);assert(!els.metricLegend.hidden);assert(els.viewportTitle.textContent.includes('RGB888'));}assert.equal(SceneCodec.settings({ui:{outputMode:'26'}}).ui.outputMode,'26');els.outputMode.value='0';els.outputMode.onchange();assert(els.visitRGBLegend.hidden);assert(els.viewportTitle.textContent.includes('RGB565'));
 // Gamma controls exercise the actual UI and raw counter transfer function.
 els.mode.value='0,4';els.outputMode.value='14';els.mode.onchange();
 assert.equal(els.metricGammaValue.textContent,'1.0');
 assert.equal(vm.runInContext('metricColor(1,255)&255',sandbox),1);
 els.metricGamma.value='4';els.metricGamma.oninput();
 assert.equal(els.metricGammaValue.textContent,'4.0');
 assert.equal(vm.runInContext('metricColor(1,255)&255',sandbox),64);
 els.metricAuto.checked=true;els.metricAuto.onchange();assert(els.metricMax.disabled);
 assert.equal(+els.metricScale.textContent,1);
 assert.equal(vm.runInContext('metricColor(1,1)&255',sandbox),255);
 els.metricGradient.onclick();assert(vm.runInContext('metricHeatmap',sandbox));
 els.metricGray.onclick();assert(!vm.runInContext('metricHeatmap',sandbox));
 els.metricHeat.onclick();assert(vm.runInContext('metricHeatmap',sandbox));
 assert.equal(+els.metricPeak.textContent,1);assert.equal(+els.metricMin.textContent,0);assert(+els.metricMean.textContent>0);
 els.metricGammaReset.onclick();assert.equal(els.metricGammaValue.textContent,'1.0');
 els.outputMode.value='26';els.outputMode.onchange();assert(!els.metricLegend.hidden);
 // Selected-ray sidebar uses actual WASM trace data and clears on deselection.
 vm.runInContext("$('showPlot').checked=true; $('rayAxis').value='Y'; rayInspector.restoreSelection({axis:'Y',index:54,chosen:73,rayLocked:true}); refreshLive()",sandbox);
 const ray=vm.runInContext('lab.traceRay(73,54)',sandbox);
 els.rayScroll.clientWidth=320;els.rayScroll.clientHeight=300;
 els.rayZoom.value='16';els.rayZoom.oninput();
 assert.equal(els.rayZoomValue.textContent,'16 px/voxel');
 assert.equal(els.rayPlot.width,320);assert.equal(els.rayPlot.height,300);
 const plot=els.rayPlot, noop=()=>{};
 plot.onpointerdown({button:2,pointerId:1,clientX:100,clientY:100,preventDefault:noop});
 plot.onpointermove({pointerId:1,clientX:-10000,clientY:10000});
 plot.onpointerup({pointerId:1});assert.equal(els.rayLockState.textContent,'Locked');
 plot.onwheel({clientX:160,clientY:150,deltaY:-100,deltaMode:0,preventDefault:noop});
 assert(parseFloat(els.rayZoomValue.textContent)>16);
 els.rayAutoZoom.onclick();assert(parseFloat(els.rayZoomValue.textContent)<16);
 assert.equal(els.rayPlot.width,320);
 els.rayZoom.value='6';els.rayZoom.oninput();
 assert.equal(els.rayPixelInfo.textContent,'Pixel (73, 54)');
 assert.equal(els.rayLockState.textContent,'Locked');
 assert.equal(+els.rayStatSteps.textContent,ray.steps);
 for(const [i,n] of [1,2,4,8].entries())assert.equal(+els['rayVisit'+n].textContent,ray.counters[i]);
 const hit=ray.events.at(-1);assert.equal(els.rayHitResult.textContent,hit.kind===3?'Hit':'Miss');
 assert.equal(els.rayHitDistance.textContent,hit.kind===3?(hit.t*Math.hypot(...ray.dir)).toFixed(2)+' blocks':'—');
 els.unlockRay.onclick();assert.equal(els.rayLockState.textContent,'Unlocked');
 els.rayAxis.value='X';els.rayAxis.onchange();assert.equal(els.rayStatSteps.textContent,'—');assert.equal(els.rayHitDistance.textContent,'—');
 console.log('PASS: actual WASM startup, compact named save/copy/reload, selected renderer diagnostics and reference labels (mock DOM).');
})().catch(e=>{console.error(e);process.exitCode=1;});

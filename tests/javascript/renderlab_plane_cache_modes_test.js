'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createLab} = require('../../web/lab.js');
const {memoryStorage} = require('../../web/scene.js');
const wasm = fs.readFileSync(process.argv[2] || path.join(__dirname, '../../web/engine.wasm'));

const total = values => values.reduce((s, v) => s + v, 0);
function metric(lab, renderer, mode) {
  lab.diagnostic(mode, renderer, 16);
  return lab.metricFrame().values;
}
function firstColumn(values) {
  let sum = 0;
  for (let i = 0; i < values.length; i += 128) sum += values[i];
  return sum;
}

(async () => {
  for (const renderer of [2, 3]) {
    const lab = await createLab(wasm, memoryStorage());
    lab.seed(0, 7);
    lab.preset(4); // Riverlands
    assert(lab.scene(true));
    assert(lab.limits(1024, 300, 63));
    lab.resFeatures(127);
    lab.skyClouds(0);
    lab.renderOptions(72, 0, 0, 0);
    assert(lab.command('/set player freefly true'));
    assert(lab.command('/tp 250,27,250'));
    const p = lab.chunkInspect().player;
    lab.step(0, 0.31 - p.yaw, -0.28 - p.pitch, 0, 0);
    assert(lab.command('/set chunks freeze true'));

    assert.equal(lab.planeCache(), 2, 'shared is the default');
    const shared = lab.render(renderer, 16).pixels;
    const sharedDepths=metric(lab,renderer,1),sharedSteps=metric(lab,renderer,8);
    function verifyHitParity(){
      const depths=metric(lab,renderer,1),steps=metric(lab,renderer,8);
      assert.deepEqual(depths,sharedDepths);
      for(let i=0;i<depths.length;i++)if(depths[i]!==65535)assert.equal(steps[i],sharedSteps[i]);
    }
    const warm = metric(lab, renderer, 9);
    assert(total(metric(lab, renderer, 20)) > 0, 'shared material hits');
    assert(total(metric(lab, renderer, 21)) > 0, 'shared empty proof reuse');

    lab.planeCache(1);
    assert.equal(lab.planeCache(), 1);
    assert.deepEqual(lab.render(renderer, 16).pixels, shared);
    verifyHitParity();
    const local = metric(lab, renderer, 9);
    assert.deepEqual(metric(lab, renderer, 9), local, 'no history between frames');
    assert(firstColumn(local) > firstColumn(warm), 'packet-local must not reuse persistent edge');
    assert(total(metric(lab, renderer, 20)) > 0, 'local material hits');
    assert(total(metric(lab, renderer, 21)) > 0, 'local empty proof reuse');

    lab.planeCache(0);
    assert.equal(lab.planeCache(), 0);
    assert.deepEqual(lab.render(renderer, 16).pixels, shared);
    verifyHitParity();
    assert.equal(total(metric(lab, renderer, 20)), 0, 'Off: no material reuse after warming');
    assert.equal(total(metric(lab, renderer, 21)), 0, 'Off: no empty proof reuse after warming');
    assert(total(metric(lab, renderer, 9)) >= total(local), 'Off does fresh hierarchy checks');

    lab.step(0, Math.PI, -0.1, 0, 0);
    const turned = lab.render(renderer, 16).pixels;
    for (const mode of [1, 2, 0]) {
      lab.planeCache(mode);
      assert.deepEqual(lab.render(renderer, 16).pixels, turned,
        'mode switches and turns cannot expose stale materials');
    }
  }
  console.log('PASS: Plane SoA/AoS Off, packet-local and Shared modes preserve pixels and isolate cache reuse');
})().catch(error => { console.error(error); process.exitCode = 1; });

'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createLab} = require('../../web/lab.js');
const {memoryStorage} = require('../../web/scene.js');

(async () => {
  const lab = await createLab(fs.readFileSync(process.argv[2] || path.join(__dirname, '../../web/engine.wasm')), memoryStorage());
  lab.seed(0, 7);
  lab.preset(4);  // Riverlands
  assert(lab.scene(true));
  assert(lab.limits(1024, 300, 63));
  lab.resFeatures(127);  // Include the first-unknown/fog path.
  lab.renderOptions(72, 0, 0, 0);
  assert(lab.command('/set player freefly true'));
  assert(lab.command('/tp 250,27,250'));
  const {yaw, pitch} = lab.chunkInspect().player;
  lab.step(0, 0.31 - yaw, -0.28 - pitch, 0, 0);
  assert(lab.command('/set chunks freeze true'));
  assert(lab.chunkInspect().frozen);

  function hierarchy(renderer, width) {
    lab.diagnostic(9, renderer, width);
    return lab.metricFrame().values;
  }
  const total = values => values.reduce((sum, count) => sum + count, 0);
  function boundaryExcess(values) {
    let sum = 0;
    for (let y = 0; y < 112; ++y) {
      for (let x = 4; x < 128; x += 4) sum += values[y * 128 + x] - values[y * 128 + x - 1];
    }
    return sum / (112 * 31);
  }
  for (const renderer of [2, 3]) {
    const wide = lab.render(renderer, 128).pixels;
    for (const width of [4, 8, 16, 32, 64]) {
      assert.deepEqual(lab.render(renderer, width).pixels, wide, 'packet width must not change visible pixels');
    }
    const narrow = hierarchy(renderer, 4);
    assert(total(narrow) < total(hierarchy(renderer, 128)), '4 lanes should reuse more hierarchy proofs than a cold packet');
    assert(Math.abs(boundaryExcess(narrow)) < 2, 'the 4-pixel boundary must not add a periodic hierarchy cost');
    assert.deepEqual(hierarchy(renderer, 4), narrow, 'row memo state must not leak into another frame');
  }

  // Change which coordinates are hit, then render against a fresh wide-packet view.
  lab.step(0, Math.PI, -0.1, 0, 0);
  for (const renderer of [2, 3]) {
    assert.deepEqual(lab.render(renderer, 4).pixels, lab.render(renderer, 128).pixels,
      'turning must not reuse stale proofs from the preceding frame');
  }
  console.log('PASS: Plane SoA/AoS row reuse reduces 4-pixel hierarchy seams without changing textured output');
})().catch(error => { console.error(error); process.exitCode = 1; });

'use strict';
// From the repo root: node tools/benchmarks/plane_row_cache_bench.js before.wasm after.wasm
const fs = require('node:fs');
const assert = require('node:assert/strict');
const {createLab} = require('../../web/lab.js');
const {memoryStorage} = require('../../web/scene.js');

const widths = [4, 8, 16, 32, 64, 128];
const median = values => values.slice().sort((a, b) => a - b)[values.length >> 1];
async function setup(bytes) {
  const lab = await createLab(bytes, memoryStorage());
  lab.seed(0, 7);
  lab.preset(4);
  assert(lab.scene(true));
  assert(lab.limits(1024, 300, 63));
  lab.resFeatures(127);
  lab.renderOptions(72, 0, 0, 0);
  assert(lab.command('/set player freefly true'));
  assert(lab.command('/tp 250,27,250'));
  assert(lab.command('/set chunks freeze true'));
  assert(lab.chunkInspect().frozen);
  const p = lab.chunkInspect().player;
  lab.step(0, 0.31 - p.yaw, -0.28 - p.pitch, 0, 0);
  return lab;
}

function hierarchy(lab, renderer, width) {
  lab.diagnostic(9, renderer, width);
  const {values} = lab.metricFrame();
  let seam = 0, n = 0;
  for (let y = 0; y < 112; ++y) {
    for (let x = width; x < 128; x += width) {
      seam += values[y * 128 + x] - values[y * 128 + x - 1];
      ++n;
    }
  }
  let firstColumnVisits = 0;
  for (let i = 0; i < values.length; i += 128) firstColumnVisits += values[i];
  return {visits: values.reduce((sum, v) => sum + v, 0), seam: n ? seam / n : null, firstColumnVisits};
}

(async () => {
  if (process.argv.length !== 4) throw new Error('Usage: node tools/benchmarks/plane_row_cache_bench.js before.wasm after.wasm');
  const labs = await Promise.all(process.argv.slice(2).map(p => setup(fs.readFileSync(p))));
  assert.deepEqual(labs[0].chunkInspect(), labs[1].chunkInspect(), 'same frozen camera and residency');
  const {player, poolUsed, poolSlots} = labs[0].chunkInspect();
  const rows = [];
  for (const [renderer, name] of [[2, 'SoA'], [3, 'AoS']]) {
    for (const width of widths) {
      const warm = labs.map(lab => lab.render(renderer, width, 8));
      assert.deepEqual(warm[0].pixels, warm[1].pixels, name + ' ' + width + ' RGB565 parity');
      labs.forEach(lab => {for (let j = 0; j < 4; ++j) lab.diagnostic(9, renderer, width);});
      const textured = [[], []], diagnostic = [[], []];
      for (let trial = 0; trial < 11; ++trial) {
        for (const i of trial % 2 ? [1, 0] : [0, 1]) {
          textured[i].push(labs[i].render(renderer, width, 5).msPerFrame);
          const t = performance.now();
          for (let j = 0; j < 5; ++j) labs[i].diagnostic(9, renderer, width);
          diagnostic[i].push((performance.now() - t) / 5);
        }
      }
      rows.push({
        renderer: name, width, rgb565Ms: textured.map(median), diagnosticMs: diagnostic.map(median),
        hierarchy: labs.map(lab => hierarchy(lab, renderer, width)),
      });
    }
  }
  console.log(JSON.stringify({
    scene: {preset: 'Riverlands', seed: 0, generator: 7, limits: labs[0].limitInfo(), poolUsed, poolSlots, player},
    sampling: '11 alternating before/after samples of five frames after warmup; median, milliseconds per frame',
    pixelParity: true, rows,
  }, null, 2));
})().catch(error => { console.error(error); process.exitCode = 1; });

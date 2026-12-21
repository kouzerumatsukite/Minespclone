'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createLab} = require('../../web/lab.js');
const {memoryStorage} = require('../../web/scene.js');

const wasm = fs.readFileSync(process.argv[2] || path.join(__dirname, '../../web/engine.wasm'));

async function setup(preset) {
  const lab = await createLab(wasm, memoryStorage());
  const river = preset === 4;
  lab.seed(0, 7);
  lab.preset(preset);
  assert(lab.scene(true));
  assert(lab.limits(river ? 1024 : 255, river ? 300 : 500, river ? 63 : 31));
  lab.resFeatures(127);
  lab.renderOptions(72, 0, 0, 0);
  assert(lab.command('/set player freefly true'));
  if (river) assert(lab.command('/tp 250,27,250'));
  assert(lab.command('/set chunks freeze true'));
  const {yaw, pitch} = lab.chunkInspect().player;
  lab.step(0, (river ? 0.31 : 0.2) - yaw, (river ? -0.28 : -0.75) - pitch, 0, 0);
  return lab;
}

function firstColumnVisits(lab, renderer, width) {
  lab.diagnostic(9, renderer, width);
  const {values} = lab.metricFrame();
  let sum = 0;
  for (let i = 0; i < values.length; i += 128) sum += values[i];
  return sum;
}

function mineCachedEdgeVoxel(lab) {
  const p = lab.chunkInspect().player;
  const hit = lab.traceRay(0, 56).events.at(-1);
  assert.equal(hit.kind, 3);
  const [x, y, z] = hit.cell;
  const dx = x + 0.5 - p.x, dy = y + 0.5 - (p.y + 1.62), dz = z + 0.5 - p.z;
  lab.step(0, Math.atan2(dz, dx) - p.yaw, Math.atan2(dy, Math.hypot(dx, dz)) - p.pitch, 0, 0);
  assert.deepEqual(lab.traceRay(64, 56).events.at(-1).cell, hit.cell);
  lab.step(0, 0, 0, 0, 1);
  assert.notDeepEqual(lab.traceRay(64, 56).events.at(-1).cell, hit.cell, 'the mining action must succeed');
  const q = lab.chunkInspect().player;
  lab.step(0, p.yaw - q.yaw, p.pitch - q.pitch, 0, 0);
}

(async () => {
  for (const [renderer, width] of [[2, 4], [3, 4], [2, 128], [3, 128]]) {
    const lab = await setup(4);
    const cold = firstColumnVisits(lab, renderer, width);
    const warm = firstColumnVisits(lab, renderer, width);
    assert(warm < cold, 'x=0 must reuse valid proofs from the preceding frame');
  }

  for (const renderer of [2, 3]) {
    const warm = await setup(3), cold = await setup(3);
    const before = warm.render(renderer, 4, 4).pixels;
    mineCachedEdgeVoxel(warm);
    mineCachedEdgeVoxel(cold);
    const after = warm.render(renderer, 4).pixels;
    assert.notEqual(after[56 * 128], before[56 * 128], 'the edit must change the leftmost pixel at y=56');
    assert.deepEqual(after, cold.render(renderer, 4).pixels, 'old material and empty proofs must not hide voxel edits');
  }
  console.log('PASS: only the left-edge history survives frames; mining invalidates its cached voxel');
})().catch(error => { console.error(error); process.exitCode = 1; });

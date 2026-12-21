'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createLab} = require('../../web/lab.js');
const {memoryStorage} = require('../../web/scene.js');

const wasm = fs.readFileSync(process.argv[2] || path.join(__dirname, '../../web/engine.wasm'));
const firstUnknown = cell => (cell & (1 << 8)) !== 0;

function captureDemand(lab) {
  const {cells} = lab.chunkInspect();
  return new Set(Array.from(cells.keys()).filter(i => firstUnknown(cells[i])));
}

async function frozenWorld() {
  const lab = await createLab(wasm, memoryStorage());
  lab.seed(0, 7);
  lab.preset(4);  // Riverlands
  assert(lab.scene(true));
  assert(lab.limits(1024, 300, 63));
  lab.resFeatures(lab.resFeatures() | 7);  // Unknown as fog, view order, ray demand
  assert(lab.command('/set player freefly true'));
  assert(lab.command('/tp 250,29,250'));
  const {yaw, pitch} = lab.chunkInspect().player;
  lab.step(0, -yaw, -0.25 - pitch, 0, 0);
  assert(lab.command('/set chunks freeze true'));
  assert(lab.chunkInspect().frozen);
  return lab;
}

(async () => {
  // Compare both histories on identical, frozen worlds. Only the first lab
  // has rendered the angle that is now behind the camera.
  const turned = await frozenWorld();
  const fresh = await frozenWorld();
  const demandFrame = lab => {
    lab.diagnostic(3, 0, 16);  // HDDA reference, shaded occupancy
    return captureDemand(lab);
  };
  const oldView = demandFrame(turned);
  for (const lab of [turned, fresh]) lab.step(0, Math.PI, 0, 0, 0);

  const second = demandFrame(turned);
  const current = demandFrame(fresh);
  assert(oldView.size > 0 && current.size > 0, 'both views must request chunks');
  assert([...oldView].some(i => !current.has(i)), 'the turn must leave requests behind');
  assert.deepEqual(turned.chunkInspect().player, fresh.chunkInspect().player);
  assert.deepEqual(second, current, 'diagnostic demand must describe only the current frame');
  assert.deepEqual(demandFrame(turned), current, 'repeated diagnostic frames must not grow demand');
  console.log('PASS: HDDA diagnostic frames discard stale ray demand after a 180° turn');
})().catch(error => { console.error(error); process.exitCode = 1; });

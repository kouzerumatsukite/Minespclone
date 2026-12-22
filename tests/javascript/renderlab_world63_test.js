'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createLab} = require('../../web/lab.js');
const Scenes = require('../../web/scene.js');

(async () => {
  const wasm = fs.readFileSync(path.join(__dirname, '../../web/engine.wasm'));
  const storage = Scenes.memoryStorage();
  const lab = await createLab(wasm, storage);
  lab.preset(3); // Superflat keeps the renderer comparison deterministic.
  assert(lab.scene(true));
  const before = lab.chunkInspect();
  const global = s => [s.offsetX + s.player.x, s.offsetZ + s.player.z];
  assert(!lab.limits(255, 1001, 256), '256 chunks is outside the supported range');
  assert(!lab.limits(255, 3845, 63), 'a wider window does not raise the pool cap');
  assert(lab.limits(255, 1001, 63));
  assert.deepEqual(lab.limitInfo().slice(0, 4), [255, 1001, 63, 1001]);
  const wide = lab.chunkInspect();
  assert.equal(wide.cells.length, 15876);
  assert.deepEqual(global(wide), global(before), 'resize preserves global position');
  assert(lab.command('/tp 260,26,260'));
  assert.match(lab.consoleRead(), /OK teleport local position/);
  lab.step(0, 0.3, -0.65);
  const cam = lab.chunkInspect().player;
  assert(cam.x > 255 && cam.z > 255);
  lab.renderOptions(72, 0, 0, 0);
  const soa = lab.render(2, 16), aos = lab.render(3, 16);
  assert.deepEqual(soa.pixels, aos.pixels, 'Plane SoA and AoS agree above x/z=255');
  assert.deepEqual(lab.render(4,16).pixels,aos.pixels,'H-Sweep agrees above x/z=255');
  for (const kind of [2, 3]) {
    const rays = lab.tracePlaneSlice('Y', 56, 16, kind);
    assert(rays.some(r => r.events.some(e => e.kind === 3 && e.cell[0] > 255 && e.cell[2] > 255)),
      'Plane ' + kind + ' must hit real terrain beyond the old byte-coordinate limit');
  }
  assert(lab.saveScene());
  const files = {};
  for (let i = 0; i < storage.length; ++i) {
    const key = storage.key(i);
    if (key.startsWith('minespclone:v59:')) files[key.slice('minespclone:v59:'.length)] = storage.getItem(key);
  }
  const scene = await Scenes.fromLegacy({version: 1, files, limits: [1024, 1001, 63]}, wasm, createLab);
  assert.equal(scene.world.columns, 63);
  assert.deepEqual(scene.settings.limits, [1024, 1001, 63]);

  // A high voxel near the saved camera, but nowhere near the test ray, keeps
  // the renderer's upper Y bounds from rejecting the long horizontal row.
  const snapshot = lab.chunkInspect();
  const high = new Uint8Array(256);
  high[6 * 64 / 2] = 2; // stone at local (0,6,0) of subchunk 3, i.e. y=30
  scene.chunks.set(Scenes.key(Math.floor((snapshot.offsetX + cam.x) / 8), 3,
    Math.floor((snapshot.offsetZ + cam.z) / 8)), high);
  const longLab = await createLab(wasm, Scenes.memoryStorage(Scenes.toLegacy(scene, lab).files));
  assert(longLab.scene(false));
  assert(!longLab.limits(1025, 1001, 63));
  assert(longLab.limits(1024, 1001, 63));
  assert.equal(longLab.limitInfo()[0], 1024);
  const current = longLab.chunkInspect().player;
  longLab.step(0, -current.yaw, -current.pitch);
  assert(longLab.command('/tp 4.25,26,4.25'));
  longLab.renderOptions(72, 0, 0, 0);
  longLab.resFeatures(longLab.resFeatures() & ~1);
  const axial = longLab.traceRay(64, 56);
  assert(axial.steps > 255 && axial.steps <= 1024, JSON.stringify(axial.events.at(-1)));
  assert(axial.events.every(e => e.cell[1] === 27 && e.cell[2] === 4));
  assert.equal(axial.events.at(-1).kind, 4);
  assert.equal(axial.events.at(-1).cell[0], 504);
  for (const kind of [1, 2, 3]) {
    const trace = kind === 1 ? longLab.traceSweepSlice('Y', 56, 0, 16) : longLab.tracePlaneSlice('Y', 56, 16, kind);
    assert(trace[64].steps > 255 && trace[64].steps <= 1024, 'renderer '+kind+' actually traverses past 255 steps');
    assert(!trace[64].truncated, 'renderer '+kind+' keeps the complete long trace');
  }
  assert.equal(longLab.diagnostic(8,4,16)[56*128+64],longLab.diagnostic(8,3,16)[56*128+64],'H-Sweep preserves long axial event count');
  // The budget, not the underlying 8-bit boundary, cuts a ray at 300.
  assert(longLab.limits(300, 1001, 63));
  assert.equal(longLab.traceRay(64, 56).steps, 300);
  assert.equal(longLab.tracePlaneSlice('Y', 56, 16, 2)[64].steps, 300);
  assert.equal(longLab.tracePlaneSlice('Y', 56, 16, 3)[64].steps, 300);
  assert.equal(longLab.diagnostic(8,4,16)[56*128+64],longLab.diagnostic(8,3,16)[56*128+64],'H-Sweep respects 300-step axial budget');
  const encoded = await Scenes.encode(scene, lab);
  const decoded = await Scenes.decode(encoded.code, wasm, createLab);
  const restored = await createLab(wasm, Scenes.memoryStorage(Scenes.toLegacy(decoded, lab).files));
  assert(restored.scene(false));
  assert(restored.limits(...decoded.settings.limits));
  assert.deepEqual(global(restored.chunkInspect()), global(lab.chunkInspect()));
  assert.equal(restored.chunkInspect().cols, 63);
  assert.equal(restored.limitInfo()[0], 1024);
  assert(restored.limits(255, 1001, 31));
  assert.equal(restored.chunkInspect().cells.length, 3844);
  console.log('PASS: 63-column resize, inspector, wide Plane coordinates, long rays on all five renderers, scene round trip and resize back.');
})().catch(error => { console.error(error); process.exitCode = 1; });

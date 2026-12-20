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
  assert(!lab.limits(255, 1001, 64), '64 chunks is outside the supported range');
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
  const scene = await Scenes.fromLegacy({version: 1, files, limits: [255, 1001, 63]}, wasm, createLab);
  assert.equal(scene.world.columns, 63);
  assert.equal(scene.settings.limits[2], 63);
  const encoded = await Scenes.encode(scene, lab);
  const decoded = await Scenes.decode(encoded.code, wasm, createLab);
  const restored = await createLab(wasm, Scenes.memoryStorage(Scenes.toLegacy(decoded, lab).files));
  assert(restored.scene(false));
  assert(restored.limits(...decoded.settings.limits));
  assert.deepEqual(global(restored.chunkInspect()), global(lab.chunkInspect()));
  assert.equal(restored.chunkInspect().cols, 63);
  assert(restored.limits(255, 1001, 31));
  assert.equal(restored.chunkInspect().cells.length, 3844);
  console.log('PASS: 63-column resize, inspector, wide Plane coordinates, scene round trip and resize back.');
})().catch(error => { console.error(error); process.exitCode = 1; });

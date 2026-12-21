'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createLab} = require('../../web/lab.js');
const Scenes = require('../../web/scene.js');

(async () => {
  const web = path.resolve(__dirname, '../../web');
  const html = fs.readFileSync(path.join(web, 'renderlab.html'), 'utf8');
  for (const id of ['worldCols', 'worldColsValue']) {
    assert.match(html, new RegExp('id="'+id+'"[^>]*max="255"'));
  }
  const wasm = fs.readFileSync(path.join(web, 'engine.wasm'));
  const storage = Scenes.memoryStorage();
  const lab = await createLab(wasm, storage);
  lab.preset(3);
  assert(lab.scene(true));
  const global = s => [s.offsetX + s.player.x, s.offsetZ + s.player.z];
  const before = global(lab.chunkInspect());
  assert(!lab.limits(255, 64, 256));
  assert(lab.limits(255, 64, 255));
  assert.deepEqual(lab.limitInfo().slice(0, 4), [255, 64, 255, 64]);
  const wide = lab.chunkInspect();
  assert.equal(wide.cells.length, 260100);
  assert.deepEqual(global(wide), before);
  assert(lab.command('/tp 1252,9,1252'));
  assert.match(lab.consoleRead(), /OK teleport local position/);
  lab.step(0, 0.3, -0.65);
  for (let i = 0; i < 24; ++i) lab.step(0, 0, 0);
  const high = lab.chunkInspect();
  assert(high.player.x > 1024 && high.player.z > 1024);

  lab.renderOptions(72, 0, 0, 0);
  for (const mode of [0, 1, 2, 3]) assert.equal(lab.render(mode, 16).pixels.length, 128*112);
  assert.deepEqual(lab.render(2, 16).pixels, lab.render(3, 16).pixels);
  for (const mode of [2, 3]) {
    const rays = lab.tracePlaneSlice('Y', 56, 16, mode);
    assert(rays.some(r => r.events.some(e => e.kind === 3 && e.cell[0] > 1024 && e.cell[2] > 1024)),
      'Plane ' + mode + ' hits terrain above the previous packed coordinate range');
  }
  assert(lab.saveScene());
  const files = {};
  for (let i = 0; i < storage.length; ++i) {
    const name = storage.key(i);
    if (name.startsWith('minespclone:v59:')) files[name.slice('minespclone:v59:'.length)] = storage.getItem(name);
  }
  const scene = await Scenes.fromLegacy({version: 1, files, limits: [255, 64, 255]}, wasm, createLab);
  const encoded = await Scenes.encode(scene, lab);
  const decoded = await Scenes.decode(encoded.code, wasm, createLab);
  assert.equal(decoded.world.columns, 255);
  assert.deepEqual(decoded.settings.limits, [255, 64, 255]);
  const restored = await createLab(wasm, Scenes.memoryStorage(Scenes.toLegacy(decoded, lab).files));
  assert(restored.scene(false));
  assert.deepEqual(global(restored.chunkInspect()), global(high));
  assert(restored.limits(255, 64, 31));
  assert.equal(restored.chunkInspect().cells.length, 3844);
  console.log('PASS: 255-column UI limits, WASM resize/inspection, rendering, portable scene round trip and resize back');
})().catch(error => { console.error(error); process.exitCode = 1; });

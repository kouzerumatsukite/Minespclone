'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createLab} = require('../../web/lab.js');
const {memoryStorage} = require('../../web/scene.js');

(async () => {
  const lab = await createLab(fs.readFileSync(path.join(__dirname, '../../web/engine.wasm')), memoryStorage());
  assert.equal(lab.chunkInspect().ram.allocated, 0);
  lab.preset(4); // Riverlands contains both compact and extended chunks.
  assert(lab.scene(true));
  function check() {
    const s = lab.chunkInspect(), r = s.ram;
    const n = s.cols * s.cols;
    // The three evicted-lately bitmaps moved to the load guard block, counted in otherAllocations.
    assert.equal(r.windowMetadata, n * (12 + 2 + 1) + Math.ceil(n * s.subY / 8) + Math.ceil(n / 8));
    assert.equal(r.compactBytes, 240);
    assert.equal(r.extendedBytes, 360);
    let compact = 0, extended = 0, binary = 0, inline = 0;
    for (let i = 0; i < s.cells.length; ++i) {
      if ((s.cells[i] & 3) !== 3) continue;
      const column = Math.floor(i / s.subY);
      const vox = lab.chunkVoxels(column % s.cols, i % s.subY, Math.floor(column / s.cols));
      assert(vox);
      if (s.cells[i] & 1024) { ++inline; continue; }
      if (s.cells[i] & 512) { ++binary; continue; }
      const isExtended = new Set(vox).size > 4;
      assert.equal(!!(s.cells[i] & 64), isExtended);
      if (isExtended) ++extended; else ++compact;
    }
    assert.equal(r.compact, compact);
    assert.equal(r.extended, extended);
    assert.equal(r.binary, binary);
    assert.equal(r.inlineCount, inline);
    assert.equal(r.poolOccupied, binary * 120 + compact * 240 + extended * 360);
    assert(r.poolOccupied <= r.poolAllocated);
    assert.equal(r.allocated, r.poolAllocated + r.windowMetadata + r.otherAllocations);
    assert.equal(r.linearBytes, r.allocated + r.staticStackReserved);
    assert.equal(r.linearBytes % 65536, 0);
    return r;
  }
  const initial = check();
  assert(initial.compact > 0 && initial.extended > 0 && initial.binary > 0);
  assert(lab.limits(255, 96, 63));
  const before = check();
  assert.equal(before.poolAllocated, 96 * 240);
  assert(lab.limits(255, 64, 255));
  const wide = check();
  assert.equal(lab.chunkInspect().poolSlots, 64);
  assert.equal(wide.poolAllocated, 96 * 240, 'shrinking retains the actually allocated slab');
  assert.equal(wide.linearBytes, before.linearBytes, 'preallocated arenas are already included in the module total');
  lab.render(2, 16);
  assert(check().otherAllocations > wide.otherAllocations, 'working lane memory is counted');
  console.log('PASS: actual chunk formats and bytes, metadata, retained pool capacity, renderer allocation, and WASM total');
})().catch(error => { console.error(error); process.exitCode = 1; });

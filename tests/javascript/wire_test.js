const fs = require('fs'), assert = require('assert/strict');
const {createLab} = require('./lab'), S = require('./scene');

(async () => {
  const lab = await createLab(fs.readFileSync('engine.wasm'), S.memoryStorage());
  lab.preset(4);
  assert(lab.scene(true));
  lab.renderOptions(72, 0, 0, 1);
  // Both plane layouts now ship in one module (2 = SoA, 3 = AoS).
  for (const [m,w] of [[0,4], [1,32], ...[2,3].flatMap(m => [4,8,16,32].map(w => [m,w]))]) {
    const before = lab.render(m,w).pixels;
    const wire = lab.diagnostic(27,m,w), faces = lab.diagnostic(28,m,w);
    const black = 0xff000000;
    assert(wire.every(v => v >>> 24 === 255));
    assert(wire.some(v => v !== black) && wire.some(v => v === black));
    const cell = ray => {
      const hit = ray.events.at(-1);
      return hit.kind === 3 ? hit.cell.join(',') : 'miss';
    };
    const row = y => m === 0 ? Array.from({length:128}, (_,x) => lab.traceRay(x,y))
      : m === 1 ? lab.traceSweepSlice('Y',y,0,w) : lab.tracePlaneSlice('Y',y,w,m);
    for (const y of [1,28,56,84,111]) {
      const p = row(y-1).map(cell), q = row(y).map(cell);
      for (let x=0; x<128; x++) {
        // Wireframe adds tile boundaries to the coloured face edges.
        const i = y*128+x;
        const edge = faces[i] !== black || (x>0 && q[x] !== q[x-1]) || q[x] !== p[x];
        assert.equal(wire[i] !== black, edge, `renderer ${m} width ${w} at ${x},${y}`);
      }
    }
    assert.deepEqual(lab.render(m,w).pixels, before);
    console.log('PASS', m, w, '640 reference pixels');
  }
})().catch(e => { console.error(e); process.exitCode=1; });

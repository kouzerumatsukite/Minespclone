'use strict';
// Render Lab split layout (V64bq): each pane's minimum width is measured from its contents, and
// stacking and the divider limits follow those measurements. Runs the page's own split layout
// source against fake elements whose overflow width is set by the test; not browser layout.

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const html = fs.readFileSync(path.resolve(__dirname, '../../web/renderlab.html'), 'utf8');
const first = html.indexOf("const playLayout = $('playLayout');");
const last = html.indexOf('function setConsoleOpen(', first);
assert(first !== -1 && last > first, 'split layout source not found');
const source = html.slice(first, last);

const PAD_RIGHT = 12, BORDER = 1;
class FakeElement {
  constructor(id) {
    this.id = id;
    this.hidden = false;
    this.attrs = {};
    this.vars = {};
    this.contentMin = 0;   // furthest descendant edge when the pane is laid out at zero width
    this.width = 0;        // current layout width
    const vars = this.vars;
    this.style = { flex: '', width: '', minWidth: '', maxWidth: '', setProperty(k, v) { vars[k] = v; } };
    this.classList = { toggle() {}, add() {}, remove() {} };
  }
  get offsetWidth() { return this.width; }
  get scrollWidth() { return this.style.width === '0px' ? this.contentMin : this.width; }
  getBoundingClientRect() { return { left: 0, top: 0, width: this.width, height: 10 }; }
  setAttribute(k, v) { this.attrs[k] = String(v); }
  addEventListener() {}
  setPointerCapture() {}
}
const els = {};
for (const id of ['playLayout', 'leftGroup', 'rightGroup', 'splitLeft', 'splitMain', 'splitRight',
  'wsConsole', 'viewportCard', 'rayLab', 'chunkLab', 'wsConsoleOutput']) els[id] = new FakeElement(id);
for (const id of ['splitLeft', 'splitMain', 'splitRight']) els[id].width = 10;

const context = vm.createContext({
  $: id => els[id],
  document: {},
  window: { addEventListener() {} },
  localStorage: { getItem: () => null, setItem() {} },
  getComputedStyle: () => ({ paddingRight: PAD_RIGHT + 'px', borderLeftWidth: BORDER + 'px', borderRightWidth: BORDER + 'px' }),
  setTimeout, clearTimeout,
  rayInspector: null, chunkInspector: null
});
vm.runInContext(source, context);
const run = code => vm.runInContext(code, context);
const extra = PAD_RIGHT + 2 * BORDER;

// Contents that cannot wrap or shrink: console 300, viewport 280, ray 400, chunk 350 px.
Object.assign(els.wsConsole, { contentMin: 300 });
Object.assign(els.viewportCard, { contentMin: 280 });
Object.assign(els.rayLab, { contentMin: 400 });
Object.assign(els.chunkLab, { contentMin: 350 });
const layout = width => { els.playLayout.width = width; run('refreshPaneLayout()'); };
const stacked = () => [els.playLayout, els.leftGroup, els.rightGroup].map(e => e.attrs['data-stacked']).join('');

layout(1500);
assert.deepEqual(JSON.parse(run('JSON.stringify(paneMins)')),
  { wsConsole: 300 + extra, viewportCard: 280 + extra, rayLab: 400 + extra, chunkLab: 350 + extra });
for (const id of ['wsConsole', 'viewportCard', 'rayLab', 'chunkLab']) {
  const s = els[id].style;
  assert.deepEqual([s.flex, s.width, s.minWidth, s.maxWidth], ['', '', '', ''], `${id} style restored after measuring`);
}
const needLeft = 300 + extra + 10 + 280 + extra, needRight = 400 + extra + 10 + 350 + extra;
assert.equal(run("branchNeed('left')"), needLeft);
assert.equal(run("branchNeed('right')"), needRight);

// Wide enough for all four side by side (needs needLeft + 10 + needRight = 1416).
assert.equal(stacked(), '000');
assert.equal(els.leftGroup.vars['--rl-min'], needLeft + 'px');
assert.equal(els.rayLab.vars['--rl-min'], 400 + extra + 'px');
layout(needLeft + 10 + needRight);
assert.equal(stacked(), '000', 'exactly the needed width still fits');

// Groups stack first; each group keeps its two panes side by side while its row is wide enough.
layout(needLeft + 10 + needRight - 1);
assert.equal(stacked(), '100');
assert.equal(els.leftGroup.vars['--rl-min'], '0px', 'a group alone on its row has no minimum');
layout(700);
assert.equal(stacked(), '101', 'right group needs 788 px, left group 618 px');
assert.equal(els.rayLab.vars['--rl-min'], '0px');
assert.equal(els.wsConsole.vars['--rl-min'], 300 + extra + 'px');
layout(500);
assert.equal(stacked(), '111');

// A panel that gains a wider control moves the stacking point without retuning anything.
els.rayLab.contentMin = 600;
layout(1500);
assert.equal(stacked(), '100', 'ray inspector grew to 614 px, so 1500 px no longer fits');
els.rayLab.contentMin = 400;
layout(1500);
assert.equal(stacked(), '000');

// A hidden pane needs nothing; a group with one pane needs only that pane.
els.chunkLab.hidden = true;
layout(1100);
assert.equal(run('paneMins.chunkLab'), 0);
assert.equal(run("branchNeed('right')"), 400 + extra);
assert.equal(stacked(), '000', '618 + 10 + 414 fits in 1100');
assert.equal(els.rayLab.vars['--rl-min'], '0px', 'a pane alone in its group has no minimum');
els.chunkLab.hidden = false;
layout(1500);

// Divider limits stop each side at its measured minimum (plus 1 px), inside 15..85.
const [mainLo, mainHi] = run("splitLimits('main')");
const avail = 1500 - 10;
assert(Math.abs(mainLo - (needLeft + 1) / avail * 100) < 1e-9);
assert(Math.abs(mainHi - (100 - (needRight + 1) / avail * 100)) < 1e-9);
els.leftGroup.width = 700;
const [leftLo, leftHi] = run("splitLimits('left')");
assert(Math.abs(leftLo - (300 + extra + 1) / 690 * 100) < 1e-9);
assert(Math.abs(leftHi - (100 - (280 + extra + 1) / 690 * 100)) < 1e-9);
els.leftGroup.width = 3000;
assert.deepEqual(Array.from(run("splitLimits('left')")), [15, 85], 'small minimums keep the plain range');
els.leftGroup.width = 400;
assert.deepEqual(Array.from(run("splitLimits('left')")), [15, 85], 'no position fits both: plain range');

// A drag past the limit stops at it.
run("moveSplit('main', 5)");
assert(Math.abs(run('splitRatios.main') - mainLo) < 1e-9);
run("moveSplit('main', 95)");
assert(Math.abs(run('splitRatios.main') - mainHi) < 1e-9);

// Repeated layout passes with nothing changed write nothing (the pane observer would see writes).
let writes = 0;
for (const e of Object.values(els)) {
  const set = e.setAttribute.bind(e), prop = e.style.setProperty;
  e.setAttribute = (k, v) => { writes++; set(k, v); };
  e.style.setProperty = (k, v) => { writes++; prop(k, v); };
}
run('applyPaneStacking()');
run('applyPaneStacking()');
assert.equal(writes, 0);

console.log(`PASS: Render Lab pane minimums measured from contents (${needLeft} + ${needRight} px), stacking order, drag limits`);

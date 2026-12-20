'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const createSim = require('../../web/sim.js');

const web = path.resolve(__dirname, '../../web');
const html = fs.readFileSync(path.join(web, 'simulator.html'), 'utf8');
const toolbar = html.slice(html.indexOf('<div class="toolbar">'), html.indexOf('<div class="screen fit"'));
assert(toolbar.indexOf('<p id="status"') >= 0 && toolbar.indexOf('<p id="status"') < toolbar.indexOf('<button'),
  'display and RAM status comes before the toolbar buttons');
const controls = toolbar.slice(toolbar.indexOf('aria-label="Controls"'));
assert.deepEqual([...controls.matchAll(/<button id="([^"]+)"/g)].map(match => match[1]),
  ['backMenu', 'lookLock', 'lookDrag', 'toggleTouch'], 'controls row and keyboard tab order');
assert.match(html, /<kbd>M<\/kbd> <kbd>Backspace<\/kbd>/, 'both menu shortcuts appear in the Controls guide');
assert.match(toolbar.slice(0, toolbar.indexOf('aria-label="Screen"')),
  /aria-label="Device"[\s\S]*data-ram[\s\S]*id="toggleNoSdk"/);
assert.match(toolbar.slice(toolbar.indexOf('aria-label="Screen"'), toolbar.indexOf('aria-label="Controls"')),
  /data-screen[\s\S]*id="zoomOut"[\s\S]*id="zoomFit"[\s\S]*id="zoomIn"/);
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const wasmBinary = fs.readFileSync(path.join(web, 'sim.wasm'));
const storageKey = 'minespclone:sim:look';

async function start({ touch = false, storage = new Map() } = {}) {
  let ready;
  const firstFrame = new Promise(resolve => { ready = resolve; });
  const callbacks = {}, captures = new Set(), look = [];
  let requests = 0, mines = 0, places = 0, menus = 0, rejectLock = false;
  const makeElement = () => {
    const classes = new Set(), listeners = {}, attrs = {};
    return {
      style: {}, attrs, classes, listeners, focus() {},
      classList: {
        toggle: (name, on) => on ? classes.add(name) : classes.delete(name),
        add: name => classes.add(name), remove: name => classes.delete(name)
      },
      setAttribute: (name, value) => { attrs[name] = value; },
      addEventListener: (name, callback) => { listeners[name] = callback; },
      setPointerCapture: id => { captures.add(id); },
      hasPointerCapture: id => captures.has(id),
      releasePointerCapture: id => { captures.delete(id); },
      getContext: () => ({
        createImageData: (w, h) => ({ data: new Uint8ClampedArray(w * h * 4) }),
        putImageData() {}
      })
    };
  };
  const els = Object.fromEntries([...html.matchAll(/\bid="([^"]+)"/g)].map(m => [m[1], makeElement()]));
  els.screen.getBoundingClientRect = () => ({ width: 320 }); // Fit shows the 128px canvas at 2.5×.
  const doc = {
    pointerLockElement: null, querySelectorAll: () => [], getElementById: id => els[id],
    addEventListener: (name, callback) => { callbacks[name] = callback; },
    exitPointerLock() { this.pointerLockElement = null; callbacks.pointerlockchange(); }
  };
  els.screen.requestPointerLock = () => { requests++; if (rejectLock) return Promise.reject(new Error('Denied')); };
  const vmContext = {
    window: { matchMedia: () => ({ matches: touch }) },
    navigator: { maxTouchPoints: touch ? 1 : 0 },
    document: doc, location: { search: '' }, URLSearchParams, performance, console,
    localStorage: { getItem: key => storage.get(key), setItem: (key, value) => storage.set(key, value) },
    addEventListener: (name, callback) => { callbacks[name] = callback; },
    requestAnimationFrame: resolveFrame => { ready(resolveFrame); return 1; },
    async createSim(opts) {
      const mod = await createSim({ ...opts, wasmBinary });
      // This host test uses the real simulator with an in-memory filesystem.
      delete mod.FS.filesystems.IDBFS;
      delete mod.IDBFS;
      const wrap = (name, record) => {
        let original = mod[name];
        const wrapper = (...args) => {
          record(...args);
          const result = original(...args);
          // Emscripten swaps its lazy export wrapper for the real function on first call.
          if (mod[name] !== wrapper) original = mod[name];
          mod[name] = wrapper;
          return result;
        };
        mod[name] = wrapper;
      };
      wrap('_sim_look', (...args) => look.push(args));
      wrap('_sim_mine', () => mines++);
      wrap('_sim_place', () => places++);
      wrap('_sim_menu', () => menus++);
      return mod;
    }
  };
  await vm.runInNewContext(script, vmContext);
  let timeout;
  const frame = await Promise.race([
    firstFrame,
    new Promise((_, reject) => { timeout = setTimeout(() => reject(new Error(els.status.textContent)), 5000); })
  ]).finally(() => clearTimeout(timeout));
  assert.match(els.status.textContent, /^TFT 128×128/, 'real WASM did not boot');
  frame();
  assert.equal(els.screen.width, 128);
  const send = (event, data = {}) => els.screen.listeners[event]({
    pointerId: 1, pointerType: 'mouse', clientX: 12, clientY: 20, button: 0,
    movementX: 0, movementY: 0, preventDefault() {}, ...data
  });
  return {
    els, send, look, captures,
    requests: () => requests, mines: () => mines, places: () => places, menus: () => menus,
    keyDown(code, overrides = {}) {
      let prevented = false;
      callbacks.keydown({
        code, target: { tagName: 'CANVAS' }, preventDefault() { prevented = true; }, ...overrides
      });
      return prevented;
    },
    blur: () => callbacks.blur(), denyLock: () => { rejectLock = true; },
    grantLock: () => { doc.pointerLockElement = els.screen; callbacks.pointerlockchange(); },
    locked: () => doc.pointerLockElement === els.screen
  };
}

(async () => {
  const settings = new Map([['minespclone:sim:zoom', '8']]);
  const sim = await start({ storage: settings });
  const { els, send, look, captures } = sim;
  assert.equal(els.lookLock.attrs['aria-pressed'], 'true', 'desktop starts in Mouse lock');
  assert.equal(els.zoomFit.textContent, '5×', 'old 8× setting clamps to the new maximum');
  els.zoomFit.onclick();
  assert.equal(els.zoomFit.textContent, 'Fit');
  assert.equal(els.zoomFit.attrs['aria-pressed'], 'true');
  els.zoomOut.onclick();
  assert.equal(els.screen.style.width, '256px', 'Fit steps down to 2×');
  assert.equal(els.zoomFit.textContent, '2×');
  els.zoomOut.onclick();
  assert.equal(els.screen.style.width, '128px');
  assert.equal(els.zoomOut.disabled, true);
  assert.equal(els.zoomFit.textContent, '1×');
  els.zoomFit.onclick();
  assert.equal(els.screen.style.width, '');
  els.zoomIn.onclick();
  assert.equal(els.screen.style.width, '384px', 'Fit steps up to 3×');
  for (let step = 4; step <= 5; step++) {
    els.zoomIn.onclick();
    assert.equal(els.zoomFit.textContent, step + '×');
  }
  assert.equal(els.screen.style.width, '640px');
  assert.equal(els.zoomIn.disabled, true);
  assert.equal(settings.get('minespclone:sim:zoom'), '5');
  sim.denyLock();
  send('pointerdown');
  assert.equal(sim.requests(), 1);
  send('pointermove', { clientX: 13 });
  assert.deepEqual(look.pop(), [4, -0]);
  send('pointerup');
  await Promise.resolve(); // denied request is handled without an unhandled rejection

  els.lookDrag.onclick();
  assert.equal(els.lookDrag.attrs['aria-pressed'], 'true');
  assert.equal(els.lookLock.attrs['aria-pressed'], 'false');
  assert.equal(settings.get(storageKey), 'drag');
  sim.grantLock();
  assert.equal(sim.locked(), false, 'late lock success cannot strand Drag mode');
  send('pointermove', { clientX: 100 });
  assert.equal(look.length, 0, 'hover must not turn');
  send('pointerdown');
  assert(captures.has(1), 'drag keeps tracking beyond the canvas');
  assert(els.screen.classes.has('look-dragging'));
  send('pointerdown', { pointerId: 2, pointerType: 'touch' });
  send('pointermove', { pointerId: 2, clientX: 100 });
  assert.equal(look.length, 0, 'second finger must not replace the active pointer');
  send('pointermove', { clientX: 22, clientY: 25 });
  assert.deepEqual(look.pop(), [36, -16]);
  send('pointerup');
  assert(!captures.has(1));
  send('pointermove', { clientX: 120 });
  assert.equal(look.length, 0);
  send('pointerdown');
  send('pointercancel');
  send('pointermove', { clientX: 120 });
  assert.equal(look.length, 0);
  send('pointerdown');
  send('lostpointercapture');
  send('pointermove', { clientX: 120 });
  assert.equal(look.length, 0);
  send('pointerdown');
  sim.blur();
  assert(!captures.has(1));
  send('pointermove', { clientX: 120 });
  assert.equal(look.length, 0);
  assert.equal(sim.requests(), 1, 'Drag mode never requests pointer lock');
  assert.equal(sim.mines(), 0, 'dragging does not mine');
  els.backMenu.onclick();
  assert.equal(sim.menus(), 1, 'toolbar remains usable');
  assert.equal(sim.keyDown('KeyM'), true);
  assert.equal(sim.keyDown('Backspace'), true);
  assert.equal(sim.menus(), 3, 'M and Backspace use the same menu action as the toolbar');
  assert.equal(sim.keyDown('Backspace', { repeat: true }), true);
  assert.equal(sim.keyDown('Backspace', { target: { tagName: 'INPUT' } }), false);
  assert.equal(sim.keyDown('Backspace', { target: { tagName: 'DIV', isContentEditable: true } }), false);
  assert.equal(sim.keyDown('Backspace', { altKey: true }), false);
  assert.equal(sim.menus(), 3, 'repeats, editing and browser shortcuts must not open the menu');
  const reloaded = await start({ storage: settings });
  assert.equal(reloaded.els.screen.style.width, '640px', 'fixed zoom survives reload');
  assert.equal(reloaded.els.lookDrag.attrs['aria-pressed'], 'true', 'mode survives reload');

  send('pointerdown');
  els.lookLock.onclick();
  assert(!captures.has(1), 'switching modes cancels the active drag');
  send('pointerdown');
  assert.equal(sim.requests(), 2);
  sim.grantLock();
  assert(sim.locked());
  send('pointermove', { movementX: 10, movementY: 5 });
  assert.deepEqual(look.pop(), [32, -14]);
  send('pointerdown');
  send('pointerdown', { button: 2 });
  assert.equal(sim.mines(), 1);
  assert.equal(sim.places(), 1);
  els.lookDrag.onclick();
  assert(!sim.locked());

  const touch = await start({ touch: true });
  assert.equal(touch.els.lookDrag.attrs['aria-pressed'], 'true');
  assert.equal(touch.els.touchControls.hidden, false);
  touch.els.lookLock.onclick();
  touch.send('pointerdown', { pointerType: 'touch' });
  touch.send('pointermove', { pointerType: 'touch', clientX: 22, clientY: 25 });
  assert.deepEqual(touch.look.pop(), [36, -16]);
  assert.equal(touch.requests(), 0, 'native touch still drags even with Mouse lock selected');
  console.log('PASS: simulator drag gestures, cancellation, persistence, unlocked toolbar, desktop pointer lock and native touch (real WASM, simulated DOM).');
})().catch(error => { console.error(error); process.exitCode = 1; });

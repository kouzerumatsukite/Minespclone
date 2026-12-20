'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const html = fs.readFileSync(path.resolve(__dirname, '../../web/renderlab.html'), 'utf8');
function source(start, end) {
  const first = html.indexOf(start);
  const last = html.indexOf(end, first);
  assert(first !== -1 && last > first, 'console source not found');
  return html.slice(first, last);
}
const times = [new Date(2026, 11, 21, 1, 24, 22, 7), new Date(2026, 11, 21, 1, 24, 22, 999),
  new Date(2026, 11, 21, 1, 24, 23, 0)];
class Clock extends Date {
  constructor() { super(times.shift().getTime()); }
}

const context = vm.createContext({
  Date: Clock, $: () => ({}), consoleRender() {}
});
const rows = vm.runInContext(`
  const consoleEntries = [];
  let consoleShowTime = true, consoleAutoScroll = false;
  ${source('const consoleStamp =', 'function consoleAppend(')}
  ${source('const consoleFormatEntry =', 'let consoleStatusTimer')}
  consoleAppendBatch([]);
  consoleAppendBatch([{line:'first'}, {line:'second'}]);
  consoleAppendBatch([{line:'last ms'}]);
  consoleAppendBatch([{line:'next second'}]);
  const withTime = consoleEntries.map(consoleFormatEntry);
  consoleShowTime = false;
  JSON.stringify([withTime, consoleEntries.map(consoleFormatEntry)]);
`, context);
assert.deepEqual(JSON.parse(rows), [
  ['[01:24:22.007] first', '[01:24:22.007] second', '[01:24:22.999] last ms', '[01:24:23.000] next second'],
  ['first', 'second', 'last ms', 'next second']
]);
assert.equal(times.length, 0, 'one clock read per nonempty batch');
console.log('PASS: Render Lab timestamps, millisecond padding, rollover, batching, and exports.');

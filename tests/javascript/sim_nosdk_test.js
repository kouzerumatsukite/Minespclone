'use strict';
const assert = require('assert');
const { createSim } = require('../../web/sim-nosdk.js');

// Minimal in-memory mock of IndexedDB sufficient for IDBFS syncfs tests.
function makeMockIndexedDB() {
  const databases = new Map();
  function fire(fn, arg) {
    if (typeof fn === 'function') queueMicrotask(() => fn(arg));
  }
  return {
    open(name) {
      const req = { onupgradeneeded: null, onsuccess: null, onerror: null, result: null };
      queueMicrotask(() => {
        let state = databases.get(name);
        const isNew = !state;
        if (!state) {
          state = { stores: new Map() };
          databases.set(name, state);
        }
        const db = {
          objectStoreNames: {
            contains: (s) => state.stores.has(s),
          },
          createObjectStore: (s) => {
            const store = new Map();
            state.stores.set(s, store);
            return {
              indexNames: { contains: () => true },
              createIndex: () => {},
            };
          },
          transaction: (storeNames, _mode) => {
            const tx = {
              oncomplete: null,
              onerror: null,
              onabort: null,
              objectStore: (s) => {
                const map = state.stores.get(s);
                return {
                  openCursor: () => {
                    const creq = { onsuccess: null, onerror: null };
                    const entries = Array.from(map.entries());
                    let idx = 0;
                    const step = () => {
                      if (idx < entries.length) {
                        const [key, value] = entries[idx++];
                        fire(creq.onsuccess, {
                          target: { result: { key, value, continue: step } },
                        });
                      } else {
                        fire(creq.onsuccess, { target: { result: null } });
                      }
                    };
                    queueMicrotask(step);
                    return creq;
                  },
                  getAllKeys: () => {
                    const kreq = { onsuccess: null, result: Array.from(map.keys()) };
                    queueMicrotask(() => {
                      kreq.onsuccess?.({ target: kreq });
                      queueMicrotask(() => fire(tx.oncomplete, {}));
                    });
                    return kreq;
                  },
                  put: (val, key) => { map.set(key, val); },
                  delete: (key) => { map.delete(key); },
                };
              },
            };
            return tx;
          },
        };
        req.result = db;
        if (isNew && typeof req.onupgradeneeded === 'function') {
          req.onupgradeneeded({
            target: {
              result: db,
              transaction: { objectStore: (s) => ({ indexNames: { contains: () => true }, createIndex: () => {} }) },
            },
          });
        }
        fire(req.onsuccess, { target: req });
      });
      return req;
    },
  };
}

// Hand-assembled minimal WASM module that imports WASI memory-free functions,
// exports memory, _initialize, malloc, free, sim_boot, sim_serial, sim_take_log.
function buildMinimalWasm() {
  // Magic + version
  const header = [0x00, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00];
  const uleb = (n) => {
    const out = [];
    do { let b = n & 0x7f; n >>= 7; if (n) b |= 0x80; out.push(b); } while (n);
    return out;
  };
  const sec = (id, payload) => [id, ...uleb(payload.length), ...payload];
  const str = (s) => {
    const b = Buffer.from(s, 'utf8');
    return [...uleb(b.length), ...b];
  };

  // Types:
  // 0: () -> ()
  // 1: (i32) -> i32
  // 2: (i32) -> ()
  // 3: (i32, f64) -> ()
  // 4: () -> i32
  const types = sec(1, [
    5,
    0x60, 0, 0,
    0x60, 1, 0x7f, 1, 0x7f,
    0x60, 1, 0x7f, 0,
    0x60, 2, 0x7f, 0x7c, 0,
    0x60, 0, 1, 0x7f,
  ]);

  // Function declarations:
  // 0: _initialize (type 0)
  // 1: malloc (type 1) -> returns 1024
  // 2: free (type 2) -> nop
  // 3: sim_boot (type 3) -> nop
  // 4: sim_serial (type 2) -> nop
  // 5: sim_take_log (type 4) -> returns 0
  const funcs = sec(3, [6, 0, 1, 2, 3, 2, 4]);

  // Memory: 1 page (64 KiB)
  const mem = sec(5, [1, 0, 1]);

  // Exports
  const exportsList = [
    [...str('memory'), 0x02, 0],
    [...str('_initialize'), 0x00, 0],
    [...str('malloc'), 0x00, 1],
    [...str('free'), 0x00, 2],
    [...str('sim_boot'), 0x00, 3],
    [...str('sim_serial'), 0x00, 4],
    [...str('sim_take_log'), 0x00, 5],
  ];
  const exps = sec(7, [exportsList.length, ...exportsList.flat()]);

  // Code bodies
  const body = (insns) => [insns.length + 1, 0x00, ...insns];
  const code = sec(10, [
    6,
    ...body([0x0b]),                     // 0: _initialize
    ...body([0x41, 0x80, 0x08, 0x0b]),   // 1: malloc -> i32.const 1024; end
    ...body([0x0b]),                     // 2: free
    ...body([0x0b]),                     // 3: sim_boot
    ...body([0x0b]),                     // 4: sim_serial
    ...body([0x41, 0x00, 0x0b]),         // 5: sim_take_log -> i32.const 0; end
  ]);

  return new Uint8Array([...header, ...types, ...funcs, ...mem, ...exps, ...code]);
}

async function run() {
  const idb = makeMockIndexedDB();
  const wasmBytes = buildMinimalWasm();
  let capturedImports = null;

  const mod1 = await createSim({
    indexedDB: idb,
    instantiateWasm: async (imports, cb) => {
      capturedImports = imports;
      const { instance } = await WebAssembly.instantiate(wasmBytes, imports);
      cb(instance);
    },
  });

  // 1. Check Module API surface
  assert.ok(mod1.FS, 'FS should be present');
  assert.ok(mod1.FS.filesystems.IDBFS, 'FS.filesystems.IDBFS should be present');
  assert.ok(mod1.IDBFS, 'mod.IDBFS should be present');
  assert.strictEqual(typeof mod1._sim_boot, 'function');
  assert.strictEqual(typeof mod1.ccall, 'function');
  assert.strictEqual(typeof mod1.UTF8ToString, 'function');

  // 2. Mount /data, write a file, sync out to mock IndexedDB
  mod1.FS.mkdir('/data');
  mod1.FS.mount(mod1.FS.filesystems.IDBFS, {}, '/data');
  await new Promise((res, rej) => mod1.FS.syncfs(true, (e) => (e ? rej(e) : res())));
  mod1.FS.writeFile('/data/eeprom.bin', new Uint8Array([1, 2, 3, 4]));
  await new Promise((res, rej) => mod1.FS.syncfs(false, (e) => (e ? rej(e) : res())));

  // 3. Test WASI syscalls directly against captured wasi_snapshot_preview1
  const wasi = capturedImports.wasi_snapshot_preview1;
  const mem = mod1.HEAPU8;
  const dv = new DataView(mem.buffer);

  // prestat on fd 4 (/data)
  assert.strictEqual(wasi.fd_prestat_get(4, 64), 0);
  assert.strictEqual(dv.getUint32(68, true), 5); // "/data".length

  // path_create_directory + path_open + fd_write + fd_seek + fd_read + fd_close
  const dirStr = Buffer.from('fs', 'utf8');
  mem.set(dirStr, 128);
  assert.strictEqual(wasi.path_create_directory(4, 128, dirStr.length), 0);

  const fileStr = Buffer.from('fs/hello.txt', 'utf8');
  mem.set(fileStr, 160);
  assert.strictEqual(wasi.path_open(4, 0, 160, fileStr.length, 1 | 8, 0n, 0n, 0, 200), 0);
  const fd = dv.getUint32(200, true);
  assert.ok(fd >= 5);

  const payload = Buffer.from('mines!', 'utf8');
  mem.set(payload, 256);
  dv.setUint32(220, 256, true);
  dv.setUint32(224, payload.length, true);
  assert.strictEqual(wasi.fd_write(fd, 220, 1, 228), 0);
  assert.strictEqual(dv.getUint32(228, true), payload.length);

  assert.strictEqual(wasi.fd_seek(fd, 0n, 0, 232), 0);
  dv.setUint32(220, 300, true);
  dv.setUint32(224, 16, true);
  assert.strictEqual(wasi.fd_read(fd, 220, 1, 228), 0);
  assert.strictEqual(dv.getUint32(228, true), payload.length);
  assert.strictEqual(Buffer.from(mem.subarray(300, 300 + payload.length)).toString('utf8'), 'mines!');
  assert.strictEqual(wasi.fd_close(fd), 0);

  // ccall with string argument + UTF8ToString
  mod1.ccall('sim_serial', null, ['string'], ['SSID=TestNet\n']);
  assert.strictEqual(mod1.UTF8ToString(1024), 'SSID=TestNet\n');

  // Persist /data/fs/hello.txt and reload into a fresh createSim instance
  await new Promise((res, rej) => mod1.FS.syncfs(false, (e) => (e ? rej(e) : res())));

  const mod2 = await createSim({
    indexedDB: idb,
    instantiateWasm: async (imports, cb) => {
      const { instance } = await WebAssembly.instantiate(wasmBytes, imports);
      cb(instance);
    },
  });
  mod2.FS.mkdir('/data');
  mod2.FS.mount(mod2.FS.filesystems.IDBFS, {}, '/data');
  await new Promise((res, rej) => mod2.FS.syncfs(true, (e) => (e ? rej(e) : res())));

  assert.deepStrictEqual(Array.from(mod2.FS.readFile('/data/eeprom.bin')), [1, 2, 3, 4]);
  assert.strictEqual(Buffer.from(mod2.FS.readFile('/data/fs/hello.txt')).toString('utf8'), 'mines!');

  console.log('sim_nosdk_test: ALL PASS');
}

run().catch((e) => {
  console.error(e);
  process.exit(1);
});

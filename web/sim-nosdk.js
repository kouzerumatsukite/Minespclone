/* Browser WASI host + IDBFS storage adapter for web/sim-nosdk.wasm.
 * Drop-in replacement for Emscripten's web/sim.js (exposes createSim). */
var createSim = (() => {
  const _scriptSrc = (typeof document !== 'undefined' && document.currentScript)
    ? document.currentScript.src
    : '';

  const ERRNO = {
    SUCCESS: 0,
    BADF: 8,
    EXIST: 20,
    INVAL: 28,
    ISDIR: 31,
    NOENT: 44,
    NOSYS: 52,
    NOTDIR: 54,
    NOTEMPTY: 55,
    PERM: 63,
    SPIPE: 70,
  };

  const FILETYPE = {
    UNKNOWN: 0,
    CHARACTER_DEVICE: 2,
    DIRECTORY: 3,
    REGULAR_FILE: 4,
  };

  const OFLAGS = {
    CREAT: 1,
    DIRECTORY: 2,
    EXCL: 4,
    TRUNC: 8,
  };

  const FDFLAGS = {
    APPEND: 1,
  };

  const textEncoder = new TextEncoder();
  const textDecoder = new TextDecoder();

  function normalizePath(p) {
    if (!p) return '/';
    const parts = [];
    for (const seg of p.split('/')) {
      if (!seg || seg === '.') continue;
      if (seg === '..') parts.pop();
      else parts.push(seg);
    }
    return '/' + parts.join('/');
  }

  function joinPath(base, rel) {
    if (!rel) return normalizePath(base);
    if (rel.startsWith('/')) return normalizePath(rel);
    return normalizePath((base === '/' ? '' : base) + '/' + rel);
  }

  function splitParent(absPath) {
    const norm = normalizePath(absPath);
    if (norm === '/') return { parent: '/', name: '' };
    const idx = norm.lastIndexOf('/');
    return {
      parent: idx === 0 ? '/' : norm.slice(0, idx),
      name: norm.slice(idx + 1),
    };
  }

  function createVfs() {
    let nextIno = 1n;
    const nowNs = () => BigInt(Date.now()) * 1000000n;
    const makeDir = () => {
      const t = nowNs();
      return { type: FILETYPE.DIRECTORY, ino: nextIno++, mode: 0o40755, mtime: t, children: new Map() };
    };
    const makeFile = (data) => {
      const t = nowNs();
      const bytes = data ? new Uint8Array(data) : new Uint8Array(0);
      return { type: FILETYPE.REGULAR_FILE, ino: nextIno++, mode: 0o100644, mtime: t, data: bytes };
    };

    const root = makeDir();
    const mounts = new Map();

    function lookup(absPath) {
      const norm = normalizePath(absPath);
      if (norm === '/') return root;
      let cur = root;
      for (const seg of norm.slice(1).split('/')) {
        if (!cur || cur.type !== FILETYPE.DIRECTORY) return null;
        cur = cur.children.get(seg);
        if (!cur) return null;
      }
      return cur;
    }

    function mkdir(absPath) {
      const norm = normalizePath(absPath);
      if (norm === '/') return root;
      const { parent, name } = splitParent(norm);
      const pNode = lookup(parent);
      if (!pNode) throw { errno: ERRNO.NOENT };
      if (pNode.type !== FILETYPE.DIRECTORY) throw { errno: ERRNO.NOTDIR };
      if (pNode.children.has(name)) throw { errno: ERRNO.EXIST };
      const node = makeDir();
      pNode.children.set(name, node);
      pNode.mtime = nowNs();
      return node;
    }

    function mkdirTree(absPath) {
      const norm = normalizePath(absPath);
      if (norm === '/') return root;
      let cur = root;
      for (const seg of norm.slice(1).split('/')) {
        if (!cur.children.has(seg)) {
          cur.children.set(seg, makeDir());
        }
        cur = cur.children.get(seg);
        if (cur.type !== FILETYPE.DIRECTORY) throw { errno: ERRNO.NOTDIR };
      }
      return cur;
    }

    function writeFile(absPath, data, mtimeMs) {
      const norm = normalizePath(absPath);
      const { parent, name } = splitParent(norm);
      const pNode = lookup(parent);
      if (!pNode || pNode.type !== FILETYPE.DIRECTORY) throw { errno: ERRNO.NOENT };
      let node = pNode.children.get(name);
      if (!node) {
        node = makeFile(data);
        pNode.children.set(name, node);
      } else if (node.type === FILETYPE.DIRECTORY) {
        throw { errno: ERRNO.ISDIR };
      } else {
        node.data = data ? new Uint8Array(data) : new Uint8Array(0);
      }
      node.mtime = mtimeMs != null ? BigInt(Math.floor(mtimeMs)) * 1000000n : nowNs();
      return node;
    }

    function readFile(absPath) {
      const node = lookup(absPath);
      if (!node) throw { errno: ERRNO.NOENT };
      if (node.type === FILETYPE.DIRECTORY) throw { errno: ERRNO.ISDIR };
      return node.data;
    }

    function unlink(absPath) {
      const { parent, name } = splitParent(absPath);
      const pNode = lookup(parent);
      if (!pNode || pNode.type !== FILETYPE.DIRECTORY) throw { errno: ERRNO.NOENT };
      const node = pNode.children.get(name);
      if (!node) throw { errno: ERRNO.NOENT };
      if (node.type === FILETYPE.DIRECTORY) throw { errno: ERRNO.ISDIR };
      pNode.children.delete(name);
      pNode.mtime = nowNs();
    }

    function rmdir(absPath) {
      const norm = normalizePath(absPath);
      if (norm === '/') throw { errno: ERRNO.PERM };
      const { parent, name } = splitParent(norm);
      const pNode = lookup(parent);
      if (!pNode || pNode.type !== FILETYPE.DIRECTORY) throw { errno: ERRNO.NOENT };
      const node = pNode.children.get(name);
      if (!node) throw { errno: ERRNO.NOENT };
      if (node.type !== FILETYPE.DIRECTORY) throw { errno: ERRNO.NOTDIR };
      if (node.children.size > 0) throw { errno: ERRNO.NOTEMPTY };
      pNode.children.delete(name);
      pNode.mtime = nowNs();
    }

    function rename(oldPath, newPath) {
      const oldNorm = normalizePath(oldPath);
      const newNorm = normalizePath(newPath);
      if (oldNorm === newNorm) return;
      const oldParts = splitParent(oldNorm);
      const newParts = splitParent(newNorm);
      const oldParent = lookup(oldParts.parent);
      const newParent = lookup(newParts.parent);
      if (!oldParent || !newParent || oldParent.type !== FILETYPE.DIRECTORY || newParent.type !== FILETYPE.DIRECTORY) {
        throw { errno: ERRNO.NOENT };
      }
      const node = oldParent.children.get(oldParts.name);
      if (!node) throw { errno: ERRNO.NOENT };
      const target = newParent.children.get(newParts.name);
      if (target) {
        if (target.type === FILETYPE.DIRECTORY && node.type !== FILETYPE.DIRECTORY) throw { errno: ERRNO.ISDIR };
        if (target.type !== FILETYPE.DIRECTORY && node.type === FILETYPE.DIRECTORY) throw { errno: ERRNO.NOTDIR };
        if (target.type === FILETYPE.DIRECTORY && target.children.size > 0) throw { errno: ERRNO.NOTEMPTY };
      }
      oldParent.children.delete(oldParts.name);
      newParent.children.set(newParts.name, node);
      const t = nowNs();
      oldParent.mtime = t;
      newParent.mtime = t;
    }

    function walk(rootPath) {
      const entries = new Map();
      const start = lookup(rootPath);
      if (!start || start.type !== FILETYPE.DIRECTORY) return entries;
      const stack = [[normalizePath(rootPath), start]];
      while (stack.length) {
        const [dirPath, dirNode] = stack.pop();
        for (const [name, child] of dirNode.children.entries()) {
          const full = dirPath === '/' ? '/' + name : dirPath + '/' + name;
          entries.set(full, child);
          if (child.type === FILETYPE.DIRECTORY) stack.push([full, child]);
        }
      }
      return entries;
    }

    return {
      lookup, mkdir, mkdirTree, writeFile, readFile, unlink, rmdir, rename, walk, makeFile, nowNs, mounts,
    };
  }

  function createIdbfs(vfs, idbFactory) {
    const dbs = new Map();
    const getIndexedDB = () => idbFactory || (typeof indexedDB !== 'undefined' ? indexedDB : null);

    function openDb(name, cb) {
      if (dbs.has(name)) return cb(null, dbs.get(name));
      const idb = getIndexedDB();
      if (!idb) return cb(new Error('IndexedDB unavailable'));
      let req;
      try {
        req = idb.open(name, 21);
      } catch (e) {
        return cb(e);
      }
      req.onupgradeneeded = (e) => {
        const db = e.target.result;
        const tx = e.target.transaction;
        const store = db.objectStoreNames.contains('FILE_DATA')
          ? tx.objectStore('FILE_DATA')
          : db.createObjectStore('FILE_DATA');
        if (!store.indexNames.contains('timestamp')) {
          store.createIndex('timestamp', 'timestamp', { unique: false });
        }
      };
      req.onsuccess = () => {
        dbs.set(name, req.result);
        cb(null, req.result);
      };
      req.onerror = (e) => {
        cb(e.target?.error || req.error || new Error('IndexedDB open failed'));
        e.preventDefault?.();
      };
    }

    function syncfs(mountpoint, populate, cb) {
      openDb(mountpoint, (err, db) => {
        if (err) return cb(err);
        try {
          if (populate) {
            const tx = db.transaction(['FILE_DATA'], 'readonly');
            const store = tx.objectStore('FILE_DATA');
            const req = store.openCursor();
            const items = [];
            req.onsuccess = (e) => {
              const cursor = e.target.result;
              if (cursor) {
                items.push([cursor.key, cursor.value]);
                cursor.continue();
              } else {
                try {
                  items.sort((a, b) => (a[0] < b[0] ? -1 : a[0] > b[0] ? 1 : 0));
                  for (const [key, entry] of items) {
                    const mtimeMs = entry.timestamp ? new Date(entry.timestamp).getTime() : Date.now();
                    if ((entry.mode & 0o170000) === 0o040000) {
                      const dirNode = vfs.mkdirTree(key);
                      dirNode.mtime = BigInt(Math.floor(mtimeMs)) * 1000000n;
                    } else {
                      const parent = splitParent(key).parent;
                      vfs.mkdirTree(parent);
                      vfs.writeFile(key, entry.contents || new Uint8Array(0), mtimeMs);
                    }
                  }
                  cb(null);
                } catch (e2) {
                  cb(e2);
                }
              }
            };
            req.onerror = (e) => cb(e.target?.error || req.error);
          } else {
            const localEntries = vfs.walk(mountpoint);
            const tx = db.transaction(['FILE_DATA'], 'readwrite');
            const store = tx.objectStore('FILE_DATA');
            const keysReq = store.getAllKeys();
            keysReq.onsuccess = () => {
              const remoteKeys = keysReq.result || [];
              for (const k of remoteKeys) {
                if (!localEntries.has(k)) store.delete(k);
              }
              for (const [path, node] of localEntries.entries()) {
                const ts = new Date(Number(node.mtime / 1000000n));
                if (node.type === FILETYPE.DIRECTORY) {
                  store.put({ timestamp: ts, mode: 0o040755 }, path);
                } else {
                  store.put({ timestamp: ts, mode: 0o100644, contents: new Uint8Array(node.data) }, path);
                }
              }
            };
            tx.oncomplete = () => cb(null);
            tx.onerror = (e) => cb(e.target?.error || tx.error);
            tx.onabort = (e) => cb(e.target?.error || tx.error);
          }
        } catch (e) {
          cb(e);
        }
      });
    }

    return { syncfs, dbs };
  }

  function createWasiHost(vfs, opts) {
    const out = opts.print || console.log.bind(console);
    const err = opts.printErr || console.error.bind(console);
    let memory = null;
    const setMemory = (m) => { memory = m; };
    const view = () => new DataView(memory.buffer);
    const u8 = () => new Uint8Array(memory.buffer);

    const fds = new Map();
    fds.set(0, { kind: 'stdio', filetype: FILETYPE.CHARACTER_DEVICE });
    fds.set(1, { kind: 'stdio', filetype: FILETYPE.CHARACTER_DEVICE, buf: '', sink: out });
    fds.set(2, { kind: 'stdio', filetype: FILETYPE.CHARACTER_DEVICE, buf: '', sink: err });
    fds.set(3, { kind: 'preopen', path: '/', filetype: FILETYPE.DIRECTORY });
    fds.set(4, { kind: 'preopen', path: '/data', filetype: FILETYPE.DIRECTORY });
    let nextFd = 5;

    function resolveFdPath(dirfd, ptr, len) {
      const dirEntry = fds.get(dirfd);
      if (!dirEntry || dirEntry.filetype !== FILETYPE.DIRECTORY) throw { errno: ERRNO.BADF };
      const rel = textDecoder.decode(u8().subarray(ptr, ptr + len)).replace(/\0+$/, '');
      return joinPath(dirEntry.path, rel);
    }

    function writeFilestat(dv, ptr, node) {
      dv.setBigUint64(ptr + 0, 1n, true);                    // dev
      dv.setBigUint64(ptr + 8, node.ino, true);              // ino
      dv.setUint8(ptr + 16, node.type);                      // filetype
      dv.setBigUint64(ptr + 24, 1n, true);                   // nlink
      dv.setBigUint64(ptr + 32, node.type === FILETYPE.DIRECTORY ? 4096n : BigInt(node.data.length), true);
      dv.setBigUint64(ptr + 40, node.mtime, true);           // atim
      dv.setBigUint64(ptr + 48, node.mtime, true);           // mtim
      dv.setBigUint64(ptr + 56, node.mtime, true);           // ctim
    }

    const wrap = (fn) => (...args) => {
      try {
        return fn(...args);
      } catch (e) {
        if (e && typeof e.errno === 'number') return e.errno;
        throw e;
      }
    };

    const wasi_snapshot_preview1 = {
      args_sizes_get: wrap((argcPtr, argvBufSizePtr) => {
        const dv = view();
        dv.setUint32(argcPtr, 0, true);
        dv.setUint32(argvBufSizePtr, 0, true);
        return ERRNO.SUCCESS;
      }),
      args_get: wrap(() => ERRNO.SUCCESS),
      environ_sizes_get: wrap((countPtr, bufSizePtr) => {
        const dv = view();
        dv.setUint32(countPtr, 0, true);
        dv.setUint32(bufSizePtr, 0, true);
        return ERRNO.SUCCESS;
      }),
      environ_get: wrap(() => ERRNO.SUCCESS),
      clock_res_get: wrap((id, resPtr) => {
        if (id !== 0 && id !== 1) return ERRNO.INVAL;
        view().setBigUint64(resPtr, 1000000n, true);
        return ERRNO.SUCCESS;
      }),
      clock_time_get: wrap((id, _prec, timePtr) => {
        let ns;
        if (id === 0) ns = BigInt(Date.now()) * 1000000n;
        else if (id === 1) ns = BigInt(Math.floor(performance.now() * 1e6));
        else return ERRNO.INVAL;
        view().setBigUint64(timePtr, ns, true);
        return ERRNO.SUCCESS;
      }),
      random_get: wrap((bufPtr, bufLen) => {
        const slice = u8().subarray(bufPtr, bufPtr + bufLen);
        if (typeof crypto !== 'undefined' && crypto.getRandomValues) {
          for (let off = 0; off < slice.length; off += 65536) {
            crypto.getRandomValues(slice.subarray(off, Math.min(off + 65536, slice.length)));
          }
        } else {
          for (let i = 0; i < slice.length; i++) slice[i] = (Math.random() * 256) | 0;
        }
        return ERRNO.SUCCESS;
      }),
      proc_exit: (code) => {
        throw new Error(`WASI proc_exit(${code})`);
      },
      sched_yield: () => ERRNO.SUCCESS,

      fd_prestat_get: wrap((fd, bufPtr) => {
        const entry = fds.get(fd);
        if (!entry || entry.kind !== 'preopen') return ERRNO.BADF;
        const dv = view();
        dv.setUint8(bufPtr, 0); // __WASI_PREOPENTYPE_DIR
        dv.setUint32(bufPtr + 4, textEncoder.encode(entry.path).length, true);
        return ERRNO.SUCCESS;
      }),
      fd_prestat_dir_name: wrap((fd, pathPtr, pathLen) => {
        const entry = fds.get(fd);
        if (!entry || entry.kind !== 'preopen') return ERRNO.BADF;
        const bytes = textEncoder.encode(entry.path);
        u8().set(bytes.subarray(0, pathLen), pathPtr);
        return ERRNO.SUCCESS;
      }),

      fd_fdstat_get: wrap((fd, bufPtr) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        const dv = view();
        dv.setUint8(bufPtr + 0, entry.filetype);
        dv.setUint16(bufPtr + 2, entry.fdflags || 0, true);
        const rights = 0xFFFFFFFFFFFFFFFFn;
        dv.setBigUint64(bufPtr + 8, rights, true);
        dv.setBigUint64(bufPtr + 16, rights, true);
        return ERRNO.SUCCESS;
      }),
      fd_fdstat_set_flags: wrap((fd, flags) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        entry.fdflags = flags;
        return ERRNO.SUCCESS;
      }),
      fd_fdstat_set_rights: wrap((fd) => (fds.has(fd) ? ERRNO.SUCCESS : ERRNO.BADF)),

      fd_filestat_get: wrap((fd, bufPtr) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        if (entry.kind === 'stdio') {
          const dv = view();
          dv.setBigUint64(bufPtr + 0, 1n, true);
          dv.setBigUint64(bufPtr + 8, BigInt(fd), true);
          dv.setUint8(bufPtr + 16, FILETYPE.CHARACTER_DEVICE);
          dv.setBigUint64(bufPtr + 24, 1n, true);
          dv.setBigUint64(bufPtr + 32, 0n, true);
          dv.setBigUint64(bufPtr + 40, 0n, true);
          dv.setBigUint64(bufPtr + 48, 0n, true);
          dv.setBigUint64(bufPtr + 56, 0n, true);
          return ERRNO.SUCCESS;
        }
        const node = entry.node || vfs.lookup(entry.path);
        if (!node) return ERRNO.NOENT;
        writeFilestat(view(), bufPtr, node);
        return ERRNO.SUCCESS;
      }),
      fd_filestat_set_size: wrap((fd, size) => {
        const entry = fds.get(fd);
        if (!entry || !entry.node) return ERRNO.BADF;
        if (entry.node.type !== FILETYPE.REGULAR_FILE) return ERRNO.ISDIR;
        const newSize = Number(size);
        const next = new Uint8Array(newSize);
        next.set(entry.node.data.subarray(0, Math.min(newSize, entry.node.data.length)));
        entry.node.data = next;
        entry.node.mtime = vfs.nowNs();
        return ERRNO.SUCCESS;
      }),
      fd_filestat_set_times: wrap((fd, _atim, mtim, fstFlags) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        const node = entry.node || vfs.lookup(entry.path);
        if (!node) return ERRNO.NOENT;
        if (fstFlags & 4) node.mtime = mtim;
        else if (fstFlags & 8) node.mtime = vfs.nowNs();
        return ERRNO.SUCCESS;
      }),

      fd_seek: wrap((fd, offset, whence, newOffsetPtr) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        if (entry.kind === 'stdio') return ERRNO.SPIPE;
        if (entry.filetype === FILETYPE.DIRECTORY) return ERRNO.ISDIR;
        const off = Number(offset);
        let pos;
        if (whence === 0) pos = off;
        else if (whence === 1) pos = entry.pos + off;
        else if (whence === 2) pos = entry.node.data.length + off;
        else return ERRNO.INVAL;
        if (pos < 0) return ERRNO.INVAL;
        entry.pos = pos;
        view().setBigUint64(newOffsetPtr, BigInt(pos), true);
        return ERRNO.SUCCESS;
      }),
      fd_tell: wrap((fd, offsetPtr) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        if (entry.kind === 'stdio') return ERRNO.SPIPE;
        view().setBigUint64(offsetPtr, BigInt(entry.pos || 0), true);
        return ERRNO.SUCCESS;
      }),

      fd_read: wrap((fd, iovsPtr, iovsLen, nreadPtr) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        if (entry.kind === 'stdio') {
          view().setUint32(nreadPtr, 0, true);
          return ERRNO.SUCCESS;
        }
        if (!entry.node || entry.node.type !== FILETYPE.REGULAR_FILE) return ERRNO.ISDIR;
        const dv = view();
        const mem = u8();
        let total = 0;
        for (let i = 0; i < iovsLen; i++) {
          const bufPtr = dv.getUint32(iovsPtr + i * 8, true);
          const bufLen = dv.getUint32(iovsPtr + i * 8 + 4, true);
          const avail = Math.max(0, entry.node.data.length - entry.pos);
          const n = Math.min(bufLen, avail);
          if (n > 0) {
            mem.set(entry.node.data.subarray(entry.pos, entry.pos + n), bufPtr);
            entry.pos += n;
            total += n;
          }
          if (n < bufLen) break;
        }
        dv.setUint32(nreadPtr, total, true);
        return ERRNO.SUCCESS;
      }),
      fd_pread: wrap((fd, iovsPtr, iovsLen, offset, nreadPtr) => {
        const entry = fds.get(fd);
        if (!entry || !entry.node || entry.node.type !== FILETYPE.REGULAR_FILE) return ERRNO.BADF;
        const saved = entry.pos;
        entry.pos = Number(offset);
        const rc = wasi_snapshot_preview1.fd_read(fd, iovsPtr, iovsLen, nreadPtr);
        entry.pos = saved;
        return rc;
      }),

      fd_write: wrap((fd, iovsPtr, iovsLen, nwrittenPtr) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        const dv = view();
        const mem = u8();
        let total = 0;
        if (entry.kind === 'stdio') {
          for (let i = 0; i < iovsLen; i++) {
            const bufPtr = dv.getUint32(iovsPtr + i * 8, true);
            const bufLen = dv.getUint32(iovsPtr + i * 8 + 4, true);
            const chunk = textDecoder.decode(mem.subarray(bufPtr, bufPtr + bufLen), { stream: true });
            entry.buf += chunk;
            total += bufLen;
          }
          const lines = entry.buf.split('\n');
          entry.buf = lines.pop();
          for (const line of lines) entry.sink(line);
          dv.setUint32(nwrittenPtr, total, true);
          return ERRNO.SUCCESS;
        }
        if (!entry.node || entry.node.type !== FILETYPE.REGULAR_FILE) return ERRNO.ISDIR;
        if (entry.fdflags & FDFLAGS.APPEND) entry.pos = entry.node.data.length;
        for (let i = 0; i < iovsLen; i++) {
          const bufPtr = dv.getUint32(iovsPtr + i * 8, true);
          const bufLen = dv.getUint32(iovsPtr + i * 8 + 4, true);
          const endPos = entry.pos + bufLen;
          if (endPos > entry.node.data.length) {
            const grown = new Uint8Array(endPos);
            grown.set(entry.node.data);
            entry.node.data = grown;
          }
          entry.node.data.set(mem.subarray(bufPtr, bufPtr + bufLen), entry.pos);
          entry.pos = endPos;
          total += bufLen;
        }
        entry.node.mtime = vfs.nowNs();
        dv.setUint32(nwrittenPtr, total, true);
        return ERRNO.SUCCESS;
      }),
      fd_pwrite: wrap((fd, iovsPtr, iovsLen, offset, nwrittenPtr) => {
        const entry = fds.get(fd);
        if (!entry || !entry.node || entry.node.type !== FILETYPE.REGULAR_FILE) return ERRNO.BADF;
        const saved = entry.pos;
        entry.pos = Number(offset);
        const rc = wasi_snapshot_preview1.fd_write(fd, iovsPtr, iovsLen, nwrittenPtr);
        entry.pos = saved;
        return rc;
      }),

      fd_close: wrap((fd) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        if (entry.kind === 'stdio' && entry.buf) {
          entry.sink(entry.buf);
          entry.buf = '';
        }
        if (entry.kind !== 'preopen') fds.delete(fd);
        return ERRNO.SUCCESS;
      }),
      fd_sync: wrap((fd) => (fds.has(fd) ? ERRNO.SUCCESS : ERRNO.BADF)),
      fd_datasync: wrap((fd) => (fds.has(fd) ? ERRNO.SUCCESS : ERRNO.BADF)),

      fd_readdir: wrap((fd, bufPtr, bufLen, cookie, bufusedPtr) => {
        const entry = fds.get(fd);
        if (!entry) return ERRNO.BADF;
        const dirNode = entry.node || vfs.lookup(entry.path);
        if (!dirNode || dirNode.type !== FILETYPE.DIRECTORY) return ERRNO.NOTDIR;
        const list = [
          ['.', dirNode],
          ['..', dirNode],
          ...Array.from(dirNode.children.entries()),
        ];
        const dv = view();
        const mem = u8();
        let off = 0;
        for (let idx = Number(cookie); idx < list.length; idx++) {
          const [name, child] = list[idx];
          const nameBytes = textEncoder.encode(name);
          const recSize = 24 + nameBytes.length;
          if (off + 24 > bufLen) break;
          dv.setBigUint64(bufPtr + off + 0, BigInt(idx + 1), true); // d_next
          dv.setBigUint64(bufPtr + off + 8, child.ino, true);       // d_ino
          dv.setUint32(bufPtr + off + 16, nameBytes.length, true);  // d_namlen
          dv.setUint8(bufPtr + off + 20, child.type);               // d_type
          if (off + recSize > bufLen) {
            const fit = bufLen - (off + 24);
            mem.set(nameBytes.subarray(0, fit), bufPtr + off + 24);
            off = bufLen;
            break;
          }
          mem.set(nameBytes, bufPtr + off + 24);
          off += recSize;
        }
        dv.setUint32(bufusedPtr, off, true);
        return ERRNO.SUCCESS;
      }),

      fd_renumber: wrap((from, to) => {
        const entry = fds.get(from);
        if (!entry) return ERRNO.BADF;
        fds.set(to, entry);
        fds.delete(from);
        return ERRNO.SUCCESS;
      }),

      path_open: wrap((dirfd, _dirflags, pathPtr, pathLen, oflags, _rightsBase, _rightsInh, fdflags, openedFdPtr) => {
        const absPath = resolveFdPath(dirfd, pathPtr, pathLen);
        let node = vfs.lookup(absPath);
        if (oflags & OFLAGS.CREAT) {
          if (node) {
            if (oflags & OFLAGS.EXCL) return ERRNO.EXIST;
          } else {
            const { parent, name } = splitParent(absPath);
            const pNode = vfs.lookup(parent);
            if (!pNode) return ERRNO.NOENT;
            if (pNode.type !== FILETYPE.DIRECTORY) return ERRNO.NOTDIR;
            node = vfs.makeFile();
            pNode.children.set(name, node);
            pNode.mtime = vfs.nowNs();
          }
        }
        if (!node) return ERRNO.NOENT;
        if ((oflags & OFLAGS.DIRECTORY) && node.type !== FILETYPE.DIRECTORY) return ERRNO.NOTDIR;
        if ((oflags & OFLAGS.TRUNC) && node.type === FILETYPE.REGULAR_FILE) {
          node.data = new Uint8Array(0);
          node.mtime = vfs.nowNs();
        }
        const fd = nextFd++;
        fds.set(fd, {
          kind: 'file',
          path: absPath,
          node,
          filetype: node.type,
          fdflags,
          pos: (fdflags & FDFLAGS.APPEND) && node.type === FILETYPE.REGULAR_FILE ? node.data.length : 0,
        });
        view().setUint32(openedFdPtr, fd, true);
        return ERRNO.SUCCESS;
      }),

      path_create_directory: wrap((dirfd, pathPtr, pathLen) => {
        vfs.mkdir(resolveFdPath(dirfd, pathPtr, pathLen));
        return ERRNO.SUCCESS;
      }),
      path_remove_directory: wrap((dirfd, pathPtr, pathLen) => {
        vfs.rmdir(resolveFdPath(dirfd, pathPtr, pathLen));
        return ERRNO.SUCCESS;
      }),
      path_unlink_file: wrap((dirfd, pathPtr, pathLen) => {
        vfs.unlink(resolveFdPath(dirfd, pathPtr, pathLen));
        return ERRNO.SUCCESS;
      }),
      path_rename: wrap((oldDirfd, oldPtr, oldLen, newDirfd, newPtr, newLen) => {
        vfs.rename(resolveFdPath(oldDirfd, oldPtr, oldLen), resolveFdPath(newDirfd, newPtr, newLen));
        return ERRNO.SUCCESS;
      }),
      path_filestat_get: wrap((dirfd, _flags, pathPtr, pathLen, bufPtr) => {
        const node = vfs.lookup(resolveFdPath(dirfd, pathPtr, pathLen));
        if (!node) return ERRNO.NOENT;
        writeFilestat(view(), bufPtr, node);
        return ERRNO.SUCCESS;
      }),
      path_filestat_set_times: wrap((dirfd, _flags, pathPtr, pathLen, _atim, mtim, fstFlags) => {
        const node = vfs.lookup(resolveFdPath(dirfd, pathPtr, pathLen));
        if (!node) return ERRNO.NOENT;
        if (fstFlags & 4) node.mtime = mtim;
        else if (fstFlags & 8) node.mtime = vfs.nowNs();
        return ERRNO.SUCCESS;
      }),
      path_symlink: () => ERRNO.NOSYS,
      path_readlink: () => ERRNO.NOSYS,
      poll_oneoff: () => ERRNO.NOSYS,
    };

    return { wasi_snapshot_preview1, setMemory };
  }

  async function createSim(moduleArg = {}) {
    const opts = moduleArg || {};
    const vfs = createVfs();
    const idbfs = createIdbfs(vfs, opts.indexedDB);
    const { wasi_snapshot_preview1, setMemory } = createWasiHost(vfs, opts);

    const FS = {
      filesystems: { IDBFS: idbfs },
      mkdir(path) {
        vfs.mkdir(path);
      },
      mount(_type, _opts, mountpoint) {
        const norm = normalizePath(mountpoint);
        vfs.mkdirTree(norm);
        vfs.mounts.set(norm, idbfs);
      },
      syncfs(populate, callback) {
        if (typeof populate === 'function') {
          callback = populate;
          populate = false;
        }
        const targets = Array.from(vfs.mounts.keys());
        if (!targets.length) return callback?.(null);
        let pending = targets.length;
        let firstErr = null;
        for (const mp of targets) {
          idbfs.syncfs(mp, populate, (err) => {
            if (err && !firstErr) firstErr = err;
            if (--pending === 0) callback?.(firstErr);
          });
        }
      },
      writeFile(path, data) { vfs.writeFile(path, data); },
      readFile(path) { return vfs.readFile(path); },
    };

    let wasmUrl;
    if (opts.locateFile) {
      wasmUrl = opts.locateFile('sim-nosdk.wasm', '');
    } else if (_scriptSrc) {
      wasmUrl = new URL('sim-nosdk.wasm', _scriptSrc).href;
    } else {
      wasmUrl = 'sim-nosdk.wasm';
    }

    const imports = { wasi_snapshot_preview1 };
    let instance;
    if (opts.instantiateWasm) {
      instance = await new Promise((resolve) => {
        opts.instantiateWasm(imports, (inst) => resolve(inst));
      });
    } else if (opts.wasmBinary) {
      ({ instance } = await WebAssembly.instantiate(opts.wasmBinary, imports));
    } else {
      const resp = await fetch(wasmUrl, { credentials: 'same-origin' });
      if (!resp.ok) throw new Error(`Failed to fetch ${wasmUrl}: ${resp.status}`);
      if (WebAssembly.instantiateStreaming) {
        try {
          ({ instance } = await WebAssembly.instantiateStreaming(resp.clone(), imports));
        } catch {
          const buf = await resp.arrayBuffer();
          ({ instance } = await WebAssembly.instantiate(buf, imports));
        }
      } else {
        const buf = await resp.arrayBuffer();
        ({ instance } = await WebAssembly.instantiate(buf, imports));
      }
    }

    const exports = instance.exports;
    const wasmMemory = exports.memory;
    setMemory(wasmMemory);

    if (typeof exports._initialize === 'function') exports._initialize();
    else if (typeof exports.__wasm_call_ctors === 'function') exports.__wasm_call_ctors();

    let heapU8 = new Uint8Array(wasmMemory.buffer);
    const getHeapU8 = () => {
      if (heapU8.buffer !== wasmMemory.buffer) heapU8 = new Uint8Array(wasmMemory.buffer);
      return heapU8;
    };

    function UTF8ToString(ptr) {
      if (!ptr) return '';
      const mem = getHeapU8();
      let end = ptr;
      while (mem[end] !== 0) end++;
      return textDecoder.decode(mem.subarray(ptr, end));
    }

    function ccall(ident, returnType, argTypes = [], args = []) {
      const fn = exports[ident];
      if (typeof fn !== 'function') throw new Error(`Missing WASM export: ${ident}`);
      const allocs = [];
      const cArgs = args.map((val, i) => {
        if (argTypes[i] === 'string') {
          const bytes = textEncoder.encode(val == null ? '' : String(val));
          if (typeof exports.malloc === 'function') {
            const ptr = exports.malloc(bytes.length + 1);
            const mem = getHeapU8();
            mem.set(bytes, ptr);
            mem[ptr + bytes.length] = 0;
            allocs.push(ptr);
            return ptr;
          }
          throw new Error('WASM module must export malloc for ccall string arguments');
        }
        return val;
      });
      try {
        const ret = fn(...cArgs);
        if (returnType === 'string') return UTF8ToString(ret);
        if (returnType === 'boolean') return Boolean(ret);
        return ret;
      } finally {
        if (typeof exports.free === 'function') {
          for (const ptr of allocs) exports.free(ptr);
        }
      }
    }

    const mod = {
      FS,
      IDBFS: idbfs,
      UTF8ToString,
      ccall,
      get HEAPU8() { return getHeapU8(); },
    };

    for (const [k, v] of Object.entries(exports)) {
      if (typeof v === 'function') mod['_' + k] = v;
    }

    return mod;
  }

  return createSim;
})();

if (typeof module !== 'undefined' && module.exports) {
  module.exports = { createSim };
}

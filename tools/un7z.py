#!/usr/bin/env python3
"""Minimal .7z extractor (LZMA / LZMA2 / copy, no BCJ, no encryption) using only the standard library.
Enough for logic-analyzer exports packed with 7-Zip's defaults.
Usage: python3 tools/un7z.py archive.7z out_dir      (or import: extract(path, out_dir) -> [written paths])"""
import lzma, os, struct, sys

SIG = b"7z\xbc\xaf\x27\x1c"


class _R:
    def __init__(s, b): s.b = b; s.i = 0
    def byte(s): v = s.b[s.i]; s.i += 1; return v
    def bytes(s, n): v = s.b[s.i:s.i + n]; s.i += n; return v
    def num(s):
        f = s.byte(); mask = 0x80; v = 0
        for k in range(8):
            if not f & mask: return v | ((f & (mask - 1)) << (8 * k))
            v |= s.byte() << (8 * k); mask >>= 1
        return v


def _bits(r, n):
    if r.byte(): return [True] * n
    res = []; b = 0; m = 0
    for _ in range(n):
        if m == 0: b = r.byte(); m = 0x80
        res.append(bool(b & m)); m >>= 1
    return res


def _streams(r):
    info = {'packsizes': [], 'folders': [], 'packpos': 0}
    while True:
        t = r.byte()
        if t == 0: return info
        if t == 6:                                   # PackInfo
            info['packpos'] = r.num(); n = r.num()
            while True:
                t2 = r.byte()
                if t2 == 0: break
                if t2 == 9: info['packsizes'] = [r.num() for _ in range(n)]
                elif t2 == 10: [r.bytes(4) for x in _bits(r, n) if x]
        elif t == 7:                                 # UnpackInfo (folders)
            assert r.byte() == 11; nf = r.num(); assert r.byte() == 0, 'external folders'
            for _ in range(nf):
                nc = r.num(); coders = []; tin = tout = 0
                for _ in range(nc):
                    f = r.byte(); cid = r.bytes(f & 15); ni = no = 1
                    if f & 0x10: ni = r.num(); no = r.num()
                    props = r.bytes(r.num()) if f & 0x20 else b''
                    coders.append((cid, props)); tin += ni; tout += no
                bps = [(r.num(), r.num()) for _ in range(tout - 1)]
                if tin - len(bps) > 1: [r.num() for _ in range(tin - len(bps))]
                info['folders'].append({'coders': coders, 'tout': tout})
            assert r.byte() == 12
            for fo in info['folders']: fo['sizes'] = [r.num() for _ in range(fo['tout'])]
            while True:
                t2 = r.byte()
                if t2 == 0: break
                if t2 == 10: [r.bytes(4) for x in _bits(r, nf) if x]
        elif t == 8:                                 # SubStreamsInfo
            nums = [1] * len(info['folders'])
            while True:
                t2 = r.byte()
                if t2 == 0: break
                if t2 == 13: nums = [r.num() for _ in info['folders']]
                elif t2 == 9:
                    info['sub'] = []
                    for fo, k in zip(info['folders'], nums):
                        ss = [r.num() for _ in range(k - 1)]
                        info['sub'].append(ss + [fo['sizes'][-1] - sum(ss)])
                elif t2 == 10: [r.bytes(4) for x in _bits(r, sum(nums)) if x]


def _decode(fo, packed):
    if len(fo['coders']) != 1: raise SystemExit('un7z: multi-coder folders (BCJ, filters) are not supported')
    cid, props = fo['coders'][0]; size = fo['sizes'][-1]
    if cid == b'\x00': return packed[:size]
    if cid == b'\x21':
        d = props[0]; ds = (2 | (d & 1)) << (d // 2 + 11) if d < 40 else 0xFFFFFFFF
        flt = {'id': lzma.FILTER_LZMA2, 'dict_size': ds}
    elif cid == b'\x03\x01\x01':
        p = props[0]; flt = {'id': lzma.FILTER_LZMA1, 'lc': p % 9, 'lp': (p // 9) % 5, 'pb': p // 45,
                             'dict_size': struct.unpack('<I', props[1:5])[0]}
    else: raise SystemExit('un7z: unsupported coder %s (only LZMA, LZMA2, copy)' % cid.hex())
    return lzma.LZMADecompressor(lzma.FORMAT_RAW, filters=[flt]).decompress(packed, max_length=size)


def extract(path, out_dir):
    data = open(path, 'rb').read()
    if data[:6] != SIG: raise SystemExit('un7z: not a 7z archive')
    off, size = struct.unpack_from('<QQ', data, 12)
    r = _R(data[32 + off:32 + off + size]); t = r.byte()
    if t == 0x17:                                    # encoded (packed) header
        info = _streams(r); p = 32 + info['packpos']
        r = _R(_decode(info['folders'][0], data[p:p + info['packsizes'][0]])); t = r.byte()
    assert t == 1, 'bad header'
    t = r.byte()
    if t == 2:                                       # archive properties
        while r.byte() != 0: pass
        t = r.byte()
    assert t == 4; info = _streams(r)
    names = []
    if r.byte() == 5:
        nfiles = r.num()
        while True:
            p = r.byte()
            if p == 0: break
            blk = r.bytes(r.num())
            if p == 0x11: names = blk[1:].decode('utf-16le').split('\0')[:nfiles]
    p = 32 + info['packpos']; outs = []
    for k, (fo, ps) in enumerate(zip(info['folders'], info['packsizes'])):
        u = _decode(fo, data[p:p + ps]); p += ps; q = 0
        for s in (info['sub'][k] if 'sub' in info else [len(u)]): outs.append(u[q:q + s]); q += s
    os.makedirs(out_dir, exist_ok=True); written = []
    for n, b in zip(names, outs):
        dst = os.path.join(out_dir, os.path.basename(n)); open(dst, 'wb').write(b); written.append(dst)
    return written


if __name__ == '__main__':
    if len(sys.argv) != 3: raise SystemExit(__doc__)
    for f in extract(sys.argv[1], sys.argv[2]): print(f, os.path.getsize(f), 'B')

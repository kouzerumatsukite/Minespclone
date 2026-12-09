#!/usr/bin/env python3
"""Decode a PX1-compressed Minespclone session log (/logs/session_NNNNNN.px1) to text.

    python3 tools/px1log.py session_000012.px1 [out.txt]

V63cr: format version 2 (PX1-K, docs/PX1_SPEC.md); version 1 logs (before V63cr) are refused.
File: "PX1L" | version 2 | log2(window)=10 | blocks. Block: 24-bit header 0xA | raw-1 (9 bits) | payload bytes
(11 bits), then the payload. Decoder state (history, LRU cache, last distance, pair list) carries across blocks.
A torn last block (power loss) is reported and skipped; everything before it is kept.
"""
import sys

MAGIC = bytes([0x50, 0x58, 0x31, 0x4C, 2, 10])
WINDOW, PAIRS = 1024, 32


class PX1DecodeError(Exception):
    pass


class Px1kDecoder:
    def __init__(self):
        self.out = bytearray()
        self.lru = []          # absolute cache, most recent first, 16 entries
        self.pairs = []        # (distance, length), most recent first, 32 entries
        self.last = 0

    def _touch(self, x):
        if x in self.lru: self.lru.remove(x)
        elif len(self.lru) >= 16: self.lru.pop()
        self.lru.insert(0, x)

    def _pair(self, d, n):
        if (d, n) in self.pairs: self.pairs.remove((d, n))
        elif len(self.pairs) >= PAIRS: self.pairs.pop()
        self.pairs.insert(0, (d, n))

    def block(self, payload: bytes, raw: int):
        bp, end = 0, len(self.out) + raw

        def bits(k):
            nonlocal bp
            v = 0
            for _ in range(k):
                if bp >> 3 >= len(payload): raise PX1DecodeError("block overrun")
                v = (v << 1) | ((payload[bp >> 3] >> (7 - (bp & 7))) & 1); bp += 1
            return v

        def count():
            q, v = bits(1), bits(4)
            while q: q = bits(1); v = (v << 7) | bits(7)
            return v + 1

        def vlq():
            v = 0
            while True:
                c = bits(1); v = (v << 7) | bits(7)
                if not c: return v + 1

        def put(x):
            if len(self.out) >= end: raise PX1DecodeError("op longer than its block")
            self.out.append(x); self._touch(x)

        def lz(d, n):
            if d < 1 or d > len(self.out) or d > WINDOW: raise PX1DecodeError(f"LZ distance {d} out of range")
            self.last = d; self._pair(d, n)
            for _ in range(n): put(self.out[-d])

        while len(self.out) < end:
            op = bits(3)
            if op == 0:                                   # relative LZ
                s = bits(8); dd = s - 256 if s & 0x80 else s; n = count()
                if not self.last or not dd: raise PX1DecodeError("relative LZ without a distance")
                lz(self.last + dd, n)
            elif op == 1:                                 # RAW
                for _ in range(count()): put(bits(8))
            elif op == 2:                                 # LRU stream
                for _ in range(count()):
                    i = bits(4)
                    if i >= len(self.lru): raise PX1DecodeError("LRU index out of range")
                    put(self.lru[i])
            elif op == 3:                                 # pair slot
                k = bits(5)
                if k >= len(self.pairs): raise PX1DecodeError("pair slot out of range")
                lz(*self.pairs[k])
            elif op in (4, 5):                            # short LZ
                d = (((op & 1) << 8) | bits(8)) + 1
                lz(d, bits(5) + 4)
            elif op == 6:
                c = count()
                if c == 1: d = vlq(); lz(d, vlq())        # long LZ
                else:
                    v = bits(8)
                    for _ in range(c): put(v)             # RLE
            else:                                         # continue
                n = count()
                if not self.last: raise PX1DecodeError("continue without a distance")
                lz(self.last, n)


def decode_px1_log(data: bytes) -> tuple[bytes, str]:
    if data[:4] == MAGIC[:4] and len(data) >= 6 and data[4] != MAGIC[4]:
        raise PX1DecodeError(f"PX1 version {data[4]} log (before V63cr): not readable by this tool")
    if data[:6] != MAGIC:
        raise PX1DecodeError("not a PX1 session log (bad magic)")
    p, dec, note = 6, Px1kDecoder(), ""
    while p < len(data):
        if p + 3 > len(data):
            note = "torn block header at end"; break
        h = (data[p] << 16) | (data[p + 1] << 8) | data[p + 2]
        if h >> 20 != 0xA:
            note = f"bad block header at byte {p}"; break
        raw, n = ((h >> 11) & 0x1FF) + 1, h & 0x7FF
        if p + 3 + n > len(data):
            note = "torn last block (cut by reset or power loss)"; break
        before = len(dec.out)
        try:
            dec.block(data[p + 3:p + 3 + n], raw)
        except PX1DecodeError as e:
            del dec.out[before:]
            note = f"block at byte {p} undecodable: {e}"; break
        p += 3 + n
    return bytes(dec.out), note


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__); sys.exit(2)
    data = open(sys.argv[1], "rb").read()
    try:
        text, note = decode_px1_log(data)
    except PX1DecodeError as e:
        sys.stderr.write(f"[px1log] {e}\n"); sys.exit(1)
    if len(sys.argv) > 2: open(sys.argv[2], "wb").write(text)
    else: sys.stdout.buffer.write(text)
    sys.stderr.write(f"[px1log] {len(data)} B -> {len(text)} B" + (f" ({note})" if note else "") + "\n")

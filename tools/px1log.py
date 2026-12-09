#!/usr/bin/env python3
"""Decode a PX1-compressed Minespclone session log (/logs/session_NNNNNN.px1) to text.

    python3 tools/px1log.py session_000012.px1 [out.txt]

File: "PX1L" | version 1 | log2(window)=10 | blocks. Block: 24-bit header 0xA | raw-1 (9 bits) | payload bytes
(11 bits), then the PX1 payload padded to a byte. Decoder state carries across blocks (firmware px1.h).
A torn last block (power loss) is reported and skipped; everything before it is kept.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from px1_decoder import PX1Decoder, PX1DecodeError

MAGIC = bytes([0x50, 0x58, 0x31, 0x4C, 1, 10])

def decode_px1_log(data: bytes) -> tuple[bytes, str]:
    if data[:6] != MAGIC:
        raise PX1DecodeError("not a PX1 session log (bad magic)")
    p, dec, total, note = 6, PX1Decoder(), 0, ""
    while p < len(data):
        if p + 3 > len(data):
            note = "torn block header at end"; break
        h = (data[p] << 16) | (data[p + 1] << 8) | data[p + 2]
        if h >> 20 != 0xA:
            note = f"bad block header at byte {p}"; break
        raw, n = ((h >> 11) & 0x1FF) + 1, h & 0x7FF
        if p + 3 + n > len(data):
            note = "torn last block (cut by reset or power loss)"; break
        try:
            dec.decode(data[p + 3:p + 3 + n], expected_size=total + raw)
        except PX1DecodeError as e:
            note = f"block at byte {p} undecodable: {e}"; break
        total += raw; p += 3 + n
    return bytes(dec.out[:total]), note

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(__doc__); sys.exit(2)
    data = open(sys.argv[1], "rb").read()
    text, note = decode_px1_log(data)
    if len(sys.argv) > 2: open(sys.argv[2], "wb").write(text)
    else: sys.stdout.buffer.write(text)
    sys.stderr.write(f"[px1log] {len(data)} B -> {len(text)} B" + (f" ({note})" if note else "") + "\n")

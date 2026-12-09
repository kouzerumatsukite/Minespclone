#!/usr/bin/env python3
"""Build a PX1 log dictionary (V63cn experiment): the text fragments between numbers that repeat most across lines.
Usage: px1_dict_build.py OUT.bin BUDGET_BYTES train_file...
Score of a fragment = occurrences x (length - 3): the bytes an LZ match into it would save, roughly.
Fragments already contained in a chosen one are skipped. Most valuable fragments go last (nearest the stream)."""
import re, sys, collections
out, budget, files = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
cnt = collections.Counter()
for f in files:
    for line in open(f, 'rb').read().split(b'\n'):
        line = line.rstrip(b'\r')
        for frag in re.split(rb'[0-9]+', line):
            frag = frag.strip(b'\x00')
            if len(frag) >= 5: cnt[frag] += 1
            # also the line head up to the first number: "[chunk] generated "
cand = sorted(cnt.items(), key=lambda kv: kv[1] * (len(kv[0]) - 3), reverse=True)
chosen, size = [], 0
for frag, n in cand:
    if n < 3: break
    if any(frag in c for c in chosen): continue
    if size + len(frag) > budget: continue
    chosen.append(frag); size += len(frag)
data = b''.join(reversed(chosen))   # most valuable last
open(out, 'wb').write(data)
print(f'[DICT] {len(chosen)} fragments, {len(data)} B -> {out}')

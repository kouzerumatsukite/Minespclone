#!/usr/bin/env python3
"""espemu_missrep.py OUTDIR [N]: V64ap. Top functions by flash iCache code misses (missed line inside the function) and
PROGMEM data misses (loading instruction inside the function) for each renderer of an espemu_renderer_bench.py run."""
import sys, bisect, os, json
out = sys.argv[1]; N = int(sys.argv[2]) if len(sys.argv) > 2 else 12
syms = []
for l in open(os.path.join(out, 'nm.txt')):
    p = l.rstrip('\n').split(None, 2)
    if len(p) == 3 and p[1] in 'tTwW': syms.append((int(p[0], 16), p[2]))
syms.sort(); addrs = [a for a, _ in syms]
def name(a):
    i = bisect.bisect_right(addrs, a) - 1
    return syms[i][1].split('(')[0][:50] if i >= 0 else '?'
names = ['HDDA', 'VSweep', 'PlaneSoA', 'PlaneAoS']
for r in range(4):
    f = os.path.join(out, f'miss_{r}.txt')
    if not os.path.exists(f): continue
    agg = {'c': {}, 'd': {}}; tot = {'c': 0, 'd': 0}
    for l in open(f):
        k, a, n = l.split(); n = int(n); a = int(a, 16)
        nm = name(a); agg[k][nm] = agg[k].get(nm, 0) + n; tot[k] += n
    print(f"== {names[r]}: code misses {tot['c']}, data misses {tot['d']}")
    for k in 'cd':
        top = sorted(agg[k].items(), key=lambda x: -x[1])[:N]
        print('  ' + ('code: ' if k == 'c' else 'data: ') + '; '.join(f"{n} {v}" for n, v in top))

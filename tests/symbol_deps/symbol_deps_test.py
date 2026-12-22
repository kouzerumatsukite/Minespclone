#!/usr/bin/env python3
"""Checks tools/symbol_deps.py against tests/symbol_deps/fixture.cpp, then one real engine symbol.

  python3 tests/symbol_deps/symbol_deps_test.py      (needs `pip install libclang`; skips without it)
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

try:
    import clang.cindex  # noqa: F401
except ImportError:
    print('[SYMDEPS] SKIP: libclang Python bindings not installed (pip install libclang)')
    sys.exit(0)

import symbol_deps as sd

fails = 0


def check(cond, what):
    global fails
    if not cond:
        fails += 1
        print('[SYMDEPS] FAIL: ' + what)


def edges(data, src_qual, kind=None):
    ids = [s for s, v in data['symbols'].items() if v['qualname'] == src_qual and v['kind'] == 'function']
    return [(e['to'], e['kind']) for e in data['edges'] if e['from'] in ids and (kind is None or e['kind'] == kind)]


d = sd.build_index('tests/symbol_deps/fixture.cpp', ['-std=c++17', '-DFEATURE_X=0'], 'fixture')
S = d['symbols']
check(d['counts']['errors'] == 0, 'fixture parses without errors')

# Overloads: two symbols named area, both called.
areas = [s for s, v in S.items() if v['qualname'] == 'area']
check(len(areas) == 2, 'two overloads of area are two symbols (got %d)' % len(areas))
check(sorted(t for t, k in edges(d, 'useBothAreas', 'call')) == sorted(areas), 'useBothAreas calls both overloads')

# Shadowed locals: three counters (global, outer local, inner local) stay apart.
counters = {s: v for s, v in S.items() if v['name'] == 'counter'}
kinds = sorted(v['kind'] for v in counters.values())
check(kinds == ['global', 'local', 'local'], 'global and two shadowing locals (got %s)' % kinds)
glob = [s for s, v in counters.items() if v['kind'] == 'global'][0]
inner = [s for s, v in counters.items() if v['kind'] == 'local' and v['line'] == 14][0]
outer = [s for s, v in counters.items() if v['kind'] == 'local' and v['line'] == 11][0]
e = edges(d, 'shadowing')
check((glob, 'read') in e and (glob, 'write') not in e, 'shadowing reads the global once and never writes it')
check((outer, 'write') in e and (outer, 'read') in e, 'the outer local is read and written')
check((inner, 'write') in e and (inner, 'read') in e, 'the inner local is read and written')

# Shared global: reverse edges from both functions.
shared = [s for s, v in S.items() if v['qualname'] == 'g_shared'][0]
users = sorted((S[x['from']]['qualname'], x['kind']) for x in d['edges'] if x['to'] == shared)
check(users == [('readShared', 'read'), ('writeShared', 'write')], 'g_shared used by %s' % users)

# Indirect call: reported, not followed; the target's address is taken.
ind = [u for u in d['unresolved'] if S[u['from']]['qualname'] == 'callThroughPointer']
check(len(ind) == 1 and ind[0]['via'] == 'callThroughPointer::fn', 'one indirect call through fn (got %s)' % ind)
twice = [s for s, v in S.items() if v['qualname'] == 'twice'][0]
check((twice, 'address') in edges(d, 'callThroughPointer'), 'address of twice taken')
check((twice, 'call') not in edges(d, 'callThroughPointer'), 'no direct call edge to twice')

# Compile-time switch: only the configured branch is indexed, the other is a skipped range.
on = [s for s, v in S.items() if v['qualname'] == 'featureOn'][0]
off = [s for s, v in S.items() if v['qualname'] == 'featureOff'][0]
calls = [t for t, k in edges(d, 'compileTimeSwitch', 'call')]
check(calls == [off], 'FEATURE_X=0 calls featureOff only (got %s)' % calls)
check(any(r['file'] == 'tests/symbol_deps/fixture.cpp' and r['line'] <= 33 <= r['end_line']
          for r in d['skipped_ranges']), 'the #if FEATURE_X branch is reported skipped')
d1 = sd.build_index('tests/symbol_deps/fixture.cpp', ['-std=c++17', '-DFEATURE_X=1'], 'fixture')
on1 = [s for s, v in d1['symbols'].items() if v['qualname'] == 'featureOn'][0]
check([t for t, k in edges(d1, 'compileTimeSwitch', 'call')] == [on1], 'FEATURE_X=1 calls featureOn only')

# One real engine symbol: callers of worldGetVoxel in the Render Lab build against a text search.
w = sd.build_index(sd.CONFIGS['wasm']['source'], sd.CONFIGS['wasm']['args'], 'wasm')
check(w['counts']['errors'] == 0, 'Render Lab configuration parses without errors')
wid = [s for s, v in w['symbols'].items() if v['qualname'] == 'worldGetVoxel']
callers = sorted({(e['at'].rsplit(':', 1)[0], int(e['at'].rsplit(':', 1)[1])) for e in w['edges']
                  if e['to'] in wid and e['kind'] == 'call'})
# Text search: every line that calls worldGetVoxel( in the files this build includes, minus comments and the definition.
included = {v['file'] for v in w['symbols'].values() if v.get('file')}
grep = set()
for f in sorted(included):
    for i, line in enumerate(open(os.path.join(ROOT, f), errors='replace'), 1):
        code = line.split('//')[0]
        if re.search(r'\bworldGetVoxel\s*\(', code) and 'static uint8_t worldGetVoxel' not in code:
            grep.add((f, i))
first_lines = {}
for f, i in sorted(grep):
    first_lines.setdefault(f, []).append(i)
# The index keeps one edge per caller, at the first call site; every caller file must match the text search.
check({f for f, _ in callers} == set(first_lines), 'worldGetVoxel caller files %s vs text %s' %
      (sorted({f for f, _ in callers}), sorted(first_lines)))
check(all(i in first_lines.get(f, []) for f, i in callers), 'every indexed call site is a real call line')

# The bare-metal ESP8266 build, read with the host target: only the known Xtensa asm / pointer-cast errors, and
# ESP8266-only code (the I2S grey OLED transport) is indexed, which the host builds skip.
n = sd.build_index(sd.CONFIGS['nosdk8266']['source'], sd.CONFIGS['nosdk8266']['args'], 'nosdk8266')
check(not sd.unexpected_errors('nosdk8266', n), 'nosdk8266 has only known errors: %s' % sd.unexpected_errors('nosdk8266', n)[:2])
i2s = [s for s, v in n['symbols'].items() if v['qualname'] == 'oled2::i2sDmaStart' and v.get('definition')]
check(len(i2s) == 1, 'nosdk8266 indexes oled2::i2sDmaStart')
check(not [s for s, v in w['symbols'].items() if v['qualname'] == 'oled2::i2sDmaStart'], 'Render Lab does not')

print('[SYMDEPS] %s (%d failed checks)' % ('PASS' if not fails else 'FAIL', fails))
sys.exit(1 if fails else 0)

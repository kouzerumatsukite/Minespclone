#!/usr/bin/env python3
"""Where the ESP8266's RAM goes, from an Arduino build's .elf and .map (standard library + binutils nm/c++filt).

  python3 tools/sram_report.py minespclone.ino.zip            (a zip with the .elf and .map, or the .elf; the .map next to it)
  python3 tools/sram_report.py new.zip --base old.zip         (what changed between two builds)
  python3 tools/sram_report.py build.zip --top 60 --strings 40
  python3 tools/sram_report.py build.zip --csv dram.csv        (every DRAM item, one row each: V63gj)

DRAM (0x3FFE8000..0x3FFFFFFF, 96 KB, the first 80 KB usable by the sketch) holds .data, .noinit, .rodata and .bss;
whatever is left is the heap the SDK, WiFi and the sketch's malloc share. Everything static in DRAM is reported:
  * sections and totals, IRAM (.text + .text1 of 32 KB) and flash code size;
  * the biggest contributors by object file / library (the SDK's WiFi buffers are fixed);
  * the sketch's own DRAM items from the map: arrays, objects, switch tables (CSWTCH, with the function that uses
    them) and string literals (.rodata.str: texts not in PROGMEM/PSTR, shown with their content).
With --base, the totals and every item that grew, shrank, appeared or vanished. (V63fh: the SRAM hunt.)"""
import argparse, bisect, collections, os, re, struct, subprocess, sys, tempfile, zipfile

DRAM_LO, DRAM_HI, DRAM_USABLE = 0x3FFE8000, 0x40000000, 80 * 1024
IRAM_SIZE = 32 * 1024


def locate(path, tmp):
    """-> (elf path, map path or None)."""
    if path.endswith('.zip'):
        z = zipfile.ZipFile(path); elf = mp = None
        for n in z.namelist():
            if n.endswith('.elf'): elf = z.extract(n, tmp)
            elif n.endswith('.map'): mp = z.extract(n, tmp)
        if not elf: raise SystemExit('no .elf in ' + path)
        return elf, mp
    mp = os.path.splitext(path)[0] + '.map'
    return path, mp if os.path.exists(mp) else None


def sections(elf):
    d = open(elf, 'rb').read()
    if d[:4] != b'\x7fELF' or d[4] != 1: raise SystemExit(elf + ': not a 32-bit ELF')
    shoff, = struct.unpack_from('<I', d, 0x20); shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 0x2E)
    hdr = [struct.unpack_from('<IIIIIIIIII', d, shoff + i * shentsize) for i in range(shnum)]
    stro = hdr[shstrndx][4]
    def nm(o): return d[stro + o:d.index(b'\0', stro + o)].decode()
    return d, {nm(h[0]): {'type': h[1], 'addr': h[3], 'off': h[4], 'size': h[5]} for h in hdr}


def demangle(names):
    try: out = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    except OSError: return names
    return [o or n for n, o in zip(names, out)]


def map_items(mp):
    """DRAM input sections from the linker map: (size, section, addr, object)."""
    pat = re.compile(r'^\s*(\.\S+)?\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$'); pend = None; items = []
    for line in open(mp, errors='replace'):
        m = pat.match(line)
        if not m:
            s = line.strip()
            pend = s if s.startswith('.') and len(s.split()) == 1 else None
            continue
        sec = m.group(1) or pend; pend = None
        if not sec: continue
        a, sz, obj = int(m.group(2), 16), int(m.group(3), 16), m.group(4).strip()
        if DRAM_LO <= a < DRAM_HI and sz and not obj.startswith('0x'): items.append((sz, sec, a, obj))
    return items


def short_obj(o):
    o = o.replace('\\', '/')
    m = re.search(r'([^/]+\.a)\(([^)]+)\)$', o)
    if m: return '%s(%s)' % (m.group(1), m.group(2))
    return o.split('/')[-1]


def kind_of(sec):
    if '.str' in sec: return 'string'
    if 'bss' in sec or sec.startswith('COMMON'): return 'bss'
    if 'rodata' in sec: return 'rodata'
    if 'data' in sec: return 'data'
    return sec.strip('.')


def item_name(sec):
    s = sec
    for p in ('.bss.', '.data.', '.rodata.', '.noinit.'):
        if s.startswith(p): return s[len(p):]
    return s


def analyse(path):
    tmp = tempfile.mkdtemp()
    elf, mp = locate(path, tmp)
    data, secs = sections(elf)
    r = {'path': path, 'secs': secs}
    dram = {k: v['size'] for k, v in secs.items() if DRAM_LO <= v['addr'] < DRAM_HI and v['size']}
    r['dram'] = dram; r['dram_total'] = sum(dram.values())
    r['iram'] = sum(v['size'] for k, v in secs.items() if 0x40100000 <= v['addr'] < 0x40108000)
    r['flash'] = sum(v['size'] for k, v in secs.items() if 0x40200000 <= v['addr'] < 0x40300000)
    # symbols (for switch tables: which function references them)
    syms = []
    try:
        out = subprocess.run(['nm', '-S', '-C', elf], capture_output=True, text=True).stdout
        for l in out.split('\n'):
            p = l.split(' ', 3)
            if len(p) == 4 and len(p[0]) == 8 and len(p[1]) == 8: syms.append((int(p[0], 16), int(p[1], 16), p[2], p[3]))
    except OSError: pass
    r['syms'] = syms
    code = sorted((a, n) for a, sz, t, n in syms if t in 'tTW' and 0x40100000 <= a < 0x40300000)
    caddr = [a for a, _ in code]
    def code_section_bytes():
        for k, v in secs.items():
            if v['size'] and 0x40100000 <= v['addr'] < 0x40300000 and v['type'] == 1:
                yield v['addr'], data[v['off']:v['off'] + v['size']]
    def users(addr):
        pat = struct.pack('<I', addr); found = []
        for base, blob in code_section_bytes():
            i = blob.find(pat)
            while i != -1:
                j = bisect.bisect_right(caddr, base + i)        # literal pools sit just before the function using them
                found.append(code[j][1] if j < len(code) else '?'); i = blob.find(pat, i + 1)
        return sorted(set(found))
    def read(addr, n):
        for k, v in secs.items():
            if v['type'] == 1 and v['addr'] <= addr < v['addr'] + v['size']: return data[v['off'] + addr - v['addr']:v['off'] + addr - v['addr'] + n]
        return b''
    r['items'] = []
    if mp:
        its = map_items(mp)
        names = demangle([item_name(s).split('.')[0] if '.str' in s else item_name(s) for _, s, _, _ in its])
        for (sz, sec, a, obj), nm in zip(its, names):
            it = {'size': sz, 'sec': sec, 'addr': a, 'obj': short_obj(obj), 'kind': kind_of(sec), 'name': nm}
            if it['kind'] == 'string':
                it['text'] = ' | '.join(p.decode('latin1') for p in read(a, sz).split(b'\0') if p)
            r['items'].append(it)
        cs = [(a, sz, n) for a, sz, t, n in syms if n.startswith('CSWTCH') and DRAM_LO <= a < DRAM_HI]
        r['cswitch'] = sorted(((sz, n, a, users(a)) for a, sz, n in cs), reverse=True)
    return r


def report(r, top, nstr):
    print('== %s' % r['path'])
    print('DRAM static: %d B of %d B usable -> about %d B left for the heap (SDK/WiFi take part of it at run time)' %
          (r['dram_total'], DRAM_USABLE, DRAM_USABLE - r['dram_total']))
    print('   ' + ', '.join('%s %d B' % kv for kv in sorted(r['dram'].items(), key=lambda kv: -kv[1])))
    print('IRAM: %d B of %d B (%d B free); flash code+consts: %d B' % (r['iram'], IRAM_SIZE, IRAM_SIZE - r['iram'], r['flash']))
    if not r['items']: print('(no .map: per-item breakdown skipped)'); return
    by = collections.defaultdict(collections.Counter)
    for it in r['items']: by[it['obj']][it['kind']] += it['size']
    print('\nBy object / library (top %d):' % min(top, len(by)))
    for o, c in sorted(by.items(), key=lambda kv: -sum(kv[1].values()))[:top]:
        print('  %6d B  %-50s %s' % (sum(c.values()), o[:50], ', '.join('%s %d' % kv for kv in c.most_common())))
    sk = [it for it in r['items'] if it['obj'].endswith('.ino.cpp.o')]
    if sk:
        c = collections.Counter()
        for it in sk: c[it['kind']] += it['size']
        print('\nSketch (%s): %d B = %s' % (sk[0]['obj'], sum(c.values()), ', '.join('%s %d' % kv for kv in c.most_common())))
        print('  biggest items:')
        for it in sorted([i for i in sk if i['kind'] != 'string'], key=lambda i: -i['size'])[:top]:
            print('  %6d B  %-6s %s' % (it['size'], it['kind'], it['name'][:100]))
        st = sorted([i for i in sk if i['kind'] == 'string'], key=lambda i: -i['size'])
        print('  string literals in DRAM (not PSTR/PROGMEM): %d B in %d groups; biggest:' % (sum(i['size'] for i in st), len(st)))
        for it in st[:nstr]:
            print('  %6d B  %s: %s' % (it['size'], it['name'][:50], it['text'][:160]))
    if r.get('cswitch'):
        print('\nSwitch tables in DRAM (CSWTCH; gone with #pragma GCC optimize("no-tree-switch-conversion") around the function):')
        for sz, n, a, u in r['cswitch'][:top]: print('  %6d B  %s  used by %s' % (sz, n, '; '.join(x[:60] for x in u) or '?'))


def compare(new, base, top):
    print('\n== change from %s' % base['path'])
    print('DRAM static: %d -> %d B (%+d); IRAM %d -> %d (%+d); flash %d -> %d (%+d)' % (
        base['dram_total'], new['dram_total'], new['dram_total'] - base['dram_total'], base['iram'], new['iram'], new['iram'] - base['iram'],
        base['flash'], new['flash'], new['flash'] - base['flash']))
    for k in sorted(set(new['dram']) | set(base['dram'])):
        a, b = base['dram'].get(k, 0), new['dram'].get(k, 0)
        if a != b: print('   %-10s %6d -> %6d (%+d)' % (k, a, b, b - a))
    def key(it):                                     # switch tables are renumbered every build: compare them as one item
        n = 'CSWTCH (all switch tables)' if it['name'].startswith('CSWTCH') else it['name']
        return (it['obj'], it['kind'], n if it['kind'] != 'string' else n + '/str')
    ca, cb = collections.Counter(), collections.Counter()
    for it in base['items']: ca[key(it)] += it['size']
    for it in new['items']: cb[key(it)] += it['size']
    d = [(cb[k] - ca[k], k) for k in set(ca) | set(cb) if cb[k] != ca[k]]
    d.sort()
    print('  biggest decreases:')
    for v, k in d[:top]:
        if v < 0: print('  %+6d B  %-6s %s  [%s]' % (v, k[1], k[2][:80], k[0][:30]))
    print('  biggest increases:')
    for v, k in reversed(d[-top:]):
        if v > 0: print('  %+6d B  %-6s %s  [%s]' % (v, k[1], k[2][:80], k[0][:30]))


def group_of(obj):
    """Who owns an item: the sketch, the ESP8266 SDK (Wi-Fi etc.), the Arduino core, or a library."""
    if obj.startswith('minespclone'): return 'sketch'
    m = re.match(r'(lib[\w-]+)\.a\(', obj)
    if m: return 'sdk ' + m.group(1)[3:].split('-')[0] if m.group(1) in ('libpp', 'libnet80211', 'libwpa', 'libphy', 'libmain', 'liblwip2-536-feat', 'libcrypto', 'libwpa2', 'libwps', 'libespnow', 'libsmartconfig', 'libairkiss', 'libbearssl') else 'libc/libm/gcc'
    if obj.startswith('core.a('): return 'arduino core'
    return 'library'


def write_csv(r, path):
    import csv
    with open(path, 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['size_B', 'kind', 'owner', 'object', 'name', 'text', 'address', 'section'])
        for it in sorted(r['items'], key=lambda x: -x['size']):
            w.writerow([it['size'], it['kind'], group_of(it['obj']), it['obj'], it['name'], it.get('text', ''), '0x%08x' % it['addr'], it['sec']])
    print('wrote %d DRAM items (%d B) to %s' % (len(r['items']), sum(i['size'] for i in r['items']), path))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('build'); ap.add_argument('--base', help='an older build to compare with')
    ap.add_argument('--top', type=int, default=30); ap.add_argument('--strings', type=int, default=25)
    ap.add_argument('--csv', help='write every DRAM item to this CSV file')
    a = ap.parse_args()
    r = analyse(a.build); report(r, a.top, a.strings)
    if a.csv: write_csv(r, a.csv)
    if a.base: compare(r, analyse(a.base), a.top)


if __name__ == '__main__':
    main()

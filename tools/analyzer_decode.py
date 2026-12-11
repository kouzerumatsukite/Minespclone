#!/usr/bin/env python3
"""Decode a logic-analyzer export of the OLED Special Mode (SSD1306 at 0x3C) and rebuild the pictures. Standard library only.

Input: the analyzer's CSV export (Saleae Logic 2 "Export Raw Data", columns SDA, SCL and optionally SCK; absolute ISO
or relative-seconds timestamps), or that CSV inside a .zip or .7z.

  python3 tools/analyzer_decode.py digital.7z [-o decoded.png] [--rot180] [--scale 3] [--list 40]

What it does (V63fa..V63fb captures):
  * splits the capture into SPI segments (SCK toggling: the dual-SPI I2C transports) and I2C segments (SCK idle);
  * decodes I2C from SDA/SCL as the panel sees it ("panel got"), and, in SPI segments, also from SDA/SCL sampled just
    before every SCK rise ("sent": the stream exactly as the ESP clocked it out, without the glitches in the gaps
    between FIFO chunks; the panel's own ACK pull-downs can still clear a few bits);
  * replays the transactions into a simulated SSD1306 RAM, groups the data writes into planes (pages from the
    21/22 headers, inferred from the page order where a header is corrupt), labels each plane by its 81h contrast
    (repairing lost labels from the contrast cycle), and stacks the last complete set into a grey picture;
  * reports the transaction mix, SPI chunk/gap statistics (what the lines do after each chunk) and how many of the
    sent transactions reached the panel intact.

Output PNG: one row per segment kind - grey composite, then each plane - for "sent" and "panel got". --rot180 turns
the pictures the way the panel shows them when the lab writes with C8h/mirrored planes (HUD upside down otherwise)."""
import argparse, collections, io, os, struct, sys, tempfile, zipfile, zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))


# ------------------------------------------------------------------ input
def _ts_parser(sample):
    if 'T' in sample:                                # 2026-12-11T11:47:02.172213500+00:00
        def iso(s):
            h, m, sec = int(s[11:13]), int(s[14:16]), int(s[17:19])
            frac = (s[20:29] + '000000000')[:9] if len(s) > 19 and s[19] == '.' else '0'
            return (h * 3600 + m * 60 + sec) * 1000000000 + int(frac)
        return iso
    return lambda s: round(float(s) * 1e9)


def load_rows(path):
    """-> list of (t_ns from start, sda, scl, sck or None), one per change record."""
    if path.endswith('.7z'):
        import un7z
        with tempfile.TemporaryDirectory() as d:
            files = [f for f in un7z.extract(path, d) if f.lower().endswith('.csv')]
            if not files: raise SystemExit('no .csv inside ' + path)
            return _parse(open(files[0], encoding='utf-8', errors='replace'))
    if path.endswith('.zip'):
        z = zipfile.ZipFile(path); names = [n for n in z.namelist() if n.lower().endswith('.csv')]
        if not names: raise SystemExit('no .csv inside ' + path)
        return _parse(io.TextIOWrapper(z.open(names[0]), encoding='utf-8', errors='replace'))
    return _parse(open(path, encoding='utf-8', errors='replace'))


def _parse(f):
    head = [h.strip().upper() for h in f.readline().split(',')]
    def col(name):
        for i, h in enumerate(head):
            if h.startswith(name): return i
        return None
    isda, iscl, isck = col('SDA'), col('SCL'), col('SCK')
    if isda is None or iscl is None: raise SystemExit('CSV needs SDA and SCL columns, got: %s' % head)
    rows = []; tsp = None; t0 = None
    for line in f:
        p = line.rstrip().split(',')
        if len(p) < len(head): continue
        if tsp is None: tsp = _ts_parser(p[0])
        t = tsp(p[0])
        if t0 is None: t0 = t
        rows.append((t - t0, int(p[isda]), int(p[iscl]), int(p[isck]) if isck is not None else None))
    return rows


# ------------------------------------------------------------------ I2C decode
def decode(states):
    """states: (t, sda, scl) in time order -> transactions [(t_start, t_end, bytes)]; empty ones included."""
    tx = []; cur = None; bits = 0; val = 0; byts = []; psda = pscl = 1; viol = 0
    for t, sda, scl in states:
        if scl and pscl and sda != psda:
            if cur is not None: tx.append((cur, t, byts))
            if sda == 0: cur = t; bits = 0; val = 0; byts = []
            else: cur = None
        else:
            if sda != psda and scl != pscl: viol += 1       # both lines changed between two samples
        if cur is not None and not pscl and scl:
            if bits < 8: val = (val << 1) | sda; bits += 1
            else: byts.append(val); bits = 0; val = 0
        psda, pscl = sda, scl
    return tx, viol


def kind(b):
    if len(b) < 2: return 'EMPTY' if not b else 'ADDR only'
    if b[1] == 0x00: return 'CMD ' + ' '.join('%02X' % x for x in b[2:10]) + (' ..' if len(b) > 10 else '')
    if b[1] == 0x40: return 'DATA %d B' % (len(b) - 2)
    return 'OTHER ' + ' '.join('%02X' % x for x in b[:6])


# ------------------------------------------------------------------ segments
def segments(rows):
    """-> [(kind, t0, t1)], kind 'spi' (SCK toggling) or 'i2c' (SCK idle >= 50 ms with bus activity)."""
    end = rows[-1][0] if rows else 0
    if rows and rows[0][3] is None: return [('i2c', 0, end)]
    edges = [rows[i][0] for i in range(1, len(rows)) if rows[i][3] != rows[i - 1][3]]
    if not edges: return [('i2c', 0, end)]
    segs = []; a = edges[0]; prev = edges[0]
    for t in edges[1:]:
        if t - prev > 50_000_000: segs.append(('spi', a, prev)); a = t
        prev = t
    segs.append(('spi', a, prev))
    out = []; last = 0
    for k, s, e in segs:
        if s - last > 1_000_000: out.append(('i2c', last, s))
        out.append((k, s, e + 1)); last = e + 1
    if end - last > 1_000_000: out.append(('i2c', last, end))
    return out


# ------------------------------------------------------------------ SSD1306 model and planes
ARGS = {0x20: 1, 0x21: 2, 0x22: 2, 0x81: 1, 0xA8: 1, 0xD3: 1, 0xD5: 1, 0xD9: 1, 0xDB: 1, 0x8D: 1, 0xDA: 1, 0xA3: 2,
        0x23: 1, 0xD6: 1, 0x26: 6, 0x27: 6, 0x29: 5, 0x2A: 5}


class Panel:
    """GDDRAM + addressing (horizontal / page modes), enough for the lab's command set."""
    def __init__(s):
        s.ram = [bytearray(128) for _ in range(8)]; s.mode = 2; s.c0 = 0; s.c1 = 127; s.p0 = 0; s.p1 = 7
        s.col = 0; s.page = 0; s.contrast = None
    def cmd(s, c):
        i = 0
        while i < len(c):
            op = c[i]; i += 1; n = ARGS.get(op, 0); a = list(c[i:i + n]) + [0] * (n - len(c[i:i + n])); i += n
            if op == 0x20: s.mode = a[0] & 3
            elif op == 0x21: s.c0, s.c1 = a[0] & 127, a[1] & 127; s.col = s.c0
            elif op == 0x22: s.p0, s.p1 = a[0] & 7, a[1] & 7; s.page = s.p0
            elif op == 0x81: s.contrast = a[0]
            elif 0xB0 <= op <= 0xB7: s.page = op & 7
            elif op < 0x10: s.col = (s.col & 0xF0) | op
            elif op < 0x20: s.col = (s.col & 0x0F) | ((op & 7) << 4)
    def data(s, d):
        for v in d:
            s.ram[s.page][s.col] = v
            if s.mode == 0:
                s.col += 1
                if s.col > s.c1:
                    s.col = s.c0; s.page += 1
                    if s.page > s.p1: s.page = s.p0
            elif s.mode == 1:
                s.page += 1
                if s.page > s.p1:
                    s.page = s.p0; s.col += 1
                    if s.col > s.c1: s.col = s.c0
            else:
                s.col = min(s.col + 1, 127)
    def snapshot(s): return [bytes(p) for p in s.ram]


def planes(tx):
    """Group data writes into planes: [{'t0','t1','pages':{p: 128 B},'c': contrast}]."""
    out = []; cur = None; hdr = None; hdr_seen = False; last_pages = []; cons = []; last_end = -1
    def close():
        nonlocal cur
        if cur and cur['pages']: out.append(cur)
        cur = None
    for t0, t1, b in tx:
        if len(b) < 2 or b[0] not in (0x78, 0x7A): continue
        if b[1] == 0x00:
            c = b[2:]
            for j in range(len(c)):
                if c[j] == 0x22 and j + 2 < len(c):
                    hdr_seen = True; hdr = c[j + 1] if c[j + 1] == c[j + 2] and c[j + 1] < 8 else None
                if c[j] == 0x81 and j + 1 < len(c): cons.append((t0, c[j + 1]))
            continue
        if b[1] != 0x40: continue
        d = b[2:]
        if len(d) >= 1024 and not hdr_seen:              # whole plane in one transaction
            close(); out.append({'t0': t0, 't1': t1, 'pages': {p: d[p * 128:p * 128 + 128] for p in range(8)}}); continue
        if len(d) < 100: continue
        if hdr is not None: pg = hdr
        elif len(last_pages) >= 2: pg = (last_pages[-1] + (last_pages[-1] - last_pages[-2])) % 8
        elif last_pages: pg = (last_pages[-1] + 1) % 8
        else: pg = 0
        hdr = None
        if cur is None or pg in cur['pages']: close(); cur = {'t0': t0, 't1': t1, 'pages': {}}
        cur['pages'][pg] = bytes(d[:128]); cur['t1'] = t1; last_pages.append(pg)
    close()
    for pl in out:                                       # contrast set between the previous plane's end and this one's
        inside = [c for t, c in cons if last_end < t <= pl['t1']]
        before = [c for t, c in cons if t <= last_end]
        pl['c'] = inside[-1] if inside else (before[-1] if before else None); last_end = pl['t1']
    # repair labels from the cycle (a corrupted 81h, or two planes seen with the same label)
    succ = collections.defaultdict(collections.Counter)
    for a, b in zip(out, out[1:]):
        if a['c'] is not None and b['c'] is not None and a['c'] != b['c']: succ[a['c']][b['c']] += 1
    nxt = {a: c.most_common(1)[0][0] for a, c in succ.items()}
    for i in range(1, len(out)):
        p = out[i - 1]['c']
        if p in nxt and (out[i]['c'] == p or out[i]['c'] not in nxt): out[i]['c'] = nxt[p]
    return out


def plane_bits(pages):
    img = [[0] * 128 for _ in range(64)]
    for pg, d in pages.items():
        for x, v in enumerate(d[:128]):
            for y in range(8):
                if (v >> y) & 1: img[pg * 8 + y][x] = 1
    return img


def last_set(pls):
    """contrast -> the last complete plane with it (all 8 pages), in contrast order high to low."""
    best = {}
    for pl in pls:
        if len(pl['pages']) == 8: best[pl['c']] = pl
    return dict(sorted(best.items(), key=lambda kv: -(kv[0] or 0)))


# ------------------------------------------------------------------ PNG (no dependencies)
FONT = {  # 3x5
    'A': '010101111101101', 'B': '110101110101110', 'C': '011100100100011', 'D': '110101101101110', 'E': '111100110100111',
    'F': '111100110100100', 'G': '011100101101011', 'H': '101101111101101', 'I': '111010010010111', 'J': '001001001101010',
    'K': '101101110101101', 'L': '100100100100111', 'M': '101111111101101', 'N': '110101101101101', 'O': '010101101101010',
    'P': '110101110100100', 'Q': '010101101110011', 'R': '110101110101101', 'S': '011100010001110', 'T': '111010010010010',
    'U': '101101101101111', 'V': '101101101101010', 'W': '101101111111101', 'X': '101101010101101', 'Y': '101101010010010',
    'Z': '111001010100111', '0': '111101101101111', '1': '010110010010111', '2': '110001010100111', '3': '110001010001110',
    '4': '101101111001001', '5': '111100110001110', '6': '011100111101111', '7': '111001010010010', '8': '111101111101111',
    '9': '111101111001110', ' ': '000000000000000', '-': '000000111000000', ':': '000010000010000', '.': '000000000000010',
    '/': '001001010100100', '(': '010100100100010', ')': '010001001001010', '=': '000111000111000', '>': '100010001010100',
    '<': '001010100010001', ',': '000000000010100', '%': '101001010100101'}


class Canvas:
    def __init__(s, w, h, bg=(24, 24, 24)): s.w, s.h = w, h; s.px = bytearray(bytes(bg) * (w * h))
    def rect(s, x, y, w, h, c):
        for yy in range(max(0, y), min(s.h, y + h)):
            row = yy * s.w
            for xx in range(max(0, x), min(s.w, x + w)): s.px[3 * (row + xx):3 * (row + xx) + 3] = bytes(c)
    def text(s, x, y, txt, c=(210, 230, 255), k=2):
        for ch in txt.upper():
            g = FONT.get(ch, FONT[' '])
            for i, bit in enumerate(g):
                if bit == '1': s.rect(x + (i % 3) * k, y + (i // 3) * k, k, k, c)
            x += 4 * k
    def image(s, x, y, img, scale):                       # img: 64 rows of 0..1 floats
        for yy, row in enumerate(img):
            for xx, v in enumerate(row):
                g = max(0, min(255, int(round(v * 255)))); s.rect(x + xx * scale, y + yy * scale, scale, scale, (g, g, g))
    def save(s, path):
        raw = b''.join(b'\x00' + bytes(s.px[3 * s.w * y:3 * s.w * (y + 1)]) for y in range(s.h))
        def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
        open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', s.w, s.h, 8, 2, 0, 0, 0)) +
                               chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))


def render(rowsets, path, scale, rot):
    """rowsets: [(title, {contrast: plane})]; each row = grey composite + planes."""
    tw, th = 128 * scale + 8, 64 * scale + 22
    ncol = 1 + max((len(s) for _, s in rowsets), default=1)
    cv = Canvas(tw * ncol, th * max(1, len(rowsets)))
    for r, (title, sets) in enumerate(rowsets):
        y = r * th
        imgs = {c: plane_bits(pl['pages']) for c, pl in sets.items()}
        if rot: imgs = {c: [row[::-1] for row in im[::-1]] for c, im in imgs.items()}
        weights = {c: (c if c else 1) for c in imgs}; tot = sum(weights.values()) or 1
        grey = [[sum(imgs[c][yy][xx] * weights[c] for c in imgs) / tot for xx in range(128)] for yy in range(64)]
        cv.text(4, y + 5, title + ' - grey'); cv.image(4, y + 18, grey, scale)
        for k, (c, im) in enumerate(imgs.items()):
            x = (k + 1) * tw
            cv.text(x + 4, y + 5, 'plane %s' % ('%02X' % c if c is not None else '?')); cv.image(x + 4, y + 18, im, scale)
    cv.save(path)


# ------------------------------------------------------------------ SPI gap statistics
def spi_report(rows, s0, s1):
    seg = [r for r in rows if s0 <= r[0] <= s1]
    rises = [(seg[i][0], seg[i - 1][1], seg[i - 1][2]) for i in range(1, len(seg)) if seg[i][3] == 1 and seg[i - 1][3] == 0]
    if len(rises) < 10: return rises, []
    per = collections.Counter(rises[i + 1][0] - rises[i][0] for i in range(min(5000, len(rises) - 1))).most_common(1)[0][0]
    gaps = [i for i in range(len(rises) - 1) if rises[i + 1][0] - rises[i][0] > 3 * per]
    starts = [0] + [g + 1 for g in gaps]
    lens = collections.Counter(b - a for a, b in zip(starts, starts[1:] + [len(rises)]))
    import bisect
    ts = [r[0] for r in seg]; after = collections.Counter(); floats = []
    for g in gaps:
        t = rises[g][0]; i = bisect.bisect_right(ts, t + per * 6 // 10) - 1          # just after the trailing fall
        after[((rises[g][1], rises[g][2]), (seg[i][1], seg[i][2]))] += 1
        j = bisect.bisect_right(ts, t)
        while j < len(seg) and seg[j][0] < rises[g + 1][0] and not (seg[j][2] and not seg[j - 1][2]): j += 1
        if j < len(seg) and seg[j][0] < rises[g + 1][0]: floats.append(seg[j][0] - t)
    print('  SCK period %.0f ns (%.0f kHz), %d chunks, clocks per chunk %s' % (per, 1e6 / per, len(starts),
          ', '.join('%d x%d' % kv for kv in lens.most_common(5))))
    gl = sorted(rises[g + 1][0] - rises[g][0] for g in gaps)
    if gl: print('  gaps: min %.1f us, median %.1f us' % (gl[0] / 1e3, gl[len(gl) // 2] / 1e3))
    print('  (SDA,SCL) at the chunk end -> after the trailing SCK fall: ' +
          ', '.join('%s->%s x%d' % (a, b, n) for (a, b), n in after.most_common(4)))
    if floats:
        floats.sort(); print('  SCL rises inside %d of %d gaps (median %.2f us after the last rise)' % (len(floats), len(gaps), floats[len(floats) // 2] / 1e3))
    return rises, gaps


# ------------------------------------------------------------------ main
def summarize(name, tx, n=12):
    c = collections.Counter(kind(b) for _, _, b in tx)
    print('  %s: %d transactions' % (name, len(tx)))
    for k, v in c.most_common(n): print('    %5d  %s' % (v, k))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('capture'); ap.add_argument('-o', '--out', default=None, help='PNG path (default: next to the capture)')
    ap.add_argument('--rot180', action='store_true', help='turn the pictures 180 degrees (C8h / mirrored-plane captures)')
    ap.add_argument('--scale', type=int, default=3); ap.add_argument('--list', type=int, default=0, help='print the first N transactions per segment')
    a = ap.parse_args()
    rows = load_rows(a.capture)
    print('%s: %d change records, %.3f s' % (a.capture, len(rows), rows[-1][0] / 1e9 if rows else 0))
    asy, viol = decode([(t, s, c) for t, s, c, _ in rows])
    rowsets = []
    for k, s0, s1 in segments(rows):
        tx = [x for x in asy if s0 <= x[0] < s1]
        if not tx: continue
        print('\n[%s] %.1f .. %.1f ms' % (k.upper(), s0 / 1e6, s1 / 1e6))
        if k == 'i2c':
            summarize('decoded', tx)
            sets = last_set(planes(tx))
            if sets: rowsets.append(('I2C %.0f-%.0f ms' % (s0 / 1e6, s1 / 1e6), sets))
        else:
            rises, gaps = spi_report(rows, s0, s1)
            sent, _ = decode(rises)
            summarize('sent (sampled before each SCK rise)', sent); summarize('panel got (SDA/SCL as on the wire)', tx)
            sc = collections.Counter(tuple(b) for _, _, b in sent if b); pc = collections.Counter(tuple(b) for _, _, b in tx if b)
            ok = sum(min(v, pc[k2]) for k2, v in sc.items())
            print('  sent transactions that reached the panel intact: %d of %d (%.0f %%); empty START/STOPs at the panel: %d' %
                  (ok, sum(sc.values()), 100.0 * ok / max(1, sum(sc.values())), sum(1 for _, _, b in tx if not b)))
            spl = planes(sent); sets = last_set(spl)
            if sets: rowsets.append(('SPI sent %.0f-%.0f ms' % (s0 / 1e6, s1 / 1e6), sets))
            # what the panel stored: replay its own decode, snapshot at the end of each sent plane
            P = Panel(); ends = sorted((pl['t1'], pl['c']) for pl in spl if len(pl['pages']) == 8); got = {}; j = 0   # complete planes only
            for t0, t1, b in tx:
                while j < len(ends) and ends[j][0] < t0:
                    got[ends[j][1]] = {'pages': {p: P.snapshot()[p] for p in range(8)}}; j += 1
                if len(b) >= 2 and b[0] in (0x78, 0x7A):
                    if b[1] == 0x00: P.cmd(b[2:])
                    elif b[1] == 0x40: P.data(b[2:])
            if got: rowsets.append(('SPI panel got', dict(sorted(got.items(), key=lambda kv: -(kv[0] or 0)))))
        if a.list:
            for t0, t1, b in (sent if k == 'spi' else tx)[:a.list]: print('    %10.3f ms  %s' % (t0 / 1e6, kind(b)))
    print('\nline changes at the same instant (whole capture): %d' % viol)
    if rowsets:
        out = a.out or os.path.splitext(a.capture)[0] + '_decoded.png'
        render(rowsets, out, a.scale, a.rot180); print('picture: %s' % out)


if __name__ == '__main__':
    main()

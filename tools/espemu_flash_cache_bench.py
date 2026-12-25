#!/usr/bin/env python3
"""espemu_flash_cache_bench.py OUTDIR [--emu=PATH] [--seg=s] [--tp=x,y,z] [--yaw=mrad] [--pitch=mrad]

Flash chunk cache experiment in espemu (docs/FLASH_CHUNK_CACHE.md). OUTDIR holds app.bin, a 4 MiB nosdk8266 image built
with EXTRA_CXXFLAGS=-DMINESPCLONE_FLASH_CACHE=1. Drives the menus like tools/espemu_renderer_bench.py (New World, Riverlands),
runs `/set chunks flash test` (ring wrap-around self test on the real window), freezes streaming, then for each renderer
measures the average [FPS] frame time reading chunks from RAM and again after `/set chunks flash snap` (chunkVoxel / YMask /
Vertical / Coarse read the flash copy). Emulator numbers only, not hardware. Writes uart.log, drive.log, flash_bench.json."""
import json, subprocess, sys, os, re
out = sys.argv[1]
def arg(n, d=None): return next((a.split('=', 1)[1] for a in sys.argv if a.startswith('--' + n + '=')), d)
seg = float(arg('seg', 12)); tp = arg('tp'); yaw = arg('yaw'); pitch = arg('pitch', '0')
emu = arg('emu', os.environ.get('ESPEMU', 'esp8266emu'))
renderers = [(3, 'PlaneAoS'), (2, 'PlaneSoA'), (1, 'VSweep')]
args = [emu, '--flash', os.path.join(out, 'app.bin'), '--chip', 'esp12e', '--flash-size', '4194304', '--speed', '0',
        '--uart-log', os.path.join(out, 'uart.log'), '--st7735-dc', '5', '--st7735-cs', '4', '--st7735-size', '128x128',
        '--st7735-out', os.path.join(out, 'screen.ppm')]
p = subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=open(os.path.join(out, 'emu.err'), 'w'), text=True, bufsize=1)
log = open(os.path.join(out, 'drive.log'), 'w')
vt = 0.0; buf = ''; state = 'boot'; downs = 0; timers = []; cur = None; res = []; fcache = []
def send(c): log.write(f"{vt:8.3f} > {c}\n"); p.stdin.write(c + '\n'); p.stdin.flush()
def rx(s): send('rx 0 ' + s.encode().hex())
def at(t, c): timers.append((t, c)); timers.sort(key=lambda x: x[0])
def begin(label):
    global cur; cur = {'label': label, 'fps': [], 'ms': []}
def end():
    global cur; res.append(cur); cur = None
def cmd(c): return lambda: rx(c + '\n')
for ln in p.stdout:
    if not ln.startswith('{'): continue
    try: ev = json.loads(ln)
    except Exception: continue
    tt = ev.get('t')
    if 'vt_us' in ev: vt = ev['vt_us'] / 1e6
    if tt == 'stat' and state == 'nw' and downs < 8:
        downs += 1
        if 2 <= downs <= 7: rx('s')
        elif downs == 8: rx('\r')
    while timers and timers[0][0] <= vt:
        _, c = timers.pop(0)
        if callable(c): c()
        else: send(c)
    if tt == 'uart':
        buf += bytes.fromhex(ev['d']).decode('latin1')
        while '\n' in buf:
            l, buf = buf.split('\n', 1)
            if '[FCACHE]' in l or '[CHUNKS] residency' in l: log.write(f"{vt:8.3f} ! {l}\n"); fcache.append(l)
            if state == 'boot' and '| page Minespclone' in l: state = 'main'; at(vt + 0.4, 'rx 0 0d')
            elif state == 'main' and '| page PLAY GAME' in l: state = 'play'; at(vt + 0.4, 'rx 0 0d')
            elif state == 'play' and '| page NEW WORLD' in l: state = 'nw'; downs = 0
            elif state == 'nw' and 'gameplay started' in l:
                state = 'game'; t = vt
                at(t + 1.0, cmd('/set player freefly true'))
                if tp: at(t + 1.2, cmd(f'/tp {tp}'))
                if yaw: at(t + 1.5, cmd(f'$L:{yaw},{pitch}'))
                at(t + 3.0, cmd('/set chunks flash test'))
                at(t + 30.0, cmd('/set chunks freeze true'))
                k = t + 2.0
                while k < t + 40 + len(renderers) * 2 * seg + 10: at(k, cmd('$K:0')); k += 4.0
                s = t + 34.0
                for rid, name in renderers:
                    for mode in ('off', 'snap'):
                        at(s, cmd(f'$R:{rid}')); at(s + 0.4, cmd(f'/set chunks flash {mode}'))
                        if yaw: at(s + 0.8, cmd(f'$L:{yaw},{pitch}'))
                        at(s + 2.5, (lambda lab=f"{name} {'RAM' if mode == 'off' else 'flash'}": begin(lab)))
                        at(s + seg - 0.1, end)
                        s += seg
                at(s + 0.2, cmd('/set chunks flash status')); at(s + 1.0, 'quit')
            if cur is not None and l.startswith('[FPS]'):
                m = re.match(r'\[FPS\] ([\d.]+) fps \| frame ([\d.]+)', l)
                if m: cur['fps'].append(float(m.group(1))); cur['ms'].append(float(m.group(2)))
    if state == 'boot' and vt > 8: state = 'main'; send('rx 0 0d')
p.wait()
rows = [{'label': r['label'], 'fps': round(sum(r['fps']) / len(r['fps']), 2) if r['fps'] else 0,
         'ms': round(sum(r['ms']) / len(r['ms']), 2) if r['ms'] else 0, 'n': len(r['fps'])} for r in res]
json.dump({'rows': rows, 'fcache_lines': fcache}, open(os.path.join(out, 'flash_bench.json'), 'w'), indent=1)
for l in fcache: print(l)
for r in rows: print(f"{r['label']:16s} {r['fps']:6.2f} fps {r['ms']:7.2f} ms n={r['n']}")

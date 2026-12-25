#!/usr/bin/env python3
"""espemu_flash_tier_bench.py OUTDIR --mode=base|tier [--walk=s] [--emu=PATH]

Flash tier experiment in espemu (docs/FLASH_CHUNK_CACHE.md). OUTDIR holds app.bin, a 4 MiB nosdk8266 image built with
EXTRA_CXXFLAGS=-DMINESPCLONE_FLASH_CACHE=1. Menus as in tools/espemu_renderer_bench.py (New World, Riverlands), freefly, then
  base: nothing; tier: `/set chunks flash tier`, `auto`, and `free` after the spawn area has loaded (moves clean binary halves
  into flash and keeps moving new loads).
Then it flies forward at sprint speed (`$K:33`) for --walk virtual seconds so the ring shifts and streams, and every 10 s prints
the pool state (`/set chunks flash tstat`: free slots/halves, entries live, sector erases) and chunk residency, plus the average
[FPS] frame time. Emulator numbers only, not hardware."""
import json, subprocess, sys, os, re
out = sys.argv[1]
def arg(n, d=None): return next((a.split('=', 1)[1] for a in sys.argv if a.startswith('--' + n + '=')), d)
mode = arg('mode', 'base'); walk = float(arg('walk', 90)); emu = arg('emu', os.environ.get('ESPEMU', 'esp8266emu'))
args = [emu, '--flash', os.path.join(out, 'app.bin'), '--chip', 'esp12e', '--flash-size', '4194304', '--speed', '0',
        '--uart-log', os.path.join(out, f'uart_{mode}.log'), '--st7735-dc', '5', '--st7735-cs', '4', '--st7735-size', '128x128',
        '--st7735-out', os.path.join(out, f'screen_{mode}.ppm')]
p = subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=open(os.path.join(out, f'emu_{mode}.err'), 'w'), text=True, bufsize=1)
log = open(os.path.join(out, f'drive_{mode}.log'), 'w')
segs = []; seg = []; vt = 0.0; buf = ''; state = 'boot'; downs = 0; timers = []; fps = []; lines = []; measuring = False
def send(c): log.write(f"{vt:8.3f} > {c}\n"); p.stdin.write(c + '\n'); p.stdin.flush()
def rx(s): send('rx 0 ' + s.encode().hex())
def at(t, c): timers.append((t, c)); timers.sort(key=lambda x: x[0])
def cmd(c): return lambda: rx(c + '\n')
def setm(v): return lambda: globals().__setitem__('measuring', v)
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
            if '[FCACHE]' in l or '[CHUNKS] residency' in l: lines.append((round(vt, 1), l)); log.write(f"{vt:8.3f} ! {l}\n")
            if state == 'boot' and '| page Minespclone' in l: state = 'main'; at(vt + 0.4, 'rx 0 0d')
            elif state == 'main' and '| page PLAY GAME' in l: state = 'play'; at(vt + 0.4, 'rx 0 0d')
            elif state == 'play' and '| page NEW WORLD' in l: state = 'nw'; downs = 0
            elif state == 'nw' and 'gameplay started' in l:
                state = 'game'; t = vt
                at(t + 1.0, cmd('/set player freefly true')); at(t + 1.2, cmd('/set player noclip true'))
                if mode == 'tier':
                    at(t + 1.5, cmd('/set chunks flash tier')); at(t + 1.8, cmd('/set chunks flash auto'))
                    at(t + 20.0, cmd('/set chunks flash free'))
                at(t + 19.0, cmd('/set chunks status')); at(t + 19.2, cmd('/set chunks flash tstat'))
                at(t + 28.0, cmd('/set chunks status')); at(t + 28.2, cmd('/set chunks flash tstat'))
                w0 = t + 30.0
                at(w0, setm(True))
                k = w0 - 4
                while k < w0 + walk + 1: at(k, cmd('$K:33')); k += 0.4
                s = w0 + 10
                while s <= w0 + walk: at(s, cmd('/set chunks status')); at(s + 0.2, cmd('/set chunks flash tstat')); s += 10
                at(w0 + walk, setm(False))
                # stationary A/B at the end of the walk: same camera, chunks read from flash, then moved back into RAM
                e0 = w0 + walk + 3.0
                at(e0 - 1.0, cmd('/set chunks flash tstat'))
                if mode == 'tier': at(e0 - 0.5, cmd('/set chunks flash check'))
                at(e0 + 2.0, lambda: (globals().__setitem__('seg', []), globals().__setitem__('measuring', True)))
                at(e0 + 10.0, lambda: (globals().__setitem__('measuring', False), segs.append(('end state', list(seg)))))
                if mode == 'tier':
                    at(e0 + 10.5, cmd('/set chunks flash back')); at(e0 + 11.0, cmd('/set chunks flash tstat'))
                    at(e0 + 14.0, lambda: (globals().__setitem__('seg', []), globals().__setitem__('measuring', True)))
                    at(e0 + 22.0, lambda: (globals().__setitem__('measuring', False), segs.append(('after back', list(seg)))))
                    at(e0 + 24.0, 'quit')
                else: at(e0 + 12.0, 'quit')
            if measuring and l.startswith('[FPS]'):
                m = re.match(r'\[FPS\] ([\d.]+) fps \| frame ([\d.]+)', l)
                if m: fps.append((float(m.group(1)), float(m.group(2)))); seg.append(float(m.group(2)))
    if state == 'boot' and vt > 8: state = 'main'; send('rx 0 0d')
p.wait()
avg = (sum(f for f, _ in fps) / len(fps), sum(m for _, m in fps) / len(fps)) if fps else (0, 0)
json.dump({'mode': mode, 'fps': avg[0], 'ms': avg[1], 'n': len(fps), 'lines': lines}, open(os.path.join(out, f'tier_{mode}.json'), 'w'), indent=1)
for t, l in lines: print(t, l)
for n_, v_ in segs: print(f"segment {n_}: {sum(v_)/len(v_):.1f} ms avg over {len(v_)} frames" if v_ else f"segment {n_}: no frames")
print(f"mode={mode} walk={walk}s avg {avg[0]:.2f} fps {avg[1]:.1f} ms n={len(fps)}")

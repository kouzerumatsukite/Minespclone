#!/usr/bin/env python3
"""espemu_renderer_bench.py OUTDIR [--emu=PATH] [--oled] [--tp=x,y,z] [--yaw=mrad] [--pitch=mrad] [--seg=s] [--height=32|64|128] [--hsweep] [--freeze] [--modes=3,4]

V64ap: renderer benchmark in espemu (github.com/kouzerumatsukite/espemu). OUTDIR holds app.bin (4 MiB image) and
nm.txt (`xtensa-lx106-elf-nm -C -n app.elf`). The script drives the firmware over UART0: menus by their [UI] page
lines (Play Game > New World > Start New World, Riverlands), then `/set player freefly true`, `/tp`, `$L` for a fixed
camera (re-sent before every renderer), `$K:0` every 4 s, and `$R:0..3` for HDDA, Vertical Sweep, Plane SoA, Plane AoS,
SEG seconds each. Per renderer: average of the [FPS] lines after +2.5 s, espemu's CPU profiler (`prof cpu`) and, with
tools/espemu-missprof.patch applied to espemu, flash iCache code / PROGMEM data misses per address (miss_N.txt).
Writes bench.json, drive.log, uart.log, report.json and the last screen. Emulator numbers only, not hardware."""
import json, subprocess, sys, os, re, bisect
out = sys.argv[1]
def arg(n, d=None): return next((a.split('=', 1)[1] for a in sys.argv if a.startswith('--' + n + '=')), d)
oled = '--oled' in sys.argv
freeze = '--freeze' in sys.argv
seg = float(arg('seg', 12)); tp = arg('tp'); ndown = int(arg('downs', 6)); yaw = arg('yaw'); pitch = arg('pitch', '0')  # six New World rows above Start
height = int(arg('height', 32))
if height not in (32,64,128): raise ValueError('height must be 32, 64 or 128')
height_clicks = {32:0,64:1,128:2}[height]
if height_clicks and ndown!=6: raise ValueError('tall selection requires the new 6-row menu')
emu = arg('emu', os.environ.get('ESPEMU', 'esp8266emu'))
syms = os.path.abspath(os.path.join(out, 'syms.map'))
with open(os.path.join(out, 'nm.txt')) as f, open(syms, 'w') as g:
    for ln in f:
        p = ln.rstrip('\n').split(None, 2)
        if len(p) == 3 and len(p[0]) == 8 and p[1] in 'tTwWdDbBrR':
            g.write(f"                0x{p[0]}                {p[2].split('(')[0].replace(' ', '_')[:60]}\n")
args = [emu, '--flash', os.path.join(out, 'app.bin'), '--chip', 'esp12e', '--flash-size', '4194304', '--speed', '0',
        '--uart-log', os.path.join(out, 'uart.log'), '--report', os.path.join(out, 'report.json')]
if oled: args += ['--ssd1306-sda', '13', '--ssd1306-scl', '12', '--ssd1306-out', os.path.join(out, 'oled.ppm')]
else: args += ['--st7735-dc', '5', '--st7735-cs', '4', '--st7735-size', '128x128', '--st7735-out', os.path.join(out, 'screen.ppm')]
p = subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=open(os.path.join(out, 'emu.err'), 'w'), text=True, bufsize=1)
log = open(os.path.join(out, 'drive.log'), 'w')
def send(c):
    log.write(f"{vt:8.3f} > {c}\n"); p.stdin.write(c + '\n'); p.stdin.flush()
def rx(s): send('rx 0 ' + s.encode().hex())
vt = 0.0; buf = ''; state = 'boot'; t_state = 0.0; downs = 0; timers = []; segs = []; cur = None; game_t = None
send('symmap ' + syms)
def at(t, c): timers.append((t, c)); timers.sort(key=lambda x: x[0])
all_names=['HDDA','VSweep','PlaneSoA','PlaneAoS','HSweep']
ids=[int(x) for x in arg('modes','0,1,2,3,4' if '--hsweep' in sys.argv else '0,1,2,3').split(',')]
if not ids or any(i<0 or i>=len(all_names) for i in ids) or len(set(ids))!=len(ids):raise ValueError('Invalid --modes')
names=[all_names[i] for i in ids]
for ln in p.stdout:
    if not ln.startswith('{'): continue
    try: ev = json.loads(ln)
    except Exception: continue
    tt = ev.get('t')
    if 'vt_us' in ev: vt = ev['vt_us'] / 1e6
    if tt == 'stat' and state == 'nw' and downs < ndown + 2:
        if downs == 6 and height_clicks: # row 5: World Height, before down to Start
            rx('d'); height_clicks -= 1; continue
        downs += 1          # one key per stat event (~0.75 s emulated): 1 settle, ndown downs, Enter
        if 2 <= downs <= ndown + 1: rx('s')
        elif downs == ndown + 2: rx('\r')
    log.flush()
    while timers and timers[0][0] <= vt:
        _, c = timers.pop(0)
        if callable(c): c()
        else: send(c)
    if tt == 'uart':
        buf += bytes.fromhex(ev['d']).decode('latin1')
        while '\n' in buf:
            l, buf = buf.split('\n', 1)
            if '[UI] TFT menu | setting' in l or 'OLED menu | setting' in l: log.write(f"{vt:8.3f} ! {l}\n")
            if state == 'boot' and ('| page Minespclone' in l):
                state = 'main'; at(vt + 0.4, 'rx 0 ' + '0d')
            elif state == 'main' and '| page PLAY GAME' in l:
                state = 'play'; at(vt + 0.4, 'rx 0 ' + '0d')
            elif state == 'play' and '| page NEW WORLD' in l:
                state = 'nw'; downs = 0
            elif state == 'nw' and 'gameplay started' in l:
                state = 'game'; game_t = vt; log.write(f"{vt:8.3f} gameplay\n")
                for q in (1.35, 6.0): at(vt + q, 'rx 0 ' + '/set chunks status\n'.encode().hex())
                if tp:
                    at(vt + 1.0, 'rx 0 ' + '/set player freefly true\n'.encode().hex())
                    at(vt + 1.2, 'rx 0 ' + f'/tp {tp}\n'.encode().hex())
                if yaw: at(vt + 1.5, 'rx 0 ' + f'$L:{yaw},{pitch}\n'.encode().hex())
                t0 = vt + (34.0 if freeze else 7.0)
                if freeze:
                    at(vt + 31.0, 'rx 0 ' + '/set chunks freeze true\n'.encode().hex())
                    at(vt + 32.0, 'rx 0 ' + '/set chunks status\n'.encode().hex())
                k = vt + 2.0
                while k < t0 + len(names) * seg: at(k, 'rx 0 ' + '$K:0\n'.encode().hex()); k += 4.0
                for idx,r in enumerate(ids):
                    s = t0 + idx * seg
                    at(s, 'rx 0 ' + f'$R:{r}\n'.encode().hex())
                    if tp and not freeze: at(s + 0.6, 'rx 0 ' + f'/tp {tp}\n'.encode().hex())
                    elif freeze and yaw: at(s + 0.6, 'rx 0 ' + f'$L:{yaw},{pitch}\n'.encode().hex())
                    at(s + seg - 0.3, 'rx 0 ' + '/set chunks status\n'.encode().hex())
                    at(s + 2.5, 'prof cpu 1'); at(s + 2.5, 'prof reset all'); at(s + 2.5, 'missprof reset'); at(s + 2.5, 'missprof on')
                    at(s + 2.5, lambda: globals().__setitem__('cur', {'fps': [], 'ms': []}))
                    at(s + seg - 0.1, 'missprof dump ' + os.path.abspath(os.path.join(out, f'miss_{idx}.txt')))
                    at(s + seg - 0.1, 'missprof off')
                    at(s + seg - 0.1, 'prof cpu 1')   # emits the final snapshot
                    at(s + seg - 0.05, lambda: (segs.append(cur), globals().__setitem__('cur', None)))
                at(t0 + len(names) * seg + 0.05, 'rx 0 ' + '/set chunks status\n'.encode().hex())
                at(t0 + len(names) * seg + 0.6, 'quit')
            if cur is not None and l.startswith('[FPS]'):
                m = re.match(r'\[FPS\] ([\d.]+) fps \| frame ([\d.]+)', l)
                if m: cur['fps'].append(float(m.group(1))); cur['ms'].append(float(m.group(2)))
    elif tt == 'prof' and cur is not None and ev.get('cpu', {}).get('total', 0) > 0:
        cur['prof'] = ev
    if state == 'boot' and vt > 8: state = 'main'; send('rx 0 0d')   # no main page line: press once
p.wait()
res = []
for i, s in enumerate(segs[:len(names)]):
    if not s or 'prof' not in s: continue
    mt = {'c': 0, 'd': 0}
    mf = os.path.join(out, f'miss_{i}.txt')
    if os.path.exists(mf):
        for l in open(mf):
            k, a, n = l.split(); mt[k] += int(n)
    fps = sum(s['fps']) / len(s['fps']) if s['fps'] else 0
    ms = sum(s['ms']) / len(s['ms']) if s['ms'] else 0
    res.append({'r': names[i], 'fps': round(fps, 2), 'ms': round(ms, 2), 'n': len(s['fps']), 'miss_code': mt['c'], 'miss_data': mt['d'],
                'cpu': [(r['name'], r['hits']) for r in s['prof']['cpu']['rows']], 'cpu_total': s['prof']['cpu']['total']})
json.dump(res, open(os.path.join(out, 'bench.json'), 'w'), indent=1)
for r in res:
    print(f"{r['r']:9s} {r['fps']:6.2f} fps {r['ms']:7.2f} ms n={r['n']} code-miss={r['miss_code']} data-miss={r['miss_data']}")

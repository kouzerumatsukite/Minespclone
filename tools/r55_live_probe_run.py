#!/usr/bin/env python3
"""Run paired live streaming probe from identical disposable emulator images.
Usage: python3 tools/r55_live_probe_run.py ESPEMU APP_BIN OUTPUT_DIR
The probe recreates its research region inside a fresh copy; never use a personal flash image.
"""
import csv,json,re,statistics,subprocess,sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
emu,app,out=map(Path,sys.argv[1:]);out.mkdir(exist_ok=False,parents=True)
def run(mode):
    args=[str(emu.resolve()),'--flash',str(app.resolve()),'--chip','esp12e','--flash-size','4194304','--speed','0','--flash-latency',mode,'--uart-log',str(out/f'uart-{mode}.log'),'--st7735-dc','5','--st7735-cs','4','--st7735-size','128x128']
    rows=[];buf='';passed=False
    with (out/f'err-{mode}.log').open('w') as err:
        p=subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=err,text=True,bufsize=1)
        try:
            for line in p.stdout:
                if not line.startswith('{'):continue
                try:ev=json.loads(line)
                except json.JSONDecodeError:continue
                if ev.get('vt_us',0)>600_000_000 or (ev.get('t')=='stage' and ev.get('s')=='halted'):break
                if ev.get('t')!='uart':continue
                buf+=bytes.fromhex(ev['d']).decode('latin1')
                while '\n' in buf:
                    l,buf=buf.split('\n',1)
                    if '[R55L]' not in l:continue
                    if 'FAIL' in l:raise RuntimeError(l)
                    if 'PASS' in l:passed=True;break
                    fields=dict(re.findall(r'(\w+)=(\d+)',l))
                    if "tick" in fields:rows.append({'latency':mode,**{k:int(v) for k,v in fields.items()}})
                if passed:break
        finally:
            if p.poll() is None:
                try:p.stdin.write('quit\n');p.stdin.flush()
                except BrokenPipeError:pass
            try:p.wait(timeout=20)
            except subprocess.TimeoutExpired:p.kill();p.wait()
    if not passed or len(rows)!=160:raise RuntimeError(f'{mode}: pass={passed}, rows={len(rows)}')
    return rows
with ThreadPoolExecutor(max_workers=2) as ex:
    rows=sum(ex.map(run,['off','on']),[])
with (out/'raw.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n");w.writeheader();w.writerows(rows)
for mode in ['off','on']:
    for h in [32,128]:
        def select(enabled):
            return [r for r in rows if r['latency']==mode and r['h']==h and r['enabled']==enabled]
        for metric in ['stream_us','frame_us']:
            a=select(0);b=select(1)
            def ms(r,p):
                v=sorted(x[metric] for x in r)
                return (statistics.median(v) if p==.5 else v[int((len(v)-1)*p)])/1000
            print(mode,h,metric, 'median',f'{ms(a,.5):.3f}->{ms(b,.5):.3f}', 'p95',f'{ms(a,.95):.3f}->{ms(b,.95):.3f}')
        print('  consumed',sum(r['used'] for r in select(1)), 'attempts',sum(r['attempts'] for r in select(1)), 'lowest heap',min(r['min'] for r in select(0)),min(r['min'] for r in select(1)))

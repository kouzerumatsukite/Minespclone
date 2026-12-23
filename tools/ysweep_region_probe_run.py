#!/usr/bin/env python3
"""Run paired Y-Sweep region skipping probe from identical disposable emulator images.
Usage: python3 tools/ysweep_region_probe_run.py ESPEMU APP_BIN OUTPUT_DIR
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
                    if '[YREG]' not in l:continue
                    if 'FAIL' in l:raise RuntimeError(l)
                    if 'PASS' in l:passed=True;break
                    fields=dict(re.findall(r'(\w+)=(\d+)',l))
                    if "rep" in fields:rows.append({'latency':mode,**{k:int(v) for k,v in fields.items()}})
                if passed:break
        finally:
            if p.poll() is None:
                try:p.stdin.write('quit\n');p.stdin.flush()
                except BrokenPipeError:pass
            try:p.wait(timeout=20)
            except subprocess.TimeoutExpired:p.kill();p.wait()
    if not passed or len(rows)!=56:raise RuntimeError(f'{mode}: pass={passed}, rows={len(rows)}')
    return rows
with ThreadPoolExecutor(max_workers=2) as ex:
    rows=sum(ex.map(run,['off','on']),[])
with (out/'raw.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator="\n");w.writeheader();w.writerows(rows)
for mode in ['off','on']:
    for h in [32,128]:
        for sparse in [0,1]:
            def select(enabled):
                return [r for r in rows if r['latency']==mode and r['h']==h and r['sparse']==sparse and r['enabled']==enabled]
            a=select(0);b=select(1)
            aa=statistics.median(r['us'] for r in a);bb=statistics.median(r['us'] for r in b)
            print(mode,h,'unknown' if sparse else 'proven gap',f'{aa/1000:.3f}->{bb/1000:.3f} ms ({(bb/aa-1)*100:+.1f}%)', 'jumps',statistics.median(r['jumps'] for r in b), 'proofs',statistics.median(r['proofs'] for r in b))

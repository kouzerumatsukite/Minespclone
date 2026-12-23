#!/usr/bin/env python3
"""Disposable ESPemu LittleFS timing and actual physical flash-cut regression."""
import concurrent.futures
import csv
import json
import re
import subprocess
import sys
from pathlib import Path
emu,app,out=map(lambda x:Path(x).resolve(),sys.argv[1:4]);out.mkdir(exist_ok=True,parents=True)
def run(name,image,goal,cut=None,save=False):
    args=[str(emu),'--flash',str(image),'--chip','esp12e','--flash-size','4194304','--speed','0','--flash-latency','on','--uart-log',str(out/f'{name}.uart'),'--report',str(out/f'{name}.json'),'--st7735-dc','5','--st7735-cs','4','--st7735-size','128x128','--max-seconds','600']
    if save:args+=['--flash-out',str(out/f'{name}.bin')]
    if cut:args+=['--power-cut',cut,'--power-cut-stop']
    lines=[];buf='';passed=False;fired=None
    with (out/f'{name}.stderr').open('w') as err:
        p=subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=err,text=True,bufsize=1)
        try:
            for line in p.stdout:
                if not line.startswith('{'):continue
                try:ev=json.loads(line)
                except json.JSONDecodeError:continue
                if ev.get('t')=='powercut' and ev.get('state')=='cut':fired=ev;print(name,ev,flush=True)
                if ev.get('t')!='uart':continue
                buf+=bytes.fromhex(ev['d']).decode('latin1')
                while '\n' in buf:
                    l,buf=buf.split('\n',1)
                    if '[R55S]' not in l:continue
                    print(name,l,flush=True);lines.append(l)
                    if 'FAIL' in l:raise RuntimeError(f'{name}: {l}')
                    if (goal and goal in l) or (cut and 'PASS' in l):passed=True;break
                if passed:break
        finally:
            if p.poll() is None:
                try:p.stdin.write('quit\n');p.stdin.flush()
                except BrokenPipeError:pass
            try:p.wait(timeout=20)
            except subprocess.TimeoutExpired:p.kill();p.wait()
    if goal and not passed:raise RuntimeError(f'{name}: no {goal}')
    report=json.loads((out/f'{name}.json').read_text())
    return lines,report,fired
if not (out/'fixture.bin').exists():
    logs,r,_=run('fixture',app,'READY',save=True)
    rows=[dict(re.findall(r'(\w+)=(\d+)',l)) for l in logs if 'mode=' in l]
    with (out/'benchmark.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
if not (out/'uncut.json').exists():
    logs,report,_=run('uncut',out/'fixture.bin','PASS',save=True)
    print('uncut report flash keys', {k:v for k,v in report.items() if 'flash' in k or 'power' in k},flush=True)
# Explicit cut case list can be provided after measuring uninterrupted operations.
def case(cut):
    name='cut-'+cut.replace(':','-')
    logs,report,fired=run(name,out/'fixture.bin',None,cut=cut,save=True)
    if not fired:return {'cut':cut,'outcome':'not reached','operation':'','address':'','size':'','done':'','reboot':''}
    logs2,_,_=run(name+'-reboot',out/f'{name}.bin','PASS')
    return {'cut':cut,'outcome':'PASS',**{k:fired[k] for k in ('operation','address','size','done')},'reboot':next(l for l in logs2 if 'PASS' in l)}
if len(sys.argv)>4:
    with concurrent.futures.ThreadPoolExecutor(max_workers=3) as ex:rows=list(ex.map(case,sys.argv[4:]))
    csvpath=out/'cuts.csv'
    old=list(csv.DictReader(csvpath.open())) if csvpath.exists() else []
    bycut={r['cut']:r for r in old+rows}
    with csvpath.open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(bycut.values())

#!/usr/bin/env python3
"""8 paired NoSDK runs plus 8 cold reboots: unique placements, slab count x pacing."""
import concurrent.futures,csv,json,re,subprocess,sys
from pathlib import Path
emu,app,out=map(lambda s:Path(s).resolve(),sys.argv[1:4])
out.mkdir(exist_ok=True,parents=True)
def run(name,image,command,goal,save=False):
    args=[str(emu),'--flash',str(image),'--chip','esp12e','--flash-size','4194304','--speed','0','--flash-latency','on','--uart-log',str(out/f'{name}.uart'),'--report',str(out/f'{name}.json'),'--st7735-dc','5','--st7735-cs','4','--st7735-size','128x128','--max-seconds','600']
    if save:args+=['--flash-out',str(out/f'{name}.bin')]
    buf='';sent=False;passed=False;row=None
    with (out/f'{name}.stderr').open('w') as err:
        p=subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=err,text=True,bufsize=1)
        try:
            for line in p.stdout:
                if not line.startswith('{'):continue
                try:ev=json.loads(line)
                except json.JSONDecodeError:continue
                if ev.get('t')!='uart':continue
                buf+=bytes.fromhex(ev['d']).decode('latin1')
                while '\n' in buf:
                    l,buf=buf.split('\n',1)
                    if '[R55M]' not in l:continue
                    print(name,l,flush=True)
                    if 'COMMAND' in l and not sent:
                        p.stdin.write(f'rx 0 {ord(command):02x}\n');p.stdin.flush();sent=True
                    if 'FAIL' in l:raise RuntimeError(l)
                    if 'slabs=' in l:row=dict(re.findall(r'(\w+)=(\d+)',l))
                    if goal in l:passed=True;break
                if passed:break
        finally:
            if p.poll() is None:
                try:p.stdin.write('quit\n');p.stdin.flush()
                except BrokenPipeError:pass
            try:p.wait(timeout=20)
            except subprocess.TimeoutExpired:p.kill();p.wait()
    if not passed:raise RuntimeError(f'{name}: no {goal}')
    return row
def bench(mode):
    row=run(f'bench{mode}',app,str(mode),'[R55M] PASS',True)
    if row is None:raise RuntimeError('missing row')
    run(f'reboot{mode}',out/f'bench{mode}.bin',chr(ord('a')+mode),'REBOOT PASS')
    return row
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as ex:rows=list(ex.map(bench,range(8)))
with (out/'matrix.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)

#!/usr/bin/env python3
"""Disposable ESPemu write-handle benchmark and reboot oracle."""
import concurrent.futures,csv,json,re,subprocess,sys
from pathlib import Path
emu,app,out=map(lambda x:Path(x).resolve(),sys.argv[1:4]);out.mkdir(exist_ok=True,parents=True)
def run(name,image,goal,cut=None,save=False,command=None):
    args=[str(emu),'--flash',str(image),'--chip','esp12e','--flash-size','4194304','--speed','0','--flash-latency','on','--uart-log',str(out/f'{name}.uart'),'--report',str(out/f'{name}.json'),'--st7735-dc','5','--st7735-cs','4','--st7735-size','128x128','--max-seconds','600']
    if save:args+=['--flash-out',str(out/f'{name}.bin')]
    if cut:args+=['--power-cut',cut,'--power-cut-stop']
    lines=[];buf='';passed=False;fired=None;sent=False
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
                    if '[R55W]' not in l:continue
                    print(name,l,flush=True);lines.append(l)
                    if command is not None and not sent and 'COMMAND' in l:
                        p.stdin.write(f'rx 0 {ord(command):02x}\n');p.stdin.flush();sent=True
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
    # UART can be buffered around the cut event; the persisted wire log is
    # also examined for actually observed ACK lines, never speculative ones.
    wire=(out/f'{name}.uart').read_text(errors='replace')
    return lines,fired,wire
if not (out/'fixture.bin').exists():
    logs,_,_=run('fixture',app,'READY',save=True)
if not (out/'benchmark.csv').exists():
    def bench(command):
        logs,_,wire=run('bench-'+command,out/'fixture.bin','BENCH PASS',command=command)
        row=next(x for x in wire.split('[R55W]') if 'route=' in x)
        return dict(re.findall(r'(\w+)=(\d+)',row))
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as ex:rows=list(ex.map(bench,'012345'))
    assert len(rows)==6
    with (out/'benchmark.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
if not (out/'uncut.json').exists():run('uncut',out/'fixture.bin','PASS',save=True,command='p')
def case(cut):
    name='cut-'+cut.replace(':','-')
    logs,fired,wire=run(name,out/'fixture.bin',None,cut=cut,save=True,command='p')
    ack1='[R55W] ACK1' in wire;ack2='[R55W] ACK2' in wire
    if not fired:return {'cut':cut,'outcome':'not reached','ack1':ack1,'ack2':ack2,'a':'','b':'','operation':'','address':'','size':'','done':''}
    logs2,_,_=run(name+'-reboot',out/f'{name}.bin','PASS',command='p')
    match=re.search(r'a=(\d+) b=(\d+)',next(l for l in logs2 if 'RECOVERY' in l))
    a,b=map(int,match.groups())
    if (ack1 and a!=1) or (ack2 and b!=1):raise RuntimeError(f'{name}: lost acknowledged edit')
    return {'cut':cut,'outcome':'PASS','ack1':ack1,'ack2':ack2,'a':a,'b':b,**{k:fired[k] for k in ('operation','address','size','done')}}
if len(sys.argv)>4:
    with concurrent.futures.ThreadPoolExecutor(max_workers=3) as ex:rows=list(ex.map(case,sys.argv[4:]))
    csvpath=out/'cuts.csv';old=list(csv.DictReader(csvpath.open())) if csvpath.exists() else []
    bycut={r['cut']:r for r in old+rows}
    with csvpath.open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(bycut.values())

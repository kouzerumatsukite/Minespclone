#!/usr/bin/env python3
"""Run actual NoSDK scheduler with injected 50-ms game clock, real emulated flash latency."""
import concurrent.futures,csv,json,re,subprocess,sys
from pathlib import Path
emu,app,out=map(lambda s:Path(s).resolve(),sys.argv[1:4]);out.mkdir(exist_ok=True,parents=True)
def run(name,image,command,goal,save=False,cut=None):
    args=[str(emu),'--flash',str(image),'--chip','esp12e','--flash-size','4194304','--speed','0','--flash-latency','on','--uart-log',str(out/f'{name}.uart'),'--report',str(out/f'{name}.json'),'--st7735-dc','5','--st7735-cs','4','--st7735-size','128x128','--max-seconds','600']
    if save:args+=['--flash-out',str(out/f'{name}.bin')]
    if cut:args+=['--power-cut',cut,'--power-cut-stop']
    buf='';sent=False;passed=False;row=None;fired=None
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
                    if '[R55D]' not in l:continue
                    print(name,l,flush=True)
                    if 'COMMAND' in l and not sent:
                        p.stdin.write(f'rx 0 {ord(command):02x}\n');p.stdin.flush();sent=True
                    if 'FAIL' in l:raise RuntimeError(l)
                    if 'route=' in l or 'CUT CHECK' in l:row=dict(re.findall(r'(\w+)=(\d+)',l))
                    if goal and goal in l:passed=True;break
                    if cut and 'CUT PASS' in l:passed=True;break
                if passed:break
        finally:
            if p.poll() is None:
                try:p.stdin.write('quit\n');p.stdin.flush()
                except BrokenPipeError:pass
            try:p.wait(timeout=20)
            except subprocess.TimeoutExpired:p.kill();p.wait()
    if not passed and not fired:raise RuntimeError(f'{name}: no {goal}')
    return row,fired,(out/f'{name}.uart').read_text(errors='replace')
def bench(mode):
    row,_,_=run('bench'+str(mode),app,str(mode),'BENCH PASS',True)
    if row is None:raise RuntimeError('missing row')
    run('reboot'+str(mode),out/f'bench{mode}.bin',str(4+mode//2),'REBOOT PASS')
    return row
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as ex: rows=list(ex.map(bench,range(4)))
run('idle',app,'6','IDLE RAM ONLY',True)
run('idle-reboot',out/'idle.bin','7','REBOOT PASS')
with (out/'benchmark.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)

if len(sys.argv)>4:
    run('uncut',out/'idle.bin','8','CUT PASS',True)
    def case(cut):
        name='cut-'+cut.replace(':','-')
        _,fired,wire=run(name,out/'idle.bin','8',None,True,cut=cut)
        ack1='[R55D] ACK1' in wire;ack2='[R55D] ACK2' in wire
        if not fired:return dict(cut=cut,outcome='not reached',ack1=ack1,ack2=ack2,a='',b='',operation='',address='',size='',done='')
        row,_,_=run(name+'-reboot',out/f'{name}.bin','9','REBOOT PASS')
        assert row is not None
        a,b=int(row['a']),int(row['b'])
        assert not ack1 or a==1,(cut,'lost ACK1')
        assert not ack2 or b==1,(cut,'lost ACK2')
        return dict(cut=cut,outcome='PASS',ack1=ack1,ack2=ack2,a=a,b=b,**{k:fired[k] for k in ('operation','address','size','done')})
    with concurrent.futures.ThreadPoolExecutor(max_workers=3) as ex: cuts=list(ex.map(case,sys.argv[4:]))
    with (out/'cuts.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(cuts[0]),lineterminator='\n');w.writeheader();w.writerows(cuts)

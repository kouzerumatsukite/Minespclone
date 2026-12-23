#!/usr/bin/env python3
import csv,json,os,re,subprocess,sys,time,pathlib,concurrent.futures
# Usage: tall_powercut_run.py TRACE_EMULATOR PROBE_OUTPUT FRESH_RESULTS 64|128 [pilot|full]
emu=pathlib.Path(sys.argv[1]).resolve()
ROOT=pathlib.Path(sys.argv[2]).resolve()
RESULTS=pathlib.Path(sys.argv[3]).resolve()
RESULTS.mkdir(parents=True,exist_ok=False)
assert (ROOT/'app.bin').stat().st_size==4194304
nm={x.split()[-1]:x.split()[0] for x in (ROOT/'nm.txt').read_text().splitlines() if len(x.split())>=3}
env=dict(os.environ,TCUT_PHASE_ADDR=nm['tcut_phase'],TCUT_ACK_ADDR=nm['tcut_ack'])
def run(name,src,mode,h,cut=None):
 d=RESULTS/name;d.mkdir(parents=True,exist_ok=False);out=d/'flash.bin'
 args=[str(emu),'--flash',str(src),'--flash-out',str(out),'--chip','esp12e','--flash-size','4194304','--speed','0','--flash-latency','off','--max-seconds','60','--uart-log',str(d/'uart.log'),'--st7735-dc','5','--st7735-cs','4','--st7735-size','128x128']
 if cut:args+=['--power-cut',cut,'--power-cut-stop']
 buf='';result=None;evcut=None;sent=False
 with open(d/'stderr.log','w') as f:
  p=subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=f,text=True,bufsize=1,env=env)
  try:
   for line in p.stdout:
    if not line.startswith('{'):continue
    try:e=json.loads(line)
    except json.JSONDecodeError:continue
    if e.get('t')=='powercut' and e.get('state')=='cut':evcut=e;break
    if e.get('vt_us',0)>60_000_000:break
    if e.get('t')!='uart':continue
    buf+=bytes.fromhex(e['d']).decode('latin1')
    while '\n' in buf:
     line,buf=buf.split('\n',1)
     if '[TCUT] READY' in line and not sent:
      p.stdin.write('rx 0 '+(mode+('6' if h==64 else '8')).encode().hex()+'\n');p.stdin.flush();sent=True
     if '[TCUT]' in line and ('PASS' in line or 'FAIL' in line):result=line;break
    if result:break
  finally:
   if p.poll() is None and not evcut:
    try:p.stdin.write('quit\n');p.stdin.flush()
    except BrokenPipeError:pass
   try:p.wait(timeout=20)
   except subprocess.TimeoutExpired:p.kill();p.wait()
 trace=[]
 for line in (d/'stderr.log').read_text().splitlines():
  if line.startswith('TCUT_MUT '):
   _,idx,phase,ack,kind,addr,size=line.split();trace.append((int(idx),int(phase),int(ack),kind,int(addr),int(size)))
 return out,result,evcut,trace
if __name__=='__main__':
 h=int(sys.argv[4]); assert h in (64,128); flag=sys.argv[5] if len(sys.argv)>5 else 'full'
 seed,res,ev,tr=run(f'{h}-seed',ROOT/'app.bin','s',h);print('seed',res,len(tr),flush=True);assert res and 'SEED PASS' in res and seed.exists()
 clean,res,ev,trace=run(f'{h}-clean',seed,'m',h);print('clean mutate',res,len(trace),flush=True);assert res and 'MUTATE PASS' in res
 _,res,_,_=run(f'{h}-clean-verify',clean,'v',h);print('clean verify',res,flush=True);assert res and 'low=1 high=1 pose=1' in res
 with open(RESULTS/f'trace-{h}.csv','w') as f:
  w=csv.writer(f);w.writerow(('ordinal','phase','ack','kind','addr','size'));w.writerows(trace)
 cases=[]
 for phase in (1,2,3):
  group=[t for t in trace if t[1]==phase];print('phase',phase,'count',len(group),'first',group[:3],'last',group[-3:],flush=True);assert group
  # Choose first and last program plus first erase when available; choose one phase-1
  # mutation after an acknowledged earlier record if available.
  sel=[]
  for kind in ('program','erase'):
   g=[t for t in group if t[3]==kind];
   if g:sel.append(g[0]);
   if kind=='program' and len(g)>1 and flag!='pilot':sel.append(g[-1])
  if phase==1 and flag!='pilot':
   g=[t for t in group if t[2] in (1,2)]
   if g:sel.append(g[0])
  for t in dict.fromkeys(sel):
   for prefix in (0,t[5]//2,t[5]):cases.append((t,prefix))
 def each(item):
  t,prefix=item;idx,phase,ack,kind,addr,size=t;name=f'{h}-p{phase}-n{idx}-b{prefix}';out,res,ev,tr=run(name,seed,'m',h,f'{idx}:{prefix}')
  valid=bool(ev and ev.get('operation')==kind and ev.get('address')==addr and ev.get('size')==size and ev.get('done')==prefix and tr and tr[-1]==t and out.exists())
  if not valid:return [h,*t,prefix,False,'bad cut '+str(ev)+' '+str(res),'','','',False]
  srcbytes=clean.read_bytes();cutbytes=out.read_bytes();outside=srcbytes[:0x200000]==cutbytes[:0x200000] and srcbytes[0x3fb000:]==cutbytes[0x3fb000:]
  _,res,_,_=run(name+'-verify',out,'v',h)
  m=re.search(r'VERIFY PASS h=\d+ low=(\d) high=(\d) pose=(\d)',res or '')
  ok=False;lo=hi=pose=''
  if m:
   lo,hi,pose=map(int,m.groups());ok=(not ack&1 or lo==1) and (not ack&2 or hi==1) and (phase!=1 or pose==0) and (phase!=3 or (lo,hi,pose)==(1,1,1)) and outside
  return [h,*t,prefix,valid,res,lo,hi,pose,ok]
 with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool,open(RESULTS/f'cuts-{h}.csv','w',newline='') as f:
  w=csv.writer(f);w.writerow(('height','ordinal','phase','ack','kind','address','size','prefix','cut_matched','recovery','low','high','pose','pass'))
  rows=[]
  for row in pool.map(each,cases):print(row,flush=True);w.writerow(row);f.flush();rows.append(row)
  print('TOTAL',len(rows),'PASS',sum(r[-1] for r in rows),flush=True)
  if not all(r[-1] for r in rows):sys.exit(1)

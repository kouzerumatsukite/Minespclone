#!/usr/bin/env python3
"""Run the isolated NoSDK #159 test image on disposable espemu flash, then reboot.
Usage: python3 tools/tall159_probe_run.py EMULATOR PROBE_ELF OUTPUT_DIR
Never point at a personal flash image. Output directory must not contain app.bin.
"""
import json, subprocess, sys, os
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from tools.builder_server import elf_to_nosdk_bin
emu,elf,out=map(Path,sys.argv[1:])
out.mkdir(parents=True,exist_ok=True)
app=out/'app.bin'
if app.exists(): raise SystemExit('Refusing to overwrite existing flash. Choose a fresh directory.')
elf_to_nosdk_bin(elf,app)
for run,src in [(1,app),(2,out/'flash-1.bin')]:
    dest=out/f'flash-{run}.bin'
    args=[str(emu.resolve()),'--flash',str(src),'--flash-out',str(dest),'--chip','esp12e','--flash-size','4194304','--speed','0','--uart-log',str(out/f'uart-{run}.log'),'--st7735-dc','5','--st7735-cs','4','--st7735-size','128x128']
    with (out/f'err-{run}.log').open('w') as err:
        p=subprocess.Popen(args,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=err,text=True,bufsize=1)
        buf='';passed=False;cases=0
        try:
            for line in p.stdout:
                if not line.startswith('{'):continue
                try:ev=json.loads(line)
                except json.JSONDecodeError:continue
                if ev.get("t")=="stage" and ev.get("s")=="halted":break
                if ev.get('vt_us',0)>300_000_000:break
                if ev.get('t')!='uart':continue
                buf+=bytes.fromhex(ev['d']).decode('latin1')
                while '\n' in buf:
                    l,buf=buf.split('\n',1)
                    if '[T159]' not in l:continue
                    print(f'run={run} {l}',flush=True)
                    if '[T159] FAIL' in l:raise RuntimeError(l)
                    if ('WARM PASS' if run==1 else 'COLD PASS') in l:cases+=1
                    if '[T159] PASS' in l:passed=cases==3;break
                if passed:break
        finally:
            if p.poll() is None:
                try:p.stdin.write('quit\n');p.stdin.flush()
                except BrokenPipeError:pass
            p.wait(timeout=20)
        if not passed or not dest.exists():raise SystemExit(f'run {run}: incomplete or flash not persisted')

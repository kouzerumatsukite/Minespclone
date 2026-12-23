"""Run disposable LittleFS power-cut trials in espemu. No board is accessed."""
import argparse, csv, pathlib, re, shutil, struct, subprocess, time

ap=argparse.ArgumentParser()
ap.add_argument("emu",type=pathlib.Path)
ap.add_argument("build",type=pathlib.Path)
ap.add_argument("nm",type=pathlib.Path)
ap.add_argument("--cut-emu",type=pathlib.Path,required=True)
ap.add_argument("--quick",action="store_true")
a=ap.parse_args()
emu=a.emu.resolve(); build=a.build.resolve()
out=build/"fault-results-v7";out.mkdir(exist_ok=False)
symbols=subprocess.check_output([str(a.nm.resolve()),str(build/"bench.elf")],text=True)
def address(name):
    return "0x"+re.search(r"^([0-9a-fA-F]+) [Tt] "+name+r"$",symbols,re.M)[1]
ADDR=0x1ff000
MAGIC=0x156c07aa

def config(src,dst,stage,mode=0,op=0,kind=0,n=0,after=0):
    b=bytearray(src.read_bytes())
    if len(b)<4*1024*1024:b.extend(b"\xff"*(4*1024*1024-len(b)))
    struct.pack_into("<7I",b,ADDR,MAGIC,stage,mode,op,kind,n,after)
    dst.write_bytes(b)

def run(label,image,cut=False):
    uart=out/(label+".uart"); flash=out/(label+".bin")
    cmd=[str(a.cut_emu.resolve() if cut else emu),"--flash",str(image),"--flash-out",str(flash),
         "--speed","0","--quiet","--sym-setup",address("setup"),"--sym-loop",address("loop"),
         "--until-loops","1000000","--uart-log",str(uart)]
    cmd.append("--no-stdin")
    with (out/(label+".log")).open("wb") as log:
        p=subprocess.Popen(cmd,stdin=subprocess.DEVNULL,stdout=log,stderr=log)
        deadline=time.monotonic()+600
        sent=False
        try:
            while p.poll() is None:
                if uart.exists():
                    s=uart.read_text(errors="replace")
                    if "FAIL line=" in s:raise RuntimeError(label+" assertion: "+s[-400:])
                    if cut and not sent and "[LUNA156] CUT" in s:
                        sent=True
                        # Stock espemu periodically persists dirty flash. The guest is frozen at the callback.
                        time.sleep(2);p.kill();p.wait();break
                if time.monotonic()>deadline:raise TimeoutError(label)
                time.sleep(.1)
            if p.returncode and not (cut and sent):raise RuntimeError(label+" emulator exit "+str(p.returncode))
        finally:
            if p.poll() is None:p.kill();p.wait()
            if p.stdin:p.stdin.close()
    s=uart.read_text(errors="replace")
    if cut and not sent:raise RuntimeError(label+" did not reach cut")
    if not flash.exists():shutil.copyfile(image,flash)
    if not flash.exists():raise RuntimeError(label+" missing flash")
    return s,flash

s,seed=run("seed",build/"flash.bin")
assert "[LUNA156] SEED_DONE" in s
rows=[]
for mode in range(3):
  for op in range(2):
    label=f"m{mode}_op{op}"
    inp=out/(label+"_dry_input.bin");config(seed,inp,1,mode,op)
    s,_=run(label+"_dry",inp)
    match=re.search(r"OP_DONE mode=\d+ op=\d+ programs=(\d+) erases=(\d+)",s)
    if not match:raise RuntimeError(label+" missing dry result: "+s[-400:])
    counts=list(map(int,match.groups()))
    print(label,"block programs/erases",counts,flush=True)
    for kind,count in enumerate(counts,1):
      if not count:continue
      ns=sorted({1,count} if a.quick else {1, min(2,count), (count+1)//2,count})
      for n in ns:
        for after in (0,1):
          tag=f"{label}_k{kind}_n{n}_a{after}"
          inp=out/(tag+"_input.bin");config(seed,inp,2,mode,op,kind,n,after)
          s,cutimage=run(tag,inp,True)
          verifyin=out/(tag+"_verify_input.bin");config(cutimage,verifyin,3,mode,op)
          v,_=run(tag+"_verify",verifyin)
          m=re.search(r"VERIFY_DONE mode=\d+ op=\d+ old=(\d+) new=(\d+)",v)
          if not m:raise RuntimeError(tag+" verify missing: "+v[-400:])
          rows.append([mode,op,kind,n,after,*map(int,m.groups())])
          # Preserve UART logs and the CSV; large intermediate images are disposable.
          for f in (inp,cutimage,verifyin,out/(tag+"_verify.bin")):
              if f.exists():f.unlink()
          with (out/"results.csv").open("w",newline="") as f:
              w=csv.writer(f);w.writerow(["mode","operation","kind","ordinal","after","old_keys","new_keys"]);w.writerows(rows)
print("passed",len(rows),"cut/reboot cases",flush=True)

"""Run disposable ESPemu images. Pass emulator, nm, and build directory."""
import argparse,csv,pathlib,struct,subprocess
p=argparse.ArgumentParser()
p.add_argument("emulator");p.add_argument("nm");p.add_argument("build")
p.add_argument("--edits",type=int,default=96)
p.add_argument("--latency",choices=["on","off","both"],default="both")
p.add_argument("--out",default="tools/voxel_delta_lab/esp.csv")
a=p.parse_args();root=pathlib.Path(a.build).resolve();assert 16<=a.edits<=512
syms={}
for line in subprocess.check_output([a.nm,str(root/"bench.elf")],text=True).splitlines():
 fields=line.split()
 if len(fields)==3 and fields[2] in ("setup","loop"):syms[fields[2]]="0x"+fields[0]
assert len(syms)==2
base=bytearray((root/"flash.bin").read_bytes());base.extend(b"\xff"*(4194304-len(base)))
runs=root/"runs";runs.mkdir(exist_ok=True)
def run(data,tag,lat):
 inp=runs/(tag+"-in.bin");out=runs/(tag+"-out.bin");log=runs/(tag+".log")
 inp.write_bytes(data)
 subprocess.run([a.emulator,"--flash",str(inp),"--flash-out",str(out),
  "--flash-latency",lat,"--speed","0","--quiet","--no-stdin",
  "--sym-setup",syms["setup"],"--sym-loop",syms["loop"],
  "--until-loops","10","--uart-log",str(log)],check=True,timeout=1800,
  stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
 text=log.read_text(errors="replace")
 if "[VD] DONE" not in text:raise RuntimeError(tag+": "+text[-1000:])
 return (out.read_bytes() if out.exists() else bytes(data)),text
rows=[]
for lat in (["off","on"] if a.latency=="both" else [a.latency]):
 for work in range(3):
  for mode in range(2):
   tag=f"{lat}-{work}-{mode}-{a.edits}";image=bytearray(base)
   struct.pack_into("<5I",image,0x1ff000,0x56444c31,mode,work,a.edits,0)
   saved,log=run(image,tag,lat)
   line=next(x for x in log.splitlines() if x.startswith("[VD] mode="))
   cold=next(x for x in log.splitlines() if x.startswith("[VD] cold_cycles="))
   row=dict(x.split("=",1) for x in line[5:].split())
   row.update({"cold_"+k:v for k,v in (x.split("=",1) for x in cold[5:].split())})
   image=bytearray(saved);struct.pack_into("<5I",image,0x1ff000,0x56444c31,mode,work,a.edits,1)
   _,reboot=run(image,tag+"-reboot",lat)
   assert "[VD] REBOOT_OK" in reboot
   row["latency"]=lat;row["reboot"]="pass";rows.append(row)
   print("completed",tag,flush=True)
with open(a.out,"w",newline="") as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)

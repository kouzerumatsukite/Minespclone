"""Compare measured peak arena plus sampled stack on fresh disposable espemu images."""
import argparse,csv,pathlib,re,struct,subprocess
ap=argparse.ArgumentParser()
ap.add_argument("emu",type=pathlib.Path);ap.add_argument("nm",type=pathlib.Path);ap.add_argument("build",type=pathlib.Path)
a=ap.parse_args();build=a.build.resolve();emu=a.emu.resolve()
out=build/"equal-results";out.mkdir(exist_ok=False)
symbols=subprocess.check_output([str(a.nm.resolve()),str(build/"bench.elf")],text=True)
def addr(n):return "0x"+re.search(r"^([0-9a-fA-F]+) [Tt] "+n+r"$",symbols,re.M)[1]
def config(src,dst,stage,mode,pad):
    b=bytearray(src.read_bytes());b.extend(b"\xff"*(4194304-len(b)))
    struct.pack_into("<7I",b,0x1ff000,0x156c07aa,stage,mode,0,0,pad,0);dst.write_bytes(b)
def run(tag,src,stage,mode,pad):
    inp=out/(tag+".input.bin");dest=out/(tag+".bin");uart=out/(tag+".uart")
    config(src,inp,stage,mode,pad)
    cmd=[str(emu),"--flash",str(inp),"--flash-out",str(dest),"--speed","0","--quiet","--no-stdin",
         "--sym-setup",addr("setup"),"--sym-loop",addr("loop"),"--until-loops","1000000","--uart-log",str(uart)]
    with (out/(tag+".log")).open("wb") as f:subprocess.run(cmd,stdout=f,stderr=f,check=True,timeout=1800)
    s=uart.read_text(errors="replace")
    marker="EQUAL_VERIFY" if stage==5 else "EQUAL_DONE"
    if marker not in s:raise RuntimeError(tag+" incomplete: "+s[-500:])
    inp.unlink()
    if not dest.exists():dest=src
    rows=[]
    for line in s.splitlines():
        if "[LUNA156] METRIC " in line:
            rows.append(dict(x.split("=",1) for x in line.split("METRIC ",1)[1].split()))
    if stage==4:assert len(rows)==6,(tag,rows)
    return rows,dest
def save(rows,name):
    with (out/name).open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
base=[];peaks=[]
for mode in range(3):
    rows,_=run("cal"+str(mode),build/"flash.bin",4,mode,0)
    base.extend(rows);peaks.append(max(int(r["combined"]) for r in rows))
    print("calibration",mode,peaks[-1],flush=True)
save(base,"calibration.csv")
target=max(peaks)+512
final=[]
for mode in range(3):
    pad=max(0,((target-peaks[mode]-16)//8)*8)
    for attempt in range(3):
        rows,img=run(f"pad{mode}_{attempt}",build/"flash.bin",4,mode,pad)
        peak=max(int(r["combined"]) for r in rows)
        print("padded",mode,pad,peak,"target",target,flush=True)
        if abs(peak-target)<=32:break
        pad=max(0,((pad+target-peak)//8)*8)
    run("verify"+str(mode),img,5,mode,int(rows[0]["pad"]))
    final.extend(rows)
save(final,"padded.csv")
print("measured peaks", [max(int(r["combined"]) for r in final if int(r["mode"])==m) for m in range(3)],flush=True)

"""Compare measured peak arena plus sampled stack on fresh disposable espemu images."""
import argparse,csv,pathlib,re,struct,subprocess
ap=argparse.ArgumentParser()
ap.add_argument("emu",type=pathlib.Path);ap.add_argument("nm",type=pathlib.Path);ap.add_argument("build",type=pathlib.Path)
a=ap.parse_args();build=a.build.resolve();emu=a.emu.resolve()
out=build/"sparse-results";out.mkdir(exist_ok=False)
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
    marker="SPARSE_VERIFY" if stage==5 else "SPARSE_DONE"
    if marker not in s:raise RuntimeError(tag+" incomplete: "+s[-500:])
    inp.unlink()
    if not dest.exists():dest=src
    rows=[]
    for line in s.splitlines():
        if "[LUNA156] METRIC " in line:
            rows.append(dict(x.split("=",1) for x in line.split("METRIC ",1)[1].split()))
    if stage==4:assert len(rows)==2,(tag,rows)
    return rows,dest
def save(rows,name):
    with (out/name).open("w",newline="") as f:
        w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
rows=[]
for mode in range(3):
    r,img=run("mode"+str(mode),build/"flash.bin",4,mode,0)
    rows.extend(r)
    run("verify"+str(mode),img,5,mode,0)
save(rows,"sparse.csv")
print("three sparse layouts verified",flush=True)

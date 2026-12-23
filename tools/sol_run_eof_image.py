from pathlib import Path
import re
import subprocess
import sys
emu,nm,build=map(lambda p:Path(p).resolve(),sys.argv[1:])
syms=subprocess.check_output([str(nm),str(build/"bench.elf")],text=True)
def addr(name):
    return "0x"+re.search(r"^([0-9a-fA-F]+) [Tt] "+name+r"$",syms,re.M)[1]
for name,inp,out,marker in [
    ("sample","flash.bin","sample-flash.bin","MEASURE_DONE"),
    ("reboot","sample-flash.bin","verified-flash.bin","REBOOT_VERIFY_DONE"),
]:
    uart=build/(name+".uart")
    with (build/(name+".emu.log")).open("wb") as log:
        subprocess.run([str(emu),"--flash",str(build/inp),"--flash-out",str(build/out),
                        "--speed","0","--quiet","--no-stdin","--sym-setup",addr("setup"),
                        "--sym-loop",addr("loop"),"--until-loops","1000000",
                        "--uart-log",str(uart)],stdout=log,stderr=log,check=True,timeout=300)
    report=uart.read_text(errors="replace")
    assert marker in report and "[LUNA152] FAIL" not in report, report
    print(name,"passed",flush=True)

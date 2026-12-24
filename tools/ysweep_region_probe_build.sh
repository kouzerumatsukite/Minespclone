#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
: "${OUT_DIR:?use a disposable probe directory}"
mkdir -p "$OUT_DIR"; OUT_DIR="$(cd "$OUT_DIR" && pwd)"; export OUT_DIR
scratch="$(mktemp -d)"; trap 'rm -rf "$scratch"' EXIT
cp -a "$root/firmware" "$root/platforms" "$scratch/"
mkdir -p "$scratch/tests/nosdk" "$scratch/tests/shared"
cp "$root/tests/nosdk/ysweep_region_probe.h" "$scratch/tests/nosdk/"
cp "$root/tests/shared/ysweep_region_fixture.h" "$scratch/tests/shared/"
python3 - "$scratch/platforms/nosdk8266/main.cpp" "$scratch/firmware/minespclone/src/app/device_platform.h" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]);s='#define MINESPCLONE_YSWEEP_REGION_PROOF 1\n'+p.read_text()
s=s.replace('extern "C" void setup()', '#include "../../tests/nosdk/ysweep_region_probe.h"\n\nextern "C" void setup()')
assert s.count('  appLoop();')==1
s=s.replace('  appLoop();','  static bool once=false;if(!once){once=true;ysweepRegionProbe();} appLoop();')
p.write_text(s)
p=Path(sys.argv[2]);s=p.read_text()
needle='static inline void platformLcdPixels(int x,int y,int w,int h,const uint16_t* pixels) {'
assert s.count(needle)==1
s=s.replace(needle,'''static bool probeYHashEnabled=false;
static uint32_t probeYHash=2166136261U;
'''+needle+'''
  if(probeYHashEnabled){
    for(int i=0;i<w*h;++i){probeYHash=(probeYHash^uint8_t(pixels[i]))*16777619U;probeYHash=(probeYHash^uint8_t(pixels[i]>>8))*16777619U;}
  }''')
p.write_text(s)
PY
bash "$scratch/platforms/nosdk8266/build-nosdk.sh"
python3 - "$root" "$OUT_DIR" <<'PY'
import sys
from pathlib import Path
sys.path.insert(0,sys.argv[1]);from tools.builder_server import elf_to_nosdk_bin
p=Path(sys.argv[2]);f=p/'app.bin';elf_to_nosdk_bin(p/'minespclone_nosdk.elf',f);f.write_bytes(f.read_bytes().ljust(4194304,b'\xff'))
PY

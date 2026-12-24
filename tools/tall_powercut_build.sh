#!/usr/bin/env bash
# Test-only NoSDK image; never flash this on a physical board.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
: "${OUT_DIR:?choose a fresh disposable directory}"
mkdir -p "$OUT_DIR"; OUT_DIR="$(cd "$OUT_DIR" && pwd)"; export OUT_DIR
scratch="$(mktemp -d)"; trap 'rm -rf "$scratch"' EXIT
cp -a "$root/firmware" "$root/platforms" "$scratch/"
mkdir -p "$scratch/tests/nosdk"; cp "$root/tests/nosdk/tall_powercut_probe.h" "$scratch/tests/nosdk/"
python3 - "$scratch/platforms/nosdk8266/main.cpp" "$scratch/firmware/minespclone/src/world/storage.h" <<'PY'
import sys
from pathlib import Path
main,store=map(Path,sys.argv[1:])
def replace(s,a,b):
    if s.count(a)!=1:raise ValueError('probe hook not unique: '+a)
    return s.replace(a,b)
s=replace(main.read_text(),'#include "../../firmware/minespclone/src/minespclone_app.h"','#include <stdint.h>\nextern "C" volatile uint32_t tcut_phase;\nstatic void tcutRecordAck(int,int,int);\n#include "../../firmware/minespclone/src/minespclone_app.h"\n#include "../../tests/nosdk/tall_powercut_probe.h"')
main.write_text(replace(s,'  appLoop();','  static bool once=false;if(!once){once=true;tcutEntry();} appLoop();'))
s=replace(store.read_text(),'  chunkSetDirty(col,sy,false);\n  const unsigned ratio','  chunkSetDirty(col,sy,false);\n  tcutRecordAck(cx,sy,cz);\n  const unsigned ratio')
s=replace(s,'  static bool metaSaved=false;','  if(tcut_phase==1)tcut_phase=2;\n  static bool metaSaved=false;')
store.write_text(replace(s,'  // Phase 3: compact only while quitting','  if(tcut_phase==2)tcut_phase=3;\n  // Phase 3: compact only while quitting'))
PY
bash "$scratch/platforms/nosdk8266/build-nosdk.sh"
"${XTENSA_NM:-xtensa-lx106-elf-nm}" -C -n "$OUT_DIR/minespclone_nosdk.elf" >"$OUT_DIR/nm.txt"
python3 - "$root" "$OUT_DIR" <<'PY'
import sys
from pathlib import Path
sys.path.insert(0,sys.argv[1]);from tools.builder_server import elf_to_nosdk_bin
p=Path(sys.argv[2]);f=p/'app.bin';elf_to_nosdk_bin(p/'minespclone_nosdk.elf',f);f.write_bytes(f.read_bytes().ljust(4194304,b'\xff'))
PY

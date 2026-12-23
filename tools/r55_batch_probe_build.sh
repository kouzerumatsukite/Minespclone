#!/usr/bin/env bash
# Isolated test-only production-region.h / NoSDK LittleFS firmware.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
: "${OUT_DIR:?use a disposable probe directory}"
mkdir -p "$OUT_DIR"; OUT_DIR="$(cd "$OUT_DIR" && pwd)"; export OUT_DIR
scratch="$(mktemp -d)"; trap 'rm -rf "$scratch"' EXIT
cp -a "$root/firmware" "$root/platforms" "$scratch/"
mkdir -p "$scratch/tests/nosdk" "$scratch/tools"
cp "$root/tests/nosdk/r55_batch_probe.h" "$scratch/tests/nosdk/"
cp "$root/tools/r55_batch_read.h" "$scratch/tools/"
python3 - "$scratch/platforms/nosdk8266/main.cpp" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
s=s.replace('extern "C" void setup()', '#include "../../tests/nosdk/r55_batch_probe.h"\n\nextern "C" void setup()')
assert s.count('  appLoop();')==1
s=s.replace('  appLoop();','  static bool once=false;if(!once){once=true;r55BatchProbe();} appLoop();')
p.write_text(s)
PY
bash "$scratch/platforms/nosdk8266/build-nosdk.sh"
"${XTENSA_NM:-xtensa-lx106-elf-nm}" -C -n "$OUT_DIR/minespclone_nosdk.elf" >"$OUT_DIR/nm.txt"
python3 - "$root" "$OUT_DIR" <<'PY'
import sys
from pathlib import Path
sys.path.insert(0,sys.argv[1]);from tools.builder_server import elf_to_nosdk_bin
p=Path(sys.argv[2]);f=p/'app.bin';elf_to_nosdk_bin(p/'minespclone_nosdk.elf',f);f.write_bytes(f.read_bytes().ljust(4194304,b'\xff'))
PY

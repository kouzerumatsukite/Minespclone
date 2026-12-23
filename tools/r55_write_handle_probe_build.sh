#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
: "${OUT_DIR:?use disposable probe directory}"
mkdir -p "$OUT_DIR"; OUT_DIR="$(cd "$OUT_DIR" && pwd)"; export OUT_DIR
scratch="$(mktemp -d)"; trap 'rm -rf "$scratch"' EXIT
cp -a "$root/firmware" "$root/platforms" "$scratch/"
mkdir -p "$scratch/tests/nosdk"
cp "$root/tests/nosdk/r55_write_handle_probe.h" "$scratch/tests/nosdk/"
python3 - "$scratch/platforms/nosdk8266/main.cpp" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]);s='#define MINESPCLONE_R55_RETAIN_WRITES 1\n#define MINESPCLONE_R55_WRITE_PROBE_COUNTERS 1\n'+p.read_text()
s=s.replace('extern "C" void setup()', '#include "../../tests/nosdk/r55_write_handle_probe.h"\nextern "C" void setup()')
assert s.count('  appLoop();')==1
s=s.replace('  appLoop();','  static bool once=false;if(!once){once=true;r55WriteHandleProbe();} appLoop();')
p.write_text(s)
PY
bash "$scratch/platforms/nosdk8266/build-nosdk.sh"
python3 - "$root" "$OUT_DIR" <<'PY'
import sys
from pathlib import Path
sys.path.insert(0,sys.argv[1]);from tools.builder_server import elf_to_nosdk_bin
p=Path(sys.argv[2]);f=p/'app.bin';elf_to_nosdk_bin(p/'minespclone_nosdk.elf',f);f.write_bytes(f.read_bytes().ljust(4194304,b'\xff'))
PY

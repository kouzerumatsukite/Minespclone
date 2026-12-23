#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
: "${OUT_DIR:?use a disposable probe directory}"
mkdir -p "$OUT_DIR"; OUT_DIR="$(cd "$OUT_DIR" && pwd)"; export OUT_DIR
scratch="$(mktemp -d)"; trap 'rm -rf "$scratch"' EXIT
cp -a "$root/firmware" "$root/platforms" "$scratch/"
mkdir -p "$scratch/tests/nosdk"
probe=r55_debounce_probe.h
if [[ "${DEBOUNCE_MATRIX:-0}" == 1 ]]; then probe=r55_debounce_matrix.h; fi
cp "$root/tests/nosdk/$probe" "$scratch/tests/nosdk/r55_debounce_probe.h"
python3 - "$scratch" <<'PY'
from pathlib import Path
import sys
root=Path(sys.argv[1]);p=root/'platforms/nosdk8266/main.cpp'
s='#define MINESPCLONE_SAVE_DEBOUNCE 1\n#define MINESPCLONE_TEST_HOOKS 1\n'+p.read_text()
s=s.replace('extern "C" void setup()', '#include "../../tests/nosdk/r55_debounce_probe.h"\nextern "C" void setup()')
assert s.count('  appLoop();')==1
s=s.replace('  appLoop();','  static bool once=false;if(!once){once=true;debounceProbe();} appLoop();')
p.write_text(s)
p=root/'platforms/nosdk8266/shim/FS.h';s=p.read_text()
s=s.replace('namespace nosdk_lfs_detail {','namespace nosdk_lfs_detail {\nstruct DebounceProbeCounts { uint32_t programs,bytes,erases; };\nstatic DebounceProbeCounts debounceProbeCounts={};',1)
s=s.replace('  return nosdk_flash_write(addr', '  ++debounceProbeCounts.programs; debounceProbeCounts.bytes+=size;\n  return nosdk_flash_write(addr',1)
s=s.replace('  return nosdk_flash_erase_sector(', '  ++debounceProbeCounts.erases;\n  return nosdk_flash_erase_sector(',1)
p.write_text(s)
PY
bash "$scratch/platforms/nosdk8266/build-nosdk.sh"
python3 - "$root" "$OUT_DIR" <<'PY'
import sys
from pathlib import Path
sys.path.insert(0,sys.argv[1]);from tools.builder_server import elf_to_nosdk_bin
p=Path(sys.argv[2]);f=p/'app.bin';elf_to_nosdk_bin(p/'minespclone_nosdk.elf',f);f.write_bytes(f.read_bytes().ljust(4194304,b'\xff'))
PY

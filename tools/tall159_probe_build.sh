#!/usr/bin/env bash
# Build an isolated, test-only NoSDK image; never install on a physical device.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
: "${OUT_DIR:?point OUT_DIR to a disposable probe directory}"
mkdir -p "$OUT_DIR"; OUT_DIR="$(cd "$OUT_DIR" && pwd)"; export OUT_DIR
scratch="$(mktemp -d)"; trap 'rm -rf "$scratch"' EXIT
cp -a "$root/firmware" "$root/platforms" "$scratch/"
mkdir -p "$scratch/tests/nosdk"
cp "$root/tests/nosdk/tall_height_probe.h" "$scratch/tests/nosdk/"
python3 - "$scratch/platforms/nosdk8266/main.cpp" "$scratch/platforms/nosdk8266/build-nosdk.sh" <<'PY'
import sys
from pathlib import Path
main,build=map(Path,sys.argv[1:])
s=main.read_text().replace('#include "../../firmware/minespclone/src/minespclone_app.h"','static void tall159BeforeCompaction();\n#include "../../firmware/minespclone/src/minespclone_app.h"').replace('extern "C" void setup()', '#include "../../tests/nosdk/tall_height_probe.h"\n\nextern "C" void setup()')
s=s.replace('  appLoop();','  static bool once=false; if(!once){once=true;tall159Run();} appLoop();')
main.write_text(s)
storage=main.parents[2]/"firmware/minespclone/src/world/storage.h"
s=storage.read_text().replace("// Phase 3: compact only while quitting","tall159BeforeCompaction();\n  // Phase 3: compact only while quitting")
storage.write_text(s)
s=build.read_text().replace('"$CC" -nostdlib -mlongcalls -Wl,--gc-sections','"$CC" -nostdlib -mlongcalls -Wl,--gc-sections -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free')
build.write_text(s)
PY
bash "$scratch/platforms/nosdk8266/build-nosdk.sh"

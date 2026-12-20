import re
import sys
from pathlib import Path

from paths import FIRMWARE_DIR, ROOT as REPO_ROOT

ROOT = (Path(sys.argv[1]) if len(sys.argv) > 1 else REPO_ROOT / FIRMWARE_DIR).resolve()

INCLUDE_RE = re.compile(
    r'^\s*#\s*include\s*[<"]([^>"]+)[>"]',
    re.MULTILINE
)

files = sorted(
    p for p in ROOT.rglob("*")
    if p.is_file() and p.suffix.lower() in (".ino", ".h")
)

known_files = {
    p.resolve(): p.relative_to(ROOT).as_posix()
    for p in files
}

print(f"Scanning: {ROOT}")
print(f"Found {len(files)} source files\n")

edges = []

for path in files:
    relative = path.relative_to(ROOT).as_posix()
    source = path.read_text(encoding="utf-8", errors="replace")

    includes = INCLUDE_RE.findall(source)

    print(f"[{relative}]")

    if not includes:
        print("  (no includes)")

    for name in includes:
        target = (path.parent / name).resolve()

        if target in known_files:
            status = f"LOCAL -> {known_files[target]}"
            edges.append((relative, known_files[target]))
        else:
            # Also check the sketch root.
            target = (ROOT / name).resolve()

            if target in known_files:
                status = f"LOCAL -> {known_files[target]}"
                edges.append((relative, known_files[target]))
            else:
                status = "EXTERNAL / UNRESOLVED"

        print(f"  {name} [{status}]")

    print()

print("=== DEPENDENCY EDGES ===")
for source, target in edges:
    print(f"{source} -> {target}")

print(f"\nTotal local dependencies: {len(edges)}")

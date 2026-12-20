import re
import sys
from pathlib import Path

from paths import FIRMWARE_DIR, ROOT as REPO_ROOT

ROOT = (Path(sys.argv[1]) if len(sys.argv) > 1 else REPO_ROOT / FIRMWARE_DIR).resolve()

EXTENSIONS = {".h", ".ino"}

# Approximate C++ function-definition matcher.
FUNCTION_RE = re.compile(
    r"""
    ^[ \t]*
    (?:template\s*<[^;{}]*>\s*)?
    (?:[\w:<>~*&,\[\]]+\s+)+
    (?P<name>~?\w+)
    \s*\(
        [^;{}]*?
    \)
    \s*
    (?:const\s*)?
    (?:noexcept(?:\([^)]*\))?\s*)?
    (?:override\s*)?
    (?:final\s*)?
    \{
    """,
    re.MULTILINE | re.VERBOSE | re.DOTALL
)

CONTROL_WORDS = {
    "if", "else", "for", "while", "switch",
    "catch", "sizeof", "alignof"
}

files = sorted(
    p for p in ROOT.rglob("*")
    if p.is_file() and p.suffix.lower() in EXTENSIONS
)

total = 0

for path in files:
    source = path.read_text(
        encoding="utf-8",
        errors="replace"
    )

    # Remove comments and strings to reduce false matches.
    source = re.sub(
        r'//[^\n]*|/\*.*?\*/',
        lambda m: "\n" * m.group(0).count("\n"),
        source,
        flags=re.DOTALL
    )

    relative = path.relative_to(ROOT).as_posix()
    matches = []

    for match in FUNCTION_RE.finditer(source):
        name = match.group("name")

        if name in CONTROL_WORDS:
            continue

        line = source.count("\n", 0, match.start()) + 1

        signature = " ".join(
            source[match.start():match.end()]
            .rsplit("{", 1)[0]
            .split()
        )

        matches.append((line, signature))

    print(f"\n[{relative}]")

    if not matches:
        print("  (no function definitions detected)")
        continue

    for line, signature in matches:
        print(f"  L{line}: {signature}")

    total += len(matches)

print(f"\nTotal detected functions: {total}")

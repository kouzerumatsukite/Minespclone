#!/usr/bin/env python3
"""Compare the loadable sections of two nosdk8266 ELF files (base build and PR build).

A pure move or split (Refactor v2 Phases 3 and 4, see docs/REFACTOR_V2.md) must not change the
machine code, so every allocated section must have the same size and the same bytes. Section
contents are extracted with objcopy, so file paths and debug data do not take part in the check.

Usage: python3 tools/fw_compare.py BASE.elf HEAD.elf [--require-identical]
Writes a Markdown table to stdout and to $GITHUB_STEP_SUMMARY when set. With --require-identical
(or REQUIRE_IDENTICAL_FIRMWARE=1) any difference is an error.
"""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

SIZE = os.environ.get("XTENSA_SIZE", "xtensa-lx106-elf-size")
OBJCOPY = os.environ.get("XTENSA_OBJCOPY", "xtensa-lx106-elf-objcopy")


def allocated_sections(elf):
    """Sections with a load address, as listed by `size -A` (debug and comment sections have address 0)."""
    out = subprocess.check_output([SIZE, "-A", str(elf)], text=True)
    result = {}
    for line in out.splitlines():
        fields = line.split()
        if len(fields) == 3 and fields[0].startswith(".") and int(fields[2]) and int(fields[1]):
            result[fields[0]] = int(fields[1])
    return result


def section_digest(elf, name, tmpdir):
    """SHA-256 of a section's bytes; sections with no file contents (.bss) hash as empty."""
    out = Path(tmpdir) / (name.strip(".").replace("/", "_") + ".bin")
    subprocess.run([OBJCOPY, "-O", "binary", "--only-section=" + name, str(elf), str(out)],
                   check=True, capture_output=True)
    return hashlib.sha256(out.read_bytes() if out.exists() else b"").hexdigest()


def compare(base, head):
    """Return (markdown, identical)."""
    a, b = allocated_sections(base), allocated_sections(head)
    rows, identical = [], True
    with tempfile.TemporaryDirectory() as tmp:
        dir_a, dir_b = Path(tmp, "base"), Path(tmp, "head")
        dir_a.mkdir()
        dir_b.mkdir()
        for name in sorted(a.keys() | b.keys()):
            sa, sb = a.get(name), b.get(name)
            same = (sa is not None and sa == sb
                    and section_digest(base, name, dir_a) == section_digest(head, name, dir_b))
            identical &= same
            rows.append(f"| {name} | {sa if sa is not None else '-'} | {sb if sb is not None else '-'} | "
                        f"{'same' if same else '**differs**'} |")
    head_line = ("Firmware is **identical** to the base build (every loadable section)." if identical else
                 "Firmware **differs** from the base build. That is expected for a code change, "
                 "but not for a pure move or split.")
    table = ["### nosdk8266 · base build vs this PR", "", head_line, "",
             "| Section | Base bytes | PR bytes | Contents |", "|---|---:|---:|---|"] + rows
    return "\n".join(table), identical


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("base", type=Path)
    parser.add_argument("head", type=Path)
    parser.add_argument("--require-identical", action="store_true")
    args = parser.parse_args()
    report, identical = compare(args.base, args.head)
    print(report)
    if "GITHUB_STEP_SUMMARY" in os.environ:
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as summary:
            print(report, file=summary)
    required = args.require_identical or os.environ.get("REQUIRE_IDENTICAL_FIRMWARE") == "1"
    if required and not identical:
        raise SystemExit("Firmware differs from the base build, but this PR is marked as a pure move (label pure-move)")


if __name__ == "__main__":
    main()

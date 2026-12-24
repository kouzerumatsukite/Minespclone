#!/usr/bin/env python3
"""List comments that carry a version tag (V63dt, V64a, ...) per file.

Usage: python3 tools/list_version_comments.py [dir ...]   (default: firmware/minespclone/src)
Prints file:line: comment, then a per-file count. Read-only; Phase 6 review aid.
"""
import os, re, sys

TAG = re.compile(r"\bV[0-9]{2,3}[a-z0-9]*\b")
CMT = re.compile(r"//.*|/\*.*|^\s*\*.*")
EXT = (".h", ".hpp", ".c", ".cpp", ".ino", ".S", ".ld")


def main(argv):
    roots = argv or ["firmware/minespclone/src"]
    total = 0
    counts = {}
    for root in roots:
        for d, _, files in sorted(os.walk(root)):
            for f in sorted(files):
                if not f.endswith(EXT):
                    continue
                p = os.path.join(d, f)
                with open(p, encoding="utf-8", errors="replace") as fh:
                    for n, line in enumerate(fh, 1):
                        m = CMT.search(line)
                        if m and TAG.search(m.group(0)):
                            print("%s:%d: %s" % (p, n, line.rstrip()))
                            counts[p] = counts.get(p, 0) + 1
                            total += 1
    print("--")
    for p, c in sorted(counts.items()):
        print("%5d  %s" % (c, p))
    print("%5d  total" % total)


if __name__ == "__main__":
    main(sys.argv[1:])

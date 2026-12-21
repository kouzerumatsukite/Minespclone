#!/usr/bin/env python3
"""Report nosdk8266 memory use against the V64ay baseline and reject builds that overflow IRAM."""
import argparse
import json
import os
from pathlib import Path
import subprocess

BASELINE = Path(__file__).with_name("fw_baseline.json")
TARGET = "nosdk8266_160mhz_f80"
# platforms/nosdk8266/ld/minespclone_nosdk.ld
IRAM = 0x40100000
IRAM_SIZE = 0x8000          # 32,768 B: the only hard limit; growth over the baseline is reported, not rejected
LIMIT = IRAM + IRAM_SIZE


def sections(output):
    """Keep mapped sections, excluding comments, debug data and Xtensa metadata."""
    result = {}
    for line in output.splitlines():
        fields = line.split()
        if len(fields) != 3 or not fields[0].startswith("."):
            continue
        name, size, address = fields
        if int(address) and int(size):
            result[name] = {"size": int(size), "address": int(address)}
    return result


def iram_used(table):
    # Count alignment gaps and any additional IRAM sections, not just .text.
    if ".text" not in table:
        raise ValueError("Missing nosdk8266 .text section in size report")
    if table[".text"]["address"] != IRAM:
        raise ValueError("Unexpected .text address for nosdk8266")
    return max(s["address"] + s["size"] - IRAM for s in table.values()
               if IRAM <= s["address"] < LIMIT)


def compare(before, after):
    old, new = iram_used(before), iram_used(after)
    lines = ["### nosdk8266 · 160 MHz CPU / 80 MHz flash (bytes)", "",
             "| Section | Baseline | Current | Change |", "|---|---:|---:|---:|",
             f"| **IRAM used** | {old} | {new} | {new-old:+} |",
             f"| IRAM free (of {IRAM_SIZE}) | {IRAM_SIZE-old} | {IRAM_SIZE-new} | {old-new:+} |"]
    for name in sorted(before.keys() | after.keys()):
        a = before.get(name, {}).get("size", 0)
        b = after.get(name, {}).get("size", 0)
        lines.append(f"| {name} | {a} | {b} | {b-a:+} |")
    return "\n".join(lines), new > IRAM_SIZE


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path, nargs="?", default=Path("platforms/nosdk8266/build/minespclone_nosdk.elf"))
    parser.add_argument("--baseline", type=Path, default=BASELINE)
    args = parser.parse_args()
    baseline = json.loads(args.baseline.read_text())["builds"][TARGET]["sections"]
    output = subprocess.check_output(["xtensa-lx106-elf-size", "-A", args.elf], text=True)
    report, overflow = compare(baseline, sections(output))
    print(report)
    if "GITHUB_STEP_SUMMARY" in os.environ:
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as summary:
            print(report, file=summary)
    if overflow:
        raise SystemExit(f"nosdk8266 IRAM use is above the {IRAM_SIZE} B IRAM size")


if __name__ == "__main__":
    main()

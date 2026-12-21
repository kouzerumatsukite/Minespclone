"""Run the standalone surface lookup benchmark in espemu."""
import argparse
from pathlib import Path
import re
import subprocess
import time

parser = argparse.ArgumentParser()
parser.add_argument("--emu", type=Path, required=True)
parser.add_argument("--build", type=Path, required=True)
parser.add_argument("--repeats", type=int, default=3)
args = parser.parse_args()
root = args.build.resolve()
reference = None
for placement in ("iram", "flash"):
    previous = None
    for repeat in range(args.repeats):
        uart = root / f"{placement}-surface-{repeat}.uart"
        if uart.exists():
            uart.unlink()
        process = subprocess.Popen(
            [str(args.emu.resolve()), "--flash", str(root / f"{placement}.bin"),
             "--speed", "0", "--max-seconds", "5", "--no-stdin", "--quiet",
             "--uart-log", str(uart)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        deadline = time.monotonic() + 60
        output = ""
        try:
            while time.monotonic() < deadline and process.poll() is None:
                if uart.exists():
                    output = uart.read_text(errors="replace")
                if "DONE" in output:
                    break
                time.sleep(0.02)
            else:
                raise RuntimeError(f"espemu did not finish: {output[-300:]}")
        finally:
            if process.poll() is None:
                process.terminate()
            process.wait(timeout=10)
        rows = re.findall(r"^(\w+) cycles=([0-9a-f]+) count=([0-9a-f]+) sum=([0-9a-f]+)",
                          output, re.M)
        values = {name: (int(c, 16), int(n, 16), int(s, 16)) for name, c, n, s in rows}
        if len(values) != 12 or "MISMATCH" in output:
            raise RuntimeError(f"Missing measurements: {output}")
        checksums = {k: v[2] for k, v in values.items()}
        if reference is not None and checksums != reference:
            raise RuntimeError("Checksum mismatch across placements")
        reference = checksums
        if previous is not None and values != previous:
            raise RuntimeError(f"Non-repeatable measurements: {placement}")
        previous = values
        print(placement, repeat, "stack", re.search(r"stack_high_water_bytes=(\w+)", output)[1])
        for name, (cycles, count, checksum) in values.items():
            print(f"  {name:20s} {cycles/count:9.3f} cycles/op sum={checksum:08x}")

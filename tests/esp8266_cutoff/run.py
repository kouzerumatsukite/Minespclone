"""Run the standalone images in espemu and verify completion and checksums."""
import argparse
import re
from pathlib import Path
import subprocess
import time

parser = argparse.ArgumentParser()
parser.add_argument("--emu", required=True, type=Path)
parser.add_argument("--build", required=True, type=Path)
parser.add_argument("--repeats", type=int, default=3)
args = parser.parse_args()
root = args.build.resolve()
for placement in ("iram", "flash"):
    previous = None
    for repeat in range(args.repeats):
        uart = root / f"{placement}-run{repeat}.uart"
        if uart.exists():
            uart.unlink()
        cmd = [str(args.emu.resolve()), "--flash", str(root / f"{placement}.bin"),
               "--speed", "0", "--max-seconds", "5", "--no-stdin", "--quiet",
               "--uart-log", str(uart)]
        process = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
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
                raise RuntimeError(f"espemu did not finish: {placement}: {output[-300:]}")
        finally:
            if process.poll() is None:
                process.terminate()
            process.wait(timeout=10)
        rows = re.findall(r"^(\w+) cycles=([0-9a-f]+) count=([0-9a-f]+) sum=([0-9a-f]+)",
                          output, re.M)
        values = {name: (int(c, 16), int(n, 16), int(s, 16)) for name, c, n, s in rows}
        if len(values) != 16:
            raise RuntimeError(f"Missing measurements: {output}")
        if values["nibble"][2] != values["base9"][2] or \
                values["flash_word"][2] != values["flash_byte_exception"][2]:
            raise RuntimeError("Checksum mismatch")
        if "fragmented_full_pair_blocked=00000001 after_sibling_release=00000001" not in output:
            raise RuntimeError("Fragmentation check failed")
        for reserve, loaded in ((1, 7), (2, 6), (4, 4)):
            if f"reserve={reserve:08x} full_pairs_loaded={loaded:08x} edit_pair_available=00000001" not in output:
                raise RuntimeError("Reserve check failed")
        if previous is not None and values != previous:
            raise RuntimeError(f"Non-repeatable {placement} measurements")
        previous = values
        print(placement, repeat, "stack", re.search(r"stack_high_water_bytes=(\w+)", output)[1])
        for name, (cycles, count, checksum) in values.items():
            print(f"  {name:24s} {cycles / count:9.3f} cycles/op  sum={checksum:08x}")
        for line in output.splitlines():
            if line.startswith(("fragmented_", "reserve=")):
                print(" ", line)

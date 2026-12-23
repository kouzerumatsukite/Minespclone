"""Run the #156 three-format firmware twice against disposable espemu flash images.

Usage: python tools/luna_run_three.py EMULATOR NM BUILD_DIR
"""
import csv
import os
import pathlib
import re
import subprocess
import sys
import time

emu, nm, build = [pathlib.Path(x).resolve() for x in sys.argv[1:4]]
symbols = subprocess.check_output([str(nm), str(build / "bench.elf")], text=True)
def address(name):
    return "0x" + re.search(r"^([0-9a-fA-F]+) [Tt] " + name + r"$", symbols, re.M)[1]

for phase, image, output in [
    ("measure", build / "flash.bin", build / "measured-flash.bin"),
    ("verify", build / "measured-flash.bin", build / "verified-flash.bin"),
]:
    uart = build / (phase + ".uart")
    with (build / (phase + ".emu.log")).open("wb") as log:
        command = [str(emu), "--flash", str(image), "--flash-out", str(output),
                        "--speed", "0", "--quiet", "--no-stdin", "--sym-setup", address("setup"),
                        "--sym-loop", address("loop"), "--until-loops", "1000000",
                        "--uart-log", str(uart)]
        with subprocess.Popen(command, stdout=log, stderr=log) as process:
            deadline = time.monotonic() + 7200
            while process.poll() is None:
                if (uart.exists() and "FAIL line=" in uart.read_text(errors="replace")) or time.monotonic() > deadline:
                    process.kill()
                    raise RuntimeError(f"{phase} failed or timed out; inspect {uart}")
                time.sleep(2)
            if process.returncode:
                raise subprocess.CalledProcessError(process.returncode, command)
    text = uart.read_text(errors="replace")
    expected = "MEASURE_DONE" if phase == "measure" else "REBOOT_VERIFY_DONE"
    if expected not in text or "[LUNA156] FAIL" in text:
        raise RuntimeError(f"{phase} did not finish; inspect {uart}")
    print(phase, "passed", flush=True)

lines = []
for phase in ("measure", "verify"):
    lines.extend((build / (phase + ".uart")).read_text(errors="replace").splitlines())
header = next(x.split("columns ", 1)[1] for x in lines if "[LUNA156] columns " in x)
rows = []
with (build / "results.csv").open("w", newline="", encoding="utf8") as f:
    writer = csv.writer(f)
    writer.writerow(header.split(","))
    for line in lines:
        if re.match(r"\[LUNA156\] (R55|R64S|R6B1|R6B2_8|R6B2_16),", line):
            row = next(csv.reader([line.removeprefix("[LUNA156] ")]))
            assert len(row) == len(header.split(",")), row
            rows.append(row)
            writer.writerow(row)

modes = 5 if "LUNA_ONLY_MODE" not in os.environ else 1
assert len(rows) == 10 * modes, f"expected {10*modes} rows, got {len(rows)}"
assert len({row[0] for row in rows}) == modes
verify = (build / "verify.uart").read_text(errors="replace")
assert verify.count("[LUNA156] reboot verified mode=") == modes

"""Run the #168 locator-placement microbenchmark once on a disposable 4 MiB image.

Usage: python tools/luna_run_locator168.py EMULATOR NM BUILD_DIR --latency on|off
Writes BUILD_DIR/loc-<latency>/{results.csv,meta.json}; the directory must not exist.
"""
import argparse, csv, hashlib, json, pathlib, re, subprocess
ap = argparse.ArgumentParser()
ap.add_argument("emu", type=pathlib.Path); ap.add_argument("nm", type=pathlib.Path); ap.add_argument("build", type=pathlib.Path)
ap.add_argument("--latency", choices=("on", "off"), required=True)
a = ap.parse_args()
build, emu = a.build.resolve(), a.emu.resolve()
out = build / ("loc-" + a.latency); out.mkdir(exist_ok=False)
syms = subprocess.check_output([str(a.nm.resolve()), str(build / "bench.elf")], text=True)
addr = lambda n: "0x" + re.search(r"^([0-9a-fA-F]+) [Tt] " + n + r"$", syms, re.M)[1]
img = bytearray((build / "flash.bin").read_bytes()); img.extend(b"\xff" * (4 * 1024 * 1024 - len(img)))
pages = sum(1 for i in range(0, len(img), 256) if img[i:i + 256] != b"\xff" * 256)
(out / "in.bin").write_bytes(img)
cmd = [str(emu), "--flash", str(out / "in.bin"), "--flash-out", str(out / "out.bin"), "--flash-latency", a.latency,
       "--speed", "0", "--quiet", "--no-stdin", "--sym-setup", addr("setup"), "--sym-loop", addr("loop"),
       "--until-loops", "1000000", "--uart-log", str(out / "uart.txt")]
with (out / "emu.log").open("wb") as log:
    subprocess.run(cmd, stdout=log, stderr=log, check=True, timeout=3600)
text = (out / "uart.txt").read_text(errors="replace")
assert "[LOC168] DONE" in text and "assert" not in text.lower(), text[-400:]
lines = [l.removeprefix("[LOC168] ") for l in text.splitlines() if l.startswith("[LOC168] ")]
header = next(l for l in lines if l.startswith("columns ")).removeprefix("columns ").split(",")
rows = [next(csv.reader([l])) for l in lines if re.match(r"[FE]\d_", l)]
assert len(rows) == 30 and all(len(r) == len(header) for r in rows)
with (out / "results.csv").open("w", newline="") as f:
    w = csv.writer(f); w.writerow(header + ["latency"])
    for r in rows: w.writerow(r + [a.latency])
(out / "meta.json").write_text(json.dumps({"latency": a.latency, "image_sha256": hashlib.sha256(img).hexdigest(),
    "programmed_pages_initial": pages, "emulator_sha256": hashlib.sha256(emu.read_bytes()).hexdigest(), "cmd": " ".join(cmd)}, indent=1))
print("rows", len(rows))

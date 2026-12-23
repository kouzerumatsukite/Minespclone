"""Run one #168 layout through its three boots on a disposable 4 MiB image.

Usage: python tools/luna_run_168.py EMULATOR NM BUILD_DIR --latency on|off [--timeout SECONDS]

BUILD_DIR comes from tools/luna_build_lfs.py with LUNA_ONLY_MODE set and tools/luna_lfs_168.cpp as the source.
The image is flash.bin padded with 0xFF to 4 MiB, so the pinned ESPemu #75 erase model sees the same programmed
pages for both latency settings. Results go to BUILD_DIR/results-<latency>/ (must not exist yet).
"""
import argparse, csv, hashlib, json, pathlib, re, subprocess, time

ap = argparse.ArgumentParser()
ap.add_argument("emu", type=pathlib.Path)
ap.add_argument("nm", type=pathlib.Path)
ap.add_argument("build", type=pathlib.Path)
ap.add_argument("--latency", choices=("on", "off"), required=True)
ap.add_argument("--timeout", type=int, default=7200)
a = ap.parse_args()
build, emu = a.build.resolve(), a.emu.resolve()
out = build / ("results-" + a.latency)
out.mkdir(exist_ok=False)
symbols = subprocess.check_output([str(a.nm.resolve()), str(build / "bench.elf")], text=True)
def address(name):
    return "0x" + re.search(r"^([0-9a-fA-F]+) [Tt] " + name + r"$", symbols, re.M)[1]

image = bytearray((build / "flash.bin").read_bytes())
image.extend(b"\xff" * (4 * 1024 * 1024 - len(image)))
pages = sum(1 for i in range(0, len(image), 256) if image[i:i + 256] != b"\xff" * 256)
(out / "stage0.in.bin").write_bytes(image)
meta = {"latency": a.latency, "image_sha256": hashlib.sha256(image).hexdigest(), "programmed_pages_initial": pages,
        "emulator": str(emu.name), "emulator_sha256": hashlib.sha256(emu.read_bytes()).hexdigest()}

lines = []
for stage in range(3):
    src, dst = out / f"stage{stage}.in.bin", out / f"stage{stage + 1}.in.bin"
    uart = out / f"stage{stage}.uart"
    cmd = [str(emu), "--flash", str(src), "--flash-out", str(dst), "--flash-latency", a.latency,
           "--speed", "0", "--quiet", "--no-stdin", "--sym-setup", address("setup"),
           "--sym-loop", address("loop"), "--until-loops", "1000000", "--uart-log", str(uart)]
    meta[f"stage{stage}_cmd"] = " ".join(cmd)
    start = time.monotonic()
    with (out / f"stage{stage}.emu.log").open("wb") as log:
        with subprocess.Popen(cmd, stdout=log, stderr=log) as p:
            while p.poll() is None:
                text = uart.read_text(errors="replace") if uart.exists() else ""
                if "FAIL" in text or time.monotonic() - start > a.timeout:
                    p.kill()
                    raise RuntimeError(f"stage {stage} failed or timed out; inspect {uart}")
                time.sleep(2)
            if p.returncode:
                raise subprocess.CalledProcessError(p.returncode, cmd)
    text = uart.read_text(errors="replace")
    if f"STAGE{stage}_DONE" not in text or "assert" in text.lower():
        raise RuntimeError(f"stage {stage} did not finish; inspect {uart}")
    meta[f"stage{stage}_wall_s"] = round(time.monotonic() - start, 1)
    lines.extend(text.splitlines())
    print(f"stage {stage} passed in {meta[f'stage{stage}_wall_s']} s", flush=True)

header = next(x.split("columns ", 1)[1] for x in lines if "[LUNA168] columns " in x).split(",")
rows, stalls = [], []
for line in lines:
    if re.match(r"\[LUNA168\] (R55|R64S|R6E1|R6T1),", line):
        row = next(csv.reader([line.removeprefix("[LUNA168] ")]))
        assert len(row) == len(header), row
        rows.append(row)
    if line.startswith("[LUNA168] STALL "):
        stalls.append(next(csv.reader([line.removeprefix("[LUNA168] STALL ")])))
with (out / "results.csv").open("w", newline="") as f:
    w = csv.writer(f); w.writerow(header + ["latency"])
    for r in rows: w.writerow(r + [a.latency])
with (out / "stalls.csv").open("w", newline="") as f:
    w = csv.writer(f); w.writerow(["layout", "phase", "count", "worst_index", "worst_cycles", "over_3x_p50", "over_10x_p50", "latency"])
    for r in stalls: w.writerow(r + [a.latency])
verified = [l for l in lines if "verified layout=" in l]
assert len(verified) == 2, verified
meta["verified"] = [l.split("] ", 1)[1] for l in verified]
# A boot that changes nothing makes the emulator write no output image; the last image written is the final one.
final = next(f for f in (out / "stage3.in.bin", out / "stage2.in.bin") if f.exists())
meta["final_image"] = final.name
meta["final_image_sha256"] = hashlib.sha256(final.read_bytes()).hexdigest()
(out / "meta.json").write_text(json.dumps(meta, indent=1))
print("rows", len(rows), "stalls", len(stalls), "verified", len(verified))

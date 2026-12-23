#!/usr/bin/env python3
"""Chain of emulated power cuts against the power-cut test image.
Usage: emu_run.py EMU IMAGE_PC_BIN WORKDIR CUTS [SEED] [MAXOPS]
Each step boots the previous flash image (the firmware verifies it and reports PASS/FAIL over UART), lets it run,
then cuts at the Nth mutating flash operation with a random byte prefix (esp-emu-gui --power-cut N:BYTES).
Exit 0 if every verification passed (or, with expect-fail planted images, the FAIL was seen: see --expect-fail)."""
import json, os, random, re, subprocess, sys, pathlib
emu, img, work, cuts = sys.argv[1], pathlib.Path(sys.argv[2]), pathlib.Path(sys.argv[3]), int(sys.argv[4])
seed = int(sys.argv[5]) if len(sys.argv) > 5 else 1
maxops = int(sys.argv[6]) if len(sys.argv) > 6 else 700
expect_fail = os.environ.get("EXPECT_FAIL") == "1"
work.mkdir(parents=True, exist_ok=True)
rng = random.Random(seed)
cur = work / "cur.bin"
cur.write_bytes(img.read_bytes().ljust(4194304, b"\xff"))
stats = dict(boots=0, passes=0, fails=0, cuts=0, kinds={})
log = open(work / "chain.log", "w")
def step(i):
    nxt = work / "next.bin"
    n = rng.randint(1, maxops)
    b = rng.choice([0, 1, 4, 16, 64, 100, 128, 200, 255, 256, 1024, 2048, "after"])
    spec = f"{n}:{b}"
    args = [emu, "--flash", str(cur), "--flash-out", str(nxt), "--chip", "esp12e", "--flash-size", "4194304",
            "--speed", "0", "--flash-latency", "off", "--max-seconds", "300", "--no-stdin",
            "--power-cut", spec, "--power-cut-stop", "--uart-log", str(work / "uart.log")]
    ulog = work / "uart.log"
    if ulog.exists(): ulog.unlink()
    proc = subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, errors="replace")
    import time, threading
    def watch():  # a latched FAIL halts the firmware in a loop: stop the emulator once it is on the UART log
        while proc.poll() is None:
            time.sleep(0.3)
            try:
                if "FAIL LATCHED" in ulog.read_text(errors="replace"): proc.kill(); return
            except OSError: pass
    threading.Thread(target=watch, daemon=True).start()
    out, _ = proc.communicate()
    class R: pass
    r = R(); r.stdout = out; r.returncode = proc.returncode
    ev = [json.loads(l) for l in r.stdout.splitlines() if l.startswith('{"t":"powercut"')]
    uart = (work / "uart.log").read_text(errors="replace")
    verdict = re.findall(r"\[PC\] (VERIFY PASS|VERIFY FAIL[^\n]*|FAIL LATCHED[^\n]*)", uart)
    cutinfo = ev[-1] if ev else None
    log.write(f"step {i} cut {spec} rc={r.returncode} event={cutinfo} verdict={verdict[:2]}\n"); log.flush()
    stats["boots"] += 1
    if any(v.startswith("VERIFY PASS") for v in verdict): stats["passes"] += 1
    if any(v.startswith("VERIFY FAIL") or v.startswith("FAIL LATCHED") for v in verdict):
        stats["fails"] += 1
        print("FAIL at step", i, "cut", spec, verdict, flush=True)
        (work / f"fail-{i}-before.bin").write_bytes(cur.read_bytes())
        return False
    if r.returncode == 2 or not cutinfo:   # never reached the cut: the run settled; just continue from its image
        if nxt.exists(): cur.write_bytes(nxt.read_bytes())
        return True
    stats["cuts"] += 1
    k = cutinfo.get("operation", "?"); stats["kinds"][k] = stats["kinds"].get(k, 0) + 1
    cur.write_bytes(nxt.read_bytes())
    return True
ok = True
for i in range(cuts):
    if not step(i): ok = False; break
# final boot without a cut: must verify too
if ok:
    r = subprocess.run([emu, "--flash", str(cur), "--chip", "esp12e", "--flash-size", "4194304", "--speed", "0",
        "--flash-latency", "off", "--max-seconds", "60", "--no-stdin", "--quiet", "--uart-log", str(work / "final.log")],
        capture_output=True, text=True)
    fin = (work / "final.log").read_text(errors="replace")
    m = re.search(r"\[PC\] boot [^\n]*", fin)
    print("final:", "VERIFY PASS" in fin, m.group(0) if m else fin[-200:])
    ok = "VERIFY PASS" in fin
print(json.dumps(stats))
sys.exit(0 if ok != expect_fail else 1)

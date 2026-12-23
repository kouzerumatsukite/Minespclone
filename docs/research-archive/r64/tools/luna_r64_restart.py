"""Run actual process restarts with a fresh index. Usage: python tools/luna_r64_restart.py EXE NEW_DIRECTORY"""
import csv
import os
import pathlib
import shutil
import subprocess
import sys

exe = pathlib.Path(sys.argv[1]).resolve()
root = pathlib.Path(sys.argv[2]).resolve()
root.mkdir(exist_ok=False, parents=True)
env = os.environ.copy()
env.update(LUNA_R64_PRESET="2", LUNA_R64_SEED="2")
with (root / "restart.csv").open("w", newline="", encoding="utf8") as out:
    writer = csv.writer(out)
    writer.writerow(("rep,layout,snapshot,checkpoint_interval,entries,distinct,phase,samples,"
                     "p50_us,p95_us,worst_us,opens,seeks,reads,writes,syncs,exists,sizes,"
                     "read_bytes,write_bytes,scanned,misses,checkpoints,modeled_peak_bytes,"
                     "modeled_steady_bytes,budget_total_bytes,peak_fits").split(","))
    for layout, interval in [(0, 0), (1, 0), (1, 1), (1, 16), (1, 64)]:
        for rep in range(8):
            path = root / f"case_{layout}_{interval}_{rep}"
            args = [str(path), str(layout), str(interval)]
            subprocess.run([str(exe), "--restart-seed", *args], env=env, check=True, capture_output=True)
            edit_path = root / f"edit_{layout}_{interval}_{rep}"
            shutil.copytree(path, edit_path)
            for action, source in [("--restart-read", path), ("--restart-edit", edit_path)]:
                result = subprocess.run([str(exe), action, str(source), str(layout), str(interval)],
                                        env=env, check=True, capture_output=True, text=True)
                for row in csv.reader(result.stdout.splitlines()):
                    writer.writerow([rep, *row])

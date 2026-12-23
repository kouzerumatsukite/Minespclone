"""Summarise #168 results into markdown tables (ms at 160 MHz).

Usage: python tools/luna_168_summarize.py OUT_DIR BUILD_DIR... (each BUILD_DIR has results-off and results-on)
Reads results.csv and stalls.csv from every results-<latency> directory and writes OUT_DIR/summary.md and merged CSVs.
"""
import csv, pathlib, sys
out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
rows, stalls = [], []
for b in sys.argv[2:]:
    for lat in ("off", "on"):
        d = pathlib.Path(b) / f"results-{lat}"
        rows += list(csv.DictReader(open(d / "results.csv")))
        stalls += list(csv.DictReader(open(d / "stalls.csv")))
for name, data in (("results_all.csv", rows), ("stalls_all.csv", stalls)):
    with (out / name).open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=data[0].keys()); w.writeheader(); w.writerows(data)
ms = lambda c: f"{int(c) / 160e3:.2f}"
layouts = ["R55", "R64S", "R6E1", "R6T1"]
def get(l, lat, ph):
    return next((r for r in rows if r["layout"] == l and r["latency"] == lat and r["phase"] == ph), None)
md = []
for lat in ("off", "on"):
    md.append(f"\n### Flash latency {lat}: durable edits (ms p50 / p95 / worst; sync, block programs, erases per segment)\n")
    md.append("| Segment | " + " | ".join(layouts) + " |\n|---|" + "---|" * len(layouts))
    for ph in ("edits_128", "edits_512", "edits_1024", "edits_4096", "tail_extra13"):
        cells = []
        for l in layouts:
            r = get(l, lat, ph)
            cells.append("n/a" if not r else f"{ms(r['p50_cycles'])} / {ms(r['p95_cycles'])} / {ms(r['worst_cycles'])}; {r['file_syncs']}s {r['block_progs']}p {r['block_erases']}e")
        md.append(f"| {ph} | " + " | ".join(cells) + " |")
    md.append(f"\n### Flash latency {lat}: cold reads (ms p50 / worst; block reads per 16 trials)\n")
    md.append("| Stop | " + " | ".join(layouts) + " |\n|---|" + "---|" * len(layouts))
    for stop in ("at128", "at512", "at1024", "at4096", "postcompact", "boot1", "boot2"):
        for kind in ("one", "four"):
            ph = f"{stop}_cold_{kind}"
            cells = []
            for l in layouts:
                r = get(l, lat, ph)
                cells.append("n/a" if not r else f"{ms(r['p50_cycles'])} / {ms(r['worst_cycles'])}; {r['block_reads']}r")
            if any(c != "n/a" for c in cells): md.append(f"| {ph} | " + " | ".join(cells) + " |")
    md.append(f"\n### Flash latency {lat}: compaction (ms, one sample) and memory\n")
    md.append("| Layout | compact ms | block progs / erases | min heap | stack sample | resident |\n|---|---|---|---|---|---|")
    for l in layouts:
        r = get(l, lat, "compact")
        if r: md.append(f"| {l} | {ms(r['p50_cycles'])} | {r['block_progs']} / {r['block_erases']} | {r['min_heap']} | {r['stack_sample']} | {r['resident_or_cache']} |")
    md.append(f"\n### Flash latency {lat}: stalls (worst edit vs p50)\n")
    md.append("| Layout | Segment | worst ms (index) | edits > 3x p50 | edits > 10x p50 |\n|---|---|---|---|---|")
    for s in stalls:
        if s["latency"] == lat and s["phase"] != "edits_128":
            md.append(f"| {s['layout']} | {s['phase']} | {ms(s['worst_cycles'])} ({s['worst_index']}) | {s['over_3x_p50']} | {s['over_10x_p50']} |")
(out / "summary.md").write_text("\n".join(md) + "\n")
print(len(rows), "rows,", len(stalls), "stall rows")

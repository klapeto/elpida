#!/usr/bin/env python3
# Summary of run.sh output: per variant and CPU set the mean result, the speedup over 1 thread, IPC per thread and the
# memory-related counters per 1000 instructions. Usage: summarize.py <dir with results.csv and perf-*.txt>
import csv, sys, os, glob
d = sys.argv[1]
res = {}
for row in csv.DictReader(open(os.path.join(d, "results.csv"))):
    res.setdefault((row["variant"], row["cpus"]), []).append(float(row["result"]))
sets = []
for (v, c) in res:
    if c not in sets: sets.append(c)
for v in ("full", "geometry", "core"):
    one = sum(res[(v, sets[0])]) / len(res[(v, sets[0])])
    print(f"== {v}")
    hdr = None
    for c in sets:
        ev = {}
        for f in glob.glob(os.path.join(d, f"perf-{v}-*-{c}.txt")):
            for line in open(f):
                p = line.strip().split(",")
                if len(p) > 3 and p[0] and p[0][0].isdigit(): ev.setdefault(p[2], []).append(float(p[0]))
        a = {k: sum(x) / len(x) for k, x in ev.items()}
        ki = a["instructions"] / 1000
        keys = [k for k in a if k not in ("cycles", "instructions")]
        if hdr is None:
            hdr = keys
            print(f"{'cpus':8} {'result':>8} {'speedup':>7} {'IPC':>6} " + " ".join(f"{k[:18]:>18}" for k in keys) + "  (per ki)")
        n = len(c.split(","))
        m = sum(res[(v, c)]) / len(res[(v, c)])
        print(f"{c:8} {m:8.3f} {m / one:7.2f} {a['instructions'] / a['cycles']:6.3f} " + " ".join(f"{a[k] / ki:18.3f}" for k in keys))

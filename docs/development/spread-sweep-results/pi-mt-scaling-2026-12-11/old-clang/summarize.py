#!/usr/bin/env python3
# Summary of run.sh: per version the total compiles/s of 1 and 4 processes (mean of the rounds), the speedup, IPC
# and the counters per 1000 instructions. Usage: summarize.py <dir>
import csv, sys, os, glob
d = sys.argv[1]
tot = {}
for row in csv.DictReader(open(os.path.join(d, "results.csv"))):
    k = (row["version"], int(row["processes"]), row["round"])
    tot[k] = tot.get(k, 0) + float(row["compiles_per_second"])
print(f"{'version':8} {'procs':>5} {'compiles/s':>10} {'speedup':>7} {'IPC':>6} {'L1I refill':>10} {'L2 acc':>8} {'L2 refill':>9} {'bus':>8}  (per ki)")
for v in ("19.1.7", "14.0.0", "10.0.0"):
    one = None
    for n in (1, 4):
        vals = [x for (vv, nn, r), x in tot.items() if vv == v and nn == n]
        m = sum(vals) / len(vals)
        one = one or m
        ev = {}
        for f in glob.glob(os.path.join(d, f"perf-{v}-{n}-*.txt")):
            for line in open(f):
                p = line.strip().split(",")
                if len(p) > 3 and p[0] and p[0][0].isdigit(): ev.setdefault(p[2], []).append(float(p[0]))
        a = {k: sum(x) / len(x) for k, x in ev.items()}
        ki = a["instructions"] / 1000
        print(f"{v:8} {n:5} {m:10.3f} {m / one:7.2f} {a['instructions'] / a['cycles']:6.3f} {a['l1i_cache_refill'] / ki:10.2f} "
              f"{a['l2d_cache'] / ki:8.2f} {a['l2d_cache_refill'] / ki:9.2f} {a['bus_access'] / ki:8.2f}  "
              f"(rounds: {' '.join(f'{x:.3f}' for x in vals)})")

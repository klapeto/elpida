#!/usr/bin/env python3
# Per machine and benchmark: median single-thread and all-thread results, the scaling, the spread (max/min - 1) and
# the all-thread result relative to the 10900K. Usage: summarize.py <dir with t10900k t330m tpi>
import csv, statistics, sys, os
d = sys.argv[1] if len(sys.argv) > 1 else "."
M = ("t10900k", "t330m", "tpi"); r = {}
for m in M:
    for row in csv.DictReader(open(os.path.join(d, m, "results.csv"))):
        r.setdefault((m, row["benchmark"], row["threads"]), []).append(float(row["result"]))
med = {k: statistics.median(v) for k, v in r.items()}
print(f"{'machine':8} {'bench':6} {'1 thread':>12} {'all':>12} {'scaling':>8} {'spread 1/all':>14} {'all rel 10900K':>15} {'1 rel':>7}")
for m in M:
    for b in ("parallel", "copy"):
        one, n = med[(m, b, "1")], med[(m, b, "N")]
        sp = lambda v: max(v) / min(v) - 1
        print(f"{m:8} {b:6} {one:12.0f} {n:12.0f} {n / one:8.2f} {sp(r[(m, b, '1')]) * 100:6.1f}%/{sp(r[(m, b, 'N')]) * 100:4.1f}% "
              f"{n / med[('t10900k', b, 'N')]:15.4f} {one / med[('t10900k', b, '1')]:7.4f}")

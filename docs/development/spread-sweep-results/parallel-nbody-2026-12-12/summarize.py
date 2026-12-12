#!/usr/bin/env python3
# Per machine: median one-thread and all-thread results, scaling, spread (max/min - 1), relative to the 10900K.
import csv, statistics, sys, os
d = sys.argv[1] if len(sys.argv) > 1 else "."
M = ("t10900k", "t330m", "tpi"); r = {}
for m in M:
    for row in csv.DictReader(open(os.path.join(d, m, "results.csv"))):
        r.setdefault((m, row["threads"]), []).append(float(row["result"]))
med = {k: statistics.median(v) for k, v in r.items()}
sp = lambda v: (max(v) / min(v) - 1) * 100
print(f"{'machine':8} {'1 thread':>14} {'all':>14} {'scaling':>8} {'spread 1/all':>13} {'all rel':>8} {'1 rel':>7}")
for m in M:
    one, n = med[(m, "1")], med[(m, "N")]
    print(f"{m:8} {one:14.0f} {n:14.0f} {n / one:8.2f} {sp(r[(m, '1')]):5.1f}%/{sp(r[(m, 'N')]):4.1f}% "
          f"{n / med[('t10900k', 'N')]:8.4f} {one / med[('t10900k', '1')]:7.4f}")

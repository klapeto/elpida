#!/usr/bin/env python3
"""Per benchmark and micro task duration: spread ((max - min) / median), relative stdev, worst run / median, runs more
than 1% below the median, and each duration's median relative to the first duration's.

    python3 summary.py results.csv [MORE.csv...]      (CSV: round,benchmark,duration,result; from run.sh)
"""
import csv
import statistics as st
import sys
from collections import defaultdict

runs = defaultdict(list)
for path in sys.argv[1:]:
    for row in csv.DictReader(open(path)):
        runs[(row['benchmark'], float(row['duration']))].append(float(row['result']))
durations = sorted({d for _, d in runs})
print(f"{'Benchmark':20} " + "".join(f"{f'{d:g} s: runs':>10} {'spread':>8} {'stdev':>6} {'worst':>6} {'<0.99':>5} " for d in durations)
      + "".join(f"  {d:g}/{durations[0]:g}" for d in durations[1:]))
for name in sorted({b for b, _ in runs}):
    line, medians = f"{name:20} ", []
    for d in durations:
        v = runs.get((name, d), [])
        if len(v) < 2:
            line += f"{'-':>33} "
            medians.append(None)
            continue
        m = st.median(v)
        medians.append(m)
        line += (f"{len(v):>8} {(max(v) - min(v)) / m * 100:7.2f}% {st.stdev(v) / st.mean(v) * 100:5.2f}%"
                 f" {min(v) / m:6.3f} {sum(x < 0.99 * m for x in v):5} ")
    for m in medians[1:]:
        line += f"  {m / medians[0]:.4f}" if m and medians[0] else "  -"
    print(line)

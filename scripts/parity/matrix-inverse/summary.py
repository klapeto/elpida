#!/usr/bin/env python3
"""Median, ratio to the first build, spread ((max - min) / median), stdev and each run / median, per build and mode.

    python3 summary.py OUT.csv [MORE.csv...]      (round,variant[,threads],result; from compare.sh)

With --per-round, also the median of the per-round ratios to the first build (for machines whose clock drifts, e.g.
a throttling Raspberry Pi: the builds run back to back, so the ratio within a round is still meaningful).
"""
import csv
import statistics as st
import sys
from collections import defaultdict

args = [a for a in sys.argv[1:] if not a.startswith("--")]
runs, order = defaultdict(dict), []
for path in args:
    for row in csv.DictReader(open(path)):
        key = (row.get("threads", "st"), row["variant"])
        if key not in order:
            order.append(key)
        runs[key][int(row["round"])] = float(row["result"])
first = {}
for mode, variant in order:
    x = list(runs[(mode, variant)].values())
    m = st.median(x)
    base = first.setdefault(mode, (variant, m))
    line = (f"{mode:>3} {variant:8} median {m:14.6g}  x{m / base[1]:5.2f}  spread {(max(x) - min(x)) / m * 100:5.2f}%  "
            f"stdev {st.stdev(x) / st.mean(x) * 100:4.2f}%  runs {' '.join(f'{v / m:.3f}' for v in x)}")
    if "--per-round" in sys.argv and variant != base[0]:
        ref = runs[(mode, base[0])]
        ratios = [v / ref[r] for r, v in runs[(mode, variant)].items() if r in ref]
        line += f"  per-round x{st.median(ratios):.2f}"
    print(line)

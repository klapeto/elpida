#!/usr/bin/env python3
# stack-repeat.sh's results: per benchmark and padding the results of every round relative to the median of the
# benchmark's control paddings (1000, 2000, 3000), and their spread. A padding whose rounds are all low is decided by
# the stack position; one low only sometimes is not.
# Usage: repeat-summary.py results.csv
import csv, statistics, sys
from collections import defaultdict
CONTROLS = {1000, 2000, 3000}
data = defaultdict(lambda: defaultdict(list))
for r in csv.DictReader(open(sys.argv[1])):
    data[r["benchmark"]][int(r["pad"])].append(float(r["result"]))
for b, pads in data.items():
    ref = statistics.median(x for p, v in pads.items() if p in CONTROLS for x in v)
    print(f"{b}: control median {ref:.6g}")
    for p, v in pads.items():
        rel = [x / ref for x in v]
        tag = "control" if p in CONTROLS else ""
        print(f"   pad {p:5d} {tag:7} " + " ".join(f"{x:.4f}" for x in rel) +
              f"   spread {(max(v) - min(v)) / ref * 100:.2f}%")

#!/usr/bin/env python3
# stack-sweep.sh's results: per benchmark the median, spread (max-min)/median, and every padding below LOW (default
# 0.99) of the median, with the padding mod 64 and the count of low runs per padding mod 64.
# Usage: summary.py results.csv [LOW]
import csv, statistics, sys
from collections import defaultdict, Counter
low = float(sys.argv[2]) if len(sys.argv) > 2 else 0.99
data = defaultdict(list)
for r in csv.DictReader(open(sys.argv[1])):
    data[r["benchmark"]].append((int(r["pad"]), float(r["result"])))
for b, v in data.items():
    m = statistics.median(x for _, x in v)
    vals = [x for _, x in v]
    lows = [(p, x / m) for p, x in v if x / m < low]
    print(f"{b}: {len(v)} paddings, median {m:.6g}, spread {(max(vals) - min(vals)) / m * 100:.2f}%, "
          f"min {min(vals) / m:.4f}, max {max(vals) / m:.4f}, {len(lows)} below {low}")
    print("   by pad mod 64:", dict(sorted(Counter(p % 64 for p, _ in lows).items())))
    for p, x in lows:
        print(f"   pad {p:5d} (mod 64 {p % 64:2d}, mod 4096 {p % 4096:4d}): {x:.4f}")

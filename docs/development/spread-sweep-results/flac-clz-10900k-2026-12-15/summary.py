#!/usr/bin/env python3
# Medians and spreads of results.csv (clz-ab.sh) and bsr/results.csv (clz-bsr.sh), relative to the variant "local".
import csv, statistics as s, sys
from collections import defaultdict
for f in ["results.csv", "bsr/results.csv"]:
    d = defaultdict(list)
    for r in csv.DictReader(open(f)): d[r["variant"]].append(float(r["result"]) / 1e6)
    m = {k: s.median(v) for k, v in d.items()}
    print(f"== {f}")
    for k, v in d.items():
        print(f"{k:7} n={len(v)} median {m[k]:.3f} MB/s, min {min(v):.3f}, max {max(v):.3f}, "
              f"spread {(max(v) - min(v)) / m[k] * 100:.2f}%, / local {m[k] / m['local']:.4f}")

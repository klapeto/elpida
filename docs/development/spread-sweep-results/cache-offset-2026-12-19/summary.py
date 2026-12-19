#!/usr/bin/env python3
# run.sh's results: per benchmark and build the median, spread (max-min)/median, runs below 0.99 of the median, the
# lowest result and 4K aliasing per 1000 instructions (median and max); then off/on medians.
# Usage: summary.py results.csv
import csv, statistics as st, sys
from collections import defaultdict
d = defaultdict(list)
for r in csv.DictReader(open(sys.argv[1])):
    if r["result"]:
        d[(r["benchmark"], r["build"])].append((float(r["result"]), 1000 * float(r["alias"]) / float(r["instructions"])))
print(f"{'benchmark':20} {'build':5} {'n':>3} {'spread':>7} {'<0.99':>5} {'lowest':>7} {'alias med':>9} {'alias max':>9}")
for b in sorted({k[0] for k in d}):
    med = {}
    for build in ("on", "off"):
        v = d[(b, build)]
        res = [x for x, _ in v]; al = [a for _, a in v]
        m = st.median(res); med[build] = m
        print(f"{b:20} {build:5} {len(v):3d} {(max(res) - min(res)) / m * 100:6.2f}% {sum(x / m < 0.99 for x in res):5d} "
              f"{min(res) / m:7.4f} {st.median(al):9.2f} {max(al):9.2f}")
    print(f"{'':20} off/on medians {med['off'] / med['on']:.4f}")

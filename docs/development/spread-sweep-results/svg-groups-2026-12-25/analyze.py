#!/usr/bin/env python3
# Medians per variant and mode of results.csv (run.sh), each relative to build 1267 ("old": one image, 16x16 tiles).
# Usage: analyze.py results.csv
import csv, statistics as st, sys
rows = list(csv.DictReader(open(sys.argv[1])))
variants = []
for r in rows:
    if r["variant"] not in variants:
        variants.append(r["variant"])
for mode in ("single", "multi"):
    old = st.median(float(r["result"]) for r in rows if r["variant"] == "old" and r["mode"] == mode)
    print(f"{mode}-thread (pixels/s)")
    print(f"  {'variant':12s} {'median':>12s} {'spread':>7s} {'/old':>7s}  per round")
    for v in variants:
        vals = [float(r["result"]) for r in rows if r["variant"] == v and r["mode"] == mode]
        m = st.median(vals)
        label = "1267 (16, 1)" if v == "old" else f"tile {v.split(':')[0]}, {v.split(':')[1]}/img"
        print(f"  {label:16s} {m:12.0f} {(max(vals) - min(vals)) / m * 100:6.2f}% {m / old:7.4f}  "
              + " ".join(f"{x / old:.3f}" for x in vals))

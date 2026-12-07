#!/usr/bin/env python3
"""Summary of gap-sequence.sh (or order-sequence.sh: --column=order) results: per gap (or order), the multi-thread results' median, spread ((max - min) / median) and
the ratio of medians (gap / no gap). Usage: gap-summary.py results.csv [...]"""
import csv
import statistics
import sys

column = "gap"
paths = []
for a in sys.argv[1:]:
	if a.startswith("--column="):
		column = a.split("=", 1)[1]
	else:
		paths.append(a)

for path in paths:
	rows = list(csv.DictReader(open(path)))
	gaps = sorted({r[column] for r in rows}, key=lambda v: (not v.isdigit(), int(v) if v.isdigit() else v))
	print(path)
	for bench in ("compilation", "raytracing"):
		for mode in ("st", "mt"):
			med = {}
			for g in gaps:
				# single-thread: the median of a run's 9 results, one value per run
				runs = {}
				for r in rows:
					if r["benchmark"] == bench and r["mode"] == mode and r[column] == g and r["result"]:
						runs.setdefault(r["run"], []).append(float(r["result"]))
				vals = [statistics.median(v) for v in runs.values()]
				if not vals:
					continue
				m = statistics.median(vals)
				med[g] = m
				print(f"  {bench:12} {mode} {column} {g:>17}: n {len(vals):2}  median {m:14.6g}  spread {(max(vals) - min(vals)) / m * 100:5.2f}%"
						f"  runs {' '.join(f'{v / m:.3f}' for v in vals)}")
			if len(med) == 2:
				print(f"  {bench:12} {mode} {gaps[1]} / {gaps[0]}: {med[gaps[1]] / med[gaps[0]]:.4f}")

#!/usr/bin/env python3
"""Summary of warmup-sequence.sh results: for every 5 s multi-thread run after the single-thread block, its start
(seconds after the block ended) and its result relative to the sustained level (the median of the last 6 runs), per
run and the median over runs. Usage: warmup-summary.py results.csv [...]"""
import csv
import statistics
import sys

for path in sys.argv[1:]:
	rows = [r for r in csv.DictReader(open(path)) if r["mode"] == "mt" and r["result"]]
	runs = {}
	for r in rows:
		runs.setdefault(r["run"], []).append((int(r["step"]), float(r["start_seconds"]), float(r["result"])))
	table = {}
	for run, steps in runs.items():
		steps.sort()
		begin = steps[0][1]
		sustained = statistics.median(v for _, _, v in steps[-6:])
		for i, (step, start, value) in enumerate(steps):
			table.setdefault(i, []).append((start - begin, value / sustained, value))
	print(path)
	print("  #   start s  median ratio  runs")
	for i, cells in sorted(table.items()):
		print(f"  {i + 1:2} {statistics.median(c[0] for c in cells):8.1f}  {statistics.median(c[1] for c in cells):12.3f}"
				f"  {' '.join(f'{c[1]:.3f}' for c in cells)}")
	print("  sustained level per run:", " ".join(f"{statistics.median(v for _, _, v in sorted(s)[-6:]):.4g}" for s in runs.values()))

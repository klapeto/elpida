#!/usr/bin/env python3
"""Summary of mt-first-sequence.sh results. Per order (st-first, mt-first): the single-thread results (median of a run's
9 per benchmark), compilation multi-thread (60 s), and the ray tracing multi-thread 5 s runs relative to the level the
machine sustains (the median of the st-first runs' last 6 ray tracing runs). Usage: mt-first-summary.py results.csv [...]"""
import csv
import statistics
import sys


def spread(values):
	m = statistics.median(values)
	return (max(values) - min(values)) / m * 100


for path in sys.argv[1:]:
	rows = [r for r in csv.DictReader(open(path)) if r["result"]]
	orders = ("st-first", "mt-first")
	runs = {o: sorted({r["run"] for r in rows if r["order"] == o}, key=int) for o in orders}
	print(path)

	print("  single-thread (per run: median of its 9 results)")
	med = {}
	for bench in ("compilation", "raytracing"):
		for o in orders:
			vals = [statistics.median(float(r["result"]) for r in rows
					if r["run"] == run and r["benchmark"] == bench and r["mode"] == "st") for run in runs[o]]
			med[bench, o] = statistics.median(vals)
			print(f"    {bench:12} {o}: median {med[bench, o]:12.6g}  spread {spread(vals):5.2f}%  n {len(vals)}")
		print(f"    {bench:12} mt-first / st-first: {med[bench, 'mt-first'] / med[bench, 'st-first']:.4f}")

	print("  compilation multi-thread, 60 s")
	for o in orders:
		vals = [float(r["result"]) for r in rows if r["benchmark"] == "compilation" and r["mode"] == "mt" and r["order"] == o]
		med[o] = statistics.median(vals)
		print(f"    {o}: median {med[o]:.5g}  spread {spread(vals):5.2f}%  runs {' '.join(f'{v / med[o]:.3f}' for v in vals)}")
	print(f"    mt-first / st-first: {med['mt-first'] / med['st-first']:.4f}")

	rt = {}
	for r in rows:
		if r["benchmark"] == "raytracing" and r["mode"] == "mt":
			rt.setdefault((r["order"], r["run"]), []).append((int(r["step"]), float(r["result"])))
	sustained = statistics.median(v for (o, _), s in rt.items() if o == "st-first" for _, v in sorted(s)[-6:])
	print(f"  ray tracing multi-thread after the 60 s compilation, 5 s runs / sustained ({sustained:.4g})")
	for o in orders:
		cols = [[v / sustained for _, v in sorted(s)] for (oo, _), s in rt.items() if oo == o]
		n = max(len(c) for c in cols)
		print(f"    {o}: " + " ".join(f"{statistics.median(c[i] for c in cols if len(c) > i):.3f}" for i in range(n)))
		first6 = [statistics.mean(c[:6]) for c in cols]
		print(f"    {o}: first 30 s mean {statistics.median(first6):.4f}  spread {spread(first6):.2f}%")

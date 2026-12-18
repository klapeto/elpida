#!/usr/bin/env python3
# Trial of Xz decompression and Chess search (2026-12-17): how differently the two rank processor cores compared with
# the 20-benchmark set, by the method of overlap-2026-12-16 (its analyze.py loads the current benchmarks' results).
# Deviation: a benchmark's ratio between two cores over the geometric mean of the 20 current benchmarks' ratios.
# Distance: root mean square of the deviation differences over the comparisons, in percent.
# Each core: LABEL=CURRENT_CSV:TRIAL_CSV (elpida-affinity-test CSV of the 20, results.csv of run-cores.sh), or
# LABEL=FULL_RUN.json: a full run that has all 22 (the Celeron M).
# Usage (from the repository root): analyze.py LABEL=CUR:TRIAL... -- NUM/DEN...
import csv
import importlib.util
import math
import statistics
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("overlap", HERE.parent / "overlap-2026-12-16" / "analyze.py")
overlap = importlib.util.module_from_spec(spec)
spec.loader.exec_module(overlap)
TRIAL = ("Xz decompression", "Chess search")


def main():
    args = sys.argv[1:]
    split = args.index("--")
    cores, spreads = {}, {}
    for item in args[:split]:
        label, paths = item.split("=", 1)
        cur, _, trial = paths.partition(":")
        values = overlap.load(cur)
        runs = {}
        if trial:
            with open(trial, newline="") as f:
                for row in csv.DictReader(f):
                    if row["result"]:
                        runs.setdefault(row["name"], []).append(float(row["result"]))
        else:
            runs = {n: [values[n]] for n in TRIAL}
        for name, v in runs.items():
            values[name] = statistics.median(v)
            spreads.setdefault(name, {})[label] = ((max(v) - min(v)) / statistics.median(v) * 100, statistics.median(v))
        cores[label] = values
    pairs = [p.split("/") for p in args[split + 1:]]
    current = sorted(n for n in set.intersection(*(set(v) for v in cores.values())) if n not in TRIAL)
    names = current + list(TRIAL)
    print(f"current benchmarks: {len(current)}")
    print("== Trial benchmarks: median of 5 runs and run-to-run spread (max-min over median, %)")
    for n in TRIAL:
        print(f"  {n:18} " + "  ".join(f"{k} {m:.6g} ({s:.2f}%)" for k, (s, m) in spreads[n].items()))
    dev = {}
    for num, den in pairs:
        logs = {n: math.log(cores[num][n] / cores[den][n]) for n in names}
        mean = statistics.fmean(logs[n] for n in current)
        dev[f"{num}/{den}"] = {n: l - mean for n, l in logs.items()}
    print("== Deviation (ratio / geometric mean of the 20 current benchmarks' ratios)")
    print(f"  {'benchmark':32} " + " ".join(f"{k:>12}" for k in dev))
    for n in names:
        print(f"{'* ' if n in TRIAL else '  '}{n:32} " + " ".join(f"{math.exp(dev[k][n]):12.3f}" for k in dev))

    def distance(a, b):
        return math.sqrt(statistics.fmean((dev[k][a] - dev[k][b]) ** 2 for k in dev)) * 100

    print("== Nearest current benchmarks (distance %)")
    for t in TRIAL:
        near = sorted((distance(t, m), m) for m in current)
        print(f"  {t:18} " + ", ".join(f"{m} {d:.1f}" for d, m in near[:3]) + f"  | other trial benchmark "
              f"{distance(*TRIAL):.1f}")
    nn = sorted(min(distance(a, b) for b in current if b != a) for a in current)
    print(f"== Nearest-neighbour distance within the 20 current benchmarks: median {statistics.median(nn):.1f}, "
          f"range {nn[0]:.1f}-{nn[-1]:.1f}")


if __name__ == "__main__":
    main()

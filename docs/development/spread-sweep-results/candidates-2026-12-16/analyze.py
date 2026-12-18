#!/usr/bin/env python3
# Candidates of 2026-12-16 against the 20-benchmark set: how differently each one ranks processor cores.
#
# Method of overlap-2026-12-16 (its analyze.py): a comparison is two cores running the same build; a benchmark's
# deviation is its ratio between the two cores relative to the geometric mean of the ratios of the 20 current
# single-thread benchmarks (the set's own average, so adding candidates does not move the reference). Distance between
# two benchmarks: root mean square of their deviation differences over the comparisons, in percent.
#
# Each core: LABEL=CURRENT_CSV:CANDIDATES_CSV (elpida-affinity-test CSV of the 20, results.csv of run-candidates.sh;
# several candidate CSVs joined with "+", e.g. with the runtime-kernel image classification of ml-runtime).
# Usage (from the repository root): analyze.py LABEL=CUR:CAND... -- NUM/DEN...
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

CANDIDATES = {
    0: "zstd decompression", 1: "xz decompression", 2: "Chess search", 3: "Text shaping", 4: "H.264 decoding",
    5: "H.264 encoding", 7: "Opus encoding", 8: "WebP encoding", 9: "Image classification",
    12: "Image classification (runtime kernels)",
}
MULTI = {6: "H.264 encoding (MT)"}


def load_candidates(path):
    runs = {}
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            if row["result"]:
                runs.setdefault(int(row["index"]), []).append(float(row["result"]))
    return runs


def main():
    args = sys.argv[1:]
    split = args.index("--")
    cores = {}
    spreads = {}
    for item in args[:split]:
        label, paths = item.split("=", 1)
        cur, cand = paths.split(":")
        values = overlap.load(cur)
        runs = {}
        for path in cand.split("+"):
            for idx, v in load_candidates(path).items():
                runs.setdefault(idx, []).extend(v)
        for idx, name in {**CANDIDATES, **MULTI}.items():
            if idx in runs:
                values[name] = statistics.median(runs[idx])
                v = runs[idx]
                spreads.setdefault(name, {})[label] = (max(v) - min(v)) / statistics.median(v) * 100
        cores[label] = values
    pairs = [p.split("/") for p in args[split + 1:]]

    current = sorted(n for n in set.intersection(*(set(v) for v in cores.values()))
                     if n not in CANDIDATES.values() and n not in MULTI.values())
    cands = [n for n in CANDIDATES.values() if all(n in v for v in cores.values())]
    names = current + cands
    print(f"current benchmarks: {len(current)}, candidates: {len(cands)}")
    print("== Run-to-run spread of the candidates (max-min over median, %)")
    for n, by in spreads.items():
        print(f"  {n:32} " + "  ".join(f"{k} {v:.2f}" for k, v in by.items()))
    print()

    dev = {}
    for num, den in pairs:
        key = f"{num}/{den}"
        logs = {n: math.log(cores[num][n] / cores[den][n]) for n in names}
        mean = statistics.fmean(logs[n] for n in current)
        dev[key] = {n: l - mean for n, l in logs.items()}
    keys = list(dev)

    print("== Deviation (ratio / geometric mean of the 20 current benchmarks' ratios)")
    print(f"  {'benchmark':32} " + " ".join(f"{k:>15}" for k in keys))
    for n in names:
        mark = "* " if n in cands else "  "
        print(f"{mark}{n:32} " + " ".join(f"{math.exp(dev[k][n]):15.3f}" for k in keys))
    print()

    def distance(a, b):
        return math.sqrt(statistics.fmean((dev[k][a] - dev[k][b]) ** 2 for k in keys)) * 100

    print("== Each candidate: nearest current benchmarks and nearest other candidate (distance %)")
    for c in cands:
        near = sorted((distance(c, m), m) for m in current)
        other = sorted((distance(c, m), m) for m in cands if m != c)
        print(f"  {c:24} {', '.join(f'{m} {d:.1f}' for d, m in near[:3])}  | {other[0][1]} {other[0][0]:.1f}")
    print()
    print("== Nearest-neighbour distance within the 20 current benchmarks, for comparison")
    nn = sorted(min(distance(a, b) for b in current if b != a) for a in current)
    print(f"  median {statistics.median(nn):.1f}, range {nn[0]:.1f}-{nn[-1]:.1f}")


if __name__ == "__main__":
    main()

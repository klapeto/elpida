#!/usr/bin/env python3
# Candidates of 2026-12-19 against the 21-benchmark single-thread set: how differently each one ranks processor cores,
# by the method of overlap-2026-12-16 (its analyze.py): a benchmark's deviation is its ratio between two cores relative
# to the geometric mean of the ratios of the current single-thread benchmarks; distance between two benchmarks is the
# root mean square of their deviation differences over the comparisons, in percent.
# Current set: overlap-2026-12-16's 20 benchmarks plus Chess search from candidates-2026-12-16 (index 2 there, the
# same Stockfish search that became the benchmark).
# Each core: LABEL=CURRENT_CSV:CHESS_CSV:CANDIDATES_CSV. Usage (from the repository root):
# analyze.py LABEL=CUR:CHESS:CAND... -- NUM/DEN...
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

CANDIDATES = {0: "Sparse linear solver", 1: "SAT solving", 2: "Parallel spectrogram (1 thread)"}


def column(path, index, mode=None):
    values = []
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            if row["result"] and int(row["index"]) == index and (mode is None or row["mode"] == mode):
                values.append(float(row["result"]))
    return values


def main():
    args = sys.argv[1:]
    split = args.index("--")
    cores, spreads, mt = {}, {}, {}
    for item in args[:split]:
        label, paths = item.split("=", 1)
        cur, chess, cand = paths.split(":")
        values = overlap.load(cur)
        values["Chess search"] = statistics.median(column(chess, 2))
        for idx, name in CANDIDATES.items():
            v = column(cand, idx, "st")
            values[name] = statistics.median(v)
            spreads.setdefault(name, {})[label] = (max(v) - min(v)) / statistics.median(v) * 100
        m = column(cand, 2, "mt")
        mt[label] = (statistics.median(m), (max(m) - min(m)) / statistics.median(m) * 100)
        cores[label] = values
    pairs = [p.split("/") for p in args[split + 1:]]

    cands = list(CANDIDATES.values())
    current = sorted(n for n in set.intersection(*(set(v) for v in cores.values())) if n not in cands)
    names = current + cands
    print(f"current benchmarks: {len(current)}, candidates: {len(cands)}")
    print("== Run-to-run spread of the candidates (max-min over median, %)")
    for n, by in spreads.items():
        print(f"  {n:34} " + "  ".join(f"{k} {v:.2f}" for k, v in by.items()))
    print()
    print("== Parallel spectrogram: chunked single-thread against the Spectrogram benchmark; multi-thread scaling")
    for label, values in cores.items():
        st = values["Parallel spectrogram (1 thread)"]
        print(f"  {label:6} 1 thread {st / 1e6:8.3f} MB/s = {st / values['Spectrogram']:.3f} x Spectrogram;"
              f"  all threads {mt[label][0] / 1e6:9.3f} MB/s = {mt[label][0] / st:6.2f} x (spread {mt[label][1]:.2f}%)")
    print()

    dev = {}
    for num, den in pairs:
        key = f"{num}/{den}"
        logs = {n: math.log(cores[num][n] / cores[den][n]) for n in names}
        mean = statistics.fmean(logs[n] for n in current)
        dev[key] = {n: l - mean for n, l in logs.items()}
    keys = list(dev)

    print("== Deviation (ratio / geometric mean of the current benchmarks' ratios)")
    print(f"  {'benchmark':34} " + " ".join(f"{k:>10}" for k in keys))
    for n in names:
        mark = "* " if n in cands else "  "
        print(f"{mark}{n:34} " + " ".join(f"{math.exp(dev[k][n]):10.3f}" for k in keys))
    print()

    def distance(a, b):
        return math.sqrt(statistics.fmean((dev[k][a] - dev[k][b]) ** 2 for k in keys)) * 100

    print("== Each candidate: nearest current benchmarks (distance %)")
    for c in cands:
        near = sorted((distance(c, m), m) for m in current)
        print(f"  {c:34} {', '.join(f'{m} {d:.1f}' for d, m in near[:4])}")
    print()
    print("== Nearest-neighbour distance within the current benchmarks, for comparison")
    nn = sorted((min(distance(a, b) for b in current if b != a), a) for a in current)
    print(f"  median {statistics.median(d for d, _ in nn):.1f}, range {nn[0][0]:.1f} ({nn[0][1]})-{nn[-1][0]:.1f} ({nn[-1][1]})")


if __name__ == "__main__":
    main()

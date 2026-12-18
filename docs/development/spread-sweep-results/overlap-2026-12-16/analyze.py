#!/usr/bin/env python3
# Overlap between the full run's single-thread benchmarks: how similarly they rank processor cores.
#
# Each source gives one value per benchmark: the median of the pinned runs of an elpida-affinity-test CSV, or the
# results of a full-run JSON (mapped by UUID with apps/Application/BenchmarkBaseScores.hpp). A comparison is a pair of
# sources run with the same code (same build target), so its per-benchmark ratio shows only the cores. For each
# comparison the log ratio of every benchmark is taken relative to the geometric mean of the ratios (the deviation:
# how much better or worse than average the benchmark suits the first core). Two benchmarks overlap when their
# deviations agree in every comparison: their distance is the root mean square of the deviation differences.
#
# Usage (from the repository root): analyze.py [--exclude NAME[,NAME]...] LABEL=SOURCE... -- NUM/DEN...
import csv
import itertools
import json
import math
import re
import statistics
import sys
from pathlib import Path

HEADER = Path(__file__).resolve().parents[4] / "apps/Application/BenchmarkBaseScores.hpp"
ENTRY = re.compile(r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*[0-9.eE+-]+,\s*"([0-9a-f-]{36})"')
# elpida-affinity-test's benchmark names that differ from the header's
CSV_NAMES = {
    "Parallel Zlib Compression": "Parallel zlib compression",
    "Regex": "Regex (Boost)",
    "Tiled Ray Tracing": "Tiled 3D Ray Tracing",
    "Tiled SVG Rasterization": "Tiled Svg Rasterization",
    "Xml Parsing": "XML Parsing",
    "Zlib Decompression": "Zlib decompression",
}


def load(source):
    if source.endswith(".csv"):
        runs = {}
        with open(source, newline="") as f:
            for row in csv.DictReader(f):
                if row["mode"] == "pinned":
                    name = row["benchmark"].removesuffix(" (Single thread)")
                    name = CSV_NAMES.get(name, name)
                    runs.setdefault(name, []).append(float(row["result"]))
        return {name: statistics.median(v) for name, v in runs.items()}
    names = {st: name for name, st, _ in ENTRY.findall(HEADER.read_text(encoding="utf-8"))}
    data, _ = json.JSONDecoder().raw_decode(Path(source).read_text(encoding="utf-8"))
    values = {}
    for run in data["results"]:
        for result in run["benchmarkResults"]:
            if result["uuid"] in names:
                values.setdefault(names[result["uuid"]], []).append(result["result"])
    return {name: statistics.median(v) for name, v in values.items()}


def main():
    args = sys.argv[1:]
    exclude = {}
    while args and args[0] == "--exclude":
        for item in args[1].split(","):
            label, name = item.split(":", 1)
            exclude.setdefault(label, set()).add(name)
        args = args[2:]
    split = args.index("--")
    sources = dict(a.split("=", 1) for a in args[:split])
    pairs = [p.split("/") for p in args[split + 1:]]
    values = {label: load(path) for label, path in sources.items()}

    names = sorted(set.intersection(*(set(v) for v in values.values())))
    dev = {}
    for num, den in pairs:
        key = f"{num}/{den}"
        skip = exclude.get(key, set())
        logs = {n: math.log(values[num][n] / values[den][n]) for n in names if n not in skip}
        mean = statistics.fmean(logs.values())
        dev[key] = {n: l - mean for n, l in logs.items()}
        print(f"== {key}: geometric mean of the ratios {math.exp(mean):.4f}")
        for n in sorted(logs, key=logs.get):
            print(f"  {n:28} ratio {math.exp(logs[n]):8.4f}   / mean {math.exp(logs[n] - mean):.3f}")
        print()

    keys = list(dev)
    print("== Deviation (ratio / geometric mean of the comparison)")
    print(f"  {'benchmark':28} " + " ".join(f"{k:>17}" for k in keys))
    for n in names:
        print(f"  {n:28} " + " ".join(f"{math.exp(dev[k][n]):17.3f}" if n in dev[k] else f"{'-':>17}" for k in keys))
    print()

    def distance(a, b):
        common = [k for k in keys if a in dev[k] and b in dev[k]]
        return math.sqrt(statistics.fmean((dev[k][a] - dev[k][b]) ** 2 for k in common)) * 100

    print("== Nearest benchmark (distance: RMS difference of the deviations, %)")
    for n in names:
        others = sorted((distance(n, m), m) for m in names if m != n)
        print(f"  {n:28} " + ", ".join(f"{m} {d:.1f}" for d, m in others[:3]))
    print()
    print("== Closest pairs")
    for d, a, b in sorted((distance(a, b), a, b) for a, b in itertools.combinations(names, 2))[:15]:
        print(f"  {d:5.1f}  {a} / {b}")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
# Multi-thread / single-thread ratio of the full run's four multi-thread benchmarks (full runs of each machine) and of
# the multi-threaded H.264 encoding candidate (unpinned, x264 frame threads) against its single-thread run (pinned).
# Run from the repository root.
import csv, json, re, statistics
H = open("apps/Application/BenchmarkBaseScores.hpp").read()
E = re.findall(r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*([0-9.eE+-]+),\s*"([0-9a-f-]{36})",\s*([0-9.eE+-]+),\s*Generate<\w+>,\s*(\d+),', H)
mt = [(n, st, m) for n, st, sb, m, mb, o in E if int(o) > 0]


def full(paths):
    v = {}
    for p in paths:
        d, _ = json.JSONDecoder().raw_decode(open(p).read())
        for run in d["results"]:
            for r in run["benchmarkResults"]:
                v.setdefault(r["uuid"], []).append(r["result"])
    return {k: statistics.median(x) for k, x in v.items()}


def cand(p):
    r = {}
    for row in csv.DictReader(open(p)):
        if row["result"]:
            r.setdefault(int(row["index"]), []).append(float(row["result"]))
    return {k: statistics.median(x) for k, x in r.items()}


S = "docs/development/spread-sweep-results/"
machines = {
    "10900K (20 threads)": (full([S + "../reference-runs/2026-12-15/reference-20261215%s.json" % x for x in "abcd"]),
                            cand(S + "candidates-2026-12-16/10900k-x64/results.csv")),
    "13600K (20 threads)": (full([S + "hybrid-13600k-2026-12-14/full/full-%d.json" % i for i in range(1, 6)]),
                            cand(S + "candidates-2026-12-16/13600k/p-x64/results.csv")),
    "Prescott (2 threads, i386)": (full([S + "prescott-2026-12-14/full-%d.json" % i for i in range(1, 4)]),
                                   cand(S + "candidates-2026-12-16/prescott-i386/results.csv")),
}
print(f"{'MT / ST':28}" + "".join(f"{n[:16]:>18}" for n, _, _ in mt) + f"{'H.264 encoding':>16}")
for name, (f, c) in machines.items():
    print(f"{name:28}" + "".join(f"{f[m] / f[st]:18.2f}" for n, st, m in mt) + f"{c[6] / c[5]:16.2f}")

#!/usr/bin/env python3
# Prescott full runs against the base scores (10900K = 1000): per run scores, per-benchmark median score and spread
# (max-min)/median, and the ratio to the Celeron M run (celeron-m-2026-12-14). Usage: compare.py RUN.json... (from the
# repository root).
import json, math, re, statistics, sys
src = open("apps/Application/BenchmarkBaseScores.hpp").read()
base = {}
for name, st, stb, mt, mtb in re.findall(
        r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*([0-9.e+]+),\s*"([0-9a-f-]{36})",\s*([0-9.e+]+)', src):
    base[st] = (name, "ST", float(stb)); base[mt] = (name, "MT", float(mtb))
def load(p):
    r = json.load(open(p))["results"][0]
    return r, {x["uuid"]: x["result"] / base[x["uuid"]][2] * 1000 for x in r["benchmarkResults"]}
runs = [load(p) for p in sys.argv[1:]]
cel = load("docs/development/spread-sweep-results/celeron-m-2026-12-14/full-run-1262.json")[1]
for i, (r, _) in enumerate(runs, 1):
    print(f"run {i}: single-thread {r['singleThreadScore']:.1f} multi-thread {r['multiThreadScore']:.1f} total {r['totalScore']:.1f}")
for kind in ("ST", "MT"):
    rows = []
    for u, (n, k, _) in base.items():
        if k != kind or u not in runs[0][1]: continue
        v = [s[u] for _, s in runs]; m = statistics.median(v)
        rows.append((n, m, (max(v) - min(v)) / m * 100, m / cel[u]))
    g = math.exp(sum(math.log(x[1]) for x in rows) / len(rows))
    print(f"\n{kind}: geomean of medians {g:.1f}, Celeron M ratio geomean {math.exp(sum(math.log(x[3]) for x in rows)/len(rows)):.2f}")
    print(f"  {'benchmark':32s}{'median':>8s}{'/geo':>6s}{'spread':>8s}{'P4/CelM':>9s}")
    for n, m, sp, c in sorted(rows, key=lambda x: x[3]):
        print(f"  {n:32s}{m:8.1f}{m/g:6.2f}{sp:7.2f}%{c:9.2f}")

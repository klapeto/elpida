#!/usr/bin/env python3
# Per-benchmark scores of a full-run result JSON against the base scores in apps/Application/BenchmarkBaseScores.hpp
# (10900K = 1000), with each result's ratio to the geometric mean of its block.
# Usage: relative.py RESULT.json   (from the repository root)
import json, math, re, sys
src = open("apps/Application/BenchmarkBaseScores.hpp").read()
base = {}
for name, st, stb, mt, mtb in re.findall(
        r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*([0-9.e+]+),\s*"([0-9a-f-]{36})",\s*([0-9.e+]+)', src):
    base[st] = (name, "single-thread", float(stb))
    base[mt] = (name, "multi-thread", float(mtb))
d = json.load(open(sys.argv[1]))
rows = [(*base[r["uuid"]][:2], r["result"] / base[r["uuid"]][2] * 1000) for r in d["results"][0]["benchmarkResults"]]
for kind in ("single-thread", "multi-thread"):
    xs = sorted((x for x in rows if x[1] == kind), key=lambda x: x[2])
    g = math.exp(sum(math.log(x[2]) for x in xs) / len(xs))
    print(f"{kind}: geometric mean {g:.1f}")
    for name, _, s in xs:
        print(f"  {name:32s}{s:8.1f}  {s / g:5.2f}x")

#!/usr/bin/env python3
# Summary of the base/v3 A/B: per benchmark the result of every round, the medians, and v3/base (results are
# throughputs, higher is better). Usage: summarize.py <result dir> <apps/Application/BenchmarkBaseScores.hpp>
import json, re, sys, statistics, math, glob, os
d, hpp = sys.argv[1], sys.argv[2]
names = {}
src = open(hpp).read()
for m in re.finditer(r'"([0-9a-f-]{36})",[^"]*"([0-9a-f-]{36})",[^G]*Generate<(\w+)>', src):
    names[m.group(1)] = m.group(3) + " ST"
    names[m.group(2)] = m.group(3) + " MT"
runs = {}
for f in sorted(glob.glob(os.path.join(d, "result-*-*.json"))):
    _, b, r = os.path.basename(f)[:-5].split("-")
    res = json.load(open(f))["results"][0]
    runs[(b, int(r))] = res
rounds = sorted({r for _, r in runs})
rows = []
for uuid in [x["uuid"] for x in runs[("base", rounds[0])]["benchmarkResults"]]:
    v = {b: [next(x["result"] for x in runs[(b, r)]["benchmarkResults"] if x["uuid"] == uuid) for r in rounds]
         for b in ("base", "v3")}
    mb, mv = statistics.median(v["base"]), statistics.median(v["v3"])
    per = [y / x for x, y in zip(v["base"], v["v3"])]
    rows.append((names.get(uuid, uuid), mb, mv, mv / mb, per))
rows.sort(key=lambda x: (x[0].endswith("MT"), x[0]))
print(f"{'benchmark':28} {'base median':>13} {'v3 median':>13} {'v3/base':>8}  per round")
for n, mb, mv, ratio, per in rows:
    print(f"{n:28} {mb:13.5g} {mv:13.5g} {ratio:8.4f}  " + " ".join(f"{p:.4f}" for p in per))
for kind in ("ST", "MT"):
    rs = [r[3] for r in rows if r[0].endswith(kind)]
    print(f"geometric mean v3/base {kind} ({len(rs)}): {math.exp(sum(map(math.log, rs)) / len(rs)):.4f}")
for b in ("base", "v3"):
    for k in ("singleThreadScore", "multiThreadScore", "totalScore"):
        print(f"{b} {k}: " + " ".join(f"{runs[(b, r)][k]:.1f}" for r in rounds))

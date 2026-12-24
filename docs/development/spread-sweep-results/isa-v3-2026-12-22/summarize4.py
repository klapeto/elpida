#!/usr/bin/env python3
# Summary of the 4-way A/B (base, v3, base-lib, v3-lib; "-lib" = the libraries' own SIMD/asm paths and musl's x86_64
# asm re-enabled, see make-lib-variants.sh): per benchmark the medians over the rounds and three ratios of medians:
#   lib/base   = base-lib / base   (library SIMD/asm at the baseline ISA)
#   v3/lib     = v3-lib / base-lib (x86-64-v3 with library SIMD/asm on)
#   total      = v3-lib / base
# plus v3/base (the earlier A/B, re-measured). Results are throughputs, higher is better.
# Usage: summarize4.py <result dir> <apps/Application/BenchmarkBaseScores.hpp>
import json, re, sys, statistics, math, glob, os
d, hpp = sys.argv[1], sys.argv[2]
names = {}
src = open(hpp).read()
for m in re.finditer(r'"([0-9a-f-]{36})",[^"]*"([0-9a-f-]{36})",[^G]*Generate<(\w+)>', src):
    names[m.group(1)] = m.group(3) + " ST"
    names[m.group(2)] = m.group(3) + " MT"
B = ("base", "v3", "base-lib", "v3-lib")
runs = {}
for f in sorted(glob.glob(os.path.join(d, "r4-*.json"))):
    s = os.path.basename(f)[3:-5]
    b, r = s.rsplit("-", 1)
    runs[(b, int(r))] = json.load(open(f))["results"][0]
rounds = sorted({r for _, r in runs})
rows = []
for uuid in [x["uuid"] for x in runs[("base", rounds[0])]["benchmarkResults"]]:
    m = {b: statistics.median(next(x["result"] for x in runs[(b, r)]["benchmarkResults"] if x["uuid"] == uuid)
                              for r in rounds) for b in B}
    rows.append((names.get(uuid, uuid), m["base-lib"] / m["base"], m["v3-lib"] / m["base-lib"],
                 m["v3-lib"] / m["base"], m["v3"] / m["base"]))
rows.sort(key=lambda x: (x[0].endswith("MT"), x[0]))
print(f"{'benchmark':28} {'lib/base':>9} {'v3/lib':>9} {'total':>9} {'v3/base':>9}")
for n, *v in rows:
    print(f"{n:28} " + " ".join(f"{x:9.4f}" for x in v))
g = lambda xs: math.exp(sum(map(math.log, xs)) / len(xs))
for kind in ("ST", "MT"):
    sel = [r for r in rows if r[0].endswith(kind)]
    print(f"geometric mean {kind} ({len(sel)}): " + " ".join(f"{g([r[i] for r in sel]):9.4f}" for i in range(1, 5)))
for b in B:
    for k in ("singleThreadScore", "multiThreadScore"):
        print(f"{b:9} {k}: " + " ".join(f"{runs[(b, r)][k]:.1f}" for r in rounds))

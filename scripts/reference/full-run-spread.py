#!/usr/bin/env python3
# Per-benchmark spread of one full-run results file (elpida CLI --format=json): median, max-min spread, coefficient of
# variation and every iteration relative to the median. Names come from apps/Application/BenchmarkBaseScores.hpp.
# Usage: full-run-spread.py results.json
import json, re, sys, statistics as st
from pathlib import Path
hdr = (Path(__file__).resolve().parents[2] / 'apps/Application/BenchmarkBaseScores.hpp').read_text()
names = {}
for m in re.finditer(r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*[0-9.eE+-]+,\s*"([0-9a-f-]{36})"', hdr):
    names[m.group(2)] = m.group(1) + ' ST'; names[m.group(3)] = m.group(1) + ' MT'
d = json.load(open(sys.argv[1]))
R = d['results']
rows = {}
for r in R:
    for b in r['benchmarkResults']:
        rows.setdefault(b['uuid'], []).append(b['result'])
def line(n, v):
    med = st.median(v)
    print(f"{n:34s} med {med:14.6g}  spread {100*(max(v)-min(v))/med:6.2f}%  cv {100*st.pstdev(v)/st.mean(v):5.2f}%  " +
          " ".join(f"{x/med:.3f}" for x in v))
for u, v in rows.items(): line(names.get(u, u), v)
for k in ('singleThreadScore','multiThreadScore','totalScore'):
    line(k, [r[k] for r in R])

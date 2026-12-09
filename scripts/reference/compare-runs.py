#!/usr/bin/env python3
# Medians of several full-run results files (elpida CLI --format=json) side by side, and each run's medians over the
# first run's. Names come from apps/Application/BenchmarkBaseScores.hpp; rows sorted by the second run's ratio.
# Usage: compare-runs.py LABEL=results.json LABEL=results.json [...]
import json, re, sys, statistics as st
from pathlib import Path
hdr = (Path(__file__).resolve().parents[2] / 'apps/Application/BenchmarkBaseScores.hpp').read_text()
names = {}
for m in re.finditer(r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*[0-9.eE+-]+,\s*"([0-9a-f-]{36})"', hdr):
    names[m.group(2)] = m.group(1) + ' ST'; names[m.group(3)] = m.group(1) + ' MT'
runs = []
for arg in sys.argv[1:]:
    label, path = arg.split('=', 1)
    rows = {}
    for r in json.load(open(path))['results']:
        for b in r['benchmarkResults']:
            rows.setdefault(names.get(b['uuid'], b['uuid']), []).append(b['result'])
        for k in ('singleThreadScore', 'multiThreadScore', 'totalScore'):
            rows.setdefault(k, []).append(r[k])
    runs.append((label, {k: st.median(v) for k, v in rows.items()}))
base_label, base = runs[0]
keys = [k for k in base if all(k in m for _, m in runs)]
second = runs[1][1] if len(runs) > 1 else base
keys.sort(key=lambda k: (k.endswith('Score'), second[k] / base[k]))
print(f"{'':34s}" + "".join(f"{l:>13s}" for l, _ in runs) + "".join(f"{l + '/' + base_label:>16s}" for l, _ in runs[1:]))
for k in keys:
    print(f"{k:34s}" + "".join(f"{m[k]:13.6g}" for _, m in runs) + "".join(f"{m[k] / base[k]:16.3f}" for _, m in runs[1:]))

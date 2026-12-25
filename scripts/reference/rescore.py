#!/usr/bin/env python3
# Recomputes full-run scores (elpida CLI --format=json) with the base scores of a BenchmarkBaseScores.hpp, as
# ScoreCalculator does: single and multi-thread = 1000 x geometric mean of result / base score over the run's
# results (entries the full run does not run keep a placeholder base score and are skipped), total = sqrt(single x multi). Prints each run's scores and their medians.
# Usage: rescore.py [--header=BenchmarkBaseScores.hpp] results.json [...]
import json, math, re, sys, statistics as st
from pathlib import Path
args = sys.argv[1:]
header = Path(__file__).resolve().parents[2] / 'apps/Application/BenchmarkBaseScores.hpp'
if args and args[0].startswith('--header='):
    header = Path(args.pop(0).split('=', 1)[1])
st_base, mt_base = {}, {}
for m in re.finditer(r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*([0-9.eE+-]+),\s*"([0-9a-f-]{36})",\s*([0-9.eE+-]+)',
                     header.read_text()):
    if float(m.group(3)) > 0: st_base[m.group(2)] = float(m.group(3))
    if float(m.group(5)) > 0: mt_base[m.group(4)] = float(m.group(5))

def score(results, base):
    vals = [math.log(results[u] / b) for u, b in base.items() if u in results]
    return 1000 * math.exp(sum(vals) / len(vals))

rows = []
for path in args:
    for run in json.load(open(path))['results']:
        res = {b['uuid']: b['result'] for b in run['benchmarkResults']}
        s, m = score(res, st_base), score(res, mt_base)
        rows.append((s, m, math.sqrt(s * m), run['singleThreadScore'], run['multiThreadScore'], run['totalScore']))
print(f"{'single':>9s}{'multi':>9s}{'total':>9s}   as run: {'single':>8s}{'multi':>9s}{'total':>9s}")
for r in rows:
    print(f"{r[0]:9.1f}{r[1]:9.1f}{r[2]:9.1f}   {'':8s} {r[3]:8.1f}{r[4]:9.1f}{r[5]:9.1f}")
med = [st.median(c) for c in zip(*rows)]
print(f"median\n{med[0]:9.1f}{med[1]:9.1f}{med[2]:9.1f}   {'':8s} {med[3]:8.1f}{med[4]:9.1f}{med[5]:9.1f}")

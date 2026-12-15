# Lists results below 0.985 of their median (run numbers 1-N over the given files) and the median against the
# base score in apps/Application/BenchmarkBaseScores.hpp. Run from the repository root before --write.
import json, re, statistics, sys
from pathlib import Path
hdr = Path("apps/Application/BenchmarkBaseScores.hpp").read_text()
ent = re.findall(r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*([0-9.eE+-]+),\s*"([0-9a-f-]{36})",\s*([0-9.eE+-]+),\s*Generate<\w+>,\s*(\d+),', hdr)
names = {}
base = {}
for n, st, sb, mt, mb, o in ent:
    names[st] = n + " (ST)"; base[st] = float(sb)
    if int(o) > 0: names[mt] = n + " (MT)"; base[mt] = float(mb)
vals = {}
for p in sys.argv[1:]:
    d, _ = json.JSONDecoder().raw_decode(Path(p).read_text())
    for r in d["results"]:
        for b in r["benchmarkResults"]:
            vals.setdefault(b["uuid"], []).append(b["result"])
for u, v in vals.items():
    m = statistics.median(v)
    lows = [(i + 1, round(x / m, 3)) for i, x in enumerate(v) if x / m < 0.985]
    print(f"{names[u]:42} new/old {m/base[u]:.4f}  lows {lows}")

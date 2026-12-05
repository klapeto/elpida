#!/usr/bin/env python3
"""Per benchmark of a power-log.sh run: start, package power, mean and highest clock, highest package temperature and
the score (result / base score).

    python3 power-summary.py OUT_PREFIX [BenchmarkBaseScores.hpp]
"""
import csv
import json
import re
import statistics
import sys
from pathlib import Path

prefix = sys.argv[1]
header = Path(sys.argv[2] if len(sys.argv) > 2 else
              Path(__file__).resolve().parents[2] / "apps/Application/BenchmarkBaseScores.hpp").read_text()
entry = re.compile(r'"([^"]+)",\s*\{\s*"([0-9a-f-]{36})",\s*([0-9.eE+-]+),\s*"([0-9a-f-]{36})",\s*([0-9.eE+-]+),')
base = {}
for _, st, st_score, mt, mt_score in entry.findall(header):
    base[st], base[mt] = float(st_score), float(mt_score)
data, _ = json.JSONDecoder().raw_decode(Path(prefix + ".json").read_text())
scores = [r["result"] / base[r["uuid"]] for r in data["results"][0]["benchmarkResults"]]

lines = Path(prefix + "-progress.log").read_text().splitlines()
events = []
for line in lines:
    m = re.match(r"(\S+) Currently executing: (.*?)\t", line)
    if m:
        events.append((float(m.group(1)), m.group(2)))
end = float(lines[-1].split()[0])

rows = [tuple(map(float, r)) for r in csv.reader(open(prefix + "-power.csv"))]
samples = []  # (time, watts, mean MHz, max MHz, temperature)
for a, b in zip(rows, rows[1:]):
    joules = (b[1] - a[1]) / 1e6
    if joules >= 0:  # skip the counter wrapping
        samples.append(((a[0] + b[0]) / 2, joules / (b[0] - a[0]), b[2], b[3], b[4]))

start = events[0][0]
idle = [s for s in samples if s[0] < start]
if idle:
    print(f"idle before: {statistics.mean(s[1] for s in idle):.1f} W")
print(f"{'Benchmark':40} {'start':>6} {'W':>6} {'MHz':>6} {'max':>6} {'°C':>4} {'score':>6}")
for i, (t, name) in enumerate(events):
    t_end = events[i + 1][0] if i + 1 < len(events) else end
    sel = [s for s in samples if t + 0.5 <= s[0] <= t_end - 0.25] or [s for s in samples if t <= s[0] <= t_end]
    score = f"{scores[i]:6.3f}" if i < len(scores) else ""
    print(f"{name:40} {t - start:6.0f} {statistics.mean(s[1] for s in sel):6.1f} "
          f"{statistics.mean(s[2] for s in sel):6.0f} {statistics.mean(s[3] for s in sel):6.0f} "
          f"{max(s[4] for s in sel):4.0f} {score}")

#!/usr/bin/env python3
# Per-function cycles share, IPC and branch mispredictions from profile-functions.sh's reports (perf report -n).
# Event count per symbol = samples x the event's period.  python3 per-function.py 10900k/png-fn.txt [...]
import re, sys
PERIOD = {"cpu-cycles": 200003, "instructions": 200003, "branch-instructions": 20011, "branch-misses": 2003}
for path in sys.argv[1:]:
    counts, event = {}, None
    for line in open(path):
        m = re.match(r"# Samples: .* of event 'cpu/([a-z-]+),", line)
        if m: event = m.group(1); continue
        m = re.match(r"\s+[\d.]+%\s+(\d+)\s+\[\.\]\s+(\S+)", line)
        if m and event: counts.setdefault(m.group(2), {})[event] = int(m.group(1)) * PERIOD[event]
    total = {e: sum(c.get(e, 0) for c in counts.values()) for e in PERIOD}
    print(path)
    print(f"  {'function':45s} {'cycles':>7s} {'IPC':>5s} {'br/1000i':>8s} {'miss/1000i':>10s} {'miss rate':>9s}")
    rows = sorted(counts.items(), key=lambda kv: -kv[1].get("cpu-cycles", 0))
    for name, c in rows + [("(all)", total)]:
        cy, ins, br, mi = (c.get(e, 0) for e in PERIOD)
        if cy < 0.005 * total["cpu-cycles"]: continue
        print(f"  {name:45s} {cy / total['cpu-cycles'] * 100:6.1f}% {ins / cy:5.2f} {br / ins * 1000 if ins else 0:8.1f}"
              f" {mi / ins * 1000 if ins else 0:10.2f} {mi / br * 100 if br else 0:8.2f}%")

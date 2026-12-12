#!/usr/bin/env python3
# Summary of a candidates run (run-batch*.sh). Per machine and workload: median result of 3 rounds, spread
# ((max - min) / median), IPC, branch misses per 1000 instructions, the machine's DRAM event as bytes per 1000
# instructions (event x 64; see the input-pool record for what each event counts) and on Intel the share of cycles
# stalled on an L3 miss. Then every workload's result relative to the 10900K (the first machine).
# Usage: summarize.py <out dir name> <10900K dir> <other machine dir>...
import sys, os, statistics as st
DRAM = ("offcore_requests.l3_miss_demand_data_rd", "LLC-load-misses", "bus_access_rd", "l2_pf_miss_l2_l3")
def perf(path):
    v = {}
    if os.path.exists(path):
        for line in open(path):
            p = line.strip().split(",")
            if len(p) > 3 and p[0] and p[0][0].isdigit(): v[p[2]] = float(p[0])
    return v
out = sys.argv[1]; med = {}; order = []
for d in sys.argv[2:]:
    m = os.path.basename(os.path.normpath(d)); od = os.path.join(d, out); res = {}
    for line in open(os.path.join(od, "results.csv")).read().splitlines()[1:]:
        r, w, x = line.split(",")
        if x: res.setdefault(w, []).append((r, float(x)))
    print(f"{m}\n  {'workload':20} {'result':>14} {'spread':>7} {'IPC':>5} {'br-miss/ki':>10} {'DRAM B/ki':>9} {'L3-miss stall':>13}")
    for w, rows in res.items():
        if w not in order: order.append(w)
        xs = [x for _, x in rows]; mv = st.median(xs); med[(m, w)] = mv
        ps = [perf(f"{od}/perf-{r}-{w}.txt") for r, _ in rows]
        def md(f):
            v = [y for y in (f(p) for p in ps) if y is not None]
            return st.median(v) if v else None
        ipc = md(lambda p: p["instructions"] / p["cycles"] if p.get("cycles") else None)
        bm = md(lambda p: p["branch-misses"] / p["instructions"] * 1000 if p.get("instructions") else None)
        ev = next((e for e in DRAM if any(e in p for p in ps)), None)
        db = md(lambda p: p[ev] * 64 / p["instructions"] * 1000 if ev in p and p.get("instructions") else None) if ev else None
        stl = md(lambda p: p["cycle_activity.stalls_l3_miss"] / p["cycles"] * 100 if "cycle_activity.stalls_l3_miss" in p else None)
        f = lambda v, fmt: "-" if v is None else format(v, fmt)
        print(f"  {w:20} {mv:14.6g} {(max(xs) - min(xs)) / mv * 100:6.1f}% {f(ipc, '.2f'):>5} {f(bm, '.2f'):>10} {f(db, '.3f'):>9} {f(stl, '.1f') + ('%' if stl is not None else ''):>13}")
base = os.path.basename(os.path.normpath(sys.argv[2])); others = [os.path.basename(os.path.normpath(d)) for d in sys.argv[3:]]
print(f"\nResult / {base}")
print(f"  {'workload':20} " + " ".join(f"{m:>8}" for m in others))
for w in order:
    print(f"  {w:20} " + " ".join(f"{med[(m, w)] / med[(base, w)]:8.3f}" if (m, w) in med and (base, w) in med else f"{'-':>8}" for m in others))

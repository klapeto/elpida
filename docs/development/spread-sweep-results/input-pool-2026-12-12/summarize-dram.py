#!/usr/bin/env python3
# run-dram.sh results. Per machine and workload: pool 32 / copies 1024 / pool 256 / pool 1024: throughput (bytes/s,
# median of 3 rounds) relative to pool 32, branch misses per 1000 instructions, the machine's DRAM event as bytes from
# DRAM per byte parsed (event x 64 B / (throughput x 3 s); the run's setup, loading the files once, is included but
# small: 8-10 MB against 100s of MB parsed), and on Intel the share of cycles stalled on an L3 miss.
# Usage: summarize-dram.py <machine dir>...
import sys, os, statistics as st
DRAM = ("offcore_requests.l3_miss_demand_data_rd", "LLC-load-misses", "bus_access_rd", "ls_any_fills_from_sys.dram_io_all",
        "l2_pf_miss_l2_l3")	# 1920X: L2 prefetches that missed L3 (its demand DRAM reads are not countable per core)
def perf(path):
    v = {}
    if os.path.exists(path):
        for line in open(path):
            p = line.strip().split(",")
            if len(p) > 3 and p[0] and p[0][0].isdigit(): v[p[2]] = float(p[0])
    return v
MODES = [("pool", 32), ("copies", 1024), ("pool", 256), ("pool", 1024)]
for d in sys.argv[1:]:
    m = os.path.basename(os.path.normpath(d)); od = os.path.join(d, "out-dram")
    res = {}
    for line in open(os.path.join(od, "results.csv")).read().splitlines()[1:]:
        r, w, mode, n, x = line.split(",")
        if x: res.setdefault((w, mode, int(n)), []).append((r, float(x)))
    print(f"{m}\n  {'workload':8} {'input':12} {'MB/s':>8} {'vs pool32':>9} {'br-miss/ki':>10} {'DRAM B/B':>9} {'L3-miss stall':>13}  per-round MB/s")
    for w in ("xml", "json"):
        ref = st.median(x for _, x in res[(w, "pool", 32)])
        for mode, n in MODES:
            rows = res[(w, mode, n)]
            rate = st.median(x for _, x in rows)
            ps = [perf(f"{od}/perf-{r}-{w}-{mode}-{n}.txt") for r, _ in rows]
            def med(f):
                v = [f(p) for p in ps]; v = [x for x in v if x is not None]
                return st.median(v) if v else None
            bm = med(lambda p: p["branch-misses"] / p["instructions"] * 1000 if "branch-misses" in p else None)
            ev = next((e for e in DRAM if any(e in p for p in ps)), None)
            db = med(lambda p: p[ev] * 64 / (rate * 3) if ev in p else None) if ev else None
            stl = med(lambda p: p["cycle_activity.stalls_l3_miss"] / p["cycles"] if "cycle_activity.stalls_l3_miss" in p else None)
            f = lambda x, s: (s % x) if x is not None else "-"
            print(f"  {w:8} {mode + ' ' + str(n):12} {rate / 1e6:8.1f} {rate / ref:9.3f} {f(bm, '%10.2f'):>10} {f(db, '%9.3f'):>9} {f(stl, '%12.1f%%') if stl is None else f(stl * 100, '%12.1f%%'):>13}  {' '.join(f'{x / 1e6:.1f}' for _, x in rows)}")

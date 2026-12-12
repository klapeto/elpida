#!/usr/bin/env python3
# run-real.sh results. Per machine and workload: today's input against real content: throughput (bytes/s, median of
# 3 rounds; zlib decompression in plaintext bytes: today's 16 KB from 4899 compressed bytes, the real archive's
# plaintext is counted by the test build), branch misses per 1000 instructions, DRAM bytes per byte processed
# (the machine's DRAM event x 64 / (throughput x 3 s); see README for what each event counts) and on Intel the
# share of cycles stalled on an L3 miss. Then machine / 10900K per workload and the single-thread score relative
# to the 10900K against today (geometric mean of 18, these four change).
# Usage: summarize-real.py <10900K dir> <other machine dir>...
import sys, os, math, statistics as st
DRAM = ("offcore_requests.l3_miss_demand_data_rd", "LLC-load-misses", "bus_access_rd", "l2_pf_miss_l2_l3")
W = ("xml", "json", "regex", "zlibdec")
def perf(path):
    v = {}
    if os.path.exists(path):
        for line in open(path):
            p = line.strip().split(",")
            if len(p) > 3 and p[0] and p[0][0].isdigit(): v[p[2]] = float(p[0])
    return v
rates = {}
for d in sys.argv[1:]:
    m = os.path.basename(os.path.normpath(d)); od = os.path.join(d, "out-real")
    res = {}
    for line in open(os.path.join(od, "results.csv")).read().splitlines()[1:]:
        r, w, mode, x = line.split(",")
        if not x: continue
        x = float(x) * (16384 / 4899 if (w, mode) == ("zlibdec", "today") else 1)
        res.setdefault((w, mode), []).append((r, x))
    print(f"{m}\n  {'workload':8} {'input':6} {'MB/s':>8} {'real/today':>10} {'br-miss/ki':>10} {'DRAM B/B':>9} {'L3-miss stall':>13}  per-round MB/s")
    for w in W:
        for mode in ("today", "real"):
            rows = res[(w, mode)]; rate = st.median(x for _, x in rows); rates[(m, w, mode)] = rate
            ps = [perf(f"{od}/perf-{r}-{w}-{mode}.txt") for r, _ in rows]
            def med(f):
                v = [x for x in map(f, ps) if x is not None]
                return st.median(v) if v else None
            bm = med(lambda p: p["branch-misses"] / p["instructions"] * 1000)
            ev = next((e for e in DRAM if any(e in p for p in ps)), None)
            db = med(lambda p: p[ev] * 64 / (rate * 3) if ev in p else None) if ev else None
            stl = med(lambda p: p["cycle_activity.stalls_l3_miss"] / p["cycles"] * 100 if "cycle_activity.stalls_l3_miss" in p else None)
            rel = f"{rate / rates[(m, w, 'today')]:10.3f}" if mode == "real" else f"{'':10}"
            print(f"  {w:8} {mode:6} {rate / 1e6:8.1f} {rel} {bm:10.2f} {db if db is None else round(db, 3)!s:>9} {'-' if stl is None else f'{stl:.1f}%':>13}  {' '.join(f'{x / 1e6:.1f}' for _, x in rows)}")
base = os.path.basename(os.path.normpath(sys.argv[1]))
print(f"\nMachine / {base}, today -> real, and the single-thread score relative to {base} against today")
for a in sys.argv[2:]:
    m = os.path.basename(os.path.normpath(a)); parts = []; tot = 0
    for w in W:
        t = rates[(m, w, "today")] / rates[(base, w, "today")]; r = rates[(m, w, "real")] / rates[(base, w, "real")]
        tot += math.log(r / t); parts.append(f"{w} {t:.3f} -> {r:.3f}")
    print(f"  {m:8} " + "; ".join(parts) + f"; score x{math.exp(tot / 18):.4f}")

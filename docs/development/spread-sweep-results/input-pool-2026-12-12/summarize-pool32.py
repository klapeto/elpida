#!/usr/bin/env python3
# run-pool32.sh results. Per machine and workload: today's input repeated, pools of 8 / 16 / 32 documents and the
# 512 KB input: throughput (bytes/s, median of 3 rounds) relative to the 512 KB input (nothing learned), branch misses
# and L2 misses per 1000 instructions. Then machine / 10900K per option and the single-thread score relative to the
# 10900K against today (geometric mean of 18; XML and JSON only, zlib decompression as today).
# Usage: summarize-pool32.py <10900K dir> <other machine dir>...
import sys, os, math, statistics as st
L2 = ("mem_load_retired.l2_miss", "l2_rqsts.ld_miss", "l2d_cache_refill", "l2_cache_misses_from_dc_misses", "l2_cache_req_stat.ls_rd_blk_c")
def perf(path):
    v = {}
    if os.path.exists(path):
        for line in open(path):
            p = line.strip().split(",")
            if len(p) > 3 and p[0] and p[0][0].isdigit(): v[p[2]] = float(p[0])
    return v
MODES = [("same", 1), ("pool", 8), ("pool", 16), ("pool", 32), ("big", 512)]
rates = {}
for d in sys.argv[1:]:
    m = os.path.basename(os.path.normpath(d)); od = os.path.join(d, "out-pool32")
    res = {}
    for line in open(os.path.join(od, "results.csv")).read().splitlines()[1:]:
        r, w, mode, n, x = line.split(",")
        if x: res.setdefault((w, mode, int(n)), []).append((r, float(x)))
    print(f"{m}\n  {'workload':8} {'input':9} {'MB/s':>8} {'vs 512KB':>8} {'br-miss/ki':>10} {'L2/ki':>7}  per-round MB/s")
    for w in ("xml", "json"):
        ref = st.median(x for _, x in res[(w, "big", 512)])
        for mode, n in MODES:
            rows = res[(w, mode, n)]
            rate = st.median(x for _, x in rows); rates[(m, w, mode, n)] = rate
            ps = [perf(f"{od}/perf-{r}-{w}-{mode}-{n}.txt") for r, _ in rows]
            def ki(ev):
                v = [p[ev] / p["instructions"] * 1000 for p in ps if ev in p and "instructions" in p]
                return st.median(v) if v else float("nan")
            l2 = next((e for e in L2 if any(e in p for p in ps)), None)
            label = "same" if mode == "same" else (f"pool {n}" if mode == "pool" else "big 512KB")
            print(f"  {w:8} {label:9} {rate / 1e6:8.1f} {rate / ref:8.3f} {ki('branch-misses'):10.2f} {ki(l2) if l2 else float('nan'):7.2f}  {' '.join(f'{x / 1e6:.1f}' for _, x in rows)}")
base = os.path.basename(os.path.normpath(sys.argv[1]))
print(f"\nMachine / {base} (xml, json) and the single-thread score relative to {base}, against today")
for a in sys.argv[2:]:
    m = os.path.basename(os.path.normpath(a)); print(m)
    today = {w: rates[(m, w, "same", 1)] / rates[(base, w, "same", 1)] for w in ("xml", "json")}
    for mode, n in MODES:
        r = {w: rates[(m, w, mode, n)] / rates[(base, w, mode, n)] for w in ("xml", "json")}
        score = math.exp(sum(math.log(r[w] / today[w]) for w in r) / 18)
        label = "today" if mode == "same" else (f"pool {n}" if mode == "pool" else "big 512KB")
        print(f"  {label:10} xml {r['xml']:.3f}  json {r['json']:.3f}   score x{score:.4f}")

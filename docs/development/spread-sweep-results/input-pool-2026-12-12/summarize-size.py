#!/usr/bin/env python3
# run-size.sh results. Per machine, workload and size: the result (bytes/s; median of 3 rounds), relative to the 8 KB
# input, and per 1000 instructions: branch misses, L1D load misses, L2 data misses (the machine's event), LLC load
# misses (medians; whole process, setup included).
# Usage: summarize-size.py <machine dir>... (each with out-size/; out-size-perf/ instead when present: the 1065G7
# re-run with perf, the first run there had none)
import sys, os, statistics as st
def perf(path):
    v = {}
    if not os.path.exists(path): return v
    for line in open(path):
        p = line.strip().split(",")
        if len(p) > 3 and p[0] and p[0][0].isdigit(): v[p[2]] = float(p[0])
    return v
COMPRESSED = {8: 2635, 16: 4899, 32: 9340, 64: 17854, 128: 34792, 256: 68444, 512: 135801}	# level 9
L2 = ("mem_load_retired.l2_miss", "l2_rqsts.ld_miss", "l2d_cache_refill", "l2_cache_misses_from_dc_misses", "l2_cache_req_stat.ls_rd_blk_c")
for d in sys.argv[1:]:
    od = os.path.join(d, "out-size-perf") if os.path.exists(os.path.join(d, "out-size-perf")) else os.path.join(d, "out-size")
    m = os.path.basename(os.path.normpath(d))
    res = {}
    for line in open(os.path.join(od, "results.csv")).read().splitlines()[1:]:
        r, w, kb, b, x = line.split(",")
        if not x: continue
        x = float(x)
        if w == 'zlibdec': x *= int(kb) * 1024 / COMPRESSED[int(kb)]
        res.setdefault((w, int(kb)), []).append((r, x, int(b)))
    print(f"{m}\n  {'workload':8} {'KB':>4} {'bytes':>7} {'MB/s':>8} {'vs 8 KB':>7} {'br-miss/ki':>10} {'L1D/ki':>7} {'L2/ki':>7} {'LLC/ki':>7}  per-round MB/s")
    for w in ("zlibdec", "xml", "json"):
        base = None
        for kb in (8, 16, 32, 64, 128, 256, 512):
            rows = res.get((w, kb))
            if not rows: continue
            rate = st.median(x for _, x, _ in rows); base = base or rate
            ps = [perf(f"{od}/perf-{r}-{w}-{kb}.txt") for r, _, _ in rows]
            def ki(ev):
                vals = [p[ev] / p["instructions"] * 1000 for p in ps if ev in p and "instructions" in p]
                return f"{st.median(vals):7.2f}" if vals else f"{'-':>7}"
            l2 = next((e for e in L2 if any(e in p for p in ps)), None)
            print(f"  {w:8} {kb:4} {rows[0][2]:7} {rate/1e6:8.1f} {rate/base:7.3f} {ki('branch-misses'):>10} {ki('L1-dcache-load-misses')} {ki(l2) if l2 else '      -'} {ki('LLC-load-misses')}  {' '.join(f'{x/1e6:.1f}' for _, x, _ in rows)}")

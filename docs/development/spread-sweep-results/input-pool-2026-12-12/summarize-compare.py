#!/usr/bin/env python3
# run-compare.sh results. Per machine and workload: each way of feeding the input (same / pool / big <KB>): throughput
# (bytes/s, median of 3 rounds; zlib decompression in plaintext bytes), relative to big 512 KB (where no machine
# learns the input any more), branch misses and L2 misses per 1000 instructions. Then, per option, every machine
# relative to the 10900K and the effect on its single-thread score relative to the 10900K (geometric mean of 18,
# only these three benchmarks change) against today's inputs.
# Usage: summarize-compare.py <10900K dir> <other machine dir>...
import sys, os, math, statistics as st
COMPRESSED = {16: 4899, 128: 34792, 256: 68444, 512: 135801}	# lorem-compressed-sizes.cpp
L2 = ("mem_load_retired.l2_miss", "l2_rqsts.ld_miss", "l2d_cache_refill", "l2_cache_misses_from_dc_misses", "l2_cache_req_stat.ls_rd_blk_c")
def perf(path):
    v = {}
    if os.path.exists(path):
        for line in open(path):
            p = line.strip().split(",")
            if len(p) > 3 and p[0] and p[0][0].isdigit(): v[p[2]] = float(p[0])
    return v
MODES = {"xml": [("same", 8), ("pool", 8), ("big", 64), ("big", 128), ("big", 256), ("big", 512)],
         "json": [("same", 8), ("pool", 8), ("big", 64), ("big", 128), ("big", 256), ("big", 512)],
         "zlibdec": [("same", 16), ("pool", 16), ("big", 128), ("big", 256), ("big", 512)]}
rates = {}
for d in sys.argv[1:]:
    m = os.path.basename(os.path.normpath(d)); od = os.path.join(d, "out-compare")
    res = {}
    for line in open(os.path.join(od, "results.csv")).read().splitlines()[1:]:
        r, w, mode, kb, x = line.split(",")
        if not x: continue
        x = float(x)
        if w == "zlibdec" and mode != "pool": x *= int(kb) * 1024 / COMPRESSED[int(kb)]
        res.setdefault((w, mode, int(kb)), []).append((r, x))
    print(f"{m}\n  {'workload':8} {'input':9} {'MB/s':>8} {'vs 512KB':>8} {'br-miss/ki':>10} {'L2/ki':>7}  per-round MB/s")
    for w, modes in MODES.items():
        ref = st.median(x for _, x in res[(w, "big", 512)])
        for mode, kb in modes:
            rows = res[(w, mode, kb)]
            rate = st.median(x for _, x in rows); rates[(m, w, mode, kb)] = rate
            ps = [perf(f"{od}/perf-{r}-{w}-{mode}-{kb}.txt") for r, _ in rows]
            def ki(ev):
                v = [p[ev] / p["instructions"] * 1000 for p in ps if ev in p and "instructions" in p]
                return st.median(v) if v else float("nan")
            l2 = next((e for e in L2 if any(e in p for p in ps)), None)
            print(f"  {w:8} {mode + ' ' + str(kb):9} {rate / 1e6:8.1f} {rate / ref:8.3f} {ki('branch-misses'):10.2f} {ki(l2) if l2 else float('nan'):7.2f}  {' '.join(f'{x / 1e6:.1f}' for _, x in rows)}")
base = os.path.basename(os.path.normpath(sys.argv[1]))
OPTIONS = {"today": {"xml": ("same", 8), "json": ("same", 8), "zlibdec": ("same", 16)},
           "pool of 8": {"xml": ("pool", 8), "json": ("pool", 8), "zlibdec": ("pool", 16)},
           "big 64/64/128": {"xml": ("big", 64), "json": ("big", 64), "zlibdec": ("big", 128)},
           "big 64/64/256": {"xml": ("big", 64), "json": ("big", 64), "zlibdec": ("big", 256)},
           "big 128/128/256": {"xml": ("big", 128), "json": ("big", 128), "zlibdec": ("big", 256)},
           "big 512 (reference)": {"xml": ("big", 512), "json": ("big", 512), "zlibdec": ("big", 512)}}
print(f"\nMachine / {base} per option (xml, json, zlibdec) and the single-thread score relative to {base}, against today")
for a in sys.argv[2:]:
    m = os.path.basename(os.path.normpath(a))
    print(m)
    today = {w: rates[(m, w) + OPTIONS["today"][w]] / rates[(base, w) + OPTIONS["today"][w]] for w in MODES}
    for name, opt in OPTIONS.items():
        r = {w: rates[(m, w) + opt[w]] / rates[(base, w) + opt[w]] for w in MODES}
        score = math.exp(sum(math.log(r[w] / today[w]) for w in MODES) / 18)
        print(f"  {name:20} xml {r['xml']:.3f}  json {r['json']:.3f}  zlibdec {r['zlibdec']:.3f}   score x{score:.4f}")

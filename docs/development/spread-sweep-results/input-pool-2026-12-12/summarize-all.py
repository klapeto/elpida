#!/usr/bin/env python3
# run-all.sh results. Per machine and workload: the same input repeated (each of the 8 inputs alone) against the 8
# cycled. Every input of a workload is the same amount of work per iteration (same size, tile pixels, block size,
# one file, one matrix/system), so "same" is the plain harmonic mean of the 8 single-input results: the rate if each
# input were processed once at its own repeated rate. Medians over the rounds. Branch misses per 1000 instructions
# and IPC from the perf files (whole process, setup included).
# Compilation from out-cpp/ (30 s runs, second variant set) when present: out-all/ has the first set (see README).
# Usage: summarize-all.py <machine dir>... (each with out-all/, optionally out-cpp/)
import sys, os, glob, statistics
W = "aesenc aesdec rsaenc rsadec b64enc b64dec zlibdec fft matmul matinv nbody cpp rt svg pzlib".split()
def perf(path):
    v = {}
    for line in open(path):
        p = line.strip().split(",")
        if len(p) > 3 and p[0] and p[0][0].isdigit():
            v[p[2]] = float(p[0])
    return v
print(f"{'machine':8} {'workload':8} {'same':>12} {'pool':>12} {'pool/same':>9} {'single min/max':>14} {'miss/ki same':>12} {'miss/ki pool':>12} {'IPC same':>8} {'IPC pool':>8}  pool/same per round")
for d in sys.argv[1:]:
    data, dirs = {}, {}
    for sub in ("out-all", "out-cpp"):
        od = os.path.join(d, sub)
        if not os.path.exists(os.path.join(od, "results.csv")):
            continue
        for line in open(os.path.join(od, "results.csv")).read().splitlines()[1:]:
            p = line.split(",")
            if (sub == "out-cpp") != (p[1] == "cpp") and os.path.exists(os.path.join(d, "out-cpp", "done")):
                continue
            if p[-1]:
                data.setdefault((p[1], p[0], p[2]), []).append((",".join(p[3:-1]), float(p[-1])))
                dirs[p[1]] = od
    for w in W:
        od = dirs.get(w)
        rounds = sorted({r for (ww, r, m) in data if ww == w and (ww, r, "pool") in data and len(data.get((ww, r, "single"), [])) == 8})
        if not rounds:
            continue
        ratios, same_l, pool_l, ms, mp, ips, ipp, spread = [], [], [], [], [], [], [], []
        for r in rounds:
            singles = data[(w, r, "single")]
            same = len(singles) / sum(1 / x for _, x in singles)
            pool = data[(w, r, "pool")][0][1]
            same_l.append(same); pool_l.append(pool); ratios.append(pool / same)
            spread.append(min(x for _, x in singles) / max(x for _, x in singles))
            ps = [perf(f"{od}/perf-{r}-{w}-single-{f}.txt") for f, _ in singles]
            pp = perf(f"{od}/perf-{r}-{w}-pool-0_1_2_3_4_5_6_7.txt")
            si = sum(p["instructions"] for p in ps)
            ms.append(sum(p["branch-misses"] for p in ps) / si * 1000); mp.append(pp["branch-misses"] / pp["instructions"] * 1000)
            ips.append(si / sum(p["cycles"] for p in ps)); ipp.append(pp["instructions"] / pp["cycles"])
        m = statistics.median
        print(f"{os.path.basename(os.path.normpath(d)):8} {w:8} {m(same_l):12.6g} {m(pool_l):12.6g} {m(ratios):9.3f} {m(spread):14.3f} {m(ms):12.2f} {m(mp):12.2f} {m(ips):8.2f} {m(ipp):8.2f}  {' '.join(f'{x:.3f}' for x in ratios)}")

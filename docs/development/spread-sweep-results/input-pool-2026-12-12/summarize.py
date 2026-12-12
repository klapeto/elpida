#!/usr/bin/env python3
# Per machine and workload: the same input repeated (each of the 8 inputs alone) against the pool of 8 cycled.
# "Same": total bytes over total time if each input is processed once at its own repeated rate (size-weighted
# harmonic mean of the 8 single-input results); "pool": the pool run's result. Medians over the rounds.
# Branch misses per 1000 instructions and IPC from the perf files (whole process, setup included).
# Usage: summarize.py <machine dir>... (each with out/ and/or out-xml/)
import sys, os, glob, statistics
def rows(d):
    for f in glob.glob(os.path.join(d, "out*/results.csv")):
        for line in open(f).read().splitlines()[1:]:
            p = line.split(",")
            yield p[0], p[1], p[2], ",".join(p[3:-1]), p[-1], os.path.dirname(f)
def perf(path):
    v = {}
    for line in open(path):
        p = line.strip().split(",")
        if len(p) > 3 and p[0] and p[0][0].isdigit():
            v[p[2]] = float(p[0])
    return v
inputs = os.path.join(os.path.dirname(os.path.abspath(__file__)), "inputs")
ext = {"xml": "xml", "json": "json", "regex": "txt", "zlib": "txt"}
print(f"{'machine':8} {'workload':6} {'same':>12} {'pool':>12} {'pool/same':>9} {'miss/ki same':>12} {'miss/ki pool':>12} {'IPC same':>8} {'IPC pool':>8}  pool/same per round")
for d in sys.argv[1:]:
    data = {}
    for rnd, w, mode, files, res, od in rows(d):
        if not res or w == "xml" and not od.endswith("out-xml"):
            continue
        data.setdefault((w, rnd, mode), []).append((files, float(res), od))
    for w in ("xml", "json", "regex", "zlib"):
        rounds = sorted({r for (ww, r, m) in data if ww == w})
        if not rounds:
            continue
        ratios, same_l, pool_l, ms, mp, ips, ipp = [], [], [], [], [], [], []
        for r in rounds:
            sizes = {f: os.path.getsize(f"{inputs}/{w}/{f}.{ext[w]}") for f in map(str, range(8))}
            singles = data[(w, r, "single")]
            same = sum(sizes[f] for f, _, _ in singles) / sum(sizes[f] / x for f, x, _ in singles)
            pool = data[(w, r, "pool")][0][1]
            same_l.append(same); pool_l.append(pool); ratios.append(pool / same)
            ps = [perf(f"{od}/perf-{r}-{w}-single-{f}.txt") for f, _, od in singles]
            pp = perf(f"{data[(w, r, 'pool')][0][2]}/perf-{r}-{w}-pool-0_1_2_3_4_5_6_7.txt")
            si = sum(p["instructions"] for p in ps)
            ms.append(sum(p["branch-misses"] for p in ps) / si * 1000); mp.append(pp["branch-misses"] / pp["instructions"] * 1000)
            ips.append(si / sum(p["cycles"] for p in ps)); ipp.append(pp["instructions"] / pp["cycles"])
        m = statistics.median
        print(f"{os.path.basename(os.path.normpath(d)):8} {w:6} {m(same_l):12.0f} {m(pool_l):12.0f} {m(ratios):9.3f} {m(ms):12.2f} {m(mp):12.2f} {m(ips):8.2f} {m(ipp):8.2f}  {' '.join(f'{x:.3f}' for x in ratios)}")

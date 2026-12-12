#!/usr/bin/env python3
# run-mem.sh results. Per machine, workload and size (256 KB - 32 MB): throughput (bytes/s, median of 3 rounds; zlib
# decompression in plaintext bytes) relative to the same workload at 64 KB from the size sweep (out-size/ or
# out-size-perf/; in cache everywhere), and the counters of the benchmark loop alone: the medians of the 5 s runs
# (out-mem/) minus the medians of the 1 s runs (out-mem-short/), which removes the setup (input generation,
# compression, file reading) and leaves 4 s of loop.
#   Intel 10900K / 1065G7: DRAM stall share = cycle_activity.stalls_l3_miss / cycles, memory stall share =
#     cycle_activity.stalls_mem_any / cycles, L3 demand-read misses per 1000 instructions
#   i3 330M: LLC load misses per 1000 instructions, backend-stalled cycles share
#   Pi 4: L2 refills and bus reads per 1000 instructions (no L3: a bus read is DRAM)
#   1920X: L2 data misses and L2 prefetches that missed L3 per 1000 instructions
# Usage: summarize-mem.py <machine dir>...
import sys, os, statistics as st
COMPRESSED = {8: 2635, 16: 4899, 32: 9340, 64: 17854, 128: 34792, 256: 68444, 512: 135801, 1024: 270314,
              2048: 539692, 4096: 1078716, 8192: 2155796, 16384: 4311739, 32768: 8621675}	# lorem-compressed-sizes.cpp
def perf(path):
    v = {}
    if os.path.exists(path):
        for line in open(path):
            p = line.strip().split(",")
            if len(p) > 3 and p[0] and p[0][0].isdigit(): v[p[2]] = float(p[0])
    return v
def results(path):
    res = {}
    if os.path.exists(path):
        for line in open(path).read().splitlines()[1:]:
            r, w, kb, b, x = line.split(",")
            if not x: continue
            x = float(x) * (int(kb) * 1024 / COMPRESSED[int(kb)] if w == 'zlibdec' else 1)
            res.setdefault((w, int(kb)), []).append((r, x))
    return res
COLS = [  # (label, numerator, denominator: 'cycles' share or 'ki' per 1000 instructions)
    ("DRAM stall", "cycle_activity.stalls_l3_miss", "cycles"), ("mem stall", "cycle_activity.stalls_mem_any", "cycles"),
    ("L3 miss/ki", "offcore_requests.l3_miss_demand_data_rd", "ki"), ("LLC miss/ki", "LLC-load-misses", "ki"),
    ("BE stall", "stalled-cycles-backend", "cycles"), ("L2 refill/ki", "l2d_cache_refill", "ki"),
    ("bus rd/ki", "bus_access_rd", "ki"), ("L2 miss/ki", "l2_cache_misses_from_dc_misses", "ki"),
    ("L2 miss/ki", "mem_load_retired.l2_miss", "ki"), ("L2 miss/ki", "l2_rqsts.ld_miss", "ki"),
    ("pf L3 miss/ki", "l2_pf_miss_l2_l3", "ki")]
for d in sys.argv[1:]:
    m = os.path.basename(os.path.normpath(d))
    long_, short = results(f"{d}/out-mem/results.csv"), results(f"{d}/out-mem-short/results.csv")
    small = results(f"{d}/out-size-perf/results.csv") or results(f"{d}/out-size/results.csv")
    evs = set()
    for (w, kb), rows in long_.items():
        evs |= set(perf(f"{d}/out-mem/perf-{rows[0][0]}-{w}-{kb}.txt"))
    cols = [c for c in COLS if c[1] in evs]
    print(f"{m}\n  {'workload':8} {'KB':>6} {'MB/s':>8} {'vs 64KB':>7} {'IPC':>5} " + " ".join(f"{c[0]:>13}" for c in cols))
    for w in ("zlibdec", "xml", "json"):
        base = st.median(x for _, x in small[(w, 64)]) if (w, 64) in small else None
        for kb in (256, 512, 1024, 2048, 4096, 8192, 16384, 32768):
            if (w, kb) not in long_: continue
            rate = st.median(x for _, x in long_[(w, kb)])
            L = [perf(f"{d}/out-mem/perf-{r}-{w}-{kb}.txt") for r, _ in long_[(w, kb)]]
            S = [perf(f"{d}/out-mem-short/perf-{r}-{w}-{kb}.txt") for r, _ in short.get((w, kb), [])]
            def delta(ev):
                a = [p[ev] for p in L if ev in p]; b = [p[ev] for p in S if ev in p]
                return st.median(a) - st.median(b) if a and b else None
            cyc, ins = delta("cycles"), delta("instructions")
            out = []
            for _, ev, den in cols:
                v = delta(ev)
                if v is None or not cyc or not ins: out.append(f"{'-':>13}")
                else: out.append(f"{v / cyc:13.1%}" if den == "cycles" else f"{v / ins * 1000:13.2f}")
            ipc = f"{ins / cyc:5.2f}" if cyc and ins else f"{'-':>5}"
            rel = f"{rate / base:7.3f}" if base else f"{'-':>7}"
            print(f"  {w:8} {kb:6} {rate / 1e6:8.1f} {rel} {ipc} " + " ".join(out))

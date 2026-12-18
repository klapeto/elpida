#!/usr/bin/env python3
# Memory check of image classification: per-pixel speed at 160 and 112 relative to 224 on each core (same weights,
# activations and compute scale with the area), and the 10900K's counters per inference. Run from this directory.
import csv, statistics
px = {9: 224 * 224, 10: 160 * 160, 11: 112 * 112}
print("== Per-pixel speed relative to 224x224 (medians of 3 runs)")
print(f"  {'core':10} {'224 inf/s':>10} {'160/224':>9} {'112/224':>9}")
rel = {}
for core in ("10900k", "13600k-p", "13600k-e", "prescott"):
    r = {}
    for row in csv.DictReader(open(f"{core}/results.csv")):
        r.setdefault(int(row["index"]), []).append(float(row["result"]))
    m = {i: statistics.median(v) * px[i] for i, v in r.items()}
    rel[core] = (m[10] / m[9], m[11] / m[9])
    print(f"  {core:10} {statistics.median(r[9]):10.3f} {rel[core][0]:9.3f} {rel[core][1]:9.3f}")
print("  Prescott against the 10900K: 160 %.3f, 112 %.3f" % (rel["prescott"][0] / rel["10900k"][0],
                                                          rel["prescott"][1] / rel["10900k"][1]))
print()
print("== 10900K counters (medians of 3 runs, whole process)")
for i, size in ((9, 224), (10, 160), (11, 112)):
    vals = {}
    for rnd in (1, 2, 3):
        for line in open(f"10900k/perf-{rnd}-{i}.txt"):
            f = line.strip().split(",")
            if len(f) > 2 and f[0].replace(".", "").isdigit():
                vals.setdefault(f[2], []).append(float(f[0]))
    v = {k: statistics.median(x) for k, x in vals.items()}
    c = v["cycles"]
    print(f"  {size}: IPC {v['instructions'] / c:.2f}, stalls on L3 miss {v['cycle_activity.stalls_l3_miss'] / c * 100:.2f}%"
          f", on L2 miss {v['cycle_activity.stalls_l2_miss'] / c * 100:.2f}%, L3 demand misses per 1000 instr."
          f" {v['offcore_requests.l3_miss_demand_data_rd'] / v['instructions'] * 1000:.4f},"
          f" L2 misses per 1000 instr. {v['l2_rqsts.miss'] / v['instructions'] * 1000:.2f}")

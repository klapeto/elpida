#!/usr/bin/env python3
# Runtime-kernel image classification (indices 12-14: 224, 160, 112), next to onnx2c's (ml-memory, indices 9-11):
# speed per core, per-pixel speed at 160 and 112 relative to 224, and the 10900K's counters. Run from this directory.
import csv, statistics
px = {224: 224 * 224, 160: 160 * 160, 112: 112 * 112}


def medians(path, idx):
    r = {}
    for row in csv.DictReader(open(path)):
        r.setdefault(int(row["index"]), []).append(float(row["result"]))
    return {size: statistics.median(r[i]) for i, size in zip(idx, (224, 160, 112))}


cores = {"10900k": "10900k", "13600k-p": "13600k-p", "13600k-e": "13600k-e", "13600k-p-i386": None,
         "prescott": "prescott"}
print("== Inferences per second at 224 (medians of 5 runs; onnx2c: medians of 3 runs of ml-memory)")
print(f"  {'core':14} {'runtime':>8} {'onnx2c':>8} {'speed-up':>9} {'rt 160/224':>11} {'rt 112/224':>11}")
rel = {}
for core, old in cores.items():
    m = medians(f"{core}/results.csv", (12, 13, 14))
    rel[core] = tuple(m[s] * px[s] / (m[224] * px[224]) for s in (160, 112))
    o = medians(f"../ml-memory/{old}/results.csv", (9, 10, 11))[224] if old else None
    print(f"  {core:14} {m[224]:8.3f} " + (f"{o:8.3f} {m[224] / o:9.2f}" if o else f"{'':8} {'':9}")
          + f" {rel[core][0]:11.3f} {rel[core][1]:11.3f}")
print("  Prescott against the 10900K, per-pixel speed: 160 %.3f, 112 %.3f" % (
    rel["prescott"][0] / rel["10900k"][0], rel["prescott"][1] / rel["10900k"][1]))
print()
print("== 10900K counters, runtime kernels (medians of 5 runs, whole process)")
for i, size in ((12, 224), (13, 160), (14, 112)):
    vals = {}
    for rnd in range(1, 6):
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

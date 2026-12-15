#!/usr/bin/env python3
# Summaries of the hybrid tests (run from this directory): the multi-thread block pinned against unpinned
# (mt/results.csv), where the OS placed the unpinned single-thread benchmarks (st/placement.csv; P-cores are CPUs
# 0-11, E-cores 12-19) and the full runs' scores (full/full-*.json).
import csv, glob, json, statistics as st
from collections import defaultdict

def spread(v): return (max(v) - min(v)) / statistics_median(v) * 100
def statistics_median(v): return st.median(v)

print("== Multi-thread block: pinned against unpinned (6 rounds each)")
mt = defaultdict(list)
for r in csv.DictReader(open("mt/results.csv")):
    mt[(r["benchmark"], r["variant"])].append(float(r["result"]))
print(f"{'benchmark':<12}{'pinned median':>16}{'spread%':>9}{'unpinned median':>18}{'spread%':>9}{'unpinned/pinned':>17}")
for b in ["compilation", "raytracing", "svg", "pzlib"]:
    p, u = mt[(b, "pinned")], mt[(b, "unpinned")]
    print(f"{b:<12}{st.median(p):>16.6g}{spread(p):>9.2f}{st.median(u):>18.6g}{spread(u):>9.2f}"
          f"{st.median(u) / st.median(p):>17.4f}")

print("\n== Placement of the OS-scheduled single-thread benchmarks (busy samples: pcpu >= 50)")
# Each sample: one thread of a benchmark process. Only busy threads (the benchmark's working thread).
cnt = defaultdict(int)
per_pid = defaultdict(lambda: defaultdict(int))
for r in csv.DictReader(open("st/placement.csv")):
    if float(r["pcpu"]) < 50: continue
    core = "P" if int(r["psr"]) < 12 else "E"
    cnt[(r["mode"], core)] += 1
    if r["mode"] == "scheduled": per_pid[r["pid"]][core] += 1
for mode in ["scheduled", "pinned"]:
    p, e = cnt[(mode, "P")], cnt[(mode, "E")]
    print(f"{mode:<10} samples on P-cores {p}, on E-cores {e} ({e / max(p + e, 1) * 100:.2f}% on E)")
withE = sum(1 for c in per_pid.values() if c["E"])
print(f"scheduled processes: {len(per_pid)}, with any busy sample on an E-core: {withE}")
for pid, c in per_pid.items():
    if c["E"]: print(f"  pid {pid}: P {c['P']} E {c['E']}")

print("\n== Full runs (elpida-cli, default settings)")
for f in sorted(glob.glob("full/full-*.json")):
    r = json.load(open(f))["results"][0]
    print(f"{f}: single-thread {r['singleThreadScore']:.1f}, multi-thread {r['multiThreadScore']:.1f}, "
          f"total {r['totalScore']:.1f}")
runs = [json.load(open(f))["results"][0]["benchmarkResults"] for f in sorted(glob.glob("full/full-*.json"))]
print("per-result spread over the runs (max-min over median, %), above 1%:")
for i in range(len(runs[0])):
    v = [run[i]["result"] for run in runs]
    if spread(v) > 1: print(f"  result {i} ({runs[0][i]['uuid']}): {spread(v):.2f}%")

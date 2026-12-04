#!/usr/bin/env python3
# Finds misprediction episodes in the output of intervals.sh and compares every counter in episode and normal intervals.
# An interval is an episode when its mispredicts per 1000 instructions exceed THRESHOLD x the median of all intervals
# (default 1.4), normal when below 1.1x. Intervals with fewer than 1e8 instructions (start and end of a run) are skipped.
#
#   python3 episodes.py OUT [--threshold 1.4] [--cpu 2]
#
# --cpu: with PERCPU output, the CPU the benchmark ran on; the other CPUs' counters are shown as "CPUn:event".
import argparse, collections, glob, os, re, statistics as st

ap = argparse.ArgumentParser()
ap.add_argument("out"); ap.add_argument("--threshold", type=float, default=1.4); ap.add_argument("--cpu", default="2")
ap.add_argument("--mispredicts", default="br_misp_retired.all_branches")
a = ap.parse_args()

def runs():
    for f in sorted(glob.glob(os.path.join(a.out, "fe-*.txt")), key=lambda x: int(re.findall(r"(\d+)", x)[-1])):
        r = int(re.findall(r"(\d+)", f)[-1])
        res = open(os.path.join(a.out, f"res-{r}.txt")).read().strip()
        t = collections.defaultdict(dict)
        for line in open(f):
            if line.startswith("#") or not line.strip():
                continue
            p = line.rstrip("\n").split(",")
            try:
                if p[1].startswith("CPU"):       # per-CPU: time,CPUn,value,unit,event
                    key = p[4] if p[1] == "CPU" + a.cpu else p[1] + ":" + p[4]
                    t[float(p[0])][key] = float(p[2])
                else:                            # process: time,value,unit,event
                    t[float(p[0])][p[3]] = float(p[1])
            except (ValueError, IndexError):
                pass
        yield r, float(res) if res else None, [v for k, v in sorted(t.items()) if v.get("instructions", 0) > 1e8]

data = list(runs())
iv = [(r, v) for r, _, s in data for v in s]
rate = lambda v: v[a.mispredicts] / v["instructions"] * 1000
base = st.median(rate(v) for _, v in iv)
ep = [v for _, v in iv if rate(v) > a.threshold * base]
no = [v for _, v in iv if rate(v) < 1.1 * base]
res = [x for _, x, _ in data if x]
m = st.median(res)
print(f"{len(data)} runs: result spread {(max(res) - min(res)) / m * 100:.1f}%, worst {min(res) / m:.3f}, "
      f"below 0.99: {sum(1 for x in res if x / m < 0.99)}")
print(f"{len(iv)} intervals: {len(ep)} episode intervals in runs {sorted(set(r for r, v in iv if rate(v) > a.threshold * base))}")
if not ep:
    raise SystemExit
print(f"{'per 1000 instructions':40s} {'normal':>12s} {'episode':>12s} {'ratio':>7s}")
for k in sorted({k for _, v in iv for k in v} - {"instructions"}):
    f = (lambda v: v[k] / v["instructions"] * 1000) if not k.startswith("CPU") else (lambda v: v.get(k, 0))
    x, y = st.median(f(v) for v in no), st.median(f(v) for v in ep)
    label = k if not k.startswith("CPU") else k + " (count per interval)"
    print(f"{label:40s} {x:12.4g} {y:12.4g} {y / x if x else float('nan'):7.2f}")
ipc = lambda v: v["instructions"] / v["cycles"]
print(f"{'IPC':40s} {st.median(ipc(v) for v in no):12.4g} {st.median(ipc(v) for v in ep):12.4g}")

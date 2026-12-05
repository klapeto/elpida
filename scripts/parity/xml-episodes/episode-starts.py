#!/usr/bin/env python3
# For intervals.sh output counted per CPU (PERCPU=2): compares events per 10^9 cycles in normal intervals, the first
# interval of each episode ("start"), the interval just before it ("before") and all episode intervals. Shows whether
# something (kernel work, interrupts) happens on the CPU when an episode begins. Episode / normal as in episodes.py.
#
#   python3 episode-starts.py OUT [--cpu 2] [--mispredicts br_misp_retired.conditional:u] [--threshold 1.4]
#       [--events hw_interrupts.received,instructions:k,br_misp_retired.conditional:k]
import argparse, collections, glob, os, re, statistics as st

ap = argparse.ArgumentParser()
ap.add_argument("out"); ap.add_argument("--cpu", default="2"); ap.add_argument("--threshold", type=float, default=1.4)
ap.add_argument("--mispredicts", default="br_misp_retired.conditional:u")
ap.add_argument("--events", default="hw_interrupts.received,instructions:k,br_misp_retired.conditional:k")
a = ap.parse_args()

runs = {}
for f in glob.glob(os.path.join(a.out, "fe-*.txt")):
    t = collections.defaultdict(dict)
    for line in open(f):
        p = line.split(",")
        if len(p) > 4 and p[1] == "CPU" + a.cpu:
            try:
                t[float(p[0])][p[4]] = float(p[2])
            except ValueError:
                pass
    runs[f] = [v for _, v in sorted(t.items()) if v.get("instructions", 0) > 1e8]

rate = lambda v: v[a.mispredicts] / v["instructions"] * 1000
base = st.median(rate(v) for s in runs.values() for v in s)
rows = {"normal": [], "before": [], "start": [], "episode": []}
for s in runs.values():
    for i, v in enumerate(s):
        episode = rate(v) > a.threshold * base
        if rate(v) < 1.1 * base:
            rows["normal"].append(v)
        if episode:
            rows["episode"].append(v)
            if i == 0 or rate(s[i - 1]) <= a.threshold * base:
                rows["start"].append(v)
                if i > 0:
                    rows["before"].append(s[i - 1])
print("intervals:", {n: len(x) for n, x in rows.items()})
print(f"{'per 10^9 cycles':32}" + "".join(f"{n + ' median':>16}{'max':>12}" for n in rows))
for e in a.events.split(","):
    per = lambda v: v[e] / v["cycles"] * 1e9
    print(f"{e:32}" + "".join(f"{st.median(per(v) for v in rows[n]):16.0f}{max(per(v) for v in rows[n]):12.0f}" for n in rows))

#!/usr/bin/env python3
# Summarises switches.sh recordings: per run, the result (relative to the median) and how long kernel workers
# (kworker) held the benchmark's CPU. Input: the text of `perf script --show-switch-events -F comm,pid,tid,cpu,time,event`
# for each run, preceded by a line "RUN <n> <result>" (see docs/development/run-to-run-spread.md, "Matrix inverse:
# the low runs").
#
#   python3 switches.py switches.txt [--cpu 2]
import argparse, re, statistics as st

ap = argparse.ArgumentParser(); ap.add_argument("file"); ap.add_argument("--cpu", type=int, default=2)
a = ap.parse_args()
runs, cur = {}, None
for line in open(a.file):
    if line.startswith("RUN"):
        _, r, res = line.split(); cur = int(r); runs[cur] = (float(res), []); continue
    m = re.match(r"\s*(.+?)\s+(\d+)/(\d+)\s+\[(\d+)\]\s+([\d.]+): PERF_RECORD_SWITCH_CPU_WIDE OUT", line)
    if m and int(m.group(4)) == a.cpu:
        runs[cur][1].append((float(m.group(5)), m.group(1).strip()))
med = st.median(v[0] for v in runs.values())
for r, (res, sw) in sorted(runs.items(), key=lambda x: x[1][0]):
    # an OUT record names the task that ran since the previous switch on the CPU
    held = sum(sw[i][0] - sw[i - 1][0] for i in range(1, len(sw)) if sw[i][1].startswith("kworker"))
    print(f"run {r:3} {res / med:.4f}  kworker on CPU {a.cpu}: {held * 1000:6.1f} ms")

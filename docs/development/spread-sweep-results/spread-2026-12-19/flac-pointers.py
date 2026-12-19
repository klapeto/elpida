#!/usr/bin/env python3
# flac-pointers.sh's output: per run the result relative to the median, 4K aliasing per 1000 instructions and the
# buffers' addresses (page offset in brackets); then the runs grouped by the page offsets of (input, state, output).
# Usage: flac-pointers.py OUT
import glob, os, re, statistics, sys
from collections import defaultdict
runs = []
for p in glob.glob(os.path.join(sys.argv[1], "run-*.txt")):
    i = int(re.search(r"run-(\d+)", p)[1])
    lines = open(p).read().split("\n")
    res = float(lines[0])
    triples = [l.split() for l in lines[1:] if l.strip()]
    c = {}
    for l in open(os.path.join(sys.argv[1], f"c-{i}.txt")):
        f = l.strip().split(",")
        if len(f) > 3 and f[0].replace(".", "").isdigit():
            c[f[2].split(":")[0]] = float(f[0])
    runs.append((i, res, 1000 * c["ld_blocks_partial.address_alias"] / c["instructions"], triples))
m = statistics.median(r for _, r, _, _ in runs)
off = lambda a: int(a, 16) & 0xfff
groups = defaultdict(list)
print(f"{len(runs)} runs, median {m:.6g}")
print(" run  result  alias/1k  pData (off)  pFlac (off)  out (off)  iterations   [extra triples]")
for i, r, a, t in sorted(runs):
    t.sort(key=lambda x: -int(x[3]))
    d, f, o, n = t[0]
    extra = f"  +{len(t) - 1} other triples" if len(t) > 1 else ""
    print(f"{i:4d}  {r / m:.4f}  {a:7.2f}   {d} ({off(d):03x})  {f} ({off(f):03x})  {o} ({off(o):03x})  {n}{extra}")
    groups[(off(d), off(f), off(o))].append(r / m)
print("\nby page offsets (input, state, output): runs, min, max")
for k, v in sorted(groups.items(), key=lambda kv: min(kv[1])):
    print(f"  {k[0]:03x} {k[1]:03x} {k[2]:03x}: {len(v):3d}  {min(v):.4f}  {max(v):.4f}")

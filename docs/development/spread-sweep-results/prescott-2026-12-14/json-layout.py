#!/usr/bin/env python3
# Correlates the regions of json-layout.sh's maps with the result: per run the start of the binary (PIE), the
# 128 MB mimalloc arena, the 8 MB thread stack (8 MB + guard), libc and the main stack, sorted by result.
# Usage: json-layout.py DIR
import csv, sys, os
d = sys.argv[1]
res = {int(r["run"]): float(r["result"]) for r in csv.DictReader(open(os.path.join(d, "results.csv")))}
rows = []
for run, r in res.items():
    reg = {}
    for line in open(os.path.join(d, f"maps-{run}.txt")):
        p = line.split(); a, b = (int(x, 16) for x in p[0].split("-")); name = p[5] if len(p) > 5 else ""
        size = b - a
        if name.endswith("web-benchmarks") and "pie" not in reg: reg["pie"] = a
        elif name.endswith("libc.so.6") and "libc" not in reg: reg["libc"] = a
        elif name == "[stack]": reg["stack"] = b
        elif not name and size >= 64 << 20: reg["arena"] = a
        elif not name and size == 8 << 20: reg["tstack"] = b
    rows.append((r, run, reg))
keys = ["pie", "arena", "tstack", "libc", "stack"]
print("result      run  " + "  ".join(f"{k:>8s}" for k in keys))
for r, run, reg in sorted(rows):
    print(f"{r/1e6:6.2f}M  {run:4d}  " + "  ".join(f"{reg.get(k, 0):08x}" for k in keys))

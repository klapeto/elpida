#!/usr/bin/env python3
# For json-layout.sh's runs: which address bit (12-27) of each region, or of the difference between two regions,
# separates the fast runs from the slow ones (threshold: halfway between the two result levels). Prints the
# variables and bits that separate perfectly or nearly (at most 2 runs off).
# Usage: json-bits.py DIR
import csv, os, sys, itertools
sys.path.insert(0, os.path.dirname(__file__))
d = sys.argv[1]
res = {int(r["run"]): float(r["result"]) for r in csv.DictReader(open(os.path.join(d, "results.csv")))}
thr = (min(res.values()) + max(res.values())) / 2
regs = {}
for run in res:
    reg = {}
    for line in open(os.path.join(d, f"maps-{run}.txt")):
        p = line.split(); a, b = (int(x, 16) for x in p[0].split("-")); name = p[5] if len(p) > 5 else ""
        if name.endswith("web-benchmarks") and "pie" not in reg: reg["pie"] = a
        elif name.endswith("libc.so.6") and "libc" not in reg: reg["libc"] = a
        elif name == "[stack]": reg["stack"] = b
        elif not name and b - a == 8 << 20: reg["tstack"] = b
    regs[run] = reg
vals = {k: {r: regs[r][k] for r in res} for k in ["pie", "tstack", "libc", "stack"]}
for a, b in itertools.combinations(list(vals), 2):
    vals[f"{a}-{b}"] = {r: (vals[a][r] - vals[b][r]) & 0xffffffff for r in res}
for name, v in vals.items():
    for bit in range(12, 28):
        slow1 = sum(1 for r in res if (res[r] < thr) == bool(v[r] >> bit & 1))
        off = min(slow1, len(res) - slow1)
        if off <= 2:
            print(f"{name:14s} bit {bit:2d}: {off} runs off ({'slow when 1' if slow1 > len(res) / 2 else 'slow when 0'})")

# Windows: for each variable and modulus 2^k, the best circular interval of (value mod 2^k) holding the slow runs;
# prints those with at most 1 run off.
print("windows:")
for name, v in vals.items():
    for k in range(13, 28):
        m = 1 << k
        pts = sorted((v[r] % m, res[r] < thr) for r in res)
        n = len(pts); best = n
        for i in range(n):
            for j in range(n):
                # interval from pts[i] to pts[j] circularly, classified slow
                inside = set((i + t) % n for t in range(((j - i) % n) + 1))
                off = sum(1 for t, (_, s) in enumerate(pts) if (t in inside) != s)
                best = min(best, off)
        if best <= 1:
            print(f"  {name:14s} mod 2^{k}: {best} off")

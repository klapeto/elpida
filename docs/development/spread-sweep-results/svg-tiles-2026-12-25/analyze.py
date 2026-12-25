#!/usr/bin/env python3
# Medians of ab.csv (run.sh). run.sh's `grep -o '[0-9.e+]*'` also matched the "e" of "result", so each row ends in
# "e" and its value is on the next line: rows are read as "round,build,mode,e" followed by the value.
# Usage: analyze.py ab.csv
import statistics as st, sys

lines = [l.strip() for l in open(sys.argv[1]) if l.strip()][1:]
rows = []
i = 0
while i < len(lines):
    r, build, mode, _ = lines[i].split(",")
    rows.append((int(r), build, mode, float(lines[i + 1])))
    i += 2

for mode in ("single", "multi"):
    old = [v for _, b, m, v in rows if b == "old" and m == mode]
    new = [v for _, b, m, v in rows if b == "new" and m == mode]
    mo, mn = st.median(old), st.median(new)
    print(f"{mode:6} 16x16: median {mo:12.0f} spread {(max(old) - min(old)) / mo * 100:4.2f}% | "
          f"8x8: median {mn:12.0f} spread {(max(new) - min(new)) / mn * 100:4.2f}% | 8x8/16x16 {mn / mo:.4f} "
          f"(n={len(old)}, {len(new)})")
    print("       per round 8x8/16x16: " + " ".join(f"{n / o:.4f}" for o, n in zip(old, new)))

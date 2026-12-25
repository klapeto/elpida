#!/usr/bin/env python3
# Medians of results.csv (run.sh): CI package against the local build, per mode, and against the base scores.
# Usage: analyze.py results.csv
import csv, statistics as st, sys

BASE = {"single": 1333741.850305, "multi": 14665094.057177}  # from the local build's 20 full runs, 2026-12-25
rows = list(csv.DictReader(open(sys.argv[1])))
for mode in ("single", "multi"):
    v = {b: [float(r["result"]) for r in rows if r["build"] == b and r["mode"] == mode] for b in ("ci", "local")}
    m = {b: st.median(x) for b, x in v.items()}
    print(f"{mode:6} ci median {m['ci']:12.0f} spread {(max(v['ci']) - min(v['ci'])) / m['ci'] * 100:4.2f}% | "
          f"local median {m['local']:12.0f} spread {(max(v['local']) - min(v['local'])) / m['local'] * 100:4.2f}% | "
          f"ci/local {m['ci'] / m['local']:.4f} | ci/base {m['ci'] / BASE[mode]:.4f} (n={len(v['ci'])}, {len(v['local'])})")
    print("       per round ci/local: " + " ".join(f"{c / l:.4f}" for c, l in zip(v["ci"], v["local"])))

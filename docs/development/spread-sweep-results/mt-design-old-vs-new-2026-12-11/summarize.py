#!/usr/bin/env python3
# Per machine: the multi-thread, single-thread and total scores of the old and new designs (median of the rounds), and
# every machine relative to the reference machine (first argument) under each design. The scores of the two designs
# use different base scores, so only the ratios between machines are compared.
# Usage: summarize.py <reference machine dir> <machine dir> ...   (each dir holds result-{old,new}-<round>.json)
import json, sys, os, glob, statistics
def scores(d, b):
    out = {"mt": [], "st": [], "total": []}
    for f in sorted(glob.glob(os.path.join(d, f"result-{b}-*.json"))):
        r = json.load(open(f))["results"][0]
        out["mt"].append(r["multiThreadScore"]); out["st"].append(r["singleThreadScore"]); out["total"].append(r["totalScore"])
    return {k: statistics.median(v) for k, v in out.items()}, out
dirs = sys.argv[1:]
data = {os.path.basename(os.path.normpath(d)): {b: scores(d, b) for b in ("old", "new")} for d in dirs}
ref = os.path.basename(os.path.normpath(dirs[0]))
print(f"{'machine':10} {'design':6} {'MT':>9} {'ST':>9} {'total':>9}   rounds MT")
for m, v in data.items():
    for b in ("old", "new"):
        med, allr = v[b]
        print(f"{m:10} {b:6} {med['mt']:9.1f} {med['st']:9.1f} {med['total']:9.1f}   {' '.join(f'{x:.1f}' for x in allr['mt'])}")
print(f"\nrelative to {ref}:")
print(f"{'machine':10} {'MT old':>8} {'MT new':>8} {'new/old':>8} {'ST old':>8} {'ST new':>8} {'tot old':>8} {'tot new':>8}")
for m, v in data.items():
    r = {b: {k: v[b][0][k] / data[ref][b][0][k] for k in ("mt", "st", "total")} for b in ("old", "new")}
    print(f"{m:10} {r['old']['mt']:8.4f} {r['new']['mt']:8.4f} {r['new']['mt'] / r['old']['mt']:8.3f} {r['old']['st']:8.4f} "
          f"{r['new']['st']:8.4f} {r['old']['total']:8.4f} {r['new']['total']:8.4f}")

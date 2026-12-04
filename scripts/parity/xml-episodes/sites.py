#!/usr/bin/env python3
# Compares where branches mispredict in episode and normal 250 ms bins of mispredict-sites.sh output. A bin is an
# episode when it holds more than 1.4x the run's median number of samples, normal when below 1.1x; the first and last
# bin of a run are skipped. Prints mispredicts per bin per function and the instructions that grow the most.
#
#   python3 sites.py OUT
import collections, glob, os, re, statistics as st, sys

out = sys.argv[1]
ep, no = collections.Counter(), collections.Counter()
nep = nno = 0
for f in glob.glob(os.path.join(out, "ms-*.txt")):
    rows = []
    for line in open(f):
        p = line.split(None, 2)
        if len(p) < 3:
            continue
        rows.append((float(p[0].rstrip(":")), p[2].strip()))
    if not rows:
        continue
    t0 = rows[0][0]
    bins = collections.defaultdict(list)
    for t, s in rows:
        bins[int((t - t0) / 0.25)].append(s)
    inner = [k for k in bins if 0 < k < max(bins)]
    if not inner:
        continue
    med = st.median(len(bins[k]) for k in inner)
    for k in inner:
        if len(bins[k]) > 1.4 * med:
            ep.update(bins[k]); nep += 1
        elif len(bins[k]) < 1.1 * med:
            no.update(bins[k]); nno += 1
print(f"episode bins {nep}, normal bins {nno}")
if not nep:
    raise SystemExit
func = lambda s: re.sub(r"\+0x[0-9a-f]+$", "", s)
fe, fn = collections.Counter(), collections.Counter()
for s, c in ep.items(): fe[func(s)] += c
for s, c in no.items(): fn[func(s)] += c
print("per function: mispredicts per bin, normal -> episode")
for f, _ in (fe + fn).most_common(10):
    print(f"  {f[:90]:90s} {fn[f] / nno:8.1f} -> {fe[f] / nep:8.1f}")
print("instructions that grow the most (per bin)")
for d, s in sorted(((ep[s] / nep - no[s] / nno, s) for s in set(ep) | set(no)), reverse=True)[:10]:
    print(f"  {s[:90]:90s} {no[s] / nno:8.1f} -> {ep[s] / nep:8.1f}")

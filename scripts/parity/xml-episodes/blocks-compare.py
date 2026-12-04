#!/usr/bin/env python3
# Compares instrumented.sh output directories: per directory the runs with slow blocks (more than 8% above the run's
# median ticks per parse), the result spread, which layout signature the runs had, and the medians of every counter in
# slow and normal blocks. The first block of every run (warm-up) is skipped.
#
#   python3 blocks-compare.py OUT [OUT...]
import collections, glob, os, statistics as st, sys

cols = ["ticks/parse", "memcpy calls", "dst unaligned", "src unaligned", "layout signature", "memcpy bytes",
        "memcmp calls", "memcmp unaligned", "memcmp matched", "memcmp bytes"]
for out in sys.argv[1:]:
    res, slow, normal, by_sig = [], [], [], collections.defaultdict(list)
    files = glob.glob(os.path.join(out, "s-*.csv"))
    for f in files:
        r = f.rsplit("-", 1)[1][:-4]
        rows = [list(map(float, l.split(","))) for l in open(f) if l.strip()][1:]
        med = st.median(x[0] for x in rows)
        s = [x for x in rows if x[0] > 1.08 * med]
        slow += s; normal += [x for x in rows if x[0] < 1.02 * med]
        by_sig[round(st.median(x[4] for x in rows))].append(len(s))
        t = open(os.path.join(out, f"res-{r}.txt")).read().strip()
        if t: res.append(float(t))
    m = st.median(res)
    print(f"== {out}: {len(files)} runs, {sum(1 for v in by_sig.values() for x in v if x)} with slow blocks, "
          f"{len(slow)} slow blocks; result spread {(max(res) - min(res)) / m * 100:.1f}%, worst {min(res) / m:.3f}")
    for sig, v in sorted(by_sig.items()):
        print(f"   layout {sig}: {len(v)} runs, {sum(1 for x in v if x)} with slow blocks")
    if slow:
        for i, c in enumerate(cols):
            print(f"   {c:17s} normal {st.median(x[i] for x in normal):12.6g}  slow {st.median(x[i] for x in slow):12.6g}")

#!/usr/bin/env python3
# Summarizes the per-iteration log of patches/xml-instrument.patch (one line per parse: TSC, then the cumulative memcpy
# and memcmp counters) in blocks of 100 ms. One CSV line per block:
#   TSC ticks per parse, memcpy calls per parse, share of memcpy destinations not 16-byte aligned, share of sources not
#   aligned, layout signature per call, memcpy bytes per parse, memcmp calls per parse, share of memcmp calls with an
#   unaligned buffer, memcmp bytes matched per parse, memcmp bytes compared per parse
#
#   python3 blocks.py DUMP.csv      (TSC_HZ, default 3.7e9)
import os, sys

hz = float(os.environ.get("TSC_HZ", "3.7e9"))
rows = [list(map(int, l.split(","))) for l in open(sys.argv[1]) if l.strip()]
block, t0 = [], rows[0][0]
for a, b in zip(rows, rows[1:]):
    block.append([y - x for x, y in zip(a, b)])
    if b[0] - t0 > hz / 10:
        n = len(block)
        s = [sum(x[i] for x in block) for i in range(10)]
        calls = max(s[1], 1)
        print(",".join(f"{x:.5g}" for x in (s[0] / n, s[1] / n, s[2] / calls, s[3] / calls, s[4] / calls, s[5] / n,
                                            s[6] / n, s[7] / max(s[6], 1), s[8] / n, s[9] / n)))
        block, t0 = [], b[0]

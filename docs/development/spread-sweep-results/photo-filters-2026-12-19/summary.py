#!/usr/bin/env python3
# Summary of run.sh: per benchmark and mode (4k / thp) the spread of results (relative to the benchmark's median over
# both modes), runs below 0.99, and per-run counters per 1000 instructions; then, per benchmark and mode, the
# correlation of each counter rate with the result.
# Usage: summary.py results.csv
import csv, collections, statistics as st, sys

rows = collections.defaultdict(list)
for r in csv.DictReader(open(sys.argv[1])):
    if not r['result']:
        continue
    rows[(r['benchmark'], r['thp'])].append(r)
C = ['l1d_repl', 'l2_miss', 'l2_stall', 'dtlb_walk']


def corr(a, b):
    ma, mb = st.mean(a), st.mean(b)
    sa = sum((x - ma) ** 2 for x in a) ** .5
    sb = sum((y - mb) ** 2 for y in b) ** .5
    return sum((x - ma) * (y - mb) for x, y in zip(a, b)) / (sa * sb) if sa and sb else 0


for bench in sorted({k[0] for k in rows}):
    med = st.median(float(r['result']) for k in rows if k[0] == bench for r in rows[k])
    print(f'## {bench}')
    print(f'  {"mode":4} {"n":>3} {"spread":>7} {"<0.99":>5} {"lowest":>7} {"median":>7}  '
          + ' '.join(f'{c:>9}' for c in C) + '  IPC    thp pages')
    for mode in ('4k', 'thp'):
        rs = rows.get((bench, mode), [])
        if not rs:
            continue
        v = sorted(float(r['result']) / med for r in rs)
        rate = {c: [float(r[c]) / float(r['instructions']) * 1e3 for r in rs] for c in C}
        ipc = st.median(float(r['instructions']) / float(r['cycles']) for r in rs)
        print(f'  {mode:4} {len(rs):3} {(v[-1] - v[0]) * 100:6.2f}% {sum(x < 0.99 for x in v):5} {v[0]:7.4f} '
              f'{st.median(v):7.4f}  ' + ' '.join(f'{st.median(rate[c]):9.4f}' for c in C)
              + f'  {ipc:.3f}  {st.median(int(r["thp_faults"]) for r in rs)}')
        res = [float(r['result']) for r in rs]
        print('       correlation with result: ' + ' '.join(f'{c} {corr(rate[c], res):+.2f}' for c in C)
              + f'  IPC {corr([float(r["instructions"]) / float(r["cycles"]) for r in rs], res):+.2f}')
